# Prepara o projeto Flutter no Windows: gera a pasta windows/, aplica o ícone e baixa as dependências.
# Rode uma vez no PowerShell, dentro da pasta app:  .\setup.ps1
$ErrorActionPreference = "Stop"
Set-Location -Path $PSScriptRoot

if (-not (Get-Command flutter -ErrorAction SilentlyContinue)) {
  Write-Error "Flutter não encontrado no PATH. Veja https://docs.flutter.dev/get-started/install/windows/desktop"
}

flutter config --enable-windows-desktop | Out-Null

if (-not (Test-Path "windows")) {
  Write-Host "-> Gerando a pasta windows/ ..."
  $tmp = Join-Path $env:TEMP ("espmusic_" + [guid]::NewGuid().ToString("N"))
  New-Item -ItemType Directory -Path $tmp | Out-Null
  Copy-Item -Recurse lib (Join-Path $tmp "lib")
  Copy-Item pubspec.yaml (Join-Path $tmp "pubspec.yaml")
  flutter create --platforms=windows --project-name espmusic --org com.espmusic .
  # o 'flutter create' escreve um app de exemplo: restaura o nosso código
  Remove-Item -Recurse -Force lib, test -ErrorAction SilentlyContinue
  Copy-Item -Recurse (Join-Path $tmp "lib") lib
  Copy-Item -Force (Join-Path $tmp "pubspec.yaml") pubspec.yaml
  Remove-Item -Recurse -Force $tmp
}

Write-Host "-> Aplicando o ícone ..."
Copy-Item -Force "windows_overrides\app_icon.ico" "windows\runner\resources\app_icon.ico"

Write-Host "-> Baixando dependências ..."
flutter pub get

Write-Host ""
Write-Host "Pronto! Para rodar:"
Write-Host "  flutter run -d windows"
Write-Host "  flutter build windows --release   # saída em build\windows\x64\runner\Release\"
