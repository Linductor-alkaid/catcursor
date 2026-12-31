#!/usr/bin/env python3
"""Prepare the archived JS engine with just the current raster optimizations."""
import argparse
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[1]
BASE = 'f1c873c43ec9fd3e1f89e53c9fd43f27a7f1a60d'
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--layout-only', action='store_true', help='only match the replay driver Settings layout')
parser.add_argument('destination', type=Path, help='new directory for the control build')
args = parser.parse_args()
output = args.destination.resolve()
output.mkdir(parents=True, exist_ok=False)
# Export a fixed revision, not a checkout that could contain local changes.
archive = subprocess.check_output(['git', 'archive', '--format=tar', BASE], cwd=ROOT)
subprocess.run(['tar', '-xf', '-', '-C', output], input=archive, check=True)


def replace(path, old, new):
    file = output / path
    text = file.read_text()
    if text.count(old) != 1:
        raise RuntimeError(f'expected one occurrence of {old!r} in {path}')
    file.write_text(text.replace(old, new))


native = Path('src/native')
# Keep the replay driver's Settings layout identical in the archived engine.
replace(native / 'engine.h', '    void load();',
        '    std::shared_ptr<const void> pack;\n    void load();')
if args.layout_only:
    raise SystemExit(0)
for name in ('field.cpp', 'shadow.cpp', 'rim.cpp'):
    source = (ROOT / native / name).read_text()
    (output / native / name).write_text(source.replace('xy[i]', '$q[i]'))
replace('CMakeLists.txt', '# Embed the two headless scripts',
        'target_compile_definitions(plutovg PRIVATE PVG_FT_MINIMUM_POOL_SIZE=65536)\n'
        '# Embed the two headless scripts')
replace(native / 'geometry.h', '    std::vector<Part> IA;', '''    std::vector<Part> IA;
    struct ShadowPiece { int a,b; double center; };
    std::vector<ShadowPiece> shadowPieces;''')
replace(native / 'geometry.h', '    int32_t* tq;', '''    int32_t* tq;
    struct EdgeSpan { int first,last; };
    std::vector<EdgeSpan> edgeRows;''')

# Keep the original JS layer scheduler. Give it the same one-pass silhouette
# fill and clip as layers.cpp, without porting any of the character drawing.
canvas = native / 'canvas.cpp'
replace(canvas, 'Fill, Stroke, Clip,', 'Fill, Stroke, Clip, ClipFill,')
replace(canvas, '        case Clip:', '''        case ClipFill:
            plutovg_canvas_clip_preserve(g);
            plutovg_canvas_set_color(g, &colors.back().fill);
            plutovg_canvas_paint(g);
            break;
        case Clip:''')
replace(canvas, '        method("clip", 0, draw<Clip>);', '''        method("clip", 0, draw<Clip>);
        method("clipFill", 0, draw<ClipFill>);''')
rig = native / 'rig.js'
replace(rig, '''        o.fill();
        if (Eq.paint) {
          o.save();
          o.clip();''', '''        if (!Eq.paint && !gq.stripe) o.fill();
        if (Eq.paint) {
          o.save();
          o.clipFill();''')
replace(rig, '          o.clip();\n          nV(o, pose',
        '          if (Eq.paint) o.clip(); else o.clipFill();\n          nV(o, pose')
