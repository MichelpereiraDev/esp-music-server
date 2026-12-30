/*
  ESP32-S3 - ESP MUSIC SERVER v4.7 (módulo SD HW-125)
  Arduino-ESP32 Core 3.x

  LIGAÇÃO HW-125 (VCC precisa de 5V!)
    VCC  -> 5V
    GND  -> GND
    MISO -> GPIO 13
    MOSI -> GPIO 11
    SCK  -> GPIO 12
    CS   -> GPIO 10

  LIGAÇÃO OLED SSD1306 I2C
    VCC -> 3.3V | GND -> GND | SDA -> GPIO 8 | SCL -> GPIO 9

  BIBLIOTECAS
    ESP Async WebServer, Async TCP, Adafruit GFX, Adafruit SSD1306,
    Improv WiFi Library (Jonathas Barbosa)

  WI-FI
    Não precisa editar o código: depois de gravar pela página de instalação
    (ESP Web Tools), ela pede a rede e a senha pelo cabo USB (protocolo Improv)
    e o ESP32 guarda na memória. Para fixar a rede no código, preencha
    WIFI_SSID / WIFI_PASSWORD abaixo (a rede salva pela página tem prioridade).

  API (sem senha - acessível por qualquer aparelho da rede)
    GET    /api/info
    GET    /api/tracks
    GET    /api/files?path=/musicas
    GET    /stream?file=/musicas/x.mp3
    POST   /upload?path=/musicas/Pasta/Sub   (cria as pastas que faltarem)
    DELETE /delete?file=/musicas/x.mp3
    POST   /mkdir?path=/musicas&name=Rock
    GET    /files   (gerenciador web: pastas, arrastar e soltar)
*/

#include <Arduino.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <ESPmDNS.h>
#include <SD.h>
#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Preferences.h>
#include <ImprovWiFiLibrary.h>

// ============================================================
// CONFIGURAÇÃO
// ============================================================
#define FW_VERSION "4.7.0"

// Opcional: rede fixa no código. Deixe vazio para configurar pela página de instalação.
const char* WIFI_SSID     = "";
const char* WIFI_PASSWORD = "";

#define MUSIC_DIR "/musicas"

// IP fixo (opcional). Por padrão o IP vem do roteador (DHCP): veja no OLED, na Serial
// ou use http://esp-music.local. Para IP fixo, troque para 1 e ajuste os endereços.
#define USE_STATIC_IP 0
#if USE_STATIC_IP
IPAddress local_IP(10, 0, 0, 66);
IPAddress gateway(10, 0, 0, 1);
IPAddress subnet(255, 255, 255, 0);
IPAddress dns1(8, 8, 8, 8);
IPAddress dns2(8, 8, 4, 4);
#endif

// SD (HW-125)
#define SD_CS_PIN   10
#define SD_CLK_PIN  12
#define SD_MISO_PIN 13
#define SD_MOSI_PIN 11

// OLED
#define OLED_WIDTH   128
#define OLED_HEIGHT  64
#define OLED_SDA      8
#define OLED_SCL      9
#define OLED_ADDRESS  0x3C

#define DISPLAY_INTERVAL 1000
#define SD_RETRY_INTERVAL 5000

// ============================================================
// ESTADO
// ============================================================
AsyncWebServer server(80);
Adafruit_SSD1306 display(OLED_WIDTH, OLED_HEIGHT, &Wire, -1);

bool sdReady = false;
bool wifiReady = false;
bool displayReady = false;
bool hasCreds = false;       // existe uma rede Wi-Fi salva
bool mdnsStarted = false;
unsigned long lastWifiTry = 0;
Preferences prefs;
ImprovWiFi improvSerial(&Serial);
volatile bool needRescan = false;

unsigned long bootMillis = 0;
unsigned long lastDisplayUpdate = 0;
unsigned long lastSdRetry = 0;

uint32_t loopCounter = 0;
uint32_t lastLoopCounter = 0;
uint32_t lastCpuSample = 0;
int cpuLoad = 0;
int totalTracks = 0;

File uploadFile;
String uploadPath;
bool uploadOk = false;
volatile unsigned long lastWriteActivity = 0;  // último upload/exclusão (adia o rescan)

