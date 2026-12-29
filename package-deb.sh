#!/bin/sh
# Build on the target Ubuntu release. No root privileges or session changes.
set -eu
cd "$(dirname "$0")"
umask 022
./build.sh
. /etc/os-release
version="0.3.4-1+${ID}${VERSION_ID}"
arch=$(dpkg --print-architecture)
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
root=$tmp/debian/catcursor
usr=$root/usr
app=$usr/lib/catcursor
ext=$usr/share/gnome-shell/extensions/catcursor@local
doc=$usr/share/doc/catcursor
id=io.github.catcursor.Desktop
mkdir -p "$root/DEBIAN" "$app/web" "$ext" "$doc/web"
install -Dm755 packaging/launcher.py "$usr/bin/catcursor"
install -m755 dist/catcursor "$app/"
strip --strip-unneeded "$app/catcursor"
# Whitelist assets: stale files in a developer's dist/ must not ship.
for asset in app.js cat.png desktop.css figtree-latin-ext.woff2 figtree-latin.woff2 figtree.css host.js index.html; do
    install -m644 "dist/web/$asset" "$app/web/"
done
install -m644 gnome/metadata.json gnome/extension.js "$ext/"
ln -s ../../../../lib/catcursor "$ext/app"
desktop-file-validate "packaging/$id.desktop"
install -Dm644 "packaging/$id.desktop" "$usr/share/applications/$id.desktop"
install -Dm644 dist/web/cat.png "$usr/share/icons/hicolor/256x256/apps/$id.png"
/usr/bin/python3 packaging/cursor.py "$usr/share/icons/CatCursor"
install -m644 LICENSE "$doc/copyright"
install -m644 LICENSE README.md "$doc/"
install -m644 web/OFL.txt "$doc/web/"
cp -R docs "$doc/"
cat >"$tmp/debian/control" <<'EOF'
Source: catcursor
Section: utils
Priority: optional
Maintainer: Cat Cursor Local Build <catcursor@localhost.invalid>

Package: catcursor
Architecture: any
EOF
deps=$(cd "$tmp" && dpkg-shlibdeps -O debian/catcursor/usr/lib/catcursor/catcursor)
case "$deps" in shlibs:Depends=?*) deps=${deps#shlibs:Depends=} ;; *) exit 1 ;; esac
cat >"$root/DEBIAN/control" <<EOF
Package: catcursor
Version: $version
Architecture: $arch
Maintainer: Cat Cursor Local Build <catcursor@localhost.invalid>
Section: utils
Priority: optional
Installed-Size: $(du -sk "$usr" | cut -f1)
Depends: $deps, python3-gi, gir1.2-gtk-3.0, adwaita-icon-theme (>= 46) | adwaita-icon-theme-full | dmz-cursor-theme
Recommends: gstreamer1.0-plugins-good, gstreamer1.0-pulseaudio
Description: Unofficial Cat Cursor desktop adaptation for private study
 X11 desktop companion, GNOME Wayland extension and animated cursor theme.
 Personal non-commercial learning only. Please support Bitan Paul's original
 Cat Cursor at https://cat-cursor-xi.vercel.app/ . Do not redistribute.
EOF
(cd "$root" && find usr -type f -print0 | sort -z | xargs -0 md5sum > DEBIAN/md5sums)
dpkg-deb --root-owner-group -Zxz --build "$root" "dist/catcursor_${version}_${arch}.deb"
