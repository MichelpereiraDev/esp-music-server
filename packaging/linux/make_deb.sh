#!/bin/bash
# Gera o pacote .deb do ESP Music (Linux).
# Uso: dentro da pasta app/, depois de rodar "flutter build linux --release":
#   bash ../packaging/linux/make_deb.sh [versao]
# O .deb é criado na pasta atual.
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
PROJ="$(pwd)"
BUNDLE="$PROJ/build/linux/x64/release/bundle"
VERSION="${1:-1.0.0}"
ARCH="$(dpkg --print-architecture)"
NAME="espmusic"
STAGE="$(mktemp -d)"
trap 'rm -rf "$STAGE"' EXIT

[ -x "$BUNDLE/espmusic" ] || { echo "Nao achei $BUNDLE/espmusic. Rode antes: flutter build linux --release (na pasta do projeto)"; exit 1; }
[ -f "$HERE/espmusic.png" ] || { echo "Falta espmusic.png ao lado do make_deb.sh"; exit 1; }

# Programa
install -d "$STAGE/opt/$NAME"
cp -r "$BUNDLE/." "$STAGE/opt/$NAME/"

# Launcher (corrige o erro do GTK/GNOME "antialiasing" quando existir)
install -d "$STAGE/usr/bin"
cat > "$STAGE/usr/bin/$NAME" <<'LAUNCH'
#!/bin/sh
APP=/opt/espmusic
SRC=/usr/share/glib-2.0/schemas
F=org.gnome.settings-daemon.plugins.xsettings.gschema.xml
if [ -f "$SRC/$F" ] && grep -q 'xsettings\.deprecated' "$SRC/$F"; then
  FIX="${XDG_CACHE_HOME:-$HOME/.cache}/espmusic/gschema"
  if [ ! -f "$FIX/gschemas.compiled" ]; then
    mkdir -p "$FIX"
    cp "$SRC"/org.gnome.settings-daemon* "$FIX"/ 2>/dev/null
    sed -i -e '/^  <\/schema>$/{N;/xsettings\.deprecated/d}' "$FIX/$F" 2>/dev/null
    glib-compile-schemas "$FIX" >/dev/null 2>&1 || rm -rf "$FIX"
  fi
  [ -f "$FIX/gschemas.compiled" ] && export GSETTINGS_SCHEMA_DIR="$FIX"
fi
exec "$APP/espmusic" "$@"
LAUNCH
chmod 755 "$STAGE/usr/bin/$NAME"

# Atalho no menu
install -d "$STAGE/usr/share/applications"
cat > "$STAGE/usr/share/applications/$NAME.desktop" <<DESK
[Desktop Entry]
Type=Application
Name=ESP Music
Comment=Player de musica do servidor ESP32
Exec=$NAME
Icon=$NAME
Terminal=false
Categories=AudioVideo;Audio;Player;
DESK

# Icone
install -d "$STAGE/usr/share/icons/hicolor/256x256/apps"
install -m 644 "$HERE/espmusic.png" "$STAGE/usr/share/icons/hicolor/256x256/apps/$NAME.png"

# Metadados
SIZE="$(du -sk "$STAGE" | cut -f1)"
install -d "$STAGE/DEBIAN"
cat > "$STAGE/DEBIAN/control" <<CTRL
Package: $NAME
Version: $VERSION
Section: sound
Priority: optional
Architecture: $ARCH
Installed-Size: $SIZE
Depends: libgtk-3-0 | libgtk-3-0t64, libmpv2 | libmpv1, libglib2.0-bin
Maintainer: ESP Music <noreply@example.com>
Description: ESP Music - player do servidor de musica ESP32
 Aplicativo para tocar as musicas do servidor ESP32-S3 pela rede local.
CTRL

find "$STAGE" -type d -exec chmod 755 {} +
OUT="$PROJ/${NAME}_${VERSION}_${ARCH}.deb"
dpkg-deb --root-owner-group --build "$STAGE" "$OUT" >/dev/null
echo "Pronto: $OUT"
echo "Instalar: sudo apt install \"$OUT\""
