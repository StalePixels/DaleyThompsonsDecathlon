# Tests

They read the memory of the running program and compare it. The original must be in `original/`. Python needs Pillow.

| Variable | What it is |
|---|---|
| `DECATHLON_HARNESS` | the folder of pinesy-harness, which starts NextZXOS from a copy of an SD card image |
| `DECATHLON_ROMS` | a folder with MAME's ROM set `spectrum` |
| `PINESY` | the emulator for the original, when it is not in its usual place |

Build first. `--release` takes the release build, where a test has it. Names of cases run only those.

| Test | Needs | What it compares |
|---|---|---|
| `rules/rules.py` | ROMS | `src/rules/`, compiled for this computer, with the original in a 48K Spectrum: speed, passes, line, angle, digits, movers and marks at each step of each case. The time of each step comes from the original. Then it says how long both take with the rules' own time |
| `rules/poses.py` | nothing | every picture that the rules show is in `tools/map/poses.json` |
| `next/lockstep.py` | HARNESS | the same rules on the Next with those on this computer, with the same keys at the same ticks |
| `next/view.py` | HARNESS | sprite memory with the pictures of `art/`, pixel by pixel. `tools/poses.py png` makes `art/` |
| `next/pace.py` | HARNESS | ticks of the rules and pictures in each second of each event |
| `next/sound.py` | both | the times of the speaker's changes with the original's |
| `boot/boot.scn` | HARNESS | Layer 2 after the start. Run it with the harness's `run.py`, with `DECATHLON_GAME` for the project's folder, then `boot/check.py RUN_FOLDER` |

`next/play.py` plays any event straight after the title, and makes a sheet of pictures in `build/next/`. `next/probe.lua` lists what a run can do: keys, values written in memory, 60 Hz, the speaker, the stack.

`tools/map/check.py` checks the map of the original.

After a change, run what covers it: the rules need `rules.py` and `lockstep.py`, the drawing `view.py` and `pace.py`, the sound `sound.py`, a pose `poses.py` and `view.py`.
