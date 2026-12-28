#!/bin/sh
# All synthetic events go to a private nested or headless compositor.
set -eu
cd "$(dirname "$0")/.."
case "$(gnome-shell --version)" in
    *' 46.'*) headless=no ;;
    *' 50.'*) headless=yes ;;
    *) echo 'Requires GNOME Shell 46 or 50'; exit 1 ;;
esac
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
export HOME="$tmp" XDG_RUNTIME_DIR="$tmp" XDG_DATA_HOME="$tmp/data" XDG_CONFIG_HOME="$tmp/config"
export XDG_CACHE_HOME="$tmp/cache" XDG_STATE_HOME="$tmp/state" XDG_SESSION_TYPE=wayland
export XDG_CURRENT_DESKTOP=GNOME GNOME_SHELL_SESSION_MODE=user GSETTINGS_BACKEND=keyfile
export GDK_SCALE=1 LIBGL_ALWAYS_SOFTWARE=1 MESA_SHADER_CACHE_DISABLE=true NO_AT_BRIDGE=1 LC_ALL=C.UTF-8
unset DISPLAY WAYLAND_DISPLAY WAYLAND_SOCKET DBUS_SESSION_BUS_ADDRESS GDK_BACKEND XDG_SESSION_ID SESSION_MANAGER
mkdir -p "$tmp/config/catcursor" test-output/wayland
printf 'black\n0\n1\n100\n1\n' > "$tmp/config/catcursor/settings.txt"
if [ "$#" -eq 1 ]; then
    dpkg-deb -x "$1" "$tmp/root"
    export XDG_DATA_DIRS="$tmp/root/usr/share:/usr/local/share:/usr/share"
    export XCURSOR_PATH="$tmp/root/usr/share/icons:/usr/share/icons"
    client="$tmp/root/usr/lib/catcursor"
    app="$tmp/root/usr/bin/catcursor"
    gsettings set org.gnome.shell enabled-extensions "[]"
else
    ./gnome/install.sh
    client="$XDG_DATA_HOME/gnome-shell/extensions/catcursor@local/app"
    app=./dist/catcursor
    gsettings set org.gnome.shell enabled-extensions "['catcursor@local']"
fi
export client app
gsettings set org.gnome.shell welcome-dialog-last-shown-version '99.0'
gsettings set org.gnome.desktop.interface enable-animations false
if [ "$headless" = yes ]; then
    # Mutter 50 removed --nested. Use a virtual monitor and a test-only
    # extension to dismiss the overview and move a virtual pointer instead.
    helper="$XDG_DATA_HOME/gnome-shell/extensions/probe@local"
    mkdir -p "$helper"
    echo '{"uuid":"probe@local","name":"Probe","description":"Headless test","shell-version":["50"]}' >"$helper/metadata.json"
    cp tests/probe.js "$helper/extension.js"
    gsettings set org.gnome.shell enabled-extensions "['probe@local','catcursor@local']"
    dbus-run-session --config-file=tests/bus.conf -- sh -eu <<'HEADLESS'
export DBUS_SYSTEM_BUS_ADDRESS=$DBUS_SESSION_BUS_ADDRESS
log=test-output/wayland/shell.log
gnome-shell --headless --no-x11 --virtual-monitor 1024x768 --wayland-display=cat-test >"$log" 2>&1 &
shell=$!
trap 'kill "$shell" 2>/dev/null || true; wait "$shell" || true' EXIT
export WAYLAND_DISPLAY=cat-test GDK_BACKEND=wayland
sleep 4
kill -0 "$shell"
/usr/bin/python3 tests/wayland.py target >"$HOME/events" &
target=$!
sleep 1
timeout 15 "$app"
for i in $(seq 1 50); do
    if "$app" --active && grep -q 'probe: hidden' "$log"; then break; fi
    sleep .2
done
"$app" --active
grep -q 'probe: hidden' "$log"
"$app" --recall
sleep .5
touch "$HOME/drag"
sleep 3
grep -q 'probe: dragged' "$log"
test "$(grep -c '^button-press-event$' "$HOME/events")" = 1
test "$(grep -c '^button-release-event$' "$HOME/events")" = 1
"$app" --toggle
sleep .5
code=0
"$app" --active || code=$?
test "$code" = 2
grep -q 'probe: restored' "$log"
"$app" --toggle
sleep 1
"$app" --active
"$app" --exit
sleep .5
test "$(grep -c 'probe: restored' "$log")" -ge 2
if grep -E 'JS ERROR|Gjs-CRITICAL|Gtk-CRITICAL|Clutter-CRITICAL|mutter-CRITICAL' "$log"; then exit 1; fi
kill "$target"
echo 'GNOME 50 headless: launch, cursor visibility, clicks, drag, pause, resume and exit passed'
HEADLESS
    exit
