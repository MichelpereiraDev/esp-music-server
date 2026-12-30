# Arquitetura

## Visão geral

```mermaid
flowchart TB
  subgraph App["App Flutter (MVC)"]
    V["Views / Widgets"] --> C["Controllers<br/>(ChangeNotifier)"]
    C --> M["Models<br/>Track · Album · Playlist"]
    C --> S["ApiService (HTTP)"]
    C --> P["just_audio + just_audio_background<br/>(fila, notificação)"]
  end
  S -- "HTTP" --> ESP["ESP32-S3"]
  P -- "stream (Range)" --> ESP
  ESP --> SD["Cartão SD (FAT32)"]
```

## MVC no app

| Camada | Pasta | Responsabilidade |
|---|---|---|
| **Model** | `lib/models/` | Dados puros: `Track` (título limpo, álbum pela pasta, formato), `Album`, `Playlist` |
| **Controller** | `lib/controllers/` | Regras e estado, com `ChangeNotifier` |
| **View** | `lib/views/`, `lib/widgets/` | Telas e componentes; só leem estado e chamam métodos dos controllers |
| **Service** | `lib/services/` | `ApiService`: o único ponto que fala com o ESP |

Controllers:

- `SessionController`: IP salvo e estado da conexão. A raiz do app troca entre `LoginView` e `HomeView` conforme `connected`.
- `LibraryController`: carrega `/api/tracks`, agrupa por álbum (pasta) e filtra pela busca.
- `PlayerController`: fila (`ConcatenatingAudioSource`), tocar a seguir, reordenar, aleatório, repetir e volume. Cada faixa leva um `MediaItem` para a notificação.
- `PlaylistController`: playlists salvas em `SharedPreferences` (JSON).

Os controllers chegam às telas por um `AppScope` (um `InheritedWidget` simples), e as telas reagem com `ListenableBuilder`. Não há pacote de gerenciamento de estado.

## Plataformas do app

O mesmo código Dart roda em **Android, Linux e Windows**. A diferença está só no áudio, escolhido em `main.dart`:

| Plataforma | Backend de áudio | Extras |
|---|---|---|
| Android | ExoPlayer (`just_audio`) + `just_audio_background` | Notificação com controles e reprodução com a tela desligada |
| Linux / Windows | `just_audio_media_kit` (libmpv) | Sem notificação em segundo plano |

As pastas nativas (`android/`, `linux/`, `windows/`) não ficam no repositório: são geradas pelo `setup.sh` (Android e Linux) ou `setup.ps1` (Windows). Empacotamento e releases: [`docs/BUILD.md`](BUILD.md).

## Firmware

Um único sketch (`espmusic_hw125.ino`):

- **Servidor assíncrono** (ESPAsyncWebServer): as rotas rodam no contexto do `AsyncTCP`, e o `loop()` cuida só de OLED, CPU e remontagem do SD.
- **Streaming**: `beginChunkedResponse` lendo o arquivo em blocos; `Range` para seek.
- **Capas**: `findApic()` percorre a tag ID3v2 do MP3 e devolve o deslocamento e o tamanho da imagem, que é enviada direto do SD sem carregar em RAM.
- **Wi-Fi**: configurado pela USB com o protocolo Improv (biblioteca *Improv WiFi*) e salvo em `Preferences`; DHCP por padrão.
- **Página `/files`** (gerenciador de arquivos): HTML/JS embutidos como strings C++ comuns (veja a nota em [TROUBLESHOOTING](TROUBLESHOOTING.md#página-em-branco-ou-javascript-que-não-roda)).
