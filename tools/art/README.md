# The programs that paint

They read the original's pixels and write the finished PNGs in `art/`. The original must be in `original/`. They need Python 3 and Pillow.

```
tools/art/all.sh                     paints everything, makes the masks and checks them
python3 -B tools/art/sheet.py        sheets to look at, in build/art/
python3 -B tools/art/sheet.py NAME   the pictures whose name starts with NAME, large, in build/art/some.png
```

| File | What it does |
|---|---|
| `palette.py` | all colours of the sprites and of Layer 2; writes `gfx/palettes/sprites.nxp` and `layer2.nxp` |
| `paint.py` | shared parts: the original's pixels, boxes, the dark lines inside a figure, saving |
| `athlete.py` | the groups `tops`, `legs` and `above`, and the athlete of `whole` |
| `things.py` | the officials, the board, the discus, the shot, the shades, the sand and the hurdles |
| `layer2.py` | the logo and the two moments of the crowd |
| `loading.py` | the loading screen, with its own 256 colours |
| `sheet.py` | the original beside the painted picture, and the tops on their legs |

To change a colour, edit `palette.py` and run `all.sh`. To change what a part of a pose is, edit its line in the table of `athlete.py`: each letter is a material, followed by boxes of columns and rows. A top and its legs must have the same materials where they meet.

`palette.py` has the colours that the program itself uses, in the group of the things (indexes 1, 2, 4, 5, 6, 7 and 8 of the group) and in Layer 2 (0 to 31). Keep them.
