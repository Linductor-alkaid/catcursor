#!/bin/sh
set -eu
cd "$(dirname "$0")"
webkit=webkit2gtk-4.1
pkg-config --exists "$webkit" || webkit=webkit2gtk-4.0
packages="gtk+-3.0 $webkit ayatana-appindicator3-0.1 xi xfixes x11 libpulse-mainloop-glib"
pkg-config --print-errors --exists $packages
node tools/prepare.cjs
# Build locally: Focal and Noble use different WebKitGTK / libsoup ABIs.
${CXX:-g++} -std=c++17 -O2 -Wall -Wextra -pthread src/linux/*.cpp \
    $(pkg-config --cflags --libs $packages) -o dist/catcursor
cp README.md LICENSE dist/
cp -R docs dist/
echo 'Built dist/catcursor'