// ============================================================
// HTML DO GERENCIADOR
// ============================================================
const char FILE_MANAGER_HTML[] PROGMEM =
"<!DOCTYPE html>\n"
"<html lang=\"pt-BR\"><head><meta charset=\"UTF-8\">\n"
"<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">\n"
"<title>ESP Music Server</title>\n"
"<style>\n"
":root{--bg:#0b1220;--panel:#111c30;--line:#25334a;--txt:#eaf2ff;--mut:#8fa6c6;--acc:#1976d2;--folder:#ffd166;--red:#b52b35}\n"
"*{box-sizing:border-box}\n"
"html,body{height:100%}\n"
"body{margin:0;background:var(--bg);color:var(--txt);font-family:\"Segoe UI\",Arial,sans-serif;display:flex;flex-direction:column}\n"
"header{background:var(--panel);padding:12px 18px;border-bottom:1px solid var(--line);display:flex;align-items:center;gap:12px}\n"
"header h1{margin:0;font-size:18px}\n"
"header .sub{color:var(--mut);font-size:12px;margin-left:auto}\n"
".bar{display:flex;gap:8px;flex-wrap:wrap;align-items:center;padding:10px 18px;background:var(--panel);border-bottom:1px solid var(--line)}\n"
"button{border:0;border-radius:8px;padding:9px 13px;cursor:pointer;background:var(--acc);color:#fff;font-weight:600;font-size:13px}\n"
"button:hover{filter:brightness(1.12)}\n"
"button.gray{background:#33445e}\n"
"button.danger{background:var(--red)}\n"
"button.ghost{background:transparent;color:var(--mut);padding:6px 9px}\n"
".crumbs{display:flex;align-items:center;gap:2px;flex-wrap:wrap;padding:8px 18px;color:var(--mut);font-size:14px;border-bottom:1px solid var(--line)}\n"
".crumbs button{background:transparent;color:#8fd3ff;padding:4px 8px;font-weight:600}\n"
".crumbs button:hover{background:#1b2a45}\n"
"main{flex:1;min-height:0;display:flex;flex-direction:column;padding:12px 18px 8px}\n"
"#pane{flex:1;min-height:0;overflow:auto;background:var(--panel);border:1px solid var(--line);border-radius:10px}\n"
"#pane.drag{outline:2px dashed #37a7ff;outline-offset:-6px}\n"
"table{width:100%;border-collapse:collapse}\n"
"thead th{position:sticky;top:0;background:#16233b;color:#91a8c6;font-size:12px;text-align:left;padding:9px 8px;border-bottom:1px solid var(--line);cursor:pointer;user-select:none;z-index:1}\n"
"td{padding:9px 8px;border-bottom:1px solid #1d2b43;font-size:14px;white-space:nowrap}\n"
"td.name{white-space:normal;word-break:break-all;width:100%}\n"
"tr:hover td{background:#16233b}\n"
"tr.sel td{background:#183056}\n"
"tr.drop td{background:#1c4a7a}\n"
".ck{width:34px;text-align:center}\n"
".folder{color:var(--folder);cursor:pointer}\n"
".ico{display:inline-block;width:24px}\n"
"td a,td button.ghost{color:#8fd3ff;text-decoration:none;font-size:15px}\n"
".empty{padding:40px 10px;text-align:center;color:var(--mut)}\n"
"footer{display:flex;gap:14px;flex-wrap:wrap;align-items:center;padding:6px 18px 10px;color:var(--mut);font-size:12px}\n"
"#msg{margin-left:auto;color:#8fd3ff}\n"
".sdbar{width:110px;height:6px;background:#25334a;border-radius:3px;overflow:hidden}\n"
".sdbar div{height:100%;width:0;background:#37a7ff}\n"
"#hint{display:none;position:fixed;left:50%;top:78px;transform:translateX(-50%);background:#1976d2;color:#fff;padding:10px 18px;border-radius:10px;font-weight:600;pointer-events:none;z-index:20;box-shadow:0 6px 20px rgba(0,0,0,.4)}\n"
"#up{display:none;position:fixed;right:16px;bottom:16px;width:320px;max-width:calc(100% - 32px);background:#16233b;border:1px solid #33507a;border-radius:12px;padding:14px;z-index:30;box-shadow:0 8px 28px rgba(0,0,0,.5)}\n"
"#up b{font-size:14px}\n"
"#upf{font-size:12px;color:var(--mut);margin:6px 0;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}\n"
".pb{height:8px;background:#25334a;border-radius:4px;overflow:hidden}\n"
".pb div{height:100%;width:0;background:#37a7ff;transition:width .2s}\n"
"#upe{font-size:12px;color:#ff8a8a;margin-top:6px;max-height:70px;overflow:auto}\n"
"#upb{margin-top:10px;display:flex;gap:8px}\n"
"</style></head><body>\n"
"<header><h1>🎵 ESP Music Server</h1><div class=\"sub\" id=\"host\">gerenciador de arquivos</div></header>\n"
"<div class=\"bar\">\n"
"<button class=\"gray\" onclick=\"goUp()\">⬆ Voltar</button>\n"
"<button class=\"gray\" onclick=\"load();loadInfo()\">🔄 Atualizar</button>\n"
"<button onclick=\"newFolder()\">📁 Nova pasta</button>\n"
"<button onclick=\"$('fFiles').click()\">🎵 Adicionar músicas</button>\n"
"<button onclick=\"$('fDir').click()\">📂 Adicionar pasta</button>\n"
"<button class=\"danger\" id=\"delSel\" style=\"display:none\" onclick=\"delSelected()\">🗑 Excluir selecionados</button>\n"
"<input type=\"file\" id=\"fFiles\" multiple accept=\".mp3,.wav,.ogg,.flac,.jpg,.jpeg,.png\" hidden>\n"
"<input type=\"file\" id=\"fDir\" webkitdirectory directory multiple hidden>\n"
"</div>\n"
"<div class=\"crumbs\" id=\"crumbs\"></div>\n"
"<main><div id=\"pane\"><table>\n"
"<thead><tr><th class=\"ck\"><input type=\"checkbox\" id=\"all\"></th><th onclick=\"sortBy('name')\">Nome <span id=\"s_name\"></span></th><th onclick=\"sortBy('size')\">Tamanho <span id=\"s_size\"></span></th><th>Tipo</th><th></th></tr></thead>\n"
"<tbody id=\"list\"></tbody></table></div></main>\n"
"<footer><span id=\"cnt\">-</span><span id=\"sd\"></span><div class=\"sdbar\"><div id=\"sdfill\"></div></div><span id=\"msg\">Arraste pastas ou músicas para dentro da página</span></footer>\n"
"<div id=\"hint\"></div>\n"
"<div id=\"up\"><b id=\"upt\">Enviando...</b><div id=\"upf\"></div><div class=\"pb\"><div id=\"upbar\"></div></div><div id=\"upe\"></div>\n"
"<div id=\"upb\"><button class=\"danger\" id=\"upc\" onclick=\"cancelUp()\">Cancelar</button><button class=\"gray\" id=\"upx\" style=\"display:none\" onclick=\"$('up').style.display='none'\">Fechar</button></div></div>\n"
"<script>\n"
"\"use strict\";\n"
"const ROOT=\"/musicas\";\n"
"let cwd=ROOT,entries=[],sel=new Set(),sortKey=\"name\",sortDir=1;\n"
"const $=id=>document.getElementById(id);\n"
"const OKFILE=/\\.(mp3|wav|ogg|flac|jpe?g|png)$/i;\n"
"const AUDIO=/\\.(mp3|wav|ogg|flac)$/i;\n"
"const sleep=ms=>new Promise(r=>setTimeout(r,ms));\n"
"const say=(t,err)=>{const m=$(\"msg\");m.textContent=t;m.style.color=err?\"#ff8a8a\":\"#8fd3ff\";};\n"
"const seg=s=>{s=String(s).replace(/[\\\\:*?\"<>|']/g,\"_\").replace(/^[\\s.]+|[\\s.]+$/g,\"\");return s||\"_\";};\n"
"const joinPath=(base,rel)=>base+(rel?\"/\"+rel.split(\"/\").filter(Boolean).map(seg).join(\"/\"):\"\");\n"
"const parentOf=p=>{const i=p.lastIndexOf(\"/\");const q=p.substring(0,i);return q.startsWith(ROOT)?q:ROOT;};\n"
"const fmtMB=m=>m>=1024?(m/1024).toFixed(1)+\" GB\":m+\" MB\";\n"
"window.onerror=(m,u,l)=>say(\"Erro JS: \"+m+\" (linha \"+l+\")\",true);\n"
"\n"
"/* ---------- listagem ---------- */\n"
"async function load(){\n"
"  try{\n"
"    const r=await fetch(\"/api/files?path=\"+encodeURIComponent(cwd));\n"
"    if(r.status===404&&cwd!==ROOT){cwd=ROOT;return load();}\n"
"    if(!r.ok)throw new Error(r.status===404?\"SD não encontrado\":\"HTTP \"+r.status);\n"
"    entries=(await r.json()).entries||[];\n"
"  }catch(e){entries=[];say(\"Erro ao listar: \"+e.message,true);}\n"
"  sel.clear();render();\n"
"}\n"
"const cmp=(a,b)=>{\n"
"  if(a.dir!==b.dir)return a.dir?-1:1;\n"
"  if(sortKey===\"size\"&&!a.dir)return((a.bytes||0)-(b.bytes||0))*sortDir;\n"
"  return a.name.localeCompare(b.name,undefined,{numeric:true,sensitivity:\"base\"})*sortDir;\n"
"};\n"
"function sortBy(k){\n"
"  if(sortKey===k)sortDir=-sortDir;else{sortKey=k;sortDir=1;}\n"
"  $(\"s_name\").textContent=sortKey===\"name\"?(sortDir>0?\"▲\":\"▼\"):\"\";\n"
"  $(\"s_size\").textContent=sortKey===\"size\"?(sortDir>0?\"▲\":\"▼\"):\"\";\n"
"  render();\n"
"}\n"
"function typeOf(x){\n"
"  if(x.dir)return \"Pasta\";\n"
"  if(AUDIO.test(x.name))return x.name.split(\".\").pop().toUpperCase();\n"
"  if(/\\.(jpe?g|png)$/i.test(x.name))return \"Imagem\";\n"
"  return \"Arquivo\";\n"
"}\n"
"function iconOf(x){return x.dir?\"📁\":AUDIO.test(x.name)?\"🎵\":/\\.(jpe?g|png)$/i.test(x.name)?\"🖼\":\"📄\";}\n"
"function mk(tag,cls,txt){const e=document.createElement(tag);if(cls)e.className=cls;if(txt!=null)e.textContent=txt;return e;}\n"
"function renderCrumbs(){\n"
"  const c=$(\"crumbs\");c.textContent=\"\";\n"
"  const parts=cwd.split(\"/\").filter(Boolean);let p=\"\";\n"
"  parts.forEach((s,i)=>{\n"
"    p+=\"/\"+s;const path=p;\n"
"    const b=mk(\"button\",null,(i===0?\"💽 Músicas\":s));b.onclick=()=>go(path);c.appendChild(b);\n"
"    if(i<parts.length-1)c.appendChild(mk(\"span\",null,\"›\"));\n"
"  });\n"
"}\n"
"function render(){\n"
"  renderCrumbs();\n"
"  const tb=$(\"list\");tb.textContent=\"\";\n"
"  if(cwd!==ROOT){\n"
"    const tr=document.createElement(\"tr\");tr.dataset.dir=parentOf(cwd);\n"
"    tr.appendChild(mk(\"td\"));\n"
"    const n=mk(\"td\",\"name folder\",\"📁 ..\");n.onclick=goUp;tr.appendChild(n);\n"
"    tr.appendChild(mk(\"td\"));tr.appendChild(mk(\"td\"));tr.appendChild(mk(\"td\"));\n"
"    tb.appendChild(tr);\n"
"  }\n"
"  const list=entries.slice().sort(cmp);\n"
"  list.forEach(x=>{\n"
"    const tr=document.createElement(\"tr\");\n"
"    if(x.dir)tr.dataset.dir=x.path;\n"
"    const c0=mk(\"td\",\"ck\");const cb=document.createElement(\"input\");cb.type=\"checkbox\";cb.checked=sel.has(x.path);\n"
"    cb.onchange=()=>{cb.checked?sel.add(x.path):sel.delete(x.path);tr.classList.toggle(\"sel\",cb.checked);updSel();};\n"
"    c0.appendChild(cb);tr.appendChild(c0);\n"
"    const n=mk(\"td\",\"name\"+(x.dir?\" folder\":\"\"));\n"
"    n.appendChild(mk(\"span\",\"ico\",iconOf(x)));n.appendChild(document.createTextNode(x.name));\n"
"    if(x.dir)n.onclick=()=>go(x.path);\n"
"    tr.appendChild(n);\n"
"    tr.appendChild(mk(\"td\",null,x.dir?\"-\":(x.size||\"\")));\n"
"    tr.appendChild(mk(\"td\",null,typeOf(x)));\n"
"    const ac=mk(\"td\");\n"
"    if(!x.dir){\n"
"      const a=document.createElement(\"a\");a.textContent=\"⬇\";a.title=\"Baixar\";\n"
"      a.href=\"/stream?file=\"+encodeURIComponent(x.path);a.download=x.name;a.style.marginRight=\"10px\";ac.appendChild(a);\n"
"    }\n"
"    const d=mk(\"button\",\"ghost\",\"🗑\");d.title=\"Excluir\";d.onclick=()=>delPaths([x]);ac.appendChild(d);\n"
"    tr.appendChild(ac);tb.appendChild(tr);\n"
"  });\n"
"  if(!list.length){\n"
"    const tr=document.createElement(\"tr\");const td=mk(\"td\",\"empty\",\"Pasta vazia. Arraste músicas ou pastas para cá, ou use os botões acima.\");\n"
"    td.colSpan=5;tr.appendChild(td);tb.appendChild(tr);\n"
"  }\n"
"  const nd=list.filter(x=>x.dir).length;\n"
"  $(\"cnt\").textContent=nd+\" pasta(s), \"+(list.length-nd)+\" arquivo(s)\";\n"
"  updSel();\n"
"}\n"
"function updSel(){\n"
"  $(\"delSel\").style.display=sel.size?\"\":\"none\";\n"
"  $(\"delSel\").textContent=\"🗑 Excluir selecionados (\"+sel.size+\")\";\n"
"  $(\"all\").checked=entries.length>0&&sel.size===entries.length;\n"
"}\n"
"$(\"all\").onchange=e=>{\n"
"  sel.clear();if(e.target.checked)entries.forEach(x=>sel.add(x.path));\n"
"  document.querySelectorAll(\"#list tr\").forEach(tr=>{const c=tr.querySelector(\"input\");if(c){c.checked=e.target.checked;tr.classList.toggle(\"sel\",c.checked);}});\n"
"  updSel();\n"
"};\n"
"function go(p){cwd=p;load();}\n"
"function goUp(){if(cwd!==ROOT)go(parentOf(cwd));}\n"
"\n"
"/* ---------- info do SD ---------- */\n"
"async function loadInfo(){\n"
"  try{\n"
"    const j=await(await fetch(\"/api/info\")).json();\n"
"    if(j.status!==\"online\"){$(\"sd\").textContent=\"SD offline\";$(\"sdfill\").style.width=\"0\";return;}\n"
"    $(\"sd\").textContent=\"SD: \"+fmtMB(j.used)+\" usados de \"+fmtMB(j.total)+\" • livre \"+fmtMB(j.free);\n"
"    $(\"sdfill\").style.width=(j.total?Math.round(j.used*100/j.total):0)+\"%\";\n"
"    $(\"host\").textContent=j.ip+\" • \"+j.tracks+\" músicas\";\n"
"  }catch(e){$(\"sd\").textContent=\"servidor offline\";}\n"
"}\n"
"\n"
"/* ---------- pastas e exclusão ---------- */\n"
"async function newFolder(){\n"
"  const n=prompt(\"Nome da nova pasta:\");if(!n)return;\n"
"  const r=await fetch(\"/mkdir?path=\"+encodeURIComponent(cwd)+\"&name=\"+encodeURIComponent(seg(n)),{method:\"POST\"});\n"
"  say(await r.text(),!r.ok);load();\n"
"}\n"
"let delCount=0;\n"
"async function rmRec(path,isDir){\n"
"  if(isDir){\n"
"    const r=await fetch(\"/api/files?path=\"+encodeURIComponent(path));\n"
"    if(r.ok){const j=await r.json();for(const e of(j.entries||[]))await rmRec(e.path,e.dir);}\n"
"  }\n"
"  const r=await fetch(\"/delete?file=\"+encodeURIComponent(path),{method:\"DELETE\"});\n"
"  if(!r.ok)throw new Error(path+\": \"+await r.text());\n"
"  delCount++;say(\"Excluindo... (\"+delCount+\")\");\n"
"}\n"
"async function delPaths(items){\n"
"  if(!items.length)return;\n"
"  const hasDir=items.some(i=>i.dir);\n"
"  const msg=items.length===1?\"Excluir \\\"\"+items[0].name+\"\\\"?\":\"Excluir \"+items.length+\" itens?\";\n"
"  if(!confirm(msg+(hasDir?\"\\nAs pastas serão apagadas com todo o conteúdo.\":\"\")))return;\n"
"  delCount=0;\n"
"  try{for(const it of items)await rmRec(it.path,it.dir);say(\"Excluído.\");}\n"
"  catch(e){say(\"Erro ao excluir: \"+e.message,true);}\n"
"  load();loadInfo();\n"
"}\n"
"function delSelected(){delPaths(entries.filter(x=>sel.has(x.path)));}\n"
"document.addEventListener(\"keydown\",e=>{\n"
"  if(e.key===\"Delete\"&&sel.size)delSelected();\n"
"});\n"
"\n"
"/* ---------- envio ---------- */\n"
"let queue=[],upBusy=false,cancelFlag=false,curXhr=null,curBytes=0,curSize=0,curName=\"\";\n"
"let upS={total:0,done:0,bytesTotal:0,bytesDone:0,failed:0},upErr=[];\n"
"function queueFiles(list,base){\n"
"  const items=[];let skipped=0;\n"
"  for(const x of list){\n"
"    if(!OKFILE.test(x.file.name)){skipped++;continue;}\n"
"    const parts=String(x.rel||x.file.name).split(\"/\").filter(Boolean);\n"
"    parts.pop();\n"
"    items.push({file:x.file,name:seg(x.file.name),dir:joinPath(base,parts.join(\"/\"))});\n"
"  }\n"
"  if(skipped)say(skipped+\" arquivo(s) ignorado(s): só MP3, WAV, OGG, FLAC e capas JPG/PNG.\");\n"
"  if(!items.length){if(!skipped)say(\"Nada para enviar.\");return;}\n"
"  if(!upBusy){upS={total:0,done:0,bytesTotal:0,bytesDone:0,failed:0};upErr=[];cancelFlag=false;}\n"
"  for(const it of items){queue.push(it);upS.total++;upS.bytesTotal+=it.file.size;}\n"
"  if(!upBusy)runQueue();else showPanel();\n"
"}\n"
"function sendOne(it){\n"
"  return new Promise((res,rej)=>{\n"
"    const x=new XMLHttpRequest();curXhr=x;curBytes=0;curSize=it.file.size;\n"
"    x.open(\"POST\",\"/upload?path=\"+encodeURIComponent(it.dir));\n"
"    x.upload.onprogress=e=>{curBytes=e.loaded;showPanel();};\n"
"    x.onload=()=>x.status===200?res():rej(new Error(x.responseText||(\"HTTP \"+x.status)));\n"
"    x.onerror=()=>rej(new Error(\"falha de rede\"));\n"
"    x.onabort=()=>{const e=new Error(\"cancelado\");e.cancel=true;rej(e);};\n"
"    const fd=new FormData();fd.append(\"file\",it.file,it.name);x.send(fd);\n"
"  });\n"
"}\n"
"async function sendRetry(it){\n"
"  let last;\n"
"  for(let a=0;a<3;a++){\n"
"    try{await sendOne(it);return;}\n"
"    catch(e){last=e;if(e.cancel||cancelFlag)throw e;await sleep(800*(a+1));}\n"
"  }\n"
"  throw last;\n"
"}\n"
"async function runQueue(){\n"
"  upBusy=true;\n"
"  while(queue.length&&!cancelFlag){\n"
"    const it=queue.shift();curName=it.dir.substring(ROOT.length)+\"/\"+it.name;showPanel();\n"
"    try{await sendRetry(it);}\n"
"    catch(e){if(!e.cancel){upS.failed++;upErr.push(it.name+\": \"+e.message);}}\n"
"    upS.done++;upS.bytesDone+=it.file.size;curBytes=0;curSize=0;\n"
"  }\n"
"  upBusy=false;queue=[];showPanel(true);\n"
"  load();loadInfo();\n"
"}\n"
"function showPanel(fin){\n"
"  const p=$(\"up\");p.style.display=\"block\";\n"
"  const done=upS.bytesDone+Math.min(curBytes,curSize);\n"
"  $(\"upbar\").style.width=(upS.bytesTotal?Math.min(100,Math.round(done*100/upS.bytesTotal)):0)+\"%\";\n"
"  $(\"upe\").textContent=upErr.join(\"\\n\");\n"
"  if(fin){\n"
"    if(!cancelFlag)$(\"upbar\").style.width=\"100%\";\n"
"    const ok=upS.done-upS.failed;\n"
"    $(\"upt\").textContent=cancelFlag?\"Envio cancelado\":\"Concluído: \"+ok+\" enviado(s)\"+(upS.failed?\", \"+upS.failed+\" com erro\":\"\");\n"
"    $(\"upf\").textContent=\"\";$(\"upc\").style.display=\"none\";$(\"upx\").style.display=\"\";\n"
"    say($(\"upt\").textContent,upS.failed>0);\n"
"    if(!upS.failed&&!cancelFlag)setTimeout(()=>{if(!upBusy)p.style.display=\"none\";},6000);\n"
"  }else{\n"
"    $(\"upt\").textContent=\"Enviando \"+Math.min(upS.done+1,upS.total)+\" de \"+upS.total;\n"
"    $(\"upf\").textContent=curName;$(\"upc\").style.display=\"\";$(\"upx\").style.display=\"none\";\n"
"  }\n"
"}\n"
"function cancelUp(){cancelFlag=true;queue=[];if(curXhr)curXhr.abort();}\n"
"window.addEventListener(\"beforeunload\",e=>{if(upBusy){e.preventDefault();e.returnValue=\"\";}});\n"
"\n"
"/* botões */\n"
"function fromInput(files){\n"
"  const list=[];for(const f of files)list.push({file:f,rel:f.webkitRelativePath||f.name});\n"
"  queueFiles(list,cwd);\n"
"}\n"
"$(\"fFiles\").onchange=e=>{fromInput(e.target.files);e.target.value=\"\";};\n"
"$(\"fDir\").onchange=e=>{fromInput(e.target.files);e.target.value=\"\";};\n"
"\n"
"/* arrastar e soltar (pastas inteiras) */\n"
"async function walk(en,rel,out){\n"
"  if(en.isFile){\n"
"    const f=await new Promise((ok,no)=>en.file(ok,no));\n"
"    out.push({file:f,rel:rel});\n"
"  }else if(en.isDirectory){\n"
"    const rd=en.createReader();\n"
"    for(;;){\n"
"      const batch=await new Promise((ok,no)=>rd.readEntries(ok,no));\n"
"      if(!batch.length)break;\n"
"      for(const c of batch)await walk(c,rel+\"/\"+c.name,out);\n"
"    }\n"
"  }\n"
"}\n"
"let dragN=0,hot=null;\n"
"const hasFiles=e=>e.dataTransfer&&Array.from(e.dataTransfer.types||[]).indexOf(\"Files\")>=0;\n"
"function setHint(){\n"
"  $(\"hint\").textContent=\"Solte para enviar para \"+(hot?hot.dataset.dir:cwd);\n"
"}\n"
"function showDrag(on){\n"
"  $(\"pane\").classList.toggle(\"drag\",on);$(\"hint\").style.display=on?\"block\":\"none\";\n"
"  if(!on&&hot){hot.classList.remove(\"drop\");hot=null;}\n"
"  if(on)setHint();\n"
"}\n"
"window.addEventListener(\"dragenter\",e=>{if(!hasFiles(e))return;e.preventDefault();dragN++;showDrag(true);});\n"
"window.addEventListener(\"dragover\",e=>{\n"
"  if(!hasFiles(e))return;e.preventDefault();e.dataTransfer.dropEffect=\"copy\";\n"
"  const r=e.target&&e.target.closest?e.target.closest(\"tr[data-dir]\"):null;\n"
"  if(r!==hot){if(hot)hot.classList.remove(\"drop\");hot=r;if(hot)hot.classList.add(\"drop\");setHint();}\n"
"});\n"
"window.addEventListener(\"dragleave\",e=>{if(!hasFiles(e))return;dragN--;if(dragN<=0){dragN=0;showDrag(false);}});\n"
"window.addEventListener(\"drop\",async e=>{\n"
"  if(!hasFiles(e))return;e.preventDefault();\n"
"  const base=hot?hot.dataset.dir:cwd;dragN=0;\n"
"  const dt=e.dataTransfer,ents=[],out=[];\n"
"  if(dt.items&&dt.items.length&&dt.items[0].webkitGetAsEntry){\n"
"    for(const it of dt.items){\n"
"      if(it.kind!==\"file\")continue;\n"
"      const en=it.webkitGetAsEntry();\n"
"      if(en)ents.push(en);else{const f=it.getAsFile();if(f)out.push({file:f,rel:f.name});}\n"
"    }\n"
"  }else{for(const f of dt.files)out.push({file:f,rel:f.name});}\n"
"  showDrag(false);\n"
"  say(\"Lendo pastas...\");\n"
"  try{for(const en of ents)await walk(en,en.name,out);}\n"
"  catch(err){say(\"Erro lendo a pasta: \"+err.message,true);return;}\n"
"  queueFiles(out,base);\n"
"});\n"
"\n"
"load();loadInfo();\n"
"</script></body></html>\n";

