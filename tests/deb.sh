#!/bin/sh
# Only operate on our own package and a throw-away dpkg database.
set -eu
cd "$(dirname "$0")/.."
deb=$(realpath "${1:?Usage: ./tests/deb.sh dist/catcursor_VERSION_ARCH.deb}")
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
root="$tmp/root"
export HOME="$tmp" XDG_RUNTIME_DIR="$tmp" XDG_CONFIG_HOME="$tmp/config" XDG_DATA_HOME="$tmp/data"
export PATH="$PATH:/usr/sbin:/sbin"
export GSETTINGS_BACKEND=keyfile XDG_CURRENT_DESKTOP=GNOME
unset DBUS_SESSION_BUS_ADDRESS WAYLAND_DISPLAY WAYLAND_SOCKET DISPLAY
mkdir -p "$root/var/lib/dpkg/updates" "$root/var/lib/dpkg/info" "$tmp/config"
touch "$root/var/lib/dpkg/status" "$root/var/lib/dpkg/available"
dpkg-deb -e "$deb" "$tmp/control"
test "$(dpkg-deb -f "$deb" Package)" = catcursor
for script in preinst postinst prerm postrm; do test ! -e "$tmp/control/$script"; done
# Check runtime dependencies against the host; the empty private database
# does not know about them. Never install into / or touch a live session.
echo "Source: catcursor" >"$tmp/source"
dpkg-checkbuilddeps -I -d "$(dpkg-deb -f "$deb" Depends)" "$tmp/source"
private_dpkg() { dpkg --root="$root" --log="$tmp/actions.log" --path-include="/usr/share/doc/*" --force-not-root --force-bad-path --force-depends "$@"; }
private_dpkg -i "$deb" 2>"$tmp/dpkg.log" || { cat "$tmp/dpkg.log" >&2; exit 1; }
(cd "$root" && md5sum --quiet -c "$tmp/control/md5sums")
usr=$root/usr
app=$usr/bin/catcursor
desktop-file-validate "$usr/share/applications/io.github.catcursor.Desktop.desktop"
test -x "$usr/share/gnome-shell/extensions/catcursor@local/app/catcursor"
test -s "$usr/share/icons/CatCursor/cursors/left_ptr"
test -s "$usr/share/doc/catcursor/EUI-NEO-LICENSE.txt"
test -s "$usr/share/doc/catcursor/Kairo-LICENSE.txt"
native="$usr/lib/catcursor"
test -x "$native/CatCursorStudio"
test -s "$native/libcatcursor_engine.so"
test ! -e "$native/web"
test -z "$(find "$native" -type f \( -iname '*.js' -o -iname '*.mjs' -o -iname '*.html' -o -iname '*.css' \) -print -quit)"
if dpkg-deb -f "$deb" Depends | grep -Eiq 'webkit|javascriptcore|quickjs'; then
    echo 'Unexpected browser or script dependency' >&2
    exit 1
fi
for program in catcursor CatCursorStudio; do
    # The private library must resolve from this unpacked package, not a build tree.
    ldd "$native/$program" | grep -Fq "libcatcursor_engine.so => $native/libcatcursor_engine.so "
done
test -s "$native/assets/cat.png"
test -s "$native/assets/workshop/ember/manifest.json"
test -s "$native/assets/workshop/ember/model.glb"
test -s "$native/assets/workshop/mint/manifest.json"
test -s "$native/assets/workshop/sprout/manifest.json"
test -s "$native/assets/workshop/sprout/pet.png"
test -s "$native/docs/workshop.md"
test -s "$native/docs/workshop.schema.json"
test -s "$native/assets/audio/meow1.mp3"
test -s "$native/assets/JingNanJunJunTi-JinNanJunJunTi-Bold-2.ttf"
test -s "$native/assets/Font Awesome 7 Free-Solid-900.otf"
for coat in black orange dog pug dachshund hamster rabbit; do
    test -s "$native/assets/$coat/actions.png"
    test -s "$native/assets/$coat/badge.png"
done
current() { gsettings get org.gnome.desktop.interface cursor-theme; }
old=$(current)
"$app" --theme
"$app" --theme
test "$(current)" = "'CatCursor'"
"$app" --exit
test "$(current)" = "$old"
"$app" --theme
gsettings set org.gnome.desktop.interface cursor-theme Other
"$app" --restore
test "$(current)" = "'Other'"
# Test the Plasma command contract without accessing an actual KDE session.
(
    export PATH="$tmp/bin:$PATH" XDG_CURRENT_DESKTOP=KDE XCURSOR_PATH="$tmp/icons"
    mkdir -p "$tmp/bin" "$tmp/icons/default"
    printf '[Icon Theme]\nInherits=Example\n' >"$tmp/icons/default/index.theme"
    echo default >"$tmp/theme"
    cat >"$tmp/bin/kreadconfig6" <<'EOF'
#!/bin/sh
cat "$HOME/theme"
EOF
    cat >"$tmp/bin/plasma-apply-cursortheme" <<'EOF'
#!/bin/sh
[ "$1" = -- ] && echo "$2" >"$HOME/theme"
EOF
    chmod +x "$tmp/bin/"*
    "$app" --theme
    test "$(cat "$tmp/theme")" = CatCursor
    "$app" --restore
    test "$(cat "$tmp/theme")" = Example
)
./tests/linux.sh "$app"
# Exercise high-DPI sprite placement and yarn hit testing separately.
CATCURSOR_TEST_SCALE=2 ./tests/linux.sh "$app"
private_dpkg -P catcursor
test ! -e "$app"
test ! -e "$native"
test ! -e "$usr/share/gnome-shell/extensions/catcursor@local"
test ! -e "$usr/share/icons/CatCursor"
echo 'Installed package, desktop launch, theme restore and purge passed'
