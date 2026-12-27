#!/bin/sh
# All synthetic events go to Xvfb, which hosts a Wayland-only nested compositor.
set -eu
cd "$(dirname "$0")/.."
gnome-shell --version | grep -q ' 46\.' || { echo 'Requires GNOME Shell 46'; exit 1; }
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
export HOME="$tmp" XDG_RUNTIME_DIR="$tmp" XDG_DATA_HOME="$tmp/data" XDG_CONFIG_HOME="$tmp/config"
export XDG_CACHE_HOME="$tmp/cache" XDG_STATE_HOME="$tmp/state" XDG_SESSION_TYPE=wayland
export XDG_CURRENT_DESKTOP=GNOME GNOME_SHELL_SESSION_MODE=user GSETTINGS_BACKEND=keyfile
export GDK_SCALE=1 LIBGL_ALWAYS_SOFTWARE=1 NO_AT_BRIDGE=1 LC_ALL=C.UTF-8
unset WAYLAND_DISPLAY WAYLAND_SOCKET DBUS_SESSION_BUS_ADDRESS GDK_BACKEND XDG_SESSION_ID SESSION_MANAGER
mkdir -p "$tmp/config/catcursor" test-output/wayland
printf 'black\n0\n1\n100\n1\n' > "$tmp/config/catcursor/settings.txt"
./gnome/install.sh
client="$XDG_DATA_HOME/gnome-shell/extensions/catcursor@local/app"
export client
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
gsettings set org.gnome.shell enabled-extensions "['catcursor@local']"
gsettings set org.gnome.shell welcome-dialog-last-shown-version '99.0'
gsettings set org.gnome.desktop.interface enable-animations false
# Do not activate desktop/session services belonging to the real user.
cat >"$tmp/bus.conf" <<'BUS'
<busconfig><type>session</type><listen>unix:tmpdir=/tmp</listen><policy context="default">
<allow send_destination="*"/><allow receive_sender="*"/><allow own="*"/></policy></busconfig>
BUS
dbus-run-session --config-file="$tmp/bus.conf" -- xvfb-run -a -s '-screen 0 1440x920x24' sh -eu <<'TEST'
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
app=./dist/catcursor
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
gdbus introspect --session -d org.gnome.Shell -o /org/gnome/Shell/Extensions/CatCursor | grep -F Launch
xdotool mousemove 320 300 key Escape
sleep .5
/usr/bin/python3 tests/wayland.py target >"$HOME/events" &
target=$!
sleep 1
timeout 8 "$app"
status 0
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
# With no extension the same launcher must stay in ordinary viewer mode.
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