fi
# Optional real Mutter layouts. The nested X11 host forwards stage coordinates;
# leave GDK_SCALE unset so GTK discovers its own Wayland buffer scale.
case "${CATCURSOR_TEST_SCALE:-1}" in
    1) ;;
    2|1.5)
        unset GDK_SCALE
        export MUTTER_DEBUG_DUMMY_MODE_SPECS=1920x1200
        export MUTTER_DEBUG_DUMMY_MONITOR_SCALES=$CATCURSOR_TEST_SCALE
        if [ "$CATCURSOR_TEST_SCALE" = 1.5 ]; then
            gsettings set org.gnome.mutter experimental-features "['scale-monitor-framebuffer']"
        fi
        gsettings set org.gnome.shell enabled-extensions "['catcursor@local']"
        printf 'black\n0\n1\n100\n2\n' > "$tmp/config/catcursor/settings.txt"
        ;;
    *) echo 'Use CATCURSOR_TEST_SCALE=1, 1.5 or 2'; exit 1 ;;
esac
# Only instrument the private test copy. Mark the frame when a fast click and
# scroll have reached the real WebKit controller, not just the Shell observer.
cat >>"$client/web/app.js" <<'JS'
; if (Host.desktop) {
    const receive = Host.receive;
    const events = ['down 235 220 0 1 0', 'up 235 220 0 0 0', 'wheel 0 -100'];
    Host.receive = message => {
        receive(message);
        if (message !== events[0]) return;
        events.shift();
        if (!events.length) {
            const dot = document.createElement('span');
            dot.style.cssText = 'position:fixed;left:15px;top:100px;width:8px;height:8px;background:#f0f;z-index:99999';
            document.documentElement.append(dot);
        }
    };
}
JS
# Do not activate desktop/session services belonging to the real user.
dbus-run-session --config-file=tests/bus.conf -- xvfb-run -a -s '-screen 0 2048x1280x24' sh -eu <<'TEST'
export DBUS_SYSTEM_BUS_ADDRESS=$DBUS_SESSION_BUS_ADDRESS
log=test-output/wayland/shell.log
gnome-shell --sm-disable --wayland --nested --no-x11 --wayland-display=cat-test >"$log" 2>&1 &
shell=$!
cleanup() {
    if [ -n "${stalled:-}" ]; then kill -CONT "$stalled" 2>/dev/null || true; fi
    kill "$shell" 2>/dev/null || true
    wait "$shell" || true
}
trap cleanup EXIT
export WAYLAND_DISPLAY=cat-test GDK_BACKEND=wayland
status() {
    for i in $(seq 1 50); do
        code=0
        "$app" --active || code=$?
        if [ "$code" = "$1" ]; then return; fi
        sleep .2
    done
    echo "Expected status $1, got $code; see $log" >&2
    exit 1
}
shot() { /usr/bin/python3 tests/wayland.py "$1"; }
sleep 4
kill -0 "$shell"
xdotool mousemove 320 300 key Escape
sleep .5
if [ "${CATCURSOR_TEST_SCALE:-1}" != 1 ]; then
    timeout 10 "$app"
    status 0
    # Both layouts use 2x GTK buffers. Only the 200% session uses physical
    # stage coordinates. Check the far corner, then drag from the work area center.
    if [ "$CATCURSOR_TEST_SCALE" = 2 ]; then
        x=1570 y=960 center=960 floor=632
    else
        x=1060 y=640 center=640 floor=416
    fi
    export x y center floor
    xdotool mousemove "$x" "$y" sleep .7
    "$app" --recall
    sleep .6
    shot scaled
    xdotool mousemove "$center" "$floor" sleep .3 mousedown 1 sleep .4
    for dx in $(seq 20 20 300); do xdotool mousemove $((center+dx)) "$floor"; sleep .05; done
    sleep .5
    shot scaled-drag
    xdotool mouseup 1
    "$app" --exit
    status 1
    echo "GNOME 46 scale $CATCURSOR_TEST_SCALE: pointer, recall and drag passed"
    exit
