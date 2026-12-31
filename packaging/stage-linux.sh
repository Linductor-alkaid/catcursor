#!/bin/sh
# Shared payload for the user GNOME extension and the Debian package.
set -eu
cd "$(dirname "$0")/.."
app=${1:?Missing staging directory}
mkdir -p "$app/assets/audio"
install -m755 dist/catcursor dist/CatCursorStudio "$app/"
install -m644 dist/libcatcursor_engine.so "$app/"
# Whitelist assets: stale files in a developer's dist/ must not ship.
install -m644 dist/assets/cat.png "dist/assets/JingNanJunJunTi-JinNanJunJunTi-Bold-2.ttf" \
    "dist/assets/Font Awesome 7 Free-Solid-900.otf" "$app/assets/"
for sound in assets/audio/*.mp3; do
    install -m644 "dist/$sound" "$app/assets/audio/"
done
for coat in black orange dog pug dachshund hamster rabbit; do
    mkdir -p "$app/assets/$coat"
    install -m644 "dist/assets/$coat/badge.png" "dist/assets/$coat/actions.png" "$app/assets/$coat/"
done
mkdir -p "$app/docs" "$app/assets/workshop/sprout" "$app/assets/workshop/mint"
mkdir -p "$app/assets/workshop/ember"
install -m644 dist/assets/workshop/ember/manifest.json dist/assets/workshop/ember/model.glb "$app/assets/workshop/ember/"
install -m644 dist/assets/workshop/mint/manifest.json "$app/assets/workshop/mint/"
install -m644 dist/docs/workshop.md dist/docs/workshop.schema.json "$app/docs/"
install -m644 dist/assets/workshop/sprout/manifest.json dist/assets/workshop/sprout/pet.png "$app/assets/workshop/sprout/"
