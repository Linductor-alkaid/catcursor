import Clutter from 'gi://Clutter';
import Gio from 'gi://Gio';
import GLib from 'gi://GLib';
import Meta from 'gi://Meta';
import Shell from 'gi://Shell';
import St from 'gi://St';
import {Extension} from 'resource:///org/gnome/shell/extensions/extension.js';
import * as Main from 'resource:///org/gnome/shell/ui/main.js';

// There is deliberately no bus API for reading input or choosing a program.
// Only the fixed, locally installed Wayland client gets the anonymous pipes.
const api = `<node><interface name="org.gnome.Shell.Extensions.CatCursor">
    <method name="Launch"><arg type="b" direction="out"/></method>
</interface></node>`;

export default class CatCursor extends Extension {
    enable() {
        // Shell 50 is Wayland-only and no longer exports this predicate.
        if (Meta.is_wayland_compositor && !Meta.is_wayland_compositor()) return;
        this._bus = Gio.DBusExportedObject.wrapJSObject(api, this);
        this._bus.export(Gio.DBus.session, '/org/gnome/Shell/Extensions/CatCursor');
    }

    disable() {
        this._bus?.unexport();
        this._bus = null;
        this._stop();
    }

    Launch() {
        if (Main.sessionMode.isLocked) return false;
        // A second invocation can race the child's GtkApplication registration.
        if (this._process) return true;
        const launcher = new Gio.SubprocessLauncher({flags:
            Gio.SubprocessFlags.STDIN_PIPE | Gio.SubprocessFlags.STDOUT_PIPE});
        launcher.setenv('GDK_BACKEND', 'wayland', true);
        launcher.setenv('CATCURSOR_GNOME', '1', true);
        try {
            const argv = [`${this.path}/app/catcursor`];
            if (Meta.WaylandClient.new_subprocess) { // Mutter 49+
                this._client = Meta.WaylandClient.new_subprocess(global.context, launcher, argv);
                this._process = this._client.get_subprocess();
            } else {
                this._client = Meta.WaylandClient.new(global.context, launcher);
                this._process = this._client.spawnv(global.display, argv);
            }
        } finally {
            launcher.close();
        }
        const child = this._process;
        child.wait_async(null, (proc, result) => {
            proc.wait_finish(result);
            if (this._process === proc) this._stop(false);
        });
        this._queue = [];
        this._writing = false;
        this._last = '';
        this._mode = -1;
        this._expires = 0;
        this._connections = [];
        this._overLayer = false;
        try {
            this._tracker = global.backend.get_cursor_tracker?.() ??
                Meta.CursorTracker.get_for_display(global.display);
            this._seat = Clutter.get_default_backend().get_default_seat();
            this._focus = global.display.focus_window;
            this._connect(global.display, 'notify::focus-window', () => {
                const win = global.display.focus_window;
                if (win === this._window && win) {
                    if (this._focus?.get_compositor_private()) this._focus.focus(global.get_current_time());
                } else if (win) {
                    this._focus = win;
                }
            });
            this._connect(global.display, 'window-created', (_display, win) => this._map(win));
            this._connect(global.window_manager, 'map', (_wm, actor) => this._map(actor.meta_window));
            this._theme = St.ThemeContext.get_for_stage(global.stage);
            this._connect(this._theme, 'notify::scale-factor', () => this._layout());
            this._connect(global.display, 'workareas-changed', () => this._layout());
            this._connect(Main.layoutManager, 'monitors-changed', () => this._layout());
            this._monitor = global.backend.get_core_idle_monitor();
            this._shortcut = global.display.grab_accelerator('<Control><Shift>F8', Meta.KeyBindingFlags.NONE);
            if (this._shortcut) {
                Main.wm.allowKeybinding(Meta.external_binding_name_for_action(this._shortcut), Shell.ActionMode.NORMAL);
                this._connect(global.display, 'accelerator-activated', (_display, action) => {
                    if (action === this._shortcut) this._send('toggle');
                });
            }
            this._layout();
            this._read(child, new Gio.DataInputStream({base_stream: child.get_stdout_pipe()}));
            this._timer = GLib.timeout_add(GLib.PRIORITY_DEFAULT, 16, () => {
                try {
                    this._poll();
                } catch (e) {
                    this._timer = 0;
                    this._stop();
                    console.error(e);
                    return GLib.SOURCE_REMOVE;
                }
                return GLib.SOURCE_CONTINUE;
            });
        } catch (e) {
            this._stop();
            throw e;
        }
        return true;
    }

