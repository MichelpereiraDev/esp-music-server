#!/usr/bin/env bash
# Prepara o projeto Flutter: gera as pastas nativas (android/ e, no Linux, linux/),
# aplica manifest e ícones e baixa as dependências. Rode uma vez: bash setup.sh
# Para Windows use o setup.ps1.
set -euo pipefail
cd "$(dirname "$0")"

if ! command -v flutter >/dev/null 2>&1; then
  echo "Flutter não encontrado no PATH. Veja https://docs.flutter.dev/get-started/install" >&2
  exit 1
fi

PLATFORMS="android"
[ "$(uname -s)" = "Linux" ] && PLATFORMS="android,linux"
[ "$(uname -s)" = "Darwin" ] && PLATFORMS="android"

missing=0
for p in ${PLATFORMS//,/ }; do [ -d "$p" ] || missing=1; done
if [ "$missing" = 1 ]; then
  echo "→ Gerando as pastas nativas ($PLATFORMS) ..."
  tmp="$(mktemp -d)"
  cp -r lib "$tmp/lib"
  cp pubspec.yaml "$tmp/pubspec.yaml"
  flutter create --platforms="$PLATFORMS" --project-name espmusic --org com.espmusic .
  # o 'flutter create' escreve um app de exemplo: restaura o nosso código
  rm -rf lib test
  cp -r "$tmp/lib" lib
  cp "$tmp/pubspec.yaml" pubspec.yaml
  rm -rf "$tmp"
fi

echo "→ Aplicando manifest e ícone do Android ..."
cp android_overrides/AndroidManifest.xml android/app/src/main/AndroidManifest.xml
cp -r android_overrides/res/* android/app/src/main/res/

echo "→ Baixando dependências ..."
flutter pub get

echo
echo "Pronto! Para rodar:"
echo "  flutter run                       # Android (USB) ou:  flutter run -d linux"
echo "  flutter build apk --release       # APK em build/app/outputs/flutter-apk/"
echo "  flutter build linux --release     # Linux em build/linux/x64/release/bundle/"
echo
echo "No Linux, para compilar o desktop instale antes:"
echo "  sudo apt install clang cmake ninja-build pkg-config libgtk-3-dev libmpv-dev mpv"
