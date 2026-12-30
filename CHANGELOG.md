# Changelog

Formato baseado em [Keep a Changelog](https://keepachangelog.com/pt-BR/1.1.0/). Versionamento [SemVer](https://semver.org/lang/pt-BR/).

## [Não lançado]

### Firmware 4.7
- Instalação pelo navegador (ESP Web Tools) via [ESP Hub](https://michelpereiradev.github.io/esp-hub/p/esp-music-server/index.html), com Wi-Fi configurado pela USB (Improv); credenciais salvas na placa.
- DHCP por padrão (IP fixo opcional com `USE_STATIC_IP`).
- `/files` virou gerenciador de arquivos: pastas, arrastar pastas inteiras, fila de envio com progresso. O player foi removido da página.
- `/api/info` informa a versão (`fw`).

### Projeto
- README renovado; links dos downloads apontam para o Release mais recente.

## [1.0.0]

### Firmware
- Servidor HTTP assíncrono com streaming `Range`, gerenciador web em `/files` (player, upload, criar pasta, excluir).
- Capas reais: `cover.jpg` da pasta ou arte embutida no MP3 (ID3v2.3/2.4).
- Montagem do SD com tentativas a 4 MHz, 1 MHz e 400 kHz e registro de cada tentativa na Serial.
- Remontagem automática do cartão, OLED com status, IP fixo e mDNS.
- Sem autenticação (uso em rede local confiável).

### App
- Arquitetura MVC: álbuns, faixas, busca, fila, playlists e player completo.
- Áudio em segundo plano com notificação (Android).
- Versões para Linux (`.deb`) e Windows (instalador).

### Projeto
- GitHub Actions: CI e releases automáticas por tag.