// ============================================================
// UTILITÁRIOS
// ============================================================
bool isAudio(const String& name) {
  String l = name; l.toLowerCase();
  return l.endsWith(".mp3") || l.endsWith(".wav") ||
         l.endsWith(".ogg") || l.endsWith(".flac");
}

String cleanName(const String& filename) {
  String n = filename;
  int s = n.lastIndexOf('/');
  if (s >= 0) n = n.substring(s + 1);
  int d = n.lastIndexOf('.');
  if (d > 0) n = n.substring(0, d);
  n.replace("_", " "); n.replace("-", " ");
  n.replace("\"", "'"); n.replace("\\", "");
  return n;
}

String humanSize(uint64_t b) {
  if (b < 1024ULL) return String((uint32_t)b) + " B";
  if (b < 1024ULL * 1024ULL) return String((uint32_t)(b / 1024ULL)) + " KB";
  if (b < 1024ULL * 1024ULL * 1024ULL) return String((uint32_t)(b / (1024ULL * 1024ULL))) + " MB";
  return String((float)b / (1024.0f * 1024.0f * 1024.0f), 1) + " GB";
}

String jsonEscape(String s) {
  s.replace("\\", "\\\\"); s.replace("\"", "\\\"");
  s.replace("\r", ""); s.replace("\n", "\\n");
  return s;
}

