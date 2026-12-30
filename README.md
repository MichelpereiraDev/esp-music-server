<p align="center">
  <img src="docs/banner.png" alt="ESP Music Server" width="100%">
</p>

<p align="center">
  Um servidor de música próprio, do tamanho de uma caixa de fósforos.<br>
  O <b>ESP32-S3</b> lê as músicas de um cartão SD e transmite pelo seu Wi-Fi para um <b>app Flutter</b> — sem nuvem, sem assinatura.
</p>

<p align="center">
  <img alt="ESP32-S3" src="https://img.shields.io/badge/ESP32--S3-E7352C?logo=espressif&logoColor=white">
  <img alt="Arduino" src="https://img.shields.io/badge/Arduino-00979D?logo=arduino&logoColor=white">
  <img alt="Flutter" src="https://img.shields.io/badge/Flutter-02569B?logo=flutter&logoColor=white">
  <img alt="Licença MIT" src="https://img.shields.io/badge/licen%C3%A7a-MIT-green">
  <img alt="Plataformas" src="https://img.shields.io/badge/app-Android%20%7C%20Linux%20%7C%20Windows-blue">
</p>

<p align="center">
  <a href="https://github.com/MichelpereiraDev/esp-music-server/actions/workflows/ci.yml"><img alt="CI" src="https://github.com/MichelpereiraDev/esp-music-server/actions/workflows/ci.yml/badge.svg"></a>
  <a href="https://github.com/MichelpereiraDev/esp-music-server/releases/latest"><img alt="Última versão" src="https://img.shields.io/github/v/release/MichelpereiraDev/esp-music-server"></a>
</p>

---

## ✨ Funcionalidades

**Servidor (ESP32-S3)**
- 🎧 Streaming HTTP com suporte a `Range` (avançar/voltar dentro da faixa)
- 🗂️ Gerenciador de arquivos web em `/files`: navegue por pastas, arraste pastas inteiras para enviar, crie pastas e exclua
- 🖼️ Capas reais: `cover.jpg` da pasta do álbum **ou** a arte embutida no MP3 (ID3v2)
- 📟 Display OLED com IP, CPU, RAM, espaço do SD e número de músicas
- ⚡ **Instalação pelo navegador** (sem Arduino IDE) com configuração do Wi-Fi na hora
- 🌐 DHCP (IP fixo opcional) + mDNS (`esp-music.local`)
- 🔁 Remonta o cartão SD sozinho se ele for removido ou falhar

**App (Flutter: Android, Linux e Windows)**
- 🔌 Conexão só com o IP do servidor
- 💿 Álbuns (cada pasta do SD vira um álbum), lista de músicas e busca
- ▶️ Player completo: barra de progresso, aleatório, repetir (todas/uma) e volume
- 📋 Fila de reprodução (reordenar, remover, "tocar a seguir") e playlists salvas no celular
- 🔔 No Android, continua tocando com a tela desligada, com controles na notificação
- 🖥️ Versões para **Linux** e **Windows**, com o mesmo código
- 🧱 Arquitetura **MVC** simples, sem pacotes de gerenciamento de estado

## 🧭 Como funciona

```mermaid
flowchart LR
  subgraph rede["Rede Wi-Fi local"]
    APP["📱 App Flutter"] -- "HTTP: /api/tracks · /stream · /api/cover" --> ESP["ESP32-S3<br/>servidor web assíncrono"]
    WEB["💻 Navegador<br/>/files"] -- HTTP --> ESP
  end
  ESP -- "SPI" --> SD["Módulo HW-125<br/>+ cartão microSD"]
  ESP -- "I²C" --> OLED["Display OLED<br/>SSD1306"]
```

## 🧰 O que você precisa

