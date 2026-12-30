# Referência da API

Base: `http://<IP-do-servidor>` (porta 80). O servidor responde com CORS liberado (`Access-Control-Allow-Origin: *`) e **não exige autenticação**.

Caminhos de arquivos sempre começam com `/musicas`. Valores em query string devem ser codificados (`%20` para espaço, etc.).

## `GET /api/info`

Estado do servidor.

```json
{
  "status": "online",
  "fw": "4.7.0",
  "wifi": true,
  "ip": "192.168.0.50",
  "hostname": "esp-music.local",
  "total": 118000, "used": 2400, "free": 115600,
  "tracks": 42,
  "cpu": 3, "freeHeap": 180000, "heap": 330000, "cpuFreqMHz": 240,
  "uptime": 1234
}
```

`total`, `used` e `free` estão em MB. `status` é `offline` se o SD não estiver montado.

## `GET /api/tracks`

Lista recursiva de todas as músicas (`.mp3`, `.wav`, `.ogg`, `.flac`) dentro de `/musicas`.

```json
[{"name":"Spoonful","path":"/musicas/Etta James/Spoonful.mp3","size":"4 MB","bytes":4627283}]
```

## `GET /api/files?path=/musicas`

Entradas de uma pasta (usado pelo gerenciador web).

```json
{"path":"/musicas","entries":[
  {"name":"Etta James","path":"/musicas/Etta James","dir":true},
  {"name":"a.mp3","path":"/musicas/a.mp3","dir":false,"type":"Audio","bytes":123,"size":"123 B"}
]}
```

## `GET /api/cover`

Devolve a imagem (`image/jpeg` ou `image/png`) ou `404`.

- `?dir=/musicas/Álbum`: procura `cover.jpg|jpeg|png`, `folder.jpg|png`, `front.jpg`, `album.jpg`, `albumart.jpg` na pasta; se não achar, usa a arte (ID3v2.3/2.4) do primeiro MP3 da pasta.
- `?file=/musicas/Álbum/faixa.mp3`: arte embutida naquele arquivo.

## `GET /stream?file=/musicas/Álbum/faixa.mp3`

Transmite o áudio. Aceita o cabeçalho `Range` (resposta `206 Partial Content`), o que permite avançar e voltar na faixa.

## `POST /upload?path=/musicas`

Envio `multipart/form-data` com o campo `file`. Cria as subpastas de `path` se não existirem. Só aceita `mp3`, `wav`, `ogg`, `flac`, `jpg`, `jpeg` e `png`. Responde `200` (`Enviado`) ou `500` se a gravação falhar. O gerenciador web envia um arquivo por requisição.

## `DELETE /delete?file=/musicas/Álbum/faixa.mp3`

Exclui um arquivo ou uma pasta **vazia** (`409` se a pasta não estiver vazia). `/musicas` em si não pode ser excluída.

## `POST /mkdir?path=/musicas&name=Rock`

Cria uma pasta. `409` se já existir.

## `GET /files`

Gerenciador de arquivos web: navegação por pastas, upload de arquivos e pastas inteiras (arrastar e soltar), criar pasta e excluir.

## Códigos de erro comuns

| Código | Significado |
|---|---|
| 400 | Parâmetro ausente |
| 403 | Caminho fora de `/musicas` ou inválido |
| 404 | Arquivo, pasta ou capa não encontrado |
| 503 | Cartão SD offline |
