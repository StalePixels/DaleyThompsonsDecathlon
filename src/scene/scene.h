/* Bank scene: Layer 2 and the texts. It reads the state of the rules and never
 * changes it. */
#ifndef SCENE_H
#define SCENE_H

#include "game/game.h"

/* Layer 2 indexes: 0 to 31 plain colours, 32 to 63 the logo, 64 to 95 the crowd.
 * The rest is in scene.c. */
#define C_BLACK 0
#define C_WHITE 1
#define C_RED   3
/* Of the crowd's colours: tools/art/palette.py */
#define C_CROWD_DARK  64
#define C_CROWD_SKIN  65
#define C_CROWD_HAIR  69
#define C_CROWD_COAT  72
#define C_CROWD_COATS 20
#define C_CROWD_LINE  6
#define C_INK   96              /* a ramp of 8 for each ink of the Spectrum */

/* scene.c */
extern uint8_t field_on;                /* bands have drawn a field */
extern uint8_t *ink_row;                /* the ink of the texts in each row of cells */
uint8_t *to_clean(uint8_t y);           /* row y of the scene, in the first window */
uint8_t *to_screen(uint8_t y);
void clean_show(uint8_t y, uint8_t rows);
void clean_put(uint8_t x, uint8_t y, uint8_t w, uint8_t h);     /* a part of the scene again */

/* text.c */
void texts_forget(uint8_t from_row);
void word_draw(uint16_t a, uint8_t font);       /* not kept */

#endif
