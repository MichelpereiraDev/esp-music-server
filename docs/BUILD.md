# Compilar e publicar

O app é um único código Flutter que gera **Android**, **Linux** e **Windows**. As pastas nativas (`android/`, `linux/`, `windows/`) não são versionadas: os scripts `setup.sh` e `setup.ps1` as geram e aplicam as configurações do projeto (manifest, ícones).

> O Flutter só compila para Windows **dentro de um Windows**, e para Linux dentro de um Linux. Por isso o repositório tem um fluxo no GitHub Actions que compila cada plataforma no sistema certo.

## Compilar na sua máquina

Todos os comandos dentro de `app/`.

### Android
Requisitos: Flutter e Android SDK.
```bash
bash setup.sh
flutter build apk --release
# → build/app/outputs/flutter-apk/app-release.apk
```

### Linux
```bash
sudo apt install clang cmake ninja-build pkg-config libgtk-3-dev libmpv-dev mpv
bash setup.sh
flutter build linux --release
# → build/linux/x64/release/bundle/
```
Pacote `.deb` (com atalho no menu e ícone):
```bash
bash ../packaging/linux/make_deb.sh 1.0.0
sudo apt install ./espmusic_1.0.0_amd64.deb
```

### Windows
Requisitos: Flutter e **Visual Studio 2022** com a carga *Desenvolvimento para desktop com C++*.
```powershell
.\setup.ps1
flutter build windows --release
# → build\windows\x64\runner\Release\
```
Para o instalador `Setup.exe`, instale o [Inno Setup 6](https://jrsoftware.org/isinfo.php) e rode, na raiz do repositório:
```powershell
& "C:\Program Files (x86)\Inno Setup 6\ISCC.exe" /DAppVersion=1.0.0 packaging\windows\espmusic.iss
# → dist\espmusic-1.0.0-windows-setup.exe
```

## Publicar uma versão (GitHub Actions)

1. Atualize o [`CHANGELOG.md`](../CHANGELOG.md).
2. Crie e envie a tag:
   ```bash
   git tag v1.0.0
   git push origin v1.0.0
   ```
3. O fluxo [`release.yml`](../.github/workflows/release.yml) compila as três plataformas e cria a *release* com:
   - `espmusic-1.0.0-android.apk`
   - `espmusic-1.0.0-linux-x64.tar.gz` e `espmusic_1.0.0_amd64.deb`
   - `espmusic-1.0.0-windows-x64.zip` e `espmusic-1.0.0-windows-setup.exe`
   - `espmusic-1.0.0-firmware.zip` e `SHA256SUMS.txt`

Para testar o fluxo sem criar tag, rode **Actions → Release → Run workflow**: ele gera só os artefatos, sem publicar.

O fluxo [`ci.yml`](../.github/workflows/ci.yml) roda a cada push e pull request: analisa o app e tenta compilar o firmware.

## Observações

- **Assinatura do Android:** o APK da release é assinado com a chave de depuração do Flutter. Serve para instalar direto no celular, mas não para a Play Store. Para publicar na loja, crie uma *keystore* e configure a assinatura (guardando a chave nos *secrets* do repositório).
- **Windows:** o instalador não é assinado, então o SmartScreen pode avisar na primeira execução ("Mais informações → Executar assim mesmo").
- **Linux:** o pacote compilado no Ubuntu 22.04 roda em versões mais novas, mas não em versões mais antigas.
- O firmware dos workflows e o instalador do Windows foram escritos sem execução prévia em CI: se o primeiro run falhar, abra uma *issue* com o log.