bool validPath(const String& p) {
  return p.startsWith("/") && p.indexOf("..") < 0 && p.indexOf("\\") < 0;
}

bool allowedMusicPath(const String& p) {
  return p == MUSIC_DIR || p.startsWith(String(MUSIC_DIR) + "/");
}

// Cria /a/b/c e todas as pastas intermediárias que faltarem
bool ensureDirs(String path) {
  while (path.length() > 1 && path.endsWith("/")) path.remove(path.length() - 1);
  int i = 1;
  while (true) {
    int n = path.indexOf('/', i);
    String part = (n < 0) ? path : path.substring(0, n);
    if (!SD.exists(part) && !SD.mkdir(part)) return false;
    if (n < 0) break;
    i = n + 1;
  }
  return true;
}

bool allowedUploadName(String n) {
  n.toLowerCase();
  return n.endsWith(".mp3") || n.endsWith(".wav") || n.endsWith(".ogg") || n.endsWith(".flac") ||
         n.endsWith(".jpg") || n.endsWith(".jpeg") || n.endsWith(".png");
}

String mimeForPath(String p) {
  p.toLowerCase();
  if (p.endsWith(".mp3"))  return "audio/mpeg";
  if (p.endsWith(".wav"))  return "audio/wav";
  if (p.endsWith(".ogg"))  return "audio/ogg";
  if (p.endsWith(".flac")) return "audio/flac";
  return "application/octet-stream";
}

