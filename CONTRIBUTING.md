# Como contribuir

Obrigado pelo interesse! Este é um projeto pessoal e de hobby, mas contribuições são bem-vindas.

## Antes de começar
- Procure nas [issues](https://github.com/MichelpereiraDev/esp-music-server/issues) se o assunto já foi tratado.
- Para mudanças grandes, abra uma issue antes para combinarmos a direção.

## Firmware
- Placa: ESP32-S3, core `esp32` 3.x, bibliotecas **ESP Async WebServer** e **Async TCP** (autor ESP32Async).
- O HTML do `/files` fica em **strings C++ comuns concatenadas**, não em *raw string*: o Arduino IDE gera protótipos errados dentro de *raw strings* que contêm `function`. No JavaScript, prefira `const f = () => {}`.
- Evite *templates* de função no `.ino` (problemas na geração de protótipos).
- **Nunca** inclua senha de Wi-Fi: mantenha os placeholders `SUA_REDE_WIFI` e `SUA_SENHA_WIFI`.

## App
- Mantenha o MVC: modelos em `models/`, regras em `controllers/`, telas em `views/`, componentes em `widgets/`.
- Rode `flutter analyze` antes de abrir o pull request.
- Testes em Android, Linux e Windows quando a mudança mexer em áudio ou rede.

## Pull requests
1. Faça um *fork* e crie uma branch (`git checkout -b minha-mudanca`).
2. Commits pequenos e com mensagens claras.
3. Preencha o modelo do pull request e confirme que não há dados pessoais.
