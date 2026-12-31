#!/bin/sh
# Stage the complete extension and its matching client before replacing a build.
# Never enable the extension or change the user's session here.
set -eu
cd "$(dirname "$0")/.."
if ! test -x dist/catcursor || ! test -x dist/CatCursorStudio ||
    ! test -f dist/libcatcursor_engine.so || ! test -f dist/assets/black/badge.png; then
    echo 'Run ./build.sh first.' >&2
    exit 1
fi
base="${XDG_DATA_HOME:-$HOME/.local/share}/gnome-shell/extensions"
dest="$base/catcursor@local"
if [ -e "$dest" ] && ! grep -q '"uuid": "catcursor@local"' "$dest/metadata.json"; then
    echo "Refusing to overwrite an unrecognized directory: $dest" >&2
    exit 1
fi
umask 077
mkdir -p "$base"
tmp=$(mktemp -d "$base/.catcursor.XXXXXX")
trap 'rm -rf -- "$tmp"' EXIT
mkdir -p "$tmp/new/app"
cp gnome/metadata.json gnome/extension.js "$tmp/new/"
sh packaging/stage-linux.sh "$tmp/new/app"
cp LICENSE dist/README.md dist/EUI-NEO-LICENSE.txt dist/QuickJS-LICENSE.txt dist/PlutoVG-LICENSE.txt "$tmp/new/app/"
if [ -d "$dest" ]; then mv "$dest" "$tmp/previous"; fi
if ! mv "$tmp/new" "$dest"; then
    if [ -d "$tmp/previous" ]; then mv "$tmp/previous" "$dest"; fi
    exit 1
fi
echo "Installed: $dest"
echo 'Log out and back in, then run: gnome-extensions enable catcursor@local'
