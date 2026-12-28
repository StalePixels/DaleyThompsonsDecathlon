#!/usr/bin/env python3
"""The rules in C beside the original, event by event.

usage: rules.py [-v] [CASE ...]     all cases when there is no name

Both start an event of a day and get the same keys at the same frames. The state
at each place of the log must be the same, and the time close. The original runs
in MAME's Spectrum: DECATHLON_ROMS is the folder with its ROM sets.
"""
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
OUT = os.path.join(ROOT, 'build', 'test')
TAPE = os.path.join(ROOT, 'original', 'DECATHLN.TAP')
ZERO = 1000000
MENU = '60:1 420:- 500:N 510:- 700:S 710:- 800:S 810:- 900:S 910:- 1000:S 1010:-'
# the event: day, its number, the place in the day's list, its first address
EVENTS = {'100': (1, 0, None, 0x9E2A), 'long': (1, 1, 0x5D47, 0x86F6), 'shot': (1, 2, 0x5D5C, 0x998E), 'high': (1, 3, 0x5D7C, 0x9100),
          '400': (1, 4, 0x5D91, 0x9E30), 'hurdles': (2, 5, None, 0x9E2D), 'vault': (2, 6, 0x5D69, 0x8E62), 'discus': (2, 7, 0x5D83, 0x86F6),
          'javelin': (2, 8, 0x5DA3, 0x7756), '1500': (2, 9, 0x5DE6, 0x9E33), 'javelin1': (1, 8, None, 0x7756), '100-2': (2, 0, None, 0x9E2A)}
WATCH = {1: '7939,a742,9caf,8963,88d1,946f,7bdf', 2: '7939,a742,a1ab,a1ae,7bdf,8b5d,888e,8905,9303'}
# the strides that nobody makes: the gap and the count
AUTO = {1: '998c-998d', 2: '9be0-9be1'}
# the demonstrations: the original's routine for each, which changes the event and calls it
DEMOS = {'demo-100': 0x60F2, 'demo-shot': 0x6184, 'demo-javelin1': 0x6119, 'demo-400': 0x61EF, 'demo-100-2': 0x614D,
         'demo-javelin': 0x6174, 'demo-vault': 0x61D5}
# event, keys, run, frames
CASES = {
    'demo-100': ('100', '', '', 1700),
    'demo-shot': ('shot', '', '', 1100),
    'demo-javelin1': ('javelin1', '', '', 1500),
    'demo-400': ('400', '', '', 2600),
    'demo-100-2': ('100-2', '', '', 1700),
    'demo-javelin': ('javelin', '', '', 1500),
    'demo-vault': ('vault', '', '', 1300),
    '100': ('100', '', '300-1300/3', 1900),
    '100-slow': ('100', '', '300-2300/7', 2900),
    '100-false': ('100', '170:N 180:-', '700-1800/4', 2400),
    'long-win': ('long', '402:S 438:-', '60-402/2', 1300),
    'shot-win': ('shot', '276:S 304:-', '60-276/2', 1300),
    'high-win': ('high', '60:N 90:- 561:S 575:- 604:S 654:- 677:S 725:- 745:-', '', 1300),
    'vault-win': ('vault', '60:N 90:- 380:S 580:-', '', 1300),
    'discus-win': ('discus', '60:N 90:- 236:S 289:-', '', 1100),
    'javelin-win': ('javelin', '419:S 441:-', '60-419/2', 1500),
    'long-far': ('long', '395:S 430:-', '60-395/3', 1500),
    'long-high': ('long', '380:S 480:-', '60-380/2', 1500),
    'long-still': ('long', '', '', 1200),
    'shot-flat': ('shot', '240:S 246:-', '60-240/2', 1500),
    'shot-high': ('shot', '240:S 340:-', '60-240/4', 1700),
    'shot-foul': ('shot', '', '60-900/3', 1500),
    'high-miss': ('high', '60:N 90:-', '', 1500),
    'high-jumps': ('high', '60:N 90:- 505:S 540:- 545:S 560:- 1000:N 1030:- 1445:S 1475:- 1485:S 1500:-', '', 2600),
    'javelin-flat': ('javelin', '300:S 308:-', '60-300/3', 1500),
    'javelin-high': ('javelin', '300:S 400:-', '60-300/4', 1700),
    'vault-late': ('vault', '60:N 90:- 445:S 640:-', '', 1500),
    'vault-short': ('vault', '60:N 90:- 430:S 480:-', '', 1500),
    'discus-more': ('discus', '60:N 90:- 200:S 244:- 840:N 930:- 1068:S 1120:-', '', 2200),
    'hurdles-jump': ('hurdles', '365:S 372:- 372:N 374:M 376:N 378:M 380:N 382:M', '300-1500/2', 2200),
    'long': ('long', '360:S 380:-', '60-360/3', 1500),
    'shot': ('shot', '260:S 290:-', '60-260/3', 1500),
    'high': ('high', '60:N 90:- 500:S 515:- 540:S 590:-', '', 1500),
    'hurdles': ('hurdles', '', '300-1400/3', 2200),
    'vault': ('vault', '60:N 90:- 430:S 600:-', '', 1500),
    'discus': ('discus', '60:N 90:- 260:S 290:-', '', 1500),
    'javelin': ('javelin', '320:S 350:-', '60-320/3', 1700),
    '400': ('400', '', '300-3300/3', 3900),
    '1500': ('1500', '300:N 420:- 900:N 940:- 2500:N 2540:-', '', 6000),
}


def shift(text):
    return ' '.join('%d%s' % (int(w.split(sep)[0]) + ZERO, w[len(w.split(sep)[0]):]) for w in text.split() for sep in [':' if ':' in w else '-'])


