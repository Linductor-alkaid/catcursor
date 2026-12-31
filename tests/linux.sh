#!/bin/sh
# Run against a private display, bus and config: never move the user's mouse.
set -eu
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
export app="${1:-./dist/catcursor}"
export HOME="$tmp" XDG_DATA_HOME="$tmp/data" XDG_CACHE_HOME="$tmp/cache"
export XDG_STATE_HOME="$tmp/state"
export XDG_RUNTIME_DIR="$tmp" XDG_CONFIG_HOME="$tmp" XDG_SESSION_TYPE=x11 GDK_BACKEND=x11
export GDK_SCALE=${CATCURSOR_TEST_SCALE:-1} LIBGL_ALWAYS_SOFTWARE=1 MESA_SHADER_CACHE_DISABLE=true NO_AT_BRIDGE=1
unset WAYLAND_DISPLAY WAYLAND_SOCKET DBUS_SESSION_BUS_ADDRESS SESSION_MANAGER
mkdir -p "$tmp/catcursor"
printf 'black\n0\n1\n100\n1\n' >"$tmp/catcursor/settings.txt"
dbus-run-session --config-file=tests/bus.conf -- xvfb-run -a -s '-screen 0 1440x900x24' sh -eu <<'TEST'
xcompmgr -n &
compositor=$!
trap 'kill "$compositor" 2>/dev/null || true' EXIT
sleep 0.5
if [ "$app" = ./dist/catcursor ]; then "$app" --test; fi
GDK_SCALE=1 /usr/bin/python3 tests/trails.py background
"$app" &
pid=$!
trap 'kill "$pid" "$compositor" 2>/dev/null || true' EXIT
sleep .4
for i in $(seq 1 60); do
    if "$app" --active; then break; fi
    sleep .2
done
"$app" --active
check_engine() {
    grep -Fq '/libcatcursor_engine.so' "/proc/$1/maps"
    if grep -Eiq 'lib(webkit|javascriptcore|quickjs|cef|Qt[56]WebEngine)' "/proc/$1/maps"; then
        echo "Unexpected browser or script runtime in process $1" >&2
        exit 1
    fi
}
check_engine "$pid"
# Normal tracking must not start Studio.
if pgrep -P "$pid" -x CatCursorStudio; then
    echo 'Unexpected Studio in desktop mode' >&2
    exit 1
fi
# In bare Xvfb, xdotool distinguishes the input-shaped popup from the root.
window() { xdotool getmouselocation --shell | sed -n 's/^WINDOW=//p'; }
xdotool mousemove 240 240
sleep .6
GDK_SCALE=1 /usr/bin/python3 tests/trails.py pet
# Sweep away from the initial work area without touching the ball.
for x in $(seq 260 40 1220); do xdotool mousemove "$x" 240; sleep .012; done
sleep .6
GDK_SCALE=1 /usr/bin/python3 tests/trails.py cleared
background=$(window)
"$app" --recall
sleep .4
xdotool mousemove 720 450
sleep .2
yarn=$(window)
test "$yarn" != "$background"
xdotool keydown ctrl
sleep .2
test "$(window)" = "$background"
xdotool keyup ctrl
sleep .2
xdotool mousedown 1
sleep .4
xdotool mousemove 870 420
sleep .5
xdotool mouseup 1
sleep .3
test "$(window)" = "$yarn"
xdotool mousemove 720 450
test "$(window)" = "$background"
# Xvfb's F8 keycode. Some xdotool/XKB combinations add an unwanted Alt
# modifier when resolving the symbolic name F8 (XF86Switch_VT_8).
xdotool key ctrl+shift+74
sleep .3
status=0
"$app" --active || status=$?
test "$status" = 2
"$app" --toggle
sleep 1
"$app" --active
# Exercise the second host with the target distro's OpenGL stack. Merely
# resolving its shared library with ldd does not check window creation.
"$app" --sheet
timeout 15 xdotool search --sync --onlyvisible --name '^Cat Cursor Studio$' >/dev/null
studio=$(pgrep -P "$pid" -x CatCursorStudio)
check_engine "$studio"
"$app" --workshop
"$app" --bones
"$app" --play
"$app" --exit
wait "$pid"
echo 'X11 trail check, input, drag, Ctrl bypass, hotkey, IPC and Studio launch passed'
TEST
