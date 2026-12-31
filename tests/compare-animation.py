#!/usr/bin/env python3
"""Stream identical inputs through two Linux engine builds, then time them separately."""
import argparse
import os
from contextlib import ExitStack
from pathlib import Path
from statistics import median
import subprocess

ROOT = Path(__file__).resolve().parents[1]
LIB = 'libcatcursor_engine.so'
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('reference', type=Path, help='directory with the reference shared library')
parser.add_argument('candidate', type=Path, help='directory with the new shared library')
parser.add_argument('--driver', type=Path, default=ROOT/'.cache/native-linux/cat_replay')
parser.add_argument('--rounds', type=int, default=5)
parser.add_argument('--all-clips', action='store_true', help='compare every frame in each gallery direction')
parser.add_argument('--large-gallery', action='store_true', help='also sample each direction at 640x640')
parser.add_argument('--pursuit', action='store_true', help='also compare variable-step pursuit and abrupt reversals')
parser.add_argument('--gait', action='store_true', help='also compare live coat and scale changes during gait transitions')
parser.add_argument('--effects', action='store_true', help='compare flash, speech and interleaved previews')
parser.add_argument('--controller', action='store_true', help='compare shake recognition, queues, wake and drag demos')
parser.add_argument('--cpu', type=int, default=min(os.sched_getaffinity(0)))
args = parser.parse_args()
if args.rounds < 3:
    parser.error('at least three paired rounds are required')

driver = args.driver.resolve(strict=True)
libs = [(directory/LIB).resolve(strict=True) for directory in (args.reference, args.candidate)]
if libs[0].samefile(libs[1]):
    parser.error('reference and candidate must be different libraries')


def environment(lib):
    env = dict(os.environ, LD_LIBRARY_PATH=str(lib.parent))
    linked = subprocess.check_output(['ldd', driver], env=env, text=True)
    if f'{LIB} => {lib} (' not in linked:
        raise RuntimeError(f'driver did not resolve {lib}')
    return env


envs = [environment(lib) for lib in libs]
# A pipe bounds memory regardless of the number and resolution of frames.
options = ['--all-clips'] if args.all_clips else []
if args.large_gallery:
    options.append('--large-gallery')
if args.pursuit:
    options.append('--pursuit')
if args.gait:
    options.append('--gait')
if args.effects:
    options.append('--effects')
if args.controller:
    options.append('--controller')
with subprocess.Popen([driver, 'write', *options], env=envs[0], stdout=subprocess.PIPE) as source:
    try:
        subprocess.run([driver, 'check', *options], env=envs[1], stdin=source.stdout, check=True)
    finally:
        source.stdout.close()
    if source.wait():
        raise RuntimeError('reference replay failed')


def measure(coat, order):
    # Both processes reach a barrier before each batch. Alternate who goes
    # first by coat and round, keeping each pair close in time as clocks vary.
    with ExitStack() as stack:
        workers = [stack.enter_context(subprocess.Popen(
            [driver, 'bench', str(coat)], env=env, text=True,
            stdin=subprocess.PIPE, stdout=subprocess.PIPE)) for env in envs]
        lines = [worker.stdout.readline() for worker in workers]
        while lines == ['ready\n', 'ready\n']:
            for index in order:
                worker = workers[index]
                worker.stdin.write('+')
                worker.stdin.flush()
                lines[index] = worker.stdout.readline()
        for worker in workers:
            worker.stdin.close()
            if worker.wait():
                raise RuntimeError('benchmark worker failed')
        results = [list(map(float, line.split())) for line in lines]
        if any(len(row) != 6 or min(row) <= 0 for row in results) or results[0][1::2] != results[1][1::2]:
            raise RuntimeError('inconsistent benchmark counts')
        return results


os.sched_setaffinity(0, {args.cpu})
print(f'CPU {args.cpu}, ms/frame: standard, high detail, combined, update only', flush=True)
pairs = []
for i in range(args.rounds):
    # Alternate within each coat as well as across rounds to limit frequency drift.
    totals = [[0.0] * 6 for _ in envs]
    for coat in range(7):
        order = (0, 1) if (i + coat) % 2 == 0 else (1, 0)
        for acc, result in zip(totals, measure(coat, order)):
            for j, value in enumerate(result):
                acc[j] += value
    pair = [[a / n, b / m, (a+b) / (n+m), u / k] for a, n, b, m, u, k in totals]
    pairs.append(pair)
    old, new = ([round(x, 4) for x in times] for times in pair)
    print(f'{i+1}: {old} -> {new}', flush=True)

passed = True
for tier, name in enumerate(('standard', 'high detail', 'combined', 'update (no rendering)')):
    before, after = zip(*[(a[tier], b[tier]) for a, b in pairs])
    wins = sum(a > b for a, b in zip(before, after))
    reduction = 100 * (1 - median(after)/median(before))
    print(f'{name}: {median(before):.4f} -> {median(after):.4f} ms/frame, '
          f'{reduction:.2f}% less time, {wins}/{args.rounds} wins')
    passed &= reduction > 0 and wins > args.rounds / 2
if not passed:
    raise SystemExit('no consistent improvement in one or more tiers')