| Item | Observação |
|---|---|
| ESP32-S3 DevKit (ex.: N16R8) | Testado com a placa genérica ESP32-S3-N16R8 |
| Módulo de cartão SD **HW-125** | Tem regulador e conversor de nível: alimente com **5 V** |
| Cartão microSD (FAT32) | Músicas em `/musicas/Artista/…` |
| Display OLED SSD1306 128×64 (I²C) | Opcional |
| Fonte 5 V externa | Recomendada: evita reinícios (*brownout*) ao ligar o Wi-Fi |
| Celular Android, PC Linux ou Windows | Para o app |

### Ligação ESP32-S3 ↔ módulo SD

<p align="center">
  <img src="docs/ligacao-esp32s3-hw125.png" alt="Ligação entre o ESP32-S3 e o módulo microSD HW-125" width="100%">
</p>

| HW-125 | ESP32-S3 |
|---|---|
| CS | GPIO 10 |
| MOSI | GPIO 11 |
| SCK | GPIO 12 |
| MISO | GPIO 13 |
| VCC | 5V |
| GND | G |

Ligações completas (incluindo o OLED) em [`docs/WIRING.md`](docs/WIRING.md).

## 🚀 Começando

### 1. Firmware — instale direto pelo navegador

<p align="center">
  <a href="https://michelpereiradev.github.io/esp-hub/p/esp-music-server/index.html"><b>👉 Instalar no ESP32-S3 pelo navegador</b></a>
</p>

1. Abra o link acima no **Chrome ou Edge** (computador).
2. Conecte o ESP32-S3 por USB e clique em **Instalar**; escolha a porta serial.
3. Ao terminar, use **Connect to Wi-Fi** para informar a rede e a senha (ficam salvas na própria placa).
4. Copie as músicas para o cartão em `/musicas/` (uma pasta por álbum) e abra `http://esp-music.local/files` (ou o IP mostrado no OLED / no botão **Visit Device**).

Nada de editar código nem colocar senha no arquivo.

<details>
<summary><b>Alternativa: compilar pelo Arduino IDE</b></summary>

1. Instale o pacote de placas **esp32 (3.x)** e as bibliotecas:
   - **ESP Async WebServer** e **Async TCP** (autor **ESP32Async**, versão 3.x)
   - **Adafruit GFX** e **Adafruit SSD1306**
   - **Improv WiFi Library** (configuração do Wi-Fi pela USB)
2. Abra [`firmware/espmusic_hw125/espmusic_hw125.ino`](firmware/espmusic_hw125/espmusic_hw125.ino).
3. Placa **ESP32S3 Dev Module**, *Partition Scheme* **Huge APP (3MB No OTA)**, *USB CDC On Boot* **Enabled**. Grave.
4. Configure o Wi-Fi pelo instalador web (**Connect to Wi-Fi**) ou, se preferir, preencha `WIFI_SSID` e `WIFI_PASSWORD` no topo do arquivo. Para IP fixo, mude `USE_STATIC_IP` para `1` e ajuste o bloco logo abaixo.

> ⚠️ **Nunca publique sua senha do Wi-Fi.** Antes de qualquer `git commit` com o firmware editado, deixe `WIFI_SSID` e `WIFI_PASSWORD` vazios.

</details>

### 2. App

