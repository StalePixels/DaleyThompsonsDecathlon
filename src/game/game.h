/* What the parts of the program share: the pages, main memory, and the calls into
 * bank view. The rules are in rules/rules.h. */
#ifndef GAME_H
#define GAME_H

#include <stdint.h>
#include <arch/zxn.h>

#include "mem/mem.h"
#include "spooge.h"
#include "rules/rules.h"

/* --- pages above 17 --------------------------------------------------------
 *
 * 18 to 23    Layer 2
 * 26, 27      bank scene (13): Layer 2 and the texts
 * 28, 29      SPO/OGE: where the files are on the card
 * 30          SPO/OGE's start-up, then the tiles of lines, for each picture
 * 32, 33      bank track (16): races and throws
 * 34, 35      bank view (17)
 * 36, 37      bank field (18): jumps
 * 38, 39      bank flow (19)
 * 40 to 42    SPO/OGE: pages boot and disk, and the index of the pictures
 * 48 to 53    day 1 as the tape has it, from 0x4000
 * 54 to 59    day 2
 * 60 to 65    the day that is played: the rules write in it
 * 66 to 71    the scene without its texts, to take a text away
 * 72 to 76    the tiles of the poses
 * 77          logo and crowd
 */
#define BANK_TRACK   16
#define BANK_VIEW    17
#define BANK_FIELD   18
#define BANK_FLOW    19
#define BANK_SCENE   13
#define PAGE_LINES   30
#define PAGE_DAY     60
#define PAGE_CLEAN   66
#define PAGE_TILES   72
#define PAGE_LAYER2  77
#define ORIG_FIRST   0x4000

/* MMU2 and MMU3 are windows. A function that uses one maps it first, and nothing
 * expects to find it as it was. g() and p() use MMU3. */
#define WIN_TO       0x4000
#define WIN_FROM     0x6000

/* WORKAROUND(z88dk #3217): the plain form is  static type name[size];
 * An array in a 16K bank makes z80asm warn "integer range" where the code takes
 * the high byte of its address. Through a pointer it does not. */
#define BANK_ARRAY(type, name, size) \
    static type name##_room[size]; \
    static type *name = name##_room
#define BANK_TABLE(type, name) static const type *name = name##_room

/* --- main memory -----------------------------------------------------------*/

extern volatile uint8_t frames;         /* of the display */
extern uint8_t hz60;
extern uint16_t pictures;               /* how many the view has made, for test/next */
void frame_wait(void);                  /* for the frame that the picture is for */
void machine_start(void);
void day_choose(void);                  /* copies the day from its pages */
extern uint8_t control, key_row[3], key_bit[3];
uint8_t row_read(uint8_t high);         /* the keys that are down in rows of port 0xFE */
uint8_t left(void);                     /* the player holds BREAK */
void leave(void);                       /* back to the choice of the day */
extern uint8_t va, vb, vc;              /* the arguments of the calls below */
extern uint16_t vw;
extern uint8_t own_buffer[128];         /* for reads of the NEX: MMU2 has page 10 then */
#define SPRITES_MAX  100
extern uint8_t sprite_bytes[SPRITES_MAX * 5];
void sprites_send(uint8_t n);
void scroll_set(uint8_t crowd, uint8_t title);

extern uint8_t scene_now, crowd_is_up;
void strip_show(uint8_t x, uint8_t to); /* the pit or the mat from pixel x */
void crowd_show(uint8_t up);
extern uint8_t all_there;               /* the view puts all things at their places at once */

/* --- bank view, with sp_far16 ----------------------------------------------*/

void *view_start(void);                 /* once: reads the masks and the colours */
void *view_frame(void);                 /* the next picture, and waits for it */

/* --- bank scene ------------------------------------------------------------*/

void *view_colours(void);               /* once */
void *view_strip(void);                 /* va, vb */
void *view_crowd(void);                 /* va */
void *view_text(void);                  /* vw, vb: address and font */
void *view_bands(void);                 /* vw */
void *view_big(void);                   /* va, vb, vc: digit, row, column */
void *view_scene(void);                 /* va */
void *view_bar(void);                   /* va, vb: length, row */
void *view_light(void);                 /* va, vb: line, on */
void *view_choice(void);                /* the choice of the day, before a day is loaded */

/* --- bank flow: sound.c ----------------------------------------------------*/

void *sound_tune(void);                 /* vw */
void *sound_noise(void);
void *sound_gun(void);
void *sound_beep(void);                 /* va */

#endif