// json == nullptr -> só conta (não gasta RAM)
void listMusic(File dir, const String& path, String* json, bool& first, int& count) {
  while (true) {
    File entry = dir.openNextFile();
    if (!entry) break;
    String name = String(entry.name());
    if (entry.isDirectory()) {
      listMusic(entry, path + "/" + name, json, first, count);
    } else if (isAudio(name)) {
      count++;
      if (json) {
        size_t sz = entry.size();
        if (!first) *json += ",";
        first = false;
        *json += "{\"name\":\"" + jsonEscape(cleanName(name)) + "\",";
        *json += "\"path\":\"" + jsonEscape(path + "/" + name) + "\",";
        *json += "\"size\":\"" + humanSize(sz) + "\",";
        *json += "\"bytes\":" + String((uint32_t)sz) + "}";
      }
    }
    entry.close();
  }
}

void rescanTracks() {
  totalTracks = 0;
  if (!sdReady) return;
  File root = SD.open(MUSIC_DIR);
  if (root && root.isDirectory()) {
    bool first = true;
    listMusic(root, String(MUSIC_DIR), nullptr, first, totalTracks);
  }
  if (root) root.close();
}

// ============================================================
// SD (HW-125)
// ============================================================
const char* sdTypeName(uint8_t t) {
  switch (t) {
    case CARD_MMC:  return "MMC";
    case CARD_SD:   return "SDSC (ate 2GB)";
    case CARD_SDHC: return "SDHC/SDXC";
    default:        return "desconhecido";
  }
}

bool mountSD() {
  SD.end();
  SPI.end();
  delay(300);  // cartões SDHC/SDXC precisam de um tempo após ligar a energia
  SPI.begin(SD_CLK_PIN, SD_MISO_PIN, SD_MOSI_PIN, SD_CS_PIN);

  const uint32_t freqs[] = {4000000, 1000000, 400000};
  for (uint32_t f : freqs) {
    Serial.printf("[SD] Tentando a %u kHz...\n", (unsigned)(f / 1000));
    if (SD.begin(SD_CS_PIN, SPI, f)) {
      uint8_t t = SD.cardType();
      if (t != CARD_NONE) {
        Serial.printf("[SD] Montado a %u kHz | tipo: %s | %.2f GB\n",
          (unsigned)(f / 1000), sdTypeName(t),
          (float)SD.totalBytes() / (1024.0f * 1024.0f * 1024.0f));
        if (!SD.exists(MUSIC_DIR)) SD.mkdir(MUSIC_DIR);
        return true;
      }
      Serial.println("[SD] begin() ok, mas cardType = NONE");
    }
    SD.end();
    delay(100);
  }
  Serial.println("[SD] Falhou em todas as velocidades (ative Core Debug Level = Error para ver o motivo)");
  return false;
}

// ============================================================
// CAPAS (cover.jpg da pasta ou arte embutida no MP3 - ID3v2 APIC)
// ============================================================
static uint32_t id3Syncsafe(const uint8_t* b) {
  return ((uint32_t)(b[0] & 0x7F) << 21) | ((uint32_t)(b[1] & 0x7F) << 14) |
         ((uint32_t)(b[2] & 0x7F) << 7) | (uint32_t)(b[3] & 0x7F);
}
static uint32_t id3Be32(const uint8_t* b) {
  return ((uint32_t)b[0] << 24) | ((uint32_t)b[1] << 16) | ((uint32_t)b[2] << 8) | (uint32_t)b[3];
}

// Procura o quadro APIC (imagem) numa tag ID3v2.3/2.4.
// Devolve onde a imagem começa no arquivo (imgOff) e o tamanho (imgLen).
bool findApic(File& f, size_t& imgOff, size_t& imgLen) {
  uint8_t h[10];
  f.seek(0);
  if (f.read(h, 10) != 10 || memcmp(h, "ID3", 3) != 0) return false;
  uint8_t ver = h[3];
  if (ver < 3 || ver > 4) return false;
  size_t end = 10 + (size_t)id3Syncsafe(h + 6);
  size_t pos = 10;
  if (h[5] & 0x40) {  // cabeçalho estendido
    uint8_t e[4];
    f.seek(pos);
    if (f.read(e, 4) != 4) return false;
    pos += (ver == 4) ? id3Syncsafe(e) : (size_t)id3Be32(e) + 4;
  }
  while (pos + 10 <= end) {
    uint8_t fh[10];
    f.seek(pos);
    if (f.read(fh, 10) != 10 || fh[0] == 0) return false;
    size_t fsz = (ver == 4) ? id3Syncsafe(fh + 4) : (size_t)id3Be32(fh + 4);
    size_t body = pos + 10;
    if (fsz == 0 || body + fsz > end) return false;
    if (memcmp(fh, "APIC", 4) == 0) {
      uint8_t buf[160];
      size_t n = fsz < sizeof(buf) ? fsz : sizeof(buf);
      f.seek(body);
      if (f.read(buf, n) != n) return false;
      uint8_t enc = buf[0];
      size_t i = 1;
      while (i < n && buf[i]) i++;          // tipo MIME
      i += 2;                               // fim do MIME + tipo da imagem
      if (i >= n) return false;
      if (enc == 0 || enc == 3) {           // descrição ISO-8859-1 / UTF-8
        while (i < n && buf[i]) i++;
        i++;
      } else {                              // descrição UTF-16
        while (i + 1 < n && !(buf[i] == 0 && buf[i + 1] == 0)) i += 2;
        i += 2;
      }
      if (i >= fsz) return false;
      imgOff = body + i;
      imgLen = fsz - i;
      return true;
    }
    pos = body + fsz;
  }
  return false;
}

