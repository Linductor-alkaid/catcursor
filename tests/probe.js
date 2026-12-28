// Only loaded in the isolated GNOME 50 test session, never installed.
import Clutter from 'gi://Clutter';
import GLib from 'gi://GLib';
import {Extension} from 'resource:///org/gnome/shell/extensions/extension.js';
import * as Main from 'resource:///org/gnome/shell/ui/main.js';

export default class Probe extends Extension {
    enable() {
        const seat = Clutter.get_default_backend().get_default_seat();
        const pointer = seat.create_virtual_device(Clutter.InputDeviceType.POINTER_DEVICE);
        const tracker = global.backend.get_cursor_tracker();
        const move = (x, y) => pointer.notify_absolute_motion(GLib.get_monotonic_time(), x, y);
        const button = state => pointer.notify_button(GLib.get_monotonic_time(), 1, state);
        const press = () => button(Clutter.ButtonState.PRESSED);
        const release = () => button(Clutter.ButtonState.RELEASED);
        const hit = x => {
            let actor = global.stage.get_actor_at_pos(Clutter.PickMode.REACTIVE, x, 400);
            while (actor && !actor.meta_window) actor = actor.get_parent();
            return actor?.meta_window.get_title() === 'Cat Cursor · Desktop';
        };
        // Click through to GTK, drag the ball, and check the new input region.
        const steps = [press, release, () => move(512, 400), press,
            ...[530, 550, 570, 590, 610, 630].map(x => () => move(x, 400)),
            () => {}, release, () => move(340, 300), () => {
                if (!hit(512) && hit(630)) console.log('probe: dragged');
            }];
        let visible = true;
        let x = 340;
        this._timer = GLib.timeout_add(GLib.PRIORITY_DEFAULT, 150, () => {
            if (Main.overview.visible) Main.overview.hide();
            if (steps.length && GLib.file_test(`${GLib.get_home_dir()}/drag`, GLib.FileTest.EXISTS)) {
                steps.shift()();
            } else {
                x = x === 340 ? 360 : 340;
                move(x, 300);
            }
            if (visible !== tracker.get_pointer_visible()) {
                visible = !visible;
                console.log(`probe: ${visible ? 'restored' : 'hidden'}`);
            }
            return GLib.SOURCE_CONTINUE;
        });
    }

    disable() {
        GLib.Source.remove(this._timer);
    }
}
