"""Build an animated Xcursor theme from the same icon as the tray."""
import subprocess
import sys
import tempfile
from pathlib import Path

from PIL import Image, ImageDraw


def build(theme):
    cursors = theme / 'cursors'
    cursors.mkdir(parents=True)
    (theme / 'index.theme').write_text(
        '[Icon Theme]\nName=Cat Cursor\nComment=Unofficial study · Support Bitan Paul\n'
        'Inherits=Adwaita,breeze_cursors,DMZ-White\n', encoding='utf-8')
    icon = Image.open('dist/assets/cat.png').convert('RGBA')
    assert icon.size == (256, 256)
    # The left ear is the hotspot. Keep its position fixed during the blink.
    blink = icon.copy()
    draw = ImageDraw.Draw(blink)
    for x in (78, 144):
        draw.rectangle((x - 26, 113, x + 26, 182), fill='black')
        draw.arc((x - 20, 135, x + 20, 158), 10, 170, fill='#efb631', width=8)
    with tempfile.TemporaryDirectory() as work:
        config = []
        for size in (16, 24, 32, 36, 48, 64, 72, 96, 128):
            for frame, delay in ((icon, 2600), (blink, 135)):
                name = f'{size}-{delay}.png'
                frame.resize((size, size), getattr(Image, 'Resampling', Image).LANCZOS).save(Path(work) / name)
                config.append(f'{size} {round(size*0.045)} {round(size*0.085)} {name} {delay}\n')
        subprocess.run(['xcursorgen', '-', str((cursors / 'default').resolve())],
                       cwd=work, input=''.join(config), text=True, check=True)
    for alias in ('left_ptr', 'arrow', 'top_left_arrow'):
        (cursors / alias).symlink_to('default')


if __name__ == '__main__':
    build(Path(sys.argv[1]))