static const char* COVER_NAMES[] = {"cover.jpg", "cover.jpeg", "cover.png", "folder.jpg",
                                    "folder.png", "front.jpg", "album.jpg", "albumart.jpg"};

// Primeiro .mp3 da pasta (desce até 2 níveis de subpastas)
bool firstMp3(const String& dir, int depth, String& out) {
  File d = SD.open(dir);
  if (!d || !d.isDirectory()) { if (d) d.close(); return false; }
  String subdir = "";
  while (true) {
    File e = d.openNextFile();
    if (!e) break;
    String n = String(e.name());
    int sl = n.lastIndexOf('/');
    if (sl >= 0) n = n.substring(sl + 1);
    bool isDir = e.isDirectory();
    e.close();
    String l = n; l.toLowerCase();
    if (!isDir && l.endsWith(".mp3")) { out = dir + "/" + n; d.close(); return true; }
    if (isDir && subdir.length() == 0) subdir = dir + "/" + n;
  }
  d.close();
  if (depth < 2 && subdir.length() > 0) return firstMp3(subdir, depth + 1, out);
  return false;
}

// Envia um pedaço de um arquivo (usado para imagens)
void sendFileSlice(AsyncWebServerRequest* req, const String& path, size_t off, size_t len, const String& mime) {
  File f = SD.open(path, FILE_READ);
  if (!f || f.isDirectory()) {
    if (f) f.close();
    req->send(500, "application/json", "{\"error\":\"erro ao abrir\"}");
    return;
  }
  if (off) f.seek(off);
  AsyncWebServerResponse* r = req->beginChunkedResponse(
    mime,
    [f, len](uint8_t* buf, size_t maxLen, size_t index) mutable -> size_t {
      if (index >= len) return 0;
      return f.read(buf, min(maxLen, len - index));
    }
  );
  r->addHeader("Cache-Control", "public, max-age=86400");
  req->send(r);
}

// ============================================================
// OLED
// ============================================================
void oledLine(int y, const String& t) {
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, y);
  display.print(t);
}

void updateDisplay() {
  if (!displayReady) return;
  display.clearDisplay();
  oledLine(0, "ESP MUSIC SERVER");
  display.drawLine(0, 9, 127, 9, SSD1306_WHITE);
  oledLine(12, wifiReady ? "WiFi: OK" : (hasCreds ? "WiFi: ERRO" : "WiFi: configurar"));
  oledLine(21, "IP: " + (wifiReady ? WiFi.localIP().toString() : String("---")));
  oledLine(30, "CPU:" + String(cpuLoad) + "% " + String(getCpuFrequencyMhz()) + "MHz");
  uint32_t fh = ESP.getFreeHeap(), th = ESP.getHeapSize();
  oledLine(39, "RAM:" + humanSize(th - fh) + "/" + humanSize(th));
  if (sdReady) {
    uint64_t total = SD.totalBytes(), used = SD.usedBytes();
    if (used > total) used = total;
    oledLine(48, "SD:" + humanSize(total) + " L:" + humanSize(total - used));
    oledLine(57, "Musicas: " + String(totalTracks));
  } else {
    oledLine(48, "SD: OFFLINE");
    oledLine(57, "Server: ONLINE");
  }
  display.display();
}

void updateCpuLoad() {
  uint32_t now = millis();
  if (now - lastCpuSample < 1000) return;
  cpuLoad = constrain((int)((loopCounter - lastLoopCounter) / 100), 0, 99);
  lastLoopCounter = loopCounter;
  lastCpuSample = now;
}

// ============================================================
// WI-FI (rede salva na memória; configurada pela página de instalação via Improv)
// ============================================================
void saveWifi(const char* ssid, const char* pass) {
  prefs.begin("espmusic", false);
  prefs.putString("ssid", ssid);
  prefs.putString("pass", pass);
  prefs.end();
}

bool loadWifi(String& ssid, String& pass) {
  prefs.begin("espmusic", true);
  ssid = prefs.getString("ssid", "");
  pass = prefs.getString("pass", "");
  prefs.end();
  if (ssid.length() == 0 && strlen(WIFI_SSID) > 0) {  // rede fixa no código
    ssid = WIFI_SSID;
    pass = WIFI_PASSWORD;
  }
  return ssid.length() > 0;
}

// Chamada pelo Improv depois de conectar com sucesso: guarda a rede
void onImprovConnected(const char* ssid, const char* password) {
  saveWifi(ssid, password);
  hasCreds = true;
  Serial.printf("\n[WiFi] Rede salva: %s\n", ssid);
}

// A biblioteca lê um byte por chamada: esvazia o buffer da Serial
void pumpImprov() {
  int n = 0;
  while (Serial.available() && n++ < 256) improvSerial.handleSerial();
}

void onWifiUp() {
  wifiReady = true;
  Serial.printf("[WiFi] IP: %s\n", WiFi.localIP().toString().c_str());
  if (!mdnsStarted && MDNS.begin("esp-music")) {
    MDNS.addService("http", "tcp", 80);
    mdnsStarted = true;
    Serial.println("[mDNS] http://esp-music.local");
  }
  Serial.printf("[HTTP] Gerenciador: http://%s/files\n", WiFi.localIP().toString().c_str());
  updateDisplay();
}

