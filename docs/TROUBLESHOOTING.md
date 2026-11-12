# Problemas comuns

## Firmware

### A placa reinicia em loop ao conectar no Wi-Fi
*Brownout*: a alimentação não aguenta o pico de corrente do rádio. Use uma **fonte 5 V externa** de qualidade e um cabo curto. Trocar só o cabo geralmente não resolve.

### `[SD] Falhou`
Veja a seção [Cartão SD](#cartão-sd) abaixo: tem o passo a passo de diagnóstico.

### Erro de compilação: `mbedtls_md5_starts_ret was not declared`
A biblioteca `ESPAsyncWebServer` antiga (me-no-dev) não funciona com o core ESP32 3.x. Apague-a e instale **ESP Async WebServer** e **Async TCP** do autor **ESP32Async** pelo Gerenciador de Bibliotecas.

### `Permission denied: '/dev/ttyACM0'` (Linux)
```bash
sudo usermod -aG dialout $USER
```
Saia da sessão e entre de novo. Se a porta aparecer como ocupada, feche o Serial Monitor e, no Ubuntu, remova o `brltty` (`sudo apt remove brltty`).

### Página em branco ou JavaScript que não roda
O Arduino IDE gera protótipos de funções lendo o `.ino` como C++. Dentro de um *raw string literal* (`R"HTML(...)HTML"`), linhas como `function nome(){` eram confundidas com funções C++ e o IDE injetava `#line ...` no meio do JavaScript, quebrando a página. Por isso o HTML do gerenciador está escrito como strings C++ comuns (`"...\n"`), e o JavaScript usa `const nome = () => {...}`. Se for editar a página, mantenha esse formato.

## Cartão SD

### Passo a passo de diagnóstico

Ative **Tools → Core Debug Level → Error** e abra o Serial Monitor (115200). O firmware imprime uma linha `[SD] Tentando a … kHz` por tentativa, e o core acrescenta o motivo:

| Mensagem | O que significa |
|---|---|
| `f_mount failed: (3) The physical drive cannot work` | O cartão nunca terminou de inicializar (falha antes do sistema de arquivos). |
| `sdSelectCard(): Select Failed` | O cartão não respondeu ao ser selecionado (MISO sem o nível de "pronto"). |
| `f_mount failed: (13)` | O cartão responde, mas o sistema de arquivos não é reconhecido (formatação: veja abaixo). |

Se o cartão nunca inicializa, confira nesta ordem: **fiação** (MISO 13, MOSI 11, SCK 12, CS 10, sem curto entre pinos vizinhos), **alimentação do módulo** (5 V no VCC e ≈ 3,3 V na aba do regulador) e **outro cartão**.

### Funciona com um cartão e com outro não
Cartões diferentes se comportam de forma diferente no modo SPI. Neste projeto, dois cartões (8 GB e 128 GB) nunca montaram no módulo em que cartões de 256 MB, 512 MB e 32 GB funcionaram; a causa exata não foi determinada. O que ajuda:
- Prefira cartões **SDHC de 16 a 32 GB de marca conhecida**.
- Cuidado com cartões de 128 GB ou mais baratos: muitos são falsificados. Confira no PC com o `f3probe` (pacote `f3`).
- O firmware começa a **4 MHz** e cai para 1 MHz e 400 kHz. A 400 kHz o streaming sustenta cerca de 40 KB/s: serve para MP3 de até ~192 kbps, e MP3 de 320 kbps pode engasgar. Se o cartão só monta em velocidade baixa, o sinal está no limite: use **fios curtos (menos de 10 cm)** e um resistor de **10 kΩ entre MISO e 3V3**.

### Formatação
O ESP32 lê **FAT32 com tabela de partição MBR** (não lê exFAT). Cartões SDXC (64 GB ou mais) vêm em exFAT. No Linux, **confira o dispositivo com `lsblk` antes**: errar o nome apaga o disco errado.
```bash
sudo umount /dev/sdX?* 2>/dev/null
sudo wipefs -a /dev/sdX
sudo parted /dev/sdX --script mklabel msdos mkpart primary fat32 1MiB 100%
sudo partprobe /dev/sdX && sleep 2
sudo mkfs.vfat -F 32 -s 64 -n MUSICA /dev/sdX1
```
Use o **disco** (`/dev/sdX`) no `parted` e a **partição** (`/dev/sdX1`) no `mkfs`. Depois crie a pasta `musicas` (minúsculo, sem acento) e copie as músicas. Rode `sync` e ejete o cartão antes de tirá-lo.

### Depois de soldar o módulo HW-125
- A ordem dos pinos da régua é **GND, VCC, MISO, MOSI, SCK, CS**. O MISO fica colado no VCC: uma gota de solda entre eles é comum. Use **pouca solda e pouco calor** (2 a 3 s por pino).
- O regulador do módulo (AMS1117-3.3, componente com aba de metal) deve dar **≈ 3,3 V na aba** com 5 V no VCC. **Meça isso antes de inserir o cartão.**
- 5 V no pino VCC, mas **0 V na entrada do regulador**: a trilha ou o pad foi rompido pelo calor. Troque o módulo.
- Gambiarra que funciona se o regulador morreu: ligar o **3V3 do ESP32 na aba do regulador** e **desligar o VCC de 5 V** (nunca as duas fontes juntas). Confira antes, sem energia, que a aba não está em curto com o GND.
- Multímetro em modo de continuidade pode apitar entre MISO e GND/VCC por causa dos diodos de proteção do conversor de nível. Prefira medir **tensão**.

## App

### `Cleartext HTTP traffic not permitted` ao tocar
O Android bloqueia `http://` por padrão. Confira se o `AndroidManifest.xml` tem `android:usesCleartextTraffic="true"` e a permissão `INTERNET`. O `setup.sh` já aplica isso.

### `PlatformException: The Activity class declared in your AndroidManifest.xml is wrong…`
O áudio em segundo plano exige `com.ryanheise.audioservice.AudioServiceActivity` como atividade principal. O manifest de `app/android_overrides/` já usa isso: rode `bash setup.sh` e reinstale o app (não vale hot reload).

### O celular não aparece no `flutter devices` / VS Code
- O projeto precisa da pasta `android/` (`bash setup.sh`).
- Ative as **Opções do desenvolvedor → Depuração USB**, use um cabo de dados e aceite o aviso no celular.
- Rode `flutter doctor -v` e confira o Android SDK.

### `flutter install` diz que o APK não existe
O `flutter clean` apaga a pasta `build/`. Rode `flutter build apk --release` e logo em seguida `flutter install`.

### Erros como `'Offset' isn't a type` dentro de `packages/flutter`
Cache do Flutter corrompido ou de versão diferente. Apague `bin/cache` na pasta do SDK e rode `flutter doctor`.

### A música para quando a tela apaga (Samsung e outros)
Configurações → Apps → ESP Music → Bateria → **Sem restrições**.

### Todas as músicas aparecem como `mp3 · 4 KB` e dá `source error`
Os arquivos no cartão estão **truncados** (cópia interrompida ou cartão retirado sem ejetar). Copie de novo, rode `sync` e ejete o cartão pelo gerenciador de arquivos antes de tirá-lo. Confira os tamanhos em `http://<ip>/files`.

### Linux: `GLib-GIO-ERROR … does not contain a key named 'antialiasing'`
O app abre e fecha logo. A chave `antialiasing` foi movida para o schema `org.gnome.settings-daemon.plugins.xsettings.deprecated` em versões novas do GNOME, e o GLib trata a falta como erro fatal. O pacote `.deb` já contorna isso (o comando `espmusic` usa uma cópia corrigida do schema no cache do usuário). Para rodar com `flutter run`:
```bash
mkdir -p $HOME/gschema-fix
cp /usr/share/glib-2.0/schemas/org.gnome.settings-daemon* $HOME/gschema-fix/
sed -i -e '/^  <\/schema>$/{N;/xsettings\.deprecated/d}' $HOME/gschema-fix/org.gnome.settings-daemon.plugins.xsettings.gschema.xml
glib-compile-schemas $HOME/gschema-fix
GSETTINGS_SCHEMA_DIR=$HOME/gschema-fix flutter run -d linux
```

### Linux: `CMake is required for Linux development`
```bash
sudo apt install clang cmake ninja-build pkg-config libgtk-3-dev libmpv-dev mpv
```

### Windows: `Unable to find suitable Visual Studio toolchain`
Instale o **Visual Studio 2022** (a Community é grátis) com a carga de trabalho **Desenvolvimento para desktop com C++**.

## Capas

- A arte embutida só é lida em tags **ID3v2.3 e ID3v2.4** (a v2.2 não é suportada).
- Na primeira abertura, as capas aparecem aos poucos: o ESP atende um pedido por vez. O app guarda o que já carregou.