    _connect(object, signal, callback) {
        this._connections.push([object, object.connect(signal, callback)]);
    }

    _stop(terminate = true) {
        if (!this._process) return;
        const child = this._process;
        this._process = null;
        this._unwatch();
        this._monitor = null;
        this._cursor(false);
        if (this._timer) GLib.Source.remove(this._timer);
        this._timer = 0;
        for (const [object, id] of this._connections) object.disconnect(id);
        if (this._shortcut) {
            Main.wm.allowKeybinding(Meta.external_binding_name_for_action(this._shortcut), Shell.ActionMode.NONE);
            global.display.ungrab_accelerator(this._shortcut);
        }
        this._shortcut = 0;
        this._focus = null;
        if (this._window) this._window.disconnect(this._unmanaged);
        this._window = null;
        this._client = null;
        this._theme = null;
        this._tracker = null;
        this._seat = null;
        if (terminate) child.send_signal(15);
    }

    _map(win) {
        if (this._window || !win || !this._client.owns_window(win) ||
            win.get_title() !== 'Cat Cursor · Desktop') return;
        this._window = win;
        this._unmanaged = win.connect('unmanaged', () => {
            win.disconnect(this._unmanaged);
            this._window = null;
            this._cursor(false);
        });
        // Mutter 49 moved these operations onto Meta.Window. Only apply
        // them after verifying the private client owns this exact window.
        if (this._client.make_dock) {
            this._client.hide_from_window_list(win);
            this._client.make_dock(win);
        } else {
            win.hide_from_window_list();
            win.set_type(Meta.WindowType.DOCK);
        }
        win.stick();
        win.make_above();
        this._layout();
    }

    _layout() {
        const [width, height] = global.display.get_size();
        // Mutter's physical layout uses stage pixels (e.g. 1920x1200 at
        // 200%); fractional scaling uses logical stage coordinates already.
        // Use Shell's UI scale, not the GTK buffer scale (2 at both 150% and 200%).
        const scale = this._theme.scale_factor;
        this._scale = scale;
        const work = global.workspace_manager.get_active_workspace();
        const areas = Main.layoutManager.monitors.flatMap(({index}) => {
            const r = work.get_work_area_for_monitor(index);
            const x = Math.round(r.x / scale), y = Math.round(r.y / scale);
            return [x, y, Math.round((r.x + r.width) / scale) - x,
                Math.round((r.y + r.height) / scale) - y];
        });
        if (!areas.length) return;
        this._window?.move_resize_frame(true, 0, 0, width, height);
        this._last = '';
        this._send(`layout ${Math.ceil(width / scale)} ${Math.ceil(height / scale)} ${areas.join(' ')}`);
    }

    // Bound the queue and use async writes: a stalled renderer must never block Shell.
    _send(line) {
        if (!this._process) return;
        if (this._queue.length >= 64) {
            // Never lose a button release and leave the yarn grabbed on recovery.
            this._queue = ['cancel'];
            this._last = '';
        }
        this._queue.push(line);
        this._flush();
    }

    _flush() {
        if (this._writing || !this._queue.length) return;
        this._writing = true;
        const child = this._process;
        const bytes = new TextEncoder().encode(`${this._queue.join('\n')}\n`);
        this._queue.length = 0;
        child.get_stdin_pipe().write_all_async(bytes, GLib.PRIORITY_DEFAULT, null, (stream, res) => {
            if (this._process !== child) return;
            try {
                stream.write_all_finish(res);
                this._writing = false;
                this._flush();
            } catch {
                this._stop();
            }
        });
    }

    _read(child, stream) {
        stream.read_line_async(GLib.PRIORITY_DEFAULT, null, (source, res) => {
            if (this._process !== child) return;
            try {
                const [line] = source.read_line_finish_utf8(res);
                if (line === null) {
                    this._stop(false);
                    return;
                }
                if (/^mode (-1|[012])$/.test(line)) {
                    this._mode = Number(line.slice(5));
                    this._expires = GLib.get_monotonic_time() + 1000000;
                }
                this._read(child, stream);
            } catch {
                this._stop();
            }
        });
    }

    _active() {
        return this._window && this._mode >= 0 && GLib.get_monotonic_time() < this._expires &&
            Main.actionMode === Shell.ActionMode.NORMAL && !Main.overview.visible && !Main.sessionMode.isLocked;
    }

