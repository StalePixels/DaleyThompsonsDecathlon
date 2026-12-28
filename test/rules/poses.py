#!/usr/bin/env python3
"""Every picture that the rules show is in the table of poses.

usage: poses.py

Runs all cases of rules.py and the demonstrations on this computer.
"""
import json
import os
import subprocess
import sys

import rules

SEEN = os.path.join(rules.OUT, 'pictures')


def main():
    rules.build()
    if os.path.exists(SEEN):
        os.remove(SEEN)
    for name, (event, keys, run, frames) in rules.CASES.items():
        day, number, _, _ = rules.EVENTS[event]
        env = dict(os.environ, DECATHLON_PICTURES=SEEN)
        if name in rules.DEMOS:
            env['DECATHLON_DEMO'] = '2' if event == 'vault' else '1'
        subprocess.run([os.path.join(rules.OUT, 'host'), rules.TAPE, str(day), str(number), keys, run, str(frames)], env=env, stdout=subprocess.DEVNULL)
    with open(os.path.join(rules.ROOT, 'tools', 'map', 'poses.json')) as f:
        known = {(d, int(a, 16)) for p in json.load(f) for d, a, _, _ in p['same']}
    with open(SEEN) as f:
        seen = {(int(d), int(a, 16), int(w), int(h)) for d, a, w, h, _ in map(str.split, f)}
    # a picture with no pixel needs no pose
    tape = open(rules.TAPE, 'rb').read()
    start = {1: 265 - 0x4000, 2: 49083 - 0x4000}
    missing = sorted(s for s in seen if s[2] and s[:2] not in known and any(tape[start[s[0]] + s[1]:][:s[2] * s[3] * 8]))
    print(len(seen), 'pictures shown, not in the table:', ['day %d 0x%04X %dx%d' % m for m in missing])
    sys.exit(bool(missing))


if __name__ == '__main__':
    main()
