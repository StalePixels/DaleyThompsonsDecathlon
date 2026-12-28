#!/usr/bin/env python3
"""Plays one event of the program in Pinesy, straight after the title.

usage: play.py NAME DAY EVENT SECONDS [--keys K] [--run R] [--snaps S] [--watch W] [--poke P] [--release] [--menu M]

EVENT is a number of E_ in src/rules/rules.h. The times of K, R and S are seconds from
the start of the first scene of the event. NAME is for the run's files in build/next/.
DECATHLON_HARNESS is the folder of pinesy-harness.
"""
import argparse
import glob
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
OUT = os.path.join(ROOT, 'build', 'next')
START = 45.35       # the board and its tune are over
NAME = 'DaleyThompsonsDecathlon'


def play(name, day, event, seconds, keys='', run='', snaps='', watch='', poke='', build='debug', menu='', extra='', by_tick=False, more=None):
    harness = os.environ.get('DECATHLON_HARNESS') or sys.exit('DECATHLON_HARNESS: the folder of pinesy-harness')
    os.makedirs(OUT, exist_ok=True)
    # with by_tick, K and R are in ticks of the rules: 1000 and more for the probe
    zero = 1000 if by_tick else START
    runs = ' '.join('%.3f-%.3f/%s' % (float(a) + zero, float(b) + zero, p) for a, b, p in re.findall(r'([\d.]+)-([\d.]+)/(\d+)', run))
    keyed = ' '.join('%.3f:%s' % (float(t) + zero, k) for t, k in re.findall(r'([\d.]+):(\S+)', keys))
    scenario = os.path.join(OUT, name + '.scn')
    with open(scenario, 'w') as f:
        f.write('put %s/build/%s/%s.nex /deca/deca.nex\nput %s/original/DECATHLN.TAP /deca/DECATHLN.TAP\n' % (ROOT, build, NAME, ROOT))
        f.write('autostart .cd "/deca"\nautostart .nexload deca.nex\nno-network\nmame -nothrottle\nseconds %.1f\ntimeout 100\n' % (START + seconds))
        if snaps:
            f.write('snap %s\n' % ' '.join('%.2f' % (START + float(s)) for s in snaps.split(',')))
        f.write(extra)
    log = os.path.join(OUT, name + '.log')
    env = dict(os.environ, PINESY_HARNESS_RUNS=os.path.join(OUT, 'runs'), PINESY_HARNESS_PROBE=os.path.join(HERE, 'probe.lua'),
               DECATHLON_MAP=os.path.join(ROOT, 'build', build, 'tmp', NAME + '.map'), DECATHLON_LOG=log,
               DECATHLON_KEYS=(menu or '16:%d 16.5:- 20:1 25:- 27:N 27.1:- 31:S 31.3:- 32:S 32.3:- 33:S 33.3:-' % day) + ' ' + keyed,
               DECATHLON_RUN=runs, DECATHLON_POKES=poke, DECATHLON_EVENT=str(event), DECATHLON_WATCH=watch, **({'DECATHLON_BY_TICK': '1'} if by_tick else {}), **(more or {}))
    said = subprocess.run([sys.executable, os.path.join(harness, 'run.py'), scenario], env=env, capture_output=True, text=True)
    folder = sorted(glob.glob(os.path.join(OUT, 'runs', name, '2*')))
    return folder[-1] if folder else None, log, said.stdout + said.stderr


def sheet(folder, path, columns=3):
    from PIL import Image
    files = sorted(glob.glob(os.path.join(folder, 'snap', 'snap-*.png')))
    if not files:
        return
    out = Image.new('RGB', (516 * columns, 388 * ((len(files) + columns - 1) // columns)), (255, 0, 255))
    for i, f in enumerate(files):
        x = Image.open(f).convert('RGB')
        w, h = x.size
        x = x.crop((w // 2 - 264, h // 2 - 96, w // 2 + 248, h // 2 + 96)).resize((512, 384), 0)
        out.paste(x, (i % columns * 516, i // columns * 388))
    out.save(path)


if __name__ == '__main__':
    a = argparse.ArgumentParser(usage=__doc__)
    a.add_argument('name')
    a.add_argument('day', type=int)
    a.add_argument('event', type=int)
    a.add_argument('seconds', type=float)
    for o in ('keys', 'run', 'snaps', 'watch', 'poke', 'menu'):
        a.add_argument('--' + o, default='')
    a.add_argument('--release', action='store_true')
    a.add_argument('--ticks', action='store_true', help='K and R are in ticks of the rules')
    n = a.parse_args()
    folder, log, said = play(n.name, n.day, n.event, n.seconds, n.keys, n.run, n.snaps, n.watch, n.poke, 'release' if n.release else 'debug', n.menu, by_tick=n.ticks)
    print(re.search(r'exit.*', said)[0] if 'exit' in said else said[-500:])
    if n.snaps:
        sheet(folder, os.path.join(OUT, n.name + '.png'))
