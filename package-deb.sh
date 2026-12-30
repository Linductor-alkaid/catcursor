#!/bin/sh
# Build on the target Ubuntu release. No root privileges or session changes.
set -eu
cd "$(dirname "$0")"
umask 022
./build.sh
. /etc/os-release
version="0.4.2-1+${ID}${VERSION_ID}"
arch=$(dpkg --print-architecture)
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
root=$tmp/debian/catcursor
usr=$root/usr
app=$usr/lib/catcursor
ext=$usr/share/gnome-shell/extensions/catcursor@local
doc=$usr/share/doc/catcursor
id=io.github.catcursor.Desktop
mkdir -p "$root/DEBIAN" "$app/assets/audio" "$ext" "$doc"
install -Dm755 packaging/launcher.py "$usr/bin/catcursor"
install -m755 dist/catcursor dist/CatCursorStudio "$app/"
strip --strip-unneeded "$app/catcursor" "$app/CatCursorStudio"
# Whitelist assets: stale files in a developer's dist/ must not ship.
install -m644 dist/assets/cat.png "dist/assets/JingNanJunJunTi-JinNanJunJunTi-Bold-2.ttf" \
    "dist/assets/Font Awesome 7 Free-Solid-900.otf" "$app/assets/"
install -m644 dist/assets/audio/*.mp3 "$app/assets/audio/"
for coat in black orange dog pug dachshund hamster rabbit; do
    mkdir -p "$app/assets/$coat"
    install -m644 "dist/assets/$coat/badge.png" "dist/assets/$coat/actions.png" "$app/assets/$coat/"
done
install -m644 gnome/metadata.json gnome/extension.js "$ext/"
ln -s ../../../../lib/catcursor "$ext/app"
desktop-file-validate "packaging/$id.desktop"
install -Dm644 "packaging/$id.desktop" "$usr/share/applications/$id.desktop"
install -Dm644 dist/assets/cat.png "$usr/share/icons/hicolor/256x256/apps/$id.png"
/usr/bin/python3 packaging/cursor.py "$usr/share/icons/CatCursor"
install -m644 LICENSE "$doc/copyright"
install -m644 LICENSE dist/README.md dist/EUI-NEO-LICENSE.txt dist/QuickJS-LICENSE.txt dist/PlutoVG-LICENSE.txt "$doc/"
cat >"$tmp/debian/control" <<'EOF'
Source: catcursor
Section: utils
Priority: optional
Maintainer: Cat Cursor Local Build <catcursor@localhost.invalid>

Package: catcursor
Architecture: any
EOF
deps=$(cd "$tmp" && dpkg-shlibdeps -O debian/catcursor/usr/lib/catcursor/catcursor \
    debian/catcursor/usr/lib/catcursor/CatCursorStudio)
case "$deps" in shlibs:Depends=?*) deps=${deps#shlibs:Depends=} ;; *) exit 1 ;; esac
cat >"$root/DEBIAN/control" <<EOF
Package: catcursor
Version: $version
Architecture: $arch
Maintainer: Cat Cursor Local Build <catcursor@localhost.invalid>
Section: utils
Priority: optional
Installed-Size: $(du -sk "$usr" | cut -f1)
Depends: $deps, libegl1, libgl1, libwayland-egl1, libwayland-cursor0, libxkbcommon0, python3-gi, gir1.2-gtk-3.0, adwaita-icon-theme (>= 46) | adwaita-icon-theme-full | dmz-cursor-theme
Recommends: libasound2t64 | libasound2, libpulse0
Description: Unofficial Cat Cursor desktop adaptation for private study
 Native desktop companion, EUI-NEO studio, GNOME extension and cursor theme.
 Personal non-commercial learning only. Please support Bitan Paul's original
 Cat Cursor at https://cat-cursor-xi.vercel.app/ . Do not redistribute.
EOF
(cd "$root" && find usr -type f -print0 | sort -z | xargs -0 md5sum > DEBIAN/md5sums)
dpkg-deb --root-owner-group -Zxz --build "$root" "dist/catcursor_${version}_${arch}.deb"