fi
/usr/bin/python3 tests/wayland.py target >"$HOME/events" &
target=$!
sleep 1
if [ "$app" != ./dist/catcursor ]; then
    # Only the private Shell knows this test extension. Confirm the first-run
    # dialog by keyboard, then check that the launcher restored the old theme.
    gsettings set org.gnome.shell disable-user-extensions true
    timeout 10 "$app" &
    first=$!
    sleep 1.5
    xdotool key Tab Tab Return
    wait "$first"
    test "$(gsettings get org.gnome.shell disable-user-extensions)" = true
    gsettings set org.gnome.shell disable-user-extensions false
    test "$(gsettings get org.gnome.desktop.interface cursor-theme)" = "'CatCursor'"
    sleep .5
    xdotool mousemove 30 180 sleep .2 mousemove 320 300 sleep .35
    shot theme
    timeout 15 "$app" &
    launcher=$!
    sleep 1.5
    xdotool key Tab Return
    wait "$launcher"
    test "$(gsettings get org.gnome.desktop.interface cursor-theme)" != "'CatCursor'"
else
    timeout 8 "$app"
fi
gdbus introspect --session -d org.gnome.Shell -o /org/gnome/Shell/Extensions/CatCursor | grep -F Launch
status 0
# Let the compositor finish returning focus from the consent dialog.
sleep .4
xdotool mousemove 470 360 key a
sleep .8
grep -q '^focused$' "$HOME/events"
"$app" --recall
sleep .4
shot recall
xdotool mousemove 400 316 sleep .3 mousedown 1 sleep .4
for x in $(seq 420 20 600); do xdotool mousemove "$x" 290; sleep .05; done
sleep .5
shot drag
xdotool mouseup 1
sleep .3
test "$(wc -l <"$HOME/events")" = 1
"$app" --recall
sleep .4
xdotool mousemove 400 316 keydown ctrl sleep .25 click 1 keyup ctrl
xdotool mousemove 235 220 sleep .15 click 1 sleep .3 click 4
sleep .3
shot scroll
# Simulate an unresponsive client. Never signal a PID outside this temp install.
pid=$(gdbus call --session -d org.freedesktop.DBus -o /org/freedesktop/DBus \
    -m org.freedesktop.DBus.GetConnectionUnixProcessID io.github.catcursor.Desktop | sed -n 's/^(uint32 \([0-9]*\),)$/\1/p')
test "$(readlink "/proc/$pid/exe")" = "$client/catcursor"
stalled=$pid
kill -STOP "$pid"
sleep 1.4
shot stalled
kill -CONT "$pid"
unset stalled
sleep .6
test "$(grep -c '^button-press-event$' "$HOME/events")" = 2
test "$(grep -c '^button-release-event$' "$HOME/events")" = 2
xdotool key ctrl+shift+F8
status 2
sleep .4
shot paused
"$app" --toggle
status 0
xdotool mousemove 570 410 key a
sleep .8
shot resume
test "$(grep -c '^focused$' "$HOME/events")" = 2
"$app" --play
# Mutter may present a new window behind the focused app. Select the visible
# left edge of the viewer, not the overlay or the underlying GTK test window.
sleep 1.5
xdotool mousemove 44 300 click 1
status 2
xdotool key alt+F4
status 0
xdotool mousemove 235 220
sleep .5
"$app" --exit
status 1
sleep .5
shot exited
timeout 8 "$app"
status 0
"$app" --recall
sleep .5
gsettings set org.gnome.shell enabled-extensions "[]"
status 1
sleep .5
shot disabled
# The native binary retains its standalone viewer fallback.
app="$client/catcursor"
timeout 15 "$app" 2>"$HOME/standalone.log" &
viewer=$!
sleep 2
grep -Fq 'Opening Playground' "$HOME/standalone.log"
status 1
"$app" --sheet
"$app" --bones
"$app" --exit
wait "$viewer"
kill "$target"
if grep -E 'JS ERROR|Gjs-CRITICAL|Gtk-CRITICAL|Clutter-CRITICAL|mutter-CRITICAL' "$log"; then exit 1; fi
echo 'GNOME Wayland: follow, drag, Ctrl bypass, clicks, scroll, focus, hotkey, viewer, watchdog, cleanup and fallback passed'
TEST