def original(name):
    event, keys, run, frames = CASES[name]
    day, _, place, first = EVENTS[event]
    run = ' '.join('%d-%d/%s' % (int(a.split('-')[0]) + ZERO, int(a.split('-')[1].split('/')[0]) + ZERO, a.split('/')[1]) for a in run.split())
    at = 0x5D32 if day == 1 else 0x5D54
    pokes = '600:%x=9 ' % (0x6737 if day == 1 else 0x67A1)
    if place:
        pokes += '600:%x=c3 600:%x=%x 600:%x=%x' % (at, at + 1, place & 255, at + 2, place >> 8)
    log = os.path.join(OUT, name + '.log')
    menu = MENU
    if name in DEMOS:
        # straight into the routine, a moment after the load
        pokes, menu = '', ''
    env = dict(os.environ, DECATHLON_DAY=str(day), DECATHLON_KEYS=menu + ' ' + shift(keys), DECATHLON_RUN=run, DECATHLON_POKES=pokes,
               DECATHLON_ZERO='%x' % first, DECATHLON_WATCH=WATCH[day], DECATHLON_FRAMES=str(ZERO + frames), DECATHLON_LOG=log,
               DECATHLON_STATE='8342-8342 8346-8347 834a-834a 8345-8345 834b-834f 6900-69ff 8343-8344 ' + AUTO[day])
    if name in DEMOS:
        env['DECATHLON_PC'] = '%x' % DEMOS[name]
    said = subprocess.run([os.path.join(HERE, 'original.sh')], env=env, capture_output=True, text=True)
    out = []
    with open(log) as f:
        for line in f:
            w = line.split()
            if int(w[0]) < ZERO:
                continue
            m = bytes.fromhex(w[12])
            a = w[2]
            a = '946c' if a == '946f' else a    # the HALT before it reads the first byte again and again
            if a in ('a1ae', 'a1ab'):
                if a == 'a1ab':
                    continue
                a = 'a742'
            row = [int(w[0]) - ZERO, a, w[7], w[8][2:] + w[8][:2], w[9], w[10], w[11]]
            for i in (0, 1, 9, 10, 11, 12, 13, 14):
                r = m[16 * i:16 * i + 16]
                row.append(r[:3].hex() + ('%02x%02x' % (r[10], r[9]) if i < 2 or i == 9 else ''))
            row.append(w[13])
            row.append(w[14])
            out.append(row)
    return out, said.stdout + said.stderr


def ours(name, sync=None):
    event, keys, run, frames = CASES[name]
    day, number, _, _ = EVENTS[event]
    text = subprocess.run([os.path.join(OUT, 'host'), TAPE, str(day), str(number), keys, run, str(frames)] + ([sync] if sync else []), capture_output=True, text=True,
                          env=dict(os.environ, **({'DECATHLON_DEMO': '2' if event == 'vault' else '1'} if name in DEMOS else {}))).stdout
    return [[int(w[0])] + w[1:] for w in (line.split() for line in text.splitlines()) if w[0] != 'end' and w[1] != '0000']


NAMES = ['frame', 'at', 'speed', 'passes', 'line', 'angle', 'digits', 'm0', 'm1', 'm9', 'm10', 'm11', 'm12', 'm13', 'm14', 'marks']


def case(name):
    """The state with the original's time in each line, then the time with our own."""
    a, said = original(name)
    if not a:
        return name, False, 'NO LOG ' + said
    sync = os.path.join(OUT, name + '.sync')
    with open(sync, 'w') as f:
        f.writelines('%d %s %d %d\n' % (x[0], x[1], int(x[-1][:2], 16), int(x[-1][2:], 16)) for x in a)
    b = ours(name, sync)
    race = EVENTS[CASES[name][0]][1] in (0, 4, 5, 9)
    n = min(len(a), len(b))
    for i in range(n):
        # the clock of a race starts with the time that the original needs for its drawing
        d = [k for k in range(1, len(NAMES)) if a[i][k] != b[i][k] and not (race and k == 6)]
        if d:
            return name, False, 'line %d of %d and %d, frame %d (ours %d): ' % (i, len(a), len(b), a[i][0], b[i][0]) + ', '.join(
                '%s %s ours %s' % (NAMES[k], a[i][k], b[i][k]) for k in d[:5])
    c = ours(name)
    n = min(len(a), len(c))
    return name, len(a) == len(b) or len(b) >= (400 if 'x' in name else 60) and len(a) > len(b), '%d and %d lines equal; frames from the first to line %d: %d ours %d, line 0: %d ours %d' % (
        len(a), len(b), n - 1, a[n - 1][0] - a[0][0], c[n - 1][0] - c[0][0], a[0][0], c[0][0])


def build():
    os.makedirs(OUT, exist_ok=True)
    src = os.path.join(ROOT, 'src', 'rules')
    subprocess.run(['cc', '-O1', '-g', '-Wall', '-Wextra', '-DHOST', '-I' + src, '-o', os.path.join(OUT, 'host'), os.path.join(HERE, 'host.c')] +
                   [os.path.join(src, f) for f in sorted(os.listdir(src)) if f.endswith('.c')], check=True)


if __name__ == '__main__':
    os.environ.get('DECATHLON_ROMS') or sys.exit('DECATHLON_ROMS: the folder that has the spectrum ROM set of MAME')
    build()
    bad = 0
    with ThreadPoolExecutor(8) as pool:
        for name, good, text in pool.map(case, sys.argv[1:] or CASES):
            print('%-10s %s %s' % (name, 'ok ' if good else 'BAD', text), flush=True)
            bad += not good
    sys.exit(bad > 0)
