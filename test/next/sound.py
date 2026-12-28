#!/usr/bin/env python3
"""The sounds of the program beside the original's: the times of the speaker's changes.

usage: sound.py [--release]

Both choose the letters and see the board of the first event, then the start of the
100 metres. The tunes must have the same number of changes at the same times. The gun
and the crowd are by chance, so only their length counts.
"""
import os
import re
import subprocess
import sys

from play import OUT, ROOT, play

sys.path.insert(0, os.path.join(ROOT, 'test', 'rules'))
import rules  # noqa: E402


def parts(path):
    """The changes in groups, with 0.2 s of silence between two of them."""
    with open(path) as f:
        t = [float(x) for x in f]
    out = [[t[0]]]
    for a, b in zip(t, t[1:]):
        if b - a > 0.2:
            out.append([])
        out[-1].append(b)
    return [p for p in out if len(p) > 20]


def main():
    os.makedirs(OUT, exist_ok=True)
    os.makedirs(rules.OUT, exist_ok=True)
    theirs, ours = os.path.join(rules.OUT, 'speaker'), os.path.join(OUT, 'speaker')
    env = dict(os.environ, DECATHLON_DAY='1', DECATHLON_KEYS=rules.MENU, DECATHLON_FRAMES='1900', DECATHLON_SPEAKER=theirs,
               DECATHLON_LOG=os.path.join(rules.OUT, 'sound.log'))
    subprocess.run([os.path.join(rules.HERE, 'original.sh')], env=env)
    os.environ['DECATHLON_SPEAKER'] = ours
    play('sound', 1, 0, 8, build='release' if '--release' in sys.argv else 'debug')
    a, b = parts(theirs), [p for p in parts(ours) if p[0] > 30]
    bad = 0
    print('groups of changes: original %s, here %s' % ([len(p) for p in a], [len(p) for p in b]))
    tune_a, tune_b = max(a, key=len), max(b, key=len)
    n = min(len(tune_a), len(tune_b))
    off = max(abs((tune_a[i] - tune_a[0]) - (tune_b[i] - tune_b[0])) for i in range(n))
    print('tune: %d and %d changes, %.3f and %.3f s, at most %.2f ms apart' % (
        len(tune_a), len(tune_b), tune_a[-1] - tune_a[0], tune_b[-1] - tune_b[0], off * 1000))
    bad += len(tune_a) != len(tune_b) or off > 0.12
    for name, x, y in (('letter', a[0], b[0]), ('gun', a[-1], b[-1])):
        print('%s: %d and %d changes, %.1f and %.1f ms' % (name, len(x), len(y), 1000 * (x[-1] - x[0]), 1000 * (y[-1] - y[0])))
    sys.exit(bad > 0)


if __name__ == '__main__':
    main()
