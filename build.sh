#!/bin/sh
set -eu
cd "$(dirname "$0")"
build=.cache/native-linux
cmake -S . -B "$build" -DCMAKE_BUILD_TYPE=Release -DEUI_NEO_DIR:PATH="${EUI_NEO_DIR:-}"
cmake --build "$build" --parallel "${JOBS:-4}"
cmake --install "$build" --prefix "$PWD/dist" >.cache/install.log
(cd "$build" && ctest --output-on-failure)
echo 'Built dist/catcursor, dist/CatCursorStudio and dist/libcatcursor_engine.so'
