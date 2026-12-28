"""Native GTK input target and visual assertions for the nested GNOME test."""
import os
import sys


def target():
    import gi
    gi.require_version('Gtk', '3.0')
    gi.require_version('Gdk', '3.0')
    from gi.repository import Gdk, Gtk

    win = Gtk.Window(title='Wayland  ·  GTK 3')
    win.set_default_size(660, 460)
    box = Gtk.DrawingArea()
    box.add_events(Gdk.EventMask.BUTTON_PRESS_MASK | Gdk.EventMask.BUTTON_RELEASE_MASK)
    for signal in ('button-press-event', 'button-release-event'):
        box.connect(signal, lambda _, event, name=signal: print(name, flush=True) or True)
    win.connect('key-press-event', lambda _, event: event.keyval == Gdk.KEY_a and
                print('focused', flush=True))
    win.add(box)
    win.show_all()
    Gtk.main()


def check(name):
    from PIL import ImageGrab
    image = ImageGrab.grab(xdisplay=os.environ['DISPLAY']).crop((0, 0, 800, 600))
    image.save(f'test-output/wayland/{name}.png')

    def pixels(x, y, predicate):
        crop = image.crop((x - 90, y - 80, x + 90, y + 80))
        return sum(predicate(*pixel) for pixel in crop.getdata())

    def gold(r, g, b):
        return r > 140 and 70 < g < 220 and b < 80

    def black(r, g, b):
        return max(r, g, b) < 35

    if name == 'theme':
        cursor = image.crop((318, 297, 344, 324))
        assert sum(black(*rgb) for rgb in cursor.getdata()) > 120, 'no cat-shaped GTK cursor'
    elif name == 'recall':
        assert pixels(400, 316, gold) > 500, 'ball did not return to the work area center'
    elif name == 'drag':
        assert pixels(600, 290, gold) > 350 and pixels(400, 316, gold) < 200, 'ball did not move'
    elif name == 'scroll':
        assert image.getpixel((19, 104)) == (255, 0, 255), 'missing click/scroll sequence'
    elif name == 'stalled':
        # The last frame remains on screen, so compare just the cursor region.
        from PIL import Image, ImageChops
        before = Image.open('test-output/wayland/scroll.png')
        delta = ImageChops.difference(before, image).crop((234, 219, 255, 246))
        assert sum(max(rgb) > 80 for rgb in delta.getdata()) > 12, 'cursor not restored on stall'
    elif name == 'resume':
        assert pixels(570, 410, black) > 800, 'pet did not follow the pointer'
    elif name in ('paused', 'exited', 'disabled'):
        assert pixels(400, 316, gold) < 200, 'overlay still visible'
        assert 8 < pixels(235, 220, black) < 350, 'system pointer not restored'


if __name__ == '__main__':
    if sys.argv[1] == 'target':
        target()
    else:
        check(sys.argv[1])
