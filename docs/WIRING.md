# Ligações

## Cartão SD (módulo HW-125) → ESP32-S3

| HW-125 | ESP32-S3 | Observação |
|---|---|---|
| **VCC** | **5 V** | O módulo tem regulador de 3,3 V e conversor de nível: não ligue no 3V3 |
| GND | GND | |
| MISO | GPIO 13 | |
| MOSI | GPIO 11 | |
| SCK (CLK) | GPIO 12 | |
| CS | GPIO 10 | |

O firmware tenta montar o cartão a 4 MHz e, se falhar, a 1 MHz e a 400 kHz. Fios curtos (menos de 10 cm) e, se possível, um resistor de 10 kΩ entre MISO e 3V3 deixam o sinal mais estável.

Na placa ESP32-S3 DevKitC (N16R8) os GPIO 10 a 13 são os pinos do SPI (`FSPICS0`, `FSPID`, `FSPICLK`, `FSPIQ`) e ficam **vizinhos** na régua. Conte os pinos com cuidado: o GPIO 14 fica colado no 5V0, e é fácil soldar o MISO nele achando que é o 13.

> Ordem dos pinos do HW-125: **GND, VCC, MISO, MOSI, SCK, CS**. Se for soldar, use pouca solda e pouco calor, e leia [Depois de soldar o módulo](TROUBLESHOOTING.md#depois-de-soldar-o-módulo-hw-125).

## Display OLED SSD1306 (I²C, endereço 0x3C)

| OLED | ESP32-S3 |
|---|---|
| VCC | 3V3 |
| GND | GND |
| SDA | GPIO 8 |
| SCL | GPIO 9 |

## Alimentação

Ligar o Wi-Fi gera picos de corrente. Com alimentação fraca pela USB do computador ou um cabo ruim, a placa pode reiniciar em loop (*brownout detector*). A solução que funcionou neste projeto foi usar uma **fonte 5 V externa** (carregador de qualidade + cabo curto).

## Cartão microSD

- Formate em **FAT32**.
- Organize como `/musicas/<Álbum>/<faixa>.mp3`. Cada pasta de primeiro nível vira um álbum no app.
- Para capa, coloque `cover.jpg` (ou `folder.jpg`, `front.jpg`, `album.jpg`, `.png`) na pasta do álbum. Sem arquivo de imagem, o servidor usa a arte embutida no MP3.
