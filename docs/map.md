# The original: DECATHLN.TAP

Two programs from one source, one for each side of the tape. `tools/map/map.json` has every item, `tools/map/check.py` decodes them all, and `tools/map/dis.py DAY` lists the code. An address here is that of the running game.

## The tape

| Block | What |
|---|---|
| 0, 1 | BASIC of day 1: loads the next block and starts it |
| 2, 3 | 100 bytes of code at 65000: loads 48616 bytes without a header to 0x4000, then jumps to 0x5B00 |
| 4 | day 1, 0x4000 to 0xFDE7. File offset of an address: 265 + (address - 0x4000) |
| 5 to 8 | the same loader for day 2 |
| 9 | day 2. File offset: 49083 + (address - 0x4000) |

Nothing is packed or moved. Each block starts with the loading screen, the same on both sides. The start fills 0xFDE8 to 0xFF77 with 0xB2, a table of interrupt vectors that all lead to 0xB2B2, where a jump to the handler of the moment is.

## What differs between the days

The engine, the races and the javelin are on both sides. Day 1 has 100 m, long jump, shot, high jump and 400 m. Day 2 has 110 m hurdles, pole vault, discus, javelin and 1500 m. The texts of the title are 0x16 higher on day 2. Each side has the code of some events of the other side, without their pictures.

## Movers

16 records of 16 bytes at 0x6900: y, x in cells, phase, way, then the same four for the next place, ink, address of the pictures (2 bytes), width and height in cells, flags, 2 free.

- All drawing is XOR. The same call draws a thing and takes it away.
- 0x6A40 has the number in A and the way in B: 0 draws, 1 left, 2 right, 3 down, 4 up, 5 down left, 6 up left, 7 down right, 8 up right. Down and up are 2 pixels.
- A phase is 2 pixels: 0 to 3 to the left, 4 to 7 to the right, 8 to 11 down, 12 to 15 up. The other way turns the phase with XOR 7.
- Bit 6 of B: at the edge, only one of the two draws. Bit 7: the new place has the picture in HL.
- The picture of a phase is at address + size x (phase + 1). The size has 8 bits, so that of the logo, 27 x 3 cells, is 0x88.
- A height of 5 is drawn as 4, and counts as 5 in the size.
- Flag 0x20: past the right edge only the part that comes round at the left shows. Flag 0x40: only the part at the right.
- A picture has columns of cells, the right column first, each 8 bytes for a cell from the top.

`tools/map/poses.json` has the 73 different pictures, and for each the addresses of its copies, with how many pixels each is moved.

## Texts, lines and colours

A text is a place, codes, 0xFF. 0x7558 and 0x7565 take the place as a pixel row and a column, and XOR. 0x73CA and 0x73D4 take a row and a column of cells, and copy. Codes start at 1 (A), 0x1B is a space. The fonts are the items `fonts/`. Score, limit, clock and the names of the races are in the font of the Spectrum's ROM.

0x74AF gives the address and the bit of a pixel. Posts, bars, lines, the pole, the javelin and the tape of the finish are pixels with XOR. A line list has kind, length, y, x, and `lines/ways` has the step of each kind.

A list of colours has a count, then colour, first row and rows. The upper two rows of the crowd are bytes of the ROM from 0x0831.

## Time

The clock of the game is the interrupt, 50 a second, and the length of its own drawing. A pass that moves the ground takes about three frames of work. Then come `((63 - speed) >> 3) + 1` waits for the interrupt. In the field events a stride ends these waits, in the races it does not. `src/rules/engine.c` counts T-states in the same way: a draw of a mover is 3900 + width x (330 x rows of cells that it touches + 270 x height), and a move is two draws and 2000 more.

## Speed

- The handler at 0xAAF7 counts frames from the last stride, up to 30, at 0x833E. A stride is one foot down and the other not. The feet take turns, and 0x8340 says which is next.
- A stride adds 2 to the speed up to 31. Above that, `speed/strides` has a speed for each count of frames: at or below it the speed grows by 1, above it the speed goes down by 1. The most is 63.
- With 30 frames and no stride, each wait takes 1 from the speed.
- High jump, pole vault and discus need no strides: a handler makes one every 8 frames (4 for the discus), with a count that goes from 39 to 1.
- 1500 m: a foot that is down adds 1 every second frame, and jump takes 1.
- The interfaces of day 1 have a table of their own, `speed/joystick`.

## The ground

In each pass the crowd goes 1 pixel, the boards 2 and the marks 8. A mark that leaves at the left comes in at the right. After the fourth, the line of the event comes in from the right, 8 pixels in a pass.

## Events

The limit of an event gets harder each time round the day. `qualified` lets the athlete go on. The first limits are in `records/`, after the three best.

| Event | Limit | Rules |
|---|---|---|
| 100 m | 14.50 s less 1.00 each time, 9.50 at the least | 100 passes. The posts come in at pass 80 |
| 110 m hurdles | 15.50 less 1.00, 9.70 at the least | 220 passes, 2 for a metre. The clock has half the speed. Hurdles come from passes 20 and 40, two at a time |
| 400 m | 43.50 less 1.50, 33.00 at the least | 400 passes |
| 1500 m | 320.00 less 10.00, 26.00 at the least | 1500 passes, and energy |
| Long jump | 6.00 and 0.50 more | |
| Shot | 14.00 and 1.50 more, while it is below 21.51 | |
| High jump | 2.20 and 0.05 more, to 2.45 | bar from 2.15, 0.05 more each time, 0.01 from 2.40 |
| Pole vault | 4.30 and 0.10 more, 5.04 at the most | bar from 4.00, 0.10 more each time, 0.01 from 5.10 |
| Discus | 45.00 and 5.00 more, while it is below 75.01 | |
| Javelin | 50.00 and 10.00 more, to 110.00 | |

