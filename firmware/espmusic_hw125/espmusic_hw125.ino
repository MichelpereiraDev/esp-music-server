/*
  ESP32-S3 - ESP MUSIC SERVER v4 (módulo SD HW-125)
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
    ESPAsyncWebServer, AsyncTCP, Adafruit GFX, Adafruit SSD1306

  API (sem senha - acessível por qualquer aparelho da rede)
    GET    /api/info
    GET    /api/tracks
    GET    /api/files?path=/musicas
    GET    /stream?file=/musicas/x.mp3
    POST   /upload?path=/musicas
    DELETE /delete?file=/musicas/x.mp3
    POST   /mkdir?path=/musicas&name=Rock
    GET    /files   (gerenciador web)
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

// ============================================================
// CONFIGURAÇÃO
// ============================================================
const char* WIFI_SSID     = "SUA_REDE_WIFI";
const char* WIFI_PASSWORD = "SUA_SENHA_WIFI";

#define MUSIC_DIR "/musicas"

// IP fixo
IPAddress local_IP(10, 0, 0, 66);
IPAddress gateway(10, 0, 0, 1);
IPAddress subnet(255, 255, 255, 0);
IPAddress dns1(8, 8, 8, 8);
IPAddress dns2(8, 8, 4, 4);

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

// ============================================================
// HTML DO GERENCIADOR
// ============================================================
const char FILE_MANAGER_HTML[] PROGMEM =
"\n"
"<!DOCTYPE html>\n"
"<html lang=\"pt-BR\"><head><meta charset=\"UTF-8\">\n"
"<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">\n"
"<title>ESP Music Server</title>\n"
"<style>\n"
"*{box-sizing:border-box}\n"
"body{margin:0;background:#0b1220;color:#eaf2ff;font-family:Arial,sans-serif}\n"
"header{background:#111c30;padding:16px 20px;border-bottom:1px solid #263854}\n"
"h1{margin:0 0 5px;font-size:22px}\n"
".sub,.small{color:#8fa6c6;font-size:13px}\n"
"main{max-width:1100px;margin:auto;padding:20px}\n"
".card{background:#111c30;border:1px solid #263854;border-radius:12px;padding:16px;margin-bottom:16px}\n"
".toolbar{display:flex;gap:10px;flex-wrap:wrap}\n"
"button{border:0;border-radius:8px;padding:10px 14px;cursor:pointer;background:#1976d2;color:#fff;font-weight:bold}\n"
"button.gray{background:#33445e}button.danger{background:#b52b35}\n"
".path{font-family:monospace;color:#8fd3ff;margin:10px 0}\n"
"table{width:100%;border-collapse:collapse}\n"
"th,td{text-align:left;padding:11px 8px;border-bottom:1px solid #25334a;font-size:14px}\n"
"th{color:#91a8c6;font-size:13px}\n"
".folder{color:#ffd166;cursor:pointer}\n"
"#msg{margin-top:10px;color:#8fd3ff}\n"
"\n"
"input[type=password]{background:#0b1220;border:1px solid #3b4d68;color:#fff;border-radius:8px;padding:10px;width:260px}\n"
"</style></head><body>\n"
"<header><h1>🎵 ESP MUSIC SERVER</h1>\n"
"<div class=\"sub\">ESP32-S3 • SD • Streaming • Gerenciador • v4.5</div></header>\n"
"<main>\n"
"<div id=\"app\">\n"
"<div class=\"card\"><div class=\"toolbar\">\n"
"<button onclick=\"goUp()\">⬆ Voltar</button>\n"
"<button class=\"gray\" onclick=\"loadFiles()\">🔄 Atualizar</button>\n"
"<button onclick=\"makeFolder()\">📁 Nova pasta</button>\n"
"</div>\n"
"<div class=\"path\" id=\"path\">/musicas</div></div>\n"
"<div class=\"card\"><b>🎧 Player</b>\n"
"<div id=\"now\" class=\"path\">Nenhuma música</div>\n"
"<audio id=\"aud\" controls style=\"width:100%\"></audio>\n"
"<div class=\"toolbar\" style=\"margin-top:10px\">\n"
"<button onclick=\"prev()\">⏮</button><button onclick=\"next()\">⏭</button>\n"
"<button class=\"gray\" id=\"shufBtn\" onclick=\"toggleShuf()\">🔀 Aleatório: off</button>\n"
"<input id=\"q\" placeholder=\"Buscar...\" oninput=\"renderTracks()\" style=\"flex:1;min-width:120px;background:#0b1220;border:1px solid #3b4d68;color:#fff;border-radius:8px;padding:10px\">\n"
"</div>\n"
"<div id=\"tracks\" style=\"max-height:260px;overflow:auto;margin-top:10px\"></div></div>\n"
"<div class=\"card\"><b>Adicionar músicas</b>\n"
"<p class=\"small\">Selecione um ou vários MP3/WAV/OGG/FLAC. Os arquivos vão para a pasta /musicas.</p>\n"
"<form method=\"POST\" action=\"/upload?path=/musicas\" enctype=\"multipart/form-data\">\n"
"<input type=\"file\" name=\"file\" multiple accept=\".mp3,.wav,.ogg,.flac\">\n"
"<button type=\"submit\">⬆ Enviar</button></form>\n"
"<div id=\"msg\"></div></div>\n"
"<div class=\"card\"><table><thead><tr><th>Nome</th><th>Tamanho</th><th>Tipo</th><th>Ações</th></tr></thead>\n"
"<tbody id=\"list\"></tbody></table></div>\n"
"<div class=\"card small\"><b>Servidor:</b> <span id=\"server\">...</span></div>\n"
"</div></main>\n"
"<script>\n"
"window.onerror=(m,u,l)=>{const e=document.getElementById(\"msg\");if(e)e.innerText=\"Erro JS: \"+m+\" (linha \"+l+\")\";};\n"
"let current=\"/musicas\";\n"
"const H=()=>({});\n"
"const esc=s=>String(s).replace(/[&<>\"']/g,m=>({'&':'&amp;','<':'&lt;','>':'&gt;','\"':'&quot;',\"'\":'&#39;'}[m]));\n"
"const $=id=>document.getElementById(id);\n"
"const logout=()=>{};\n"
"const loadInfo=async ()=>{\n"
"  try{\n"
"    const r=await fetch(\"/api/info\",{headers:H()});\n"
"    if(r.status===401){logout();return;}\n"
"    const j=await r.json();\n"
"    $(\"server\").innerText=\"IP \"+j.ip+\" • \"+j.tracks+\" músicas • RAM livre \"+Math.round(j.freeHeap/1024)+\"KB • \"+j.cpuFreqMHz+\"MHz\";\n"
"  }catch(e){$(\"server\").innerText=\"offline\";}\n"
"};\n"
"const loadFiles=async ()=>{\n"
"  const r=await fetch(\"/api/files?path=\"+encodeURIComponent(current),{headers:H()});\n"
"  if(r.status===401){logout();return;}\n"
"  if(!r.ok){alert(\"Erro ao listar\");return;}\n"
"  const j=await r.json();\n"
"  $(\"path\").innerText=current;\n"
"  const tb=$(\"list\");tb.innerHTML=\"\";\n"
"  if(current!=\"/musicas\"){\n"
"    const tr=document.createElement(\"tr\");\n"
"    tr.innerHTML='<td colspan=\"4\" class=\"folder\">📁 ..</td>';tr.onclick=goUp;tb.appendChild(tr);\n"
"  }\n"
"  (j.entries||[]).forEach(x=>{\n"
"    const tr=document.createElement(\"tr\");\n"
"    const sp=String(x.path).replace(/\\\\/g,\"\\\\\\\\\").replace(/'/g,\"\\\\'\");\n"
"    if(x.dir){\n"
"      tr.innerHTML='<td class=\"folder\">📁 '+esc(x.name)+'</td><td>-</td><td>Pasta</td><td><button class=\"danger\" onclick=\"event.stopPropagation();del(\\''+sp+'\\')\">Excluir</button></td>';\n"
"      tr.onclick=()=>{current=x.path;loadFiles();};\n"
"    }else{\n"
"      tr.innerHTML='<td>🎵 '+esc(x.name)+'</td><td>'+esc(x.size)+'</td><td>'+esc(x.type)+'</td><td><button class=\"danger\" onclick=\"del(\\''+sp+'\\')\">Excluir</button></td>';\n"
"    }\n"
"    tb.appendChild(tr);\n"
"  });\n"
"};\n"
"const goUp=()=>{\n"
"  if(current===\"/musicas\")return;\n"
"  let p=current.substring(0,current.lastIndexOf(\"/\"));\n"
"  if(!p||!p.startsWith(\"/musicas\"))p=\"/musicas\";\n"
"  current=p;loadFiles();\n"
"};\n"
"const del=async (path)=>{\n"
"  if(!confirm(\"Excluir?\\n\"+path))return;\n"
"  const r=await fetch(\"/delete?file=\"+encodeURIComponent(path),{method:\"DELETE\",headers:H()});\n"
"  $(\"msg\").innerText=await r.text();loadFiles();loadInfo();\n"
"};\n"
"const makeFolder=async ()=>{\n"
"  const n=prompt(\"Nome da nova pasta:\");if(!n)return;\n"
"  const r=await fetch(\"/mkdir?path=\"+encodeURIComponent(current)+\"&name=\"+encodeURIComponent(n),{method:\"POST\",headers:H()});\n"
"  $(\"msg\").innerText=await r.text();loadFiles();\n"
"};\n"
"loadFiles();loadInfo();\n"
"let tracks=[],cur=-1,shuf=false;\n"
"const loadTracks=async ()=>{\n"
"  try{const r=await fetch(\"/api/tracks\",{headers:H()});tracks=await r.json();renderTracks();}catch(e){}\n"
"};\n"
"const renderTracks=()=>{\n"
"  const q=$(\"q\").value.toLowerCase(),d=$(\"tracks\");d.innerHTML=\"\";\n"
"  tracks.forEach((t,i)=>{\n"
"    if(q&&!t.name.toLowerCase().includes(q))return;\n"
"    const e=document.createElement(\"div\");\n"
"    e.style.cssText=\"padding:8px;cursor:pointer;border-bottom:1px solid #25334a;font-size:14px\"+(i===cur?\";color:#37a7ff\":\"\");\n"
"    e.textContent=(i===cur?\"▶ \":\"🎵 \")+t.name;e.onclick=()=>play(i);d.appendChild(e);\n"
"  });\n"
"};\n"
"const play=(i)=>{\n"
"  if(i<0||i>=tracks.length)return;cur=i;\n"
"  const a=$(\"aud\");a.src=\"/stream?file=\"+encodeURIComponent(tracks[i].path);\n"
"  a.play().catch(()=>{});$(\"now\").textContent=tracks[i].name;renderTracks();\n"
"};\n"
"const next=()=>{if(!tracks.length)return;play(shuf?Math.floor(Math.random()*tracks.length):(cur+1)%tracks.length);};\n"
"const prev=()=>{if(!tracks.length)return;play((cur-1+tracks.length)%tracks.length);};\n"
"const toggleShuf=()=>{shuf=!shuf;$(\"shufBtn\").textContent=\"🔀 Aleatório: \"+(shuf?\"on\":\"off\");};\n"
"$(\"aud\").addEventListener(\"ended\",next);\n"
"loadTracks();\n"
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
  oledLine(12, wifiReady ? "WiFi: OK" : "WiFi: ERRO");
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
// SETUP
// ============================================================
void setup() {
  Serial.begin(115200);
  delay(1000);
  bootMillis = millis();
  Serial.println("\n=== ESP MUSIC SERVER v4.5 (HW-125) ===");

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

  // Wi-Fi com IP fixo
  WiFi.mode(WIFI_STA);
  WiFi.setHostname("esp-music-server");
  if (!WiFi.config(local_IP, gateway, subnet, dns1, dns2))
    Serial.println("[WiFi] Falhou ao configurar IP fixo");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.printf("[WiFi] Conectando a %s", WIFI_SSID);
  for (int i = 0; i < 30 && WiFi.status() != WL_CONNECTED; i++) {
    delay(500); Serial.print(".");
  }
  Serial.println();
  if (WiFi.status() == WL_CONNECTED) {
    wifiReady = true;
    Serial.printf("[WiFi] IP: %s\n", WiFi.localIP().toString().c_str());
    if (MDNS.begin("esp-music")) {
      MDNS.addService("http", "tcp", 80);
      Serial.println("[mDNS] http://esp-music.local");
    }
  } else {
    Serial.println("[WiFi] ERRO");
  }

  // CORS
  DefaultHeaders::Instance().addHeader("Access-Control-Allow-Origin", "*");
  DefaultHeaders::Instance().addHeader("Access-Control-Allow-Headers", "Content-Type, Range");
  DefaultHeaders::Instance().addHeader("Access-Control-Allow-Methods", "GET, POST, DELETE, OPTIONS");

  server.onNotFound([](AsyncWebServerRequest* req) {
    if (req->method() == HTTP_OPTIONS) { req->send(200); return; }
    req->send(404, "application/json", "{\"error\":\"Nao encontrado\"}");
  });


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

  // POST /upload
  server.on("/upload", HTTP_POST,
    [](AsyncWebServerRequest* req) {
      req->redirect("/files");
    },
    [](AsyncWebServerRequest* req, String filename, size_t index, uint8_t* data, size_t len, bool final) {
      if (!sdReady) return;
      String path = req->hasParam("path") ? req->getParam("path")->value() : String(MUSIC_DIR);
      if (!validPath(path) || !allowedMusicPath(path)) return;
      int s = filename.lastIndexOf('/');
      if (s >= 0) filename = filename.substring(s + 1);
      s = filename.lastIndexOf('\\');
      if (s >= 0) filename = filename.substring(s + 1);
      filename.replace("..", ""); filename.replace("\"", ""); filename.replace("'", "");
      if (filename.length() == 0) return;
      String full = path + (path.endsWith("/") ? "" : "/") + filename;

      if (index == 0) {
        Serial.println("[UPLOAD] " + full);
        if (SD.exists(full)) SD.remove(full);
        uploadFile = SD.open(full, FILE_WRITE);
        uploadPath = full;
      }
      if (uploadFile && len > 0 && uploadFile.write(data, len) != len)
        Serial.println("[UPLOAD] ERRO de escrita");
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
    bool ok = SD.mkdir(np);
    req->send(ok ? 200 : 500, "text/plain", ok ? "Pasta criada" : "Erro ao criar pasta");
  });

  server.begin();
  Serial.println("[HTTP] Servidor iniciado");
  if (wifiReady) {
    Serial.printf("[HTTP] Gerenciador: http://%s/files\n", WiFi.localIP().toString().c_str());
    Serial.println("[HTTP] mDNS: http://esp-music.local/files");
  }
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

  if (needRescan) {
    needRescan = false;
    rescanTracks();
  }

  if (now - lastDisplayUpdate >= DISPLAY_INTERVAL) {
    lastDisplayUpdate = now;
    updateDisplay();
  }
  delay(1);
}