    _cursor(hide) {
        if (hide && this._tracker.get_pointer_visible()) {
            // Mutter normally removes pointer focus when the cursor disappears
            // (touch input). Keep regular Wayland clients receiving their events.
            if (!this._hidden) this._seat.inhibit_unfocus();
            this._hidden = true;
            if (this._tracker.inhibit_cursor_visibility)
                this._tracker.inhibit_cursor_visibility();
            else
                this._tracker.set_pointer_visible(false);
        } else if (!hide && this._hidden) {
            if (this._tracker.uninhibit_cursor_visibility)
                this._tracker.uninhibit_cursor_visibility();
            else
                this._tracker.set_pointer_visible(true);
            this._seat.uninhibit_unfocus();
            this._hidden = false;
        }
    }

    _move(x, y, ctrl) {
        // Button edges and sampled motion must agree, even at odd stage pixels.
        return `move ${Math.floor(x / this._scale)} ${Math.floor(y / this._scale)} ${ctrl ? 1 : 0}`;
    }

    _poll() {
        if (!this._active()) {
            this._unwatch();
            this._cursor(false);
            if (this._last) this._send('cancel');
            this._last = '';
            return;
        }
        if (!this._watchId) this._watch();
        const [x, y, mask] = global.get_pointer();
        const stage = global.stage;
        const target = stage.get_actor_at_pos(Clutter.PickMode.REACTIVE, x, y);
        const current = stage.get_device_actor?.(this._seat.get_pointer(), null);
        const layer = this._window.get_compositor_private();
        // Mutter can cache the underlying surface across a wl_region change.
        // Ask it to re-pick only on a mismatch involving our own input shape.
        // 49+ no longer exposes the device actor. Re-pick on crossing our
        // input region instead, including when the ball moves under a still mouse.
        const overLayer = !!(layer && target && layer.contains(target));
        if (layer && (stage.get_device_actor ?
            current && target && current !== target && (layer.contains(current) || overLayer) :
            overLayer !== this._overLayer))
            layer.queue_relayout();
        this._overLayer = overLayer;

        let actor = target;
        while (actor && !actor.meta_window) actor = actor.get_parent();
        const desktop = actor?.meta_window.get_window_type() === Meta.WindowType.DESKTOP ||
            (!actor && y >= Main.panel.height);
        const ctrl = mask & Clutter.ModifierType.CONTROL_MASK;
        const line = `${this._move(x, y, ctrl)} ${desktop ? 1 : 0}`;
        if (line !== this._last) this._send(line);
        this._last = line;
        const [hx, hy] = this._tracker.get_hot();
        // Hotspots are sprite pixels, not stage units. A normal 48px arrow
        // can have a 6px offset that represents only 3 logical pixels.
        const arrow = Math.max(hx, hy) * this._tracker.get_scale() <= 5 * this._scale;
        this._cursor(this._mode > 0 && target && !Main.panel.contains(target) && arrow);
    }

    // On Mutter 46 a Wayland client can consume an event before the stage's
    // captured-event signal. The one-shot activity notification runs during
    // dispatch, so even press/release in a single frame and scroll are visible.
    // Only inspect pointer button/scroll data, never key codes or text.
    _watch() {
        this._watchId = this._monitor.add_user_active_watch(() => {
            this._watchId = 0;
            if (!this._active()) return;
            const event = Clutter.get_current_event();
            const type = event?.type();
            if (type === Clutter.EventType.BUTTON_PRESS || type === Clutter.EventType.BUTTON_RELEASE ||
                type === Clutter.EventType.SCROLL) this._event(event, type);
            this._watch();
        });
    }

    _unwatch() {
        if (this._watchId) this._monitor.remove_watch(this._watchId);
        this._watchId = 0;
    }

    _event(event, type) {
        const [x, y] = event.get_coords();
        const ctrl = event.get_state() & Clutter.ModifierType.CONTROL_MASK;
        this._last = this._move(x, y, ctrl);
        this._send(this._last);
        if (type === Clutter.EventType.SCROLL) {
            const dir = event.get_scroll_direction();
            const [dx, dy] = dir === Clutter.ScrollDirection.SMOOTH ? event.get_scroll_delta() :
                [[0, -1], [0, 1], [-1, 0], [1, 0]][dir] ?? [0, 0];
            if (dx || dy) this._send(`wheel ${Math.round(100 * dx)} ${Math.round(100 * dy)}`);
        } else {
            const button = event.get_button();
            if (button >= 1 && button <= 3)
                this._send(`button ${button} ${type === Clutter.EventType.BUTTON_PRESS ? 1 : 0}`);
        }
    }
}