**Races.** On your marks, 100 frames, get set, 50 frames in which a foot is a false start, then the gun. Three false starts end the race. A time of 500 s, or 40 s in the hurdles, does too. A race within its limit gives 10 points for each hundredth below it.

**Hurdles.** Jump goes up 3 pixels for 5 steps, shows one picture for 2 and comes down for 5. A step is one frame, and `((63 - speed) >> 4) + 1` of them are a pass. When the hurdle is 8 to 13 cells from the left, two pixels of its left post are read. A runner on them changes them, and the hurdle falls. The speed is then a quarter.

**1500 m.** A pace starts at 55 and is 1 less for every 100 m. Faster than the pace uses energy, slower gives it back. With 8 or less left, the speed falls too. With none, it halves in each pass, and at a pace of 0 the runner is out.

**Long jump.** Free from pass 0x60, foul at pass 0x6F. The angle starts at 20 and grows by 1 in each frame that jump is down. `long/angles` has a routine for each ten degrees of the start, and `long/steps` the ones of the flight, from the entry for the angle. At 59 degrees he goes into one picture. Landing is at y 0x80. The height is 117 + 14 x speed, half of it is certain, and the rest counts for 36 less the distance of the angle from 45, in parts of 36. That is shared over the pixels from the board.

**Shot.** Foul at pass 0x42. The angle gives the height in steps, `2 x (angle / 5 - 1) + 5` below ten fifths and `2 x (16 - n) + 5` above, and how many turns a pass of the ground takes. At the top it stays `speed / 4 + 5` turns. Each pass of the ground adds 27, and the speed above 45. At the start, 50 less the distance from 45 degrees counts.

**Javelin.** Foul at pass 0x73. `javelin/paths` has a path for each five degrees, in steps of length, pixels and slope. `speed / 4`, made even, is how long each step lasts. It adds up like the shot.

**High jump.** Free from pass 0x60. The angle starts at 90. Each step with jump down takes 5 from it, down to 20, and the angle says how often he goes to the right as he rises: `high/turns`. After 20 steps he turns flat, 8 steps later on his back. Three pixels in the middle of the bar are read. He must land on the mat.

**Pole vault.** From pass 0x3C, jump puts the pole down. It bends in the steps of `vault/bends` and straightens in those of `vault/straight`. Letting go in time keeps the upward swing: `(~steps - 0xF0) & 15`, halved, when it is 4 or more. He turns over below y 0x50.

**Discus.** Eight pictures of a turn, each with a way for the discus. Only the three to the right count, and one of those with a turn after 7 steps goes along the edge. It flies `2 x speed - 5 - 3 x (distance from 45)` steps, 4 more when it goes straight. A step is 0.66 m.

**Points.** Field events give the centimetres, and jumps ten times that. Three fouls or a missed limit lose an athlete. There are three.

## Sound

The running makes no sound. `b0df` plays the tunes: two counters, one 1 less than the other, switch the speaker, 85 T-states for a turn. The gun is 75 pairs of waits by the R register, and the crowd 80 clicks, twenty times. The letters use the ROM's beeper.

## The demonstration

Key 5, or 400 steps of the runner on the title. Day 1 shows 100 m, shot, javelin and 400 m. Day 2 shows 100 m, javelin and pole vault. The code changes itself for these: one attempt, no records and points, a handler that makes the strides, and a throw at a fixed pass with an angle of 34. The javelin of day 1 shows wrong pictures at the throw.

## Faults that a player can see

- The interfaces and the keys have the feet the other way round on the letters: the left foot goes to the next letter.
- In the 1500 m, a runner who gives up at a speed of 0 leaves a pair of legs beside him.
- The limit of the shot and the discus stays that of the event before when it is past its last value.

## Bytes in no item

`tools/map/check.py` lists them. They are:

| Where | What |
|---|---|
| 0x5BFD, 0x5BF8, 0x685A, 0x68C4, 0x6A00, 0x75E4, 0x832F, 0x8FB0, 0x991D, 0x997C, 0x99CE, 0x9BCD, 0xAB47 and other short runs before code | variables, and the values that were in them when the program was saved |
| 0x6739, 0x67A3 | colours of the board before an event |
| 0x7639 | a list of numbers that no code reads |
| 0x8DF8, 0x8E39 | the ways and the starts of the arcs of the discus |
| 0xAFE3, 0xAFCD | where each choice of the controls is written into the code |
| 0xBC70 (day 1), 0xF368 (day 2) | the frame of the board, 15 letters |
| 0xF778, 0xF460 | letters for 1st, 2nd and 3rd attempt |
| 0xC350 to 0xDB67, 0xE080 to 0xE37F and 0xE580 on day 1, 0xE080 to 0xE37F, 0xBA38, 0xBB88, 0xBE98, 0xF7C0 on day 2 | pictures in phases that no event shows |
| 0xB316 to 0xB9E7 (day 1), 0xB1CA, 0xB2C5, 0xFAD8 (day 2) | left over from other versions of the program. No code reads it |
| 0xF828 (day 1), 0xAD20, 0x86D6, 0xB5FE and the ends | zeros |
