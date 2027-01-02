# DaleyThompsonsDecathlon

Daley Thompson's Decathlon for the ZX Spectrum Next, in C for z88dk with zsdcc: an
enhancer, which plays the original from the player's own tape file. It uses
the framework at `lib/gitinit2gameshit` (the `sp_` functions).

## Where to read

- The framework's `README.md`, then `docs/tools.md` and `docs/getting-started.md`.
- One doc per library folder in the framework's `docs/`. Read a folder's doc
  before you call its functions: it gives each function's arguments, the MMU
  slots and registers it changes, the library functions it calls, and where it
  may be linked.

## How this project is built

- `Makefile` is the hand-written build. It includes `banks.mk`.
- `banks.mk` belongs to `sp.py`. Do not edit it; run `sp.py` to change it.
- `src/main.lst` lists the files compiled into main memory. Each bank has
  `src/<bank>/<bank>.lst`. Paths in a `.lst` are relative to the `.lst`.
  A line `@path.lst` takes in another list; `sp.py lib add` writes one for a
  library function with a list of its own (the framework's docs/tools.md).
- `make` builds `build/debug/DaleyThompsonsDecathlon.nex`. `make release` builds `build/release/DaleyThompsonsDecathlon.nex`,
  with zsdcc's slower, deeper register allocator search. Each type builds only
  what changed in its own folder: change type without `make clean`.

## Use sp.py, not hand edits

`sp.py` is `lib/gitinit2gameshit/tools/sp.py`. Run it from this directory.

- `sp.py bank add NAME NUMBER` makes a 16K bank and adds it to `banks.mk`.
  `sp.py bank add NAME PAGE --page` makes an 8K page instead.
- `sp.py bank list` shows main memory and the banks, with their files.
- `sp.py lib add FUNCTION BANK` adds a library function, and every library
  function it calls, to a list. `BANK` is a bank name, a bank number, a page
  name, or `main`. Read its warnings: they quote the doc rules about where the
  function may be linked.
- `sp.py core set VERSION` states the core version the project requires, for
  example 3.03.03. A framework folder that needs a newer core stops the build.
- `sp.py check` compiles every framework file.
- `sp.py size` lists the bytes that each bank and page uses and has free, after
  a build. With a bank or page name, or `main`, it lists what is in it.
- `sp.py trk compile SONG.spm --out FILE` compiles a song for the music player,
  the framework's `tracker` folder (`docs/tracker.md`).

Your own `.c` files go in the `.lst` of the bank, or of main memory, where they
belong. Code in a bank runs at 0xC000; call it from main memory with `sp_far16`
or `sp_far16_ptr`. Code in a page runs at 0xC000 too; call it with `sp_far8` or
`sp_far8_ptr` (see the framework's `docs/mem.md`).

## The original game

The program reads its graphics and data from the original files on the SD card.

**Nothing of the original goes into git, the NEX or a release zip**: no code, no
data, no picture made from it. `.gitignore` covers the original files and the
finished PNGs. Masks and palettes are tracked.

- `game.cfg` has the original files, their size and CRC32, the server, the
  start-up screen's text and colours, and the place of the loading screen.
  `tools/config.py` checks it and writes `src/config.h`.
- A `.z80` file is unpacked to RAM at start-up, from its `page` in `game.cfg` on.
  A place in it is a place in the unpacked memory, in every table, tool and call.
  `tools/originals.py` gives the tools those bytes.
- `src/spooge.h` has the memory plan, the results and the start-up.
- `src/disk/disk.h` is the interface for the game: load a group of pictures and
  its data, load a palette, find a picture, read any bytes of an original file.
- `gfx/pictures.json` has the tables of the pictures and the data.
  `tools/pack.py` writes `src/disk/pics.h` and `src/disk/regions.h` from it.
  `gfx/README.md` describes the tables, the masks and `tools/masks.py`.
- `gfx/own/` has data of our own, for `own_load`. `make` writes the numbers of its files in
  `src/disk/own.h`.
- `spooge.py lib add` of SPO/OGE adds library functions: the original's memory, `own_load`,
  file calls without the ROM, the original's time, a menu before the game and a text reader. SPO/OGE's `docs/library.md` describes
  them, and the tools `dis.py`, `z80.h` and `leaks.py`.
- `spooge.mk` has the build rules for all of these. The `Makefile` includes it.

Do not edit `src/config.h`, `src/disk/pics.h`, `src/disk/regions.h` or `src/disk/own.h`:
`make` writes them. A change to the tables can change the numbers in them.

The pages `boot` (40) and `disk` (41) run at 0xC000. Main memory calls them with
`sp_far8` and `sp_far8_ptr`, and a request or a file name for them is in main
memory. The start-up runs with interrupts off. `src/boot/net.lst` has the
network functions, and `make` leaves it out when no file has an `nbn_path`.

RAM from page 48 up is the game's. `gfx/pictures.json` gives out the pages that
the original's data and pictures use, and `game.cfg` those of a `.z80`.
`src/spooge.h` has the ones below.

## How this game works

`docs/map.md` has the original's data and rules. Read it before you change `src/rules/`.

| Path | What it is |
|---|---|
| `src/main.c` | the start, the choice of the day, and the way back to it |
| `src/game/` | main memory: time, the original's bytes, keys, sprites, scrolling (`machine.c`), and the calls into the banks (`calls.c`) |
| `src/rules/engine.c`, `event.c` | main memory: movers, time, ground and speed, and what the events share |
| `src/rules/track.c`, `throws.c` | bank `track`, 16 |
| `src/rules/jumps.c` | bank `field`, 18 |
| `src/rules/flow.c`, `src/flow/` | bank `flow`, 19: title, letters, order of the events, controls, sound |
| `src/view/` | bank `view`, 17: the sprites, and the start of the pictures |
| `src/scene/` | bank `scene`, 13: Layer 2, texts, digits and bars |
| `tools/map/` | the map of the original. `items.py` writes `map.json`, and `copies.py` finds the copies of each pose |
| `tools/poses.py` | the masks of the poses, the logo and the crowd |
| `tools/art/` | the programs that paint |

`src/game/game.h` has the plan of the RAM. It fits in 1 MB. After the start nothing loads from the card.

**The original's bytes.** Both days stay as they are in pages 48 to 59. The day that is played is a copy in 60 to 65. `g()` and `p()` read and write it at the original's addresses: texts, records, limits, score and tables are there, where the original has them. The variables of the loops are C variables in `engine.c`.

**Things.** The original draws with XOR, so a thing that is drawn again goes away. `toggle()` does that with a list, `shown`. The rules only change the list, and the view only reads it.

**Time.** `halts(n)` waits for ticks of 1/50 s. `work()` is the time that the original needs for its own drawing, in T-states. When that is more than a frame, a tick goes by. So the C code that does the original's work in the original's order also has its speed. `tick()` shows a picture, and leaves one out when the program is late.

**Pictures.** At a halt, or after `settle()`, the view takes a copy of the list. Each thing slides from its old place to the new one in the time of the last step. The poses are 4-bit tiles. The patterns of each picture go to the half of pattern memory that does not show. Lines are plotted into tiles on a grid.

**Poses.** The original has each picture again for every phase, moved by 2 pixels. `poses.json` has one of them and the addresses of the others, with their distance. `src/view/poses.h` comes from it.

**Layer 2.** `view_scene` and `view_bands` draw a clean copy in pages 66 to 71, then show it. A text or a digit goes away by a copy from there. The copper scrolls the crowd and the line of the title. The colours from 96 up are in `scene.c`, the others in `tools/art/palette.py`.

**The day.** The original has one day on each side of the tape. The program asks for the day in place of the side, and CAPS SHIFT with SPACE goes back to that. This is the only thing that the original does not have.

### Rules for a change

- A variable in a bank has no first value in the NEX. Set it where it is used, or in `rules_first`. A pointer or a constant outside a function is right.
- The order of the calls in `src/rules/` is the original's, and so is its time. Do not move them.
- `src/rules/` also compiles on a computer with `-DHOST`. Keep the Next out of it.
- MMU2 and MMU3 are windows. NextZXOS needs page 10 in MMU2 for a read of the card.
- `OWN` in the `Makefile` has the files after the program in the order in which `view_start` reads them.
- `make` does not compare the pages of the banks with those in `gfx/pictures.json`. Compare them with `src/game/game.h`.
- Keep the faults of the original. `docs/map.md` lists them.
- Run the tests that cover the change: `test/README.md`.