**Pronto para usar:** baixe o arquivo da sua plataforma na aba [**Releases**](https://github.com/MichelpereiraDev/esp-music-server/releases/latest).

| Plataforma | Arquivo | Como instalar |
|---|---|---|
| 🤖 Android | [`espmusic-android.apk`](https://github.com/MichelpereiraDev/esp-music-server/releases/latest/download/espmusic-android.apk) | Copie para o celular e instale (permita "fontes desconhecidas") |
| 🐧 Linux | [`espmusic-linux-x64.tar.gz`](https://github.com/MichelpereiraDev/esp-music-server/releases/latest/download/espmusic-linux-x64.tar.gz) | Extraia e execute `espmusic` (precisa de `libgtk-3-0` e `libmpv2`) |
| 🪟 Windows | [`espmusic-1.0.0-windows-setup.exe`](https://github.com/MichelpereiraDev/esp-music-server/releases/download/v1.0.0/espmusic-1.0.0-windows-setup.exe) | Execute o instalador (o SmartScreen pode avisar: *Mais informações → Executar assim mesmo*) |

**Compilar você mesmo:** requisitos em [`docs/BUILD.md`](docs/BUILD.md).

```bash
cd app
bash setup.sh                    # Android (e Linux, se estiver no Linux): gera as pastas nativas
flutter run                      # celular com depuração USB (ou: flutter run -d linux)
flutter build apk --release      # APK em build/app/outputs/flutter-apk/
flutter build linux --release    # Linux em build/linux/x64/release/bundle/
```
No Windows use `.\setup.ps1` e `flutter build windows --release`.

## 📡 API

Todas as rotas respondem por HTTP na porta 80. Referência completa em [`docs/API.md`](docs/API.md).

| Método | Rota | Descrição |
|---|---|---|
| GET | `/api/info` | Estado do servidor, SD, CPU e memória |
| GET | `/api/tracks` | Todas as músicas (JSON) |
| GET | `/api/files?path=` | Conteúdo de uma pasta |
| GET | `/api/cover?dir=` · `?file=` | Capa do álbum ou da faixa |
| GET | `/stream?file=` | Áudio com `Range` |
| POST | `/upload?path=` | Envia um arquivo (multipart); cria as subpastas |
| DELETE | `/delete?file=` | Exclui arquivo ou pasta vazia |
| POST | `/mkdir?path=&name=` | Cria pasta |
| GET | `/files` | Gerenciador de arquivos web |

## 🏗️ Estrutura

```
esp-music-server/
├── firmware/espmusic_hw125/    # sketch do Arduino (ESP32-S3); o instalador web usa o ESP Hub
├── app/                        # app Flutter (Android, Linux, Windows)
│   ├── lib/
│   │   ├── models/             # Track, Album, Playlist
│   │   ├── services/           # ApiService (HTTP)
│   │   ├── controllers/        # Session, Library, Player, Playlist
│   │   ├── views/              # telas
│   │   └── widgets/            # componentes reutilizáveis
│   ├── android_overrides/      # manifest (áudio em 2º plano) e ícones
│   ├── windows_overrides/      # ícone do Windows
│   └── setup.sh · setup.ps1    # geram as pastas nativas
├── packaging/
│   ├── linux/                  # make_deb.sh (pacote .deb, opcional)
│   └── windows/                # espmusic.iss (instalador Inno Setup, em preparo)
├── .github/workflows/          # CI e releases automáticas
└── docs/                       # fiação, API, arquitetura, build, problemas comuns
```

Mais sobre o MVC em [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md).

## 🛠️ Problemas comuns

Reinícios ao ligar o Wi-Fi, **cartão SD que não monta**, erros de compilação, `Cleartext HTTP traffic not permitted`, celular que não aparece, erros no Linux e Windows… tudo está em [`docs/TROUBLESHOOTING.md`](docs/TROUBLESHOOTING.md).

## 🔒 Segurança

O servidor **não tem autenticação**: qualquer aparelho na mesma rede pode ouvir, enviar e apagar músicas. Use apenas em rede local confiável e **não exponha o ESP à internet** (por exemplo, com redirecionamento de portas no roteador).

## 🗺️ Roadmap

- [ ] Envio de músicas pelo app
- [ ] Leitura das tags ID3 (artista, álbum e título reais)
- [ ] Playlists compartilhadas, gravadas no cartão SD
- [ ] Capas para FLAC
- [ ] App para iOS e macOS
- [ ] Assinatura do APK para publicar na Play Store

## 🤝 Contribuindo

Sugestões e correções são bem-vindas. Veja [`CONTRIBUTING.md`](CONTRIBUTING.md). Para relatar um problema de segurança, leia [`SECURITY.md`](SECURITY.md).

## 📄 Licença

Distribuído sob a licença MIT. Veja [`LICENSE`](LICENSE).
