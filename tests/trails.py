"""Compare old cursor locations with the real Xvfb background, not a canvas snapshot."""
import sys
from pathlib import Path

import gi

gi.require_version('Gdk', '3.0')
from gi.repository import Gdk

# Gdk in Focal works even when Pillow was built without XCB support.
window = Gdk.get_default_root_window()
frame = Gdk.pixbuf_get_from_window(window, 0, 0, 1440, 480).get_pixels()


def region(data, x, y, w, h):
    stride = 1440 * 3
    return b''.join(data[row * stride + x * 3:row * stride + (x + w) * 3] for row in range(y, y + h))


background = Path.home() / 'background.rgb'
if sys.argv[1] == 'background':
    background.write_bytes(frame)
else:
    before = background.read_bytes()
    # The pet must still be visible at the destination, not simply disappear.
    x = 240 if sys.argv[1] == 'pet' else 1220
    area = (x - 100, 140, 200, 200)
    changed = zip(region(frame, *area), region(before, *area))
    assert sum(a != b for a, b in changed) > 2000, 'pet missed pointer'
    if sys.argv[1] == 'cleared':
        old = (0, 0, 600, 480)
        assert region(frame, *old) == region(before, *old), 'stale overlay pixels after pointer sweep'
