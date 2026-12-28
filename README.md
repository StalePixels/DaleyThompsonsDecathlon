# Daley Thompson's Decathlon Enhancer

Ocean's ten events of 1984, both sides of the tape, on the ZX Spectrum Next. It is the same game, with the same rules, limits, speed and controls. The pictures have 256 colours, everything that moves is a hardware sprite, and the picture follows the display's own rate at 50 and 60 Hz.

Its start-up is that of [SPO/OGE](https://github.com/StalePixels/SPOOGE).

<img src="docs/screenshots/title.png" width="256" height="192" alt="The loading screen in 256 colours"> <img src="docs/screenshots/vault.png" width="256" height="192" alt="The pole vault, upside down under the bar"> <img src="docs/screenshots/longjump.png" width="256" height="192" alt="The long jump, over the sand">

You need the original game as `DECATHLN.TAP`. The program reads its texts, pictures and tables from that file, and has none of them itself. You must own the original or be allowed to use it.

## Get the game

The game is on SPUN, the Next's package manager: [Daley's Decathlon Enhancer](https://spun.nextbestnetwork.com/catalogue/6v9tsi). On a Next with SPUN:

```
.spun get 6v9tsi
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/6v9tsi/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/daley_thompsons_decathlon](https://www.stalepixels.com/dev/spooge/daley_thompsons_decathlon/).

## Play

Open `DaleyThompsonsDecathlon.nex` in the NextZXOS Browser. If `DECATHLN.TAP` is not in the same folder, the program downloads it once, over WiFi.

First choose the day, as you chose a side of the tape:

| Key | Events |
|---|---|
| 1 | 100 metres, long jump, shot, high jump, 400 metres |
| 2 | 110 metres hurdles, pole vault, discus, javelin, 1500 metres |

Then the title has the controls. The keyboard starts with these, and asks if you want others:

| Key | |
|---|---|
| N | left foot |
| M | right foot |
| SYMBOL SHIFT | jump, throw |

2 is a Kempston joystick, 3 the cursor keys (5, 8 and 0), 4 an Interface 2 joystick (6, 7 and 0), and 5 a demonstration.

Choose three letters with the feet and jump. CAPS SHIFT and SPACE together, for half a second, go back to the choice of the day.

You have three athletes. Each event has a limit, and an athlete who does not reach it is out. After the fifth event the day starts again, with harder limits.

- **Races.** Left and right foot in turn, as fast as you can. A foot before the gun is a false start, and the third ends the race. In the hurdles, jump.
- **1500 metres.** Hold a foot to go faster, and jump to go slower. Look at the energy.
- **Long jump, shot, javelin.** Run, then hold jump before the line. The angle grows until you let go. 45 degrees is best.
- **High jump, pole vault.** A foot starts the run, and he gets faster by himself. High jump: hold jump to turn him over the bar. Pole vault: hold jump to put the pole down, and let go near the top.
- **Discus.** A foot starts the turn. Hold jump for the angle, and look where he faces when you let go.

## Build

You need Docker, git, GNU make and Python 3.9 or later.

```
git submodule update --init
make release
```

The program is `build/release/DaleyThompsonsDecathlon.nex`. `AGENTS.md` explains the code, `docs/map.md` the original, `tools/art/README.md` the pictures, and `test/README.md` the tests.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