// ============================================================
// SETUP
// ============================================================
void setup() {
  Serial.begin(115200);
  delay(1000);
  bootMillis = millis();
  Serial.println("\n=== ESP MUSIC SERVER v4.7 (HW-125) ===");

  // OLED
  Wire.begin(OLED_SDA, OLED_SCL);
  if (display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
    displayReady = true;
    display.clearDisplay();
    oledLine(0, "ESP MUSIC SERVER");
    oledLine(20, "Inicializando...");
    display.display();
    Serial.println("[OLED] OK");
  } else {
    Serial.println("[OLED] Nao encontrado");
  }

  // SD
  sdReady = mountSD();
  rescanTracks();

  // Wi-Fi (rede salva) + Improv pela Serial/USB
  WiFi.mode(WIFI_STA);
  WiFi.setHostname("esp-music-server");
#if USE_STATIC_IP
  if (!WiFi.config(local_IP, gateway, subnet, dns1, dns2))
    Serial.println("[WiFi] Falhou ao configurar IP fixo");
#endif
  improvSerial.setDeviceInfo(ImprovTypes::ChipFamily::CF_ESP32_S3, "ESP-Music-Server", FW_VERSION,
                             "ESP Music Server", "http://{LOCAL_IPV4}/files");
  improvSerial.onImprovConnected(onImprovConnected);

  String ssid, pass;
  hasCreds = loadWifi(ssid, pass);
  if (hasCreds) {
    WiFi.begin(ssid.c_str(), pass.c_str());
    Serial.printf("[WiFi] Conectando a %s", ssid.c_str());
    for (int i = 0; i < 300 && WiFi.status() != WL_CONNECTED; i++) {  // até 15 s
      pumpImprov();
      delay(50);
      if (i % 10 == 9) Serial.print(".");
    }
    Serial.println();
  } else {
    Serial.println("[WiFi] Nenhuma rede salva. Configure pela pagina de instalacao (Improv).");
  }
  if (WiFi.status() == WL_CONNECTED) onWifiUp();
  else if (hasCreds) Serial.println("[WiFi] ERRO: nao conectou (continua tentando)");

  // CORS
  DefaultHeaders::Instance().addHeader("Access-Control-Allow-Origin", "*");
  DefaultHeaders::Instance().addHeader("Access-Control-Allow-Headers", "Content-Type, Range");
  DefaultHeaders::Instance().addHeader("Access-Control-Allow-Methods", "GET, POST, DELETE, OPTIONS");

  server.onNotFound([](AsyncWebServerRequest* req) {
    if (req->method() == HTTP_OPTIONS) { req->send(200); return; }
    req->send(404, "application/json", "{\"error\":\"Nao encontrado\"}");
  });


  // GET /  -> gerenciador
  server.on("/", HTTP_GET, [](AsyncWebServerRequest* req) { req->redirect("/files"); });

  // GET /files
  server.on("/files", HTTP_GET, [](AsyncWebServerRequest* req) {
    req->send_P(200, "text/html; charset=utf-8", FILE_MANAGER_HTML);
  });

  // GET /api/info
  server.on("/api/info", HTTP_GET, [](AsyncWebServerRequest* req) {
    String j = "{";
    j += "\"status\":\"" + String(sdReady ? "online" : "offline") + "\",";
    j += "\"wifi\":" + String(wifiReady ? "true" : "false") + ",";
    j += "\"ip\":\"" + (wifiReady ? WiFi.localIP().toString() : String("")) + "\",";
    j += "\"hostname\":\"esp-music.local\",";
    j += "\"fw\":\"" + String(FW_VERSION) + "\",";
    if (sdReady) {
      uint64_t total = SD.totalBytes() / (1024ULL * 1024ULL);
      uint64_t used  = SD.usedBytes()  / (1024ULL * 1024ULL);
      j += "\"total\":" + String((uint32_t)total) + ",";
      j += "\"used\":"  + String((uint32_t)used)  + ",";
      j += "\"free\":"  + String((uint32_t)(total > used ? total - used : 0)) + ",";
    } else {
      j += "\"total\":0,\"used\":0,\"free\":0,";
    }
    j += "\"tracks\":" + String(totalTracks) + ",";
    j += "\"cpu\":" + String(cpuLoad) + ",";
    j += "\"freeHeap\":" + String(ESP.getFreeHeap()) + ",";
    j += "\"heap\":" + String(ESP.getHeapSize()) + ",";
    j += "\"cpuFreqMHz\":" + String(getCpuFrequencyMhz()) + ",";
    j += "\"uptime\":" + String((millis() - bootMillis) / 1000) + "}";
    req->send(200, "application/json", j);
  });

  // GET /api/tracks
  server.on("/api/tracks", HTTP_GET, [](AsyncWebServerRequest* req) {
    if (!sdReady) { req->send(200, "application/json", "[]"); return; }
    File root = SD.open(MUSIC_DIR);
    if (!root || !root.isDirectory()) { req->send(200, "application/json", "[]"); return; }
    String json = "[";
    bool first = true;
    int count = 0;
    listMusic(root, String(MUSIC_DIR), &json, first, count);
    root.close();
    totalTracks = count;
    json += "]";
    req->send(200, "application/json", json);
  });

  // GET /api/files
  server.on("/api/files", HTTP_GET, [](AsyncWebServerRequest* req) {
    if (!req->hasParam("path")) { req->send(400, "application/json", "{\"error\":\"path ausente\"}"); return; }
    String path = req->getParam("path")->value();
    if (!validPath(path) || !allowedMusicPath(path)) { req->send(403, "application/json", "{\"error\":\"caminho invalido\"}"); return; }
    File dir = SD.open(path);
    if (!dir || !dir.isDirectory()) { req->send(404, "application/json", "{\"error\":\"pasta nao encontrada\"}"); return; }
    String json = "{\"path\":\"" + jsonEscape(path) + "\",\"entries\":[";
    bool first = true;
    while (true) {
      File entry = dir.openNextFile();
      if (!entry) break;
      String name = String(entry.name());
      int s = name.lastIndexOf('/');
      if (s >= 0) name = name.substring(s + 1);
      if (name.length() == 0) { entry.close(); continue; }
      String full = path + (path.endsWith("/") ? "" : "/") + name;
      if (!first) json += ",";
      first = false;
      if (entry.isDirectory()) {
        json += "{\"name\":\"" + jsonEscape(name) + "\",\"path\":\"" + jsonEscape(full) + "\",\"dir\":true}";
      } else {
        json += "{\"name\":\"" + jsonEscape(name) + "\",\"path\":\"" + jsonEscape(full) + "\",\"dir\":false,";
        json += "\"type\":\"" + String(isAudio(name) ? "Audio" : "Arquivo") + "\",";
        json += "\"bytes\":" + String((uint32_t)entry.size()) + ",";
        json += "\"size\":\"" + humanSize(entry.size()) + "\"}";
      }
      entry.close();
    }
    dir.close();
    json += "]}";
    req->send(200, "application/json", json);
  });

  // GET /api/cover?dir=/musicas/Album   ou   ?file=/musicas/Album/faixa.mp3
  server.on("/api/cover", HTTP_GET, [](AsyncWebServerRequest* req) {
    if (!sdReady) { req->send(503, "application/json", "{\"error\":\"SD offline\"}"); return; }
    String dir  = req->hasParam("dir")  ? req->getParam("dir")->value()  : String("");
    String file = req->hasParam("file") ? req->getParam("file")->value() : String("");

    if (dir.length()) {
      if (!validPath(dir) || !allowedMusicPath(dir)) { req->send(403, "application/json", "{\"error\":\"caminho invalido\"}"); return; }
      // 1) imagem na pasta do álbum
      for (const char* n : COVER_NAMES) {
        String p = dir + "/" + n;
        if (SD.exists(p)) {
          File f = SD.open(p);
          size_t sz = f ? f.size() : 0;
          if (f) f.close();
          if (sz > 0) {
            String l = p; l.toLowerCase();
            sendFileSlice(req, p, 0, sz, l.endsWith(".png") ? "image/png" : "image/jpeg");
            return;
          }
        }
      }
      // 2) arte embutida no primeiro MP3 da pasta
      if (!firstMp3(dir, 0, file)) { req->send(404, "application/json", "{\"error\":\"sem capa\"}"); return; }
    }

    if (!file.length() || !validPath(file) || !allowedMusicPath(file)) { req->send(404, "application/json", "{\"error\":\"sem capa\"}"); return; }
    File f = SD.open(file, FILE_READ);
    if (!f || f.isDirectory()) { if (f) f.close(); req->send(404, "application/json", "{\"error\":\"sem capa\"}"); return; }
    size_t off = 0, len = 0;
    bool ok = findApic(f, off, len);
    uint8_t magic[2] = {0, 0};
    if (ok) { f.seek(off); f.read(magic, 2); }
    f.close();
    if (!ok || len == 0) { req->send(404, "application/json", "{\"error\":\"sem capa\"}"); return; }
    sendFileSlice(req, file, off, len, magic[0] == 0x89 ? "image/png" : "image/jpeg");
  });

  // GET /stream
  server.on("/stream", HTTP_GET, [](AsyncWebServerRequest* req) {
    if (!req->hasParam("file")) { req->send(400, "text/plain", "Parametro file ausente"); return; }
    String path = req->getParam("file")->value();
    if (!validPath(path) || !allowedMusicPath(path)) { req->send(403, "text/plain", "Acesso negado"); return; }
    if (!sdReady || !SD.exists(path)) { req->send(404, "text/plain", "Arquivo nao encontrado"); return; }
    File file = SD.open(path, FILE_READ);
    if (!file || file.isDirectory()) { req->send(500, "text/plain", "Erro ao abrir arquivo"); return; }
    size_t fileSize = file.size();
    if (fileSize == 0) { file.close(); req->send(416, "text/plain", "Arquivo vazio"); return; }

    size_t start = 0, end = fileSize - 1;
    bool partial = false;
    if (req->hasHeader("Range")) {
      String range = req->header("Range");
      int eq = range.indexOf('=');
      int dash = range.indexOf('-', eq + 1);
      if (eq >= 0 && dash >= 0) {
        String a = range.substring(eq + 1, dash);
        String b = range.substring(dash + 1);
        if (a.length() > 0) start = strtoull(a.c_str(), nullptr, 10);
        if (b.length() > 0) end = strtoull(b.c_str(), nullptr, 10);
        if (start >= fileSize || end < start) {
          file.close();
          AsyncWebServerResponse* bad = req->beginResponse(416, "text/plain", "Range invalido");
          bad->addHeader("Content-Range", "bytes */" + String(fileSize));
          req->send(bad);
          return;
        }
        if (end >= fileSize) end = fileSize - 1;
        partial = true;
      }
    }
    size_t chunkSize = end - start + 1;
    if (start > 0) file.seek(start);

    AsyncWebServerResponse* resp = req->beginChunkedResponse(
      mimeForPath(path),
      [file, chunkSize](uint8_t* buf, size_t maxLen, size_t index) mutable -> size_t {
        if (index >= chunkSize) return 0;
        return file.read(buf, min(maxLen, chunkSize - index));
      }
    );
    resp->addHeader("Accept-Ranges", "bytes");
    resp->addHeader("Cache-Control", "no-cache");
    if (partial) {
      resp->setCode(206);
      resp->addHeader("Content-Range", "bytes " + String(start) + "-" + String(end) + "/" + String(fileSize));
    }
    req->send(resp);
  });

  // POST /upload?path=/musicas/Pasta  (um arquivo por requisição; cria subpastas)
  server.on("/upload", HTTP_POST,
    [](AsyncWebServerRequest* req) {
      if (uploadOk) req->send(200, "text/plain", "Enviado");
      else req->send(500, "text/plain", "Falha ao gravar no SD");
    },
    [](AsyncWebServerRequest* req, String filename, size_t index, uint8_t* data, size_t len, bool final) {
      lastWriteActivity = millis();
      if (index == 0) {
        uploadOk = false;
        if (uploadFile) { uploadFile.close(); }  // sobra de um envio interrompido
      }
      if (!sdReady) return;
      String path = req->hasParam("path") ? req->getParam("path")->value() : String(MUSIC_DIR);
      if (!validPath(path) || !allowedMusicPath(path)) return;
      int s = filename.lastIndexOf('/');
      if (s >= 0) filename = filename.substring(s + 1);
      s = filename.lastIndexOf('\\');
      if (s >= 0) filename = filename.substring(s + 1);
      filename.replace("..", ""); filename.replace("\"", ""); filename.replace("'", "");
      if (filename.length() == 0 || !allowedUploadName(filename)) return;
      while (path.length() > 1 && path.endsWith("/")) path.remove(path.length() - 1);
      String full = path + "/" + filename;

      if (index == 0) {
        Serial.println("[UPLOAD] " + full);
        if (!ensureDirs(path)) { Serial.println("[UPLOAD] ERRO ao criar pastas"); return; }
        if (SD.exists(full)) SD.remove(full);
        uploadFile = SD.open(full, FILE_WRITE);
        if (!uploadFile) { Serial.println("[UPLOAD] ERRO ao abrir arquivo"); return; }
        uploadPath = full;
        uploadOk = true;
      }
      if (uploadFile && len > 0 && uploadFile.write(data, len) != len) {
        Serial.println("[UPLOAD] ERRO de escrita");
        uploadOk = false;
      }
      if (final) {
        if (uploadFile) { uploadFile.flush(); uploadFile.close(); }
        Serial.println("[UPLOAD] Concluido: " + uploadPath);
        uploadPath = "";
        needRescan = true;
      }
    }
  );

  // DELETE /delete
  server.on("/delete", HTTP_DELETE, [](AsyncWebServerRequest* req) {
    if (!req->hasParam("file")) { req->send(400, "text/plain", "Parametro file ausente"); return; }
    String path = req->getParam("file")->value();
    if (!validPath(path) || !allowedMusicPath(path) || path == MUSIC_DIR) { req->send(403, "text/plain", "Acesso negado"); return; }
    if (!sdReady || !SD.exists(path)) { req->send(404, "text/plain", "Arquivo nao encontrado"); return; }
    File t = SD.open(path);
    bool isDir = t && t.isDirectory();
    if (t) t.close();
    lastWriteActivity = millis();
    bool ok = isDir ? SD.rmdir(path) : SD.remove(path);
    if (ok) needRescan = true;
    req->send(ok ? 200 : 409, "text/plain",
      ok ? "Excluido com sucesso" : (isDir ? "A pasta nao esta vazia" : "Nao foi possivel excluir"));
  });

  // POST /mkdir
  server.on("/mkdir", HTTP_POST, [](AsyncWebServerRequest* req) {
    if (!req->hasParam("path") || !req->hasParam("name")) { req->send(400, "text/plain", "Parametros ausentes"); return; }
    String parent = req->getParam("path")->value();
    String name = req->getParam("name")->value();
    name.trim();
    if (!validPath(parent) || !allowedMusicPath(parent) || name.length() == 0 ||
        name.indexOf("..") >= 0 || name.indexOf('/') >= 0 || name.indexOf('\\') >= 0) {
      req->send(403, "text/plain", "Nome ou caminho invalido");
      return;
    }
    String np = parent + (parent.endsWith("/") ? "" : "/") + name;
    if (!sdReady) { req->send(503, "text/plain", "SD offline"); return; }
    if (SD.exists(np)) { req->send(409, "text/plain", "Pasta ja existe"); return; }
    lastWriteActivity = millis();
    bool ok = SD.mkdir(np);
    req->send(ok ? 200 : 500, "text/plain", ok ? "Pasta criada" : "Erro ao criar pasta");
  });

  server.begin();
  Serial.println("[HTTP] Servidor iniciado");
  updateDisplay();
}

// ============================================================
// LOOP
// ============================================================
void loop() {
  loopCounter++;
  updateCpuLoad();
  unsigned long now = millis();

  // Tenta remontar o SD se ele não estava pronto
  if (!sdReady && now - lastSdRetry >= SD_RETRY_INTERVAL) {
    lastSdRetry = now;
    sdReady = mountSD();
    if (sdReady) needRescan = true;
  }

  pumpImprov();
  if (!wifiReady && WiFi.status() == WL_CONNECTED) {
    onWifiUp();
  } else if (wifiReady && WiFi.status() != WL_CONNECTED) {
    wifiReady = false;
    Serial.println("[WiFi] Conexao perdida");
  }
  if (!wifiReady && hasCreds && now - lastWifiTry >= 30000) {
    lastWifiTry = now;
    WiFi.reconnect();
  }

  if (needRescan && (int32_t)(now - lastWriteActivity) > 2000) {
    needRescan = false;
    rescanTracks();
  }

  if (now - lastDisplayUpdate >= DISPLAY_INTERVAL) {
    lastDisplayUpdate = now;
    updateDisplay();
  }
  delay(1);
}
