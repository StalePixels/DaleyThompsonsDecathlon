/* The rules of the game. They change the state and never draw. Everything that
 * moves is a thing in shown[]; the view reads that list. This folder also
 * compiles on a computer with -DHOST, for test/rules. */
#ifndef RULES_H
#define RULES_H

#include <stdint.h>

/* The original's bytes at their own addresses, for the day that is loaded. */
uint8_t g(uint16_t a);
uint16_t g2(uint16_t a);
void p(uint16_t a, uint8_t v);
void p2(uint16_t a, uint16_t v);

/* ---- things that are shown: an equal thing that is shown again goes away ---- */

enum {
    T_NONE,
    T_PICTURE,      /* pic: address of the pixels; a, b: width and height in cells */
    T_DOWN,         /* a line down from x, y, a pixels */
    T_RIGHT,        /* a line to the right, a pixels */
    T_SLANT,        /* a line down and right, a pixels */
    T_UP,           /* a line up, a pixels */
    T_SHAPE,        /* a line of steps: pic is its table, a the pixels, b the step */
    T_POLE,         /* the pole on the run: pic is its pair of bytes */
    T_BEND,         /* the bent pole: pic is its record */
    T_TAPE          /* the tape between the finish posts */
};

typedef struct {
    uint8_t kind, who, y;               /* who: the mover and 1, or 0 */
    int16_t x;
    uint16_t pic;
    uint8_t a, b, ink;
} thing_t;

#define SHOWN 32
extern thing_t shown[SHOWN];

/* One of the original's 16 movers. x and w are in cells, and a phase is 2 pixels:
 * 0 to 3 to the left, 4 to 7 to the right. */
typedef struct {
    uint8_t y, x, phase, way;           /* where it is */
    uint8_t ny, nx, nphase, nway;       /* where it goes */
    uint8_t ink;
    uint16_t pic;
    uint8_t w, h, flags, r14, r15;
} mover_t;

#define ONLY_LEFT  0x20     /* past the edge: only the part at the left shows */
#define ONLY_RIGHT 0x40     /* only the part at the right */

extern mover_t mover[16];

/* the way of a move */
#define DRAW  0             /* draw it, or take it away */
#define LEFT  1
#define RIGHT 2
#define DOWN  3
#define UP    4
#define DOWN_LEFT  5
#define UP_LEFT    6
#define DOWN_RIGHT 7
#define UP_RIGHT   8
#define HALF 0x40           /* only one of the two draws at the edge */
#define NEW_PICTURE 0x80    /* the picture is new_picture */
extern uint16_t new_picture;
extern uint8_t half;

void move(uint8_t n, uint8_t way);
void mover_get(uint8_t n, uint16_t a);          /* from 16 bytes of the original */
void toggle(uint8_t kind, uint8_t y, int16_t x, uint16_t pic, uint8_t a, uint8_t b, uint8_t ink);
void place(uint8_t n, uint8_t y, uint8_t x);
void size(uint8_t n, uint8_t w, uint8_t h);
void turn(uint8_t n, uint8_t way, uint8_t phase);
void nothing_shown(void);

#ifdef HOST
void log_state(uint16_t a);
#define LOG(a) log_state(a)     /* test/rules compares the state at this place */
#else
#define LOG(a)
#endif

/* ---- time ---- */

/* A tick is one frame of the original, 1/50 s. work() is the time that the
 * original needs for what was done, in T-states. */
#define FRAME_T 69888UL
void work(uint16_t t);
void work_long(uint32_t t);
void halts(uint8_t n);                          /* n times: wait for the next tick */
extern uint16_t ticks;
extern uint8_t steady;          /* the things are where they should be: a halt, or after settle() */
void time_start(void);          /* the next tick is a whole one */
void settle(void);              /* for a loop that has work and no halts */

/* What the interrupt does with the keys. */
enum { IRQ_ROM, IRQ_RUN, IRQ_LONG, IRQ_AUTO, IRQ_DEMO };
extern uint8_t irq;
extern uint8_t auto_gap, auto_count, auto_every;  /* the strides that nobody makes */

/* keys, as the player chose them */
#define K_LEFT  1
#define K_RIGHT 2
#define K_JUMP  4
uint8_t keys(void);

/* ---- the state ---- */

extern uint8_t day;             /* 1 or 2 */
extern uint8_t demo;            /* the computer runs: 1, or 2 for the pole vault, which keeps its records */
extern uint8_t speed;           /* 0 to 63 */
extern uint8_t since, stroke;   /* ticks since the last stride, and the stride's own */
extern uint8_t foot[2];         /* foot[0] is 0 when the left foot is next, 1 for the right */
extern uint8_t hundredths, clock_rate;  /* time not yet on the clock, and for each tick */
extern uint16_t passes;
extern uint8_t mark[2];         /* the marks in front of the track, in cells */
extern uint8_t laps, line_on, line_gone, line_x;
extern uint8_t angle, tens;
extern uint8_t digits[5];       /* the distance or the time, the high digit first */
extern uint8_t metres[4];
extern uint8_t good, foul, attempt, qualified, countdown;
extern uint16_t result, limit;
extern uint8_t hold_pose;       /* the way of the next step, or 0 when he runs on the spot */
extern uint16_t steps_top, steps_legs;
extern uint8_t panel_on;
extern uint8_t crowd_x, title_x;
extern uint8_t marks_on, mark_off[2];   /* the marks show, and this one does not any more */
extern uint8_t pit_x, mat_x;    /* the first column of the pit or the mat, 32 for none */
extern uint8_t energy;
extern uint8_t lives;

/* ---- shared by the events ---- */

void boards_start(void);
void board_step(uint8_t n);
void boards_step(void);
void crowd_step(void);
void marks_step(void);
extern uint8_t line_early;      /* the line comes with the first marks */
uint8_t mark_step(uint8_t n);
void run_step(void);            /* the next picture of the runner */
void run_in_step(void);         /* the same while he comes in */
void runner_set(uint16_t start, uint16_t first, uint8_t free);
extern uint16_t top_first, strides_table;
void wait_pass(void);
uint8_t pass_halts(void);
uint8_t strides(void);
void slower(void);
void rules_first(void);          /* before a day */
uint8_t run_irq(void);
void event_clear(void);
void event_panel(void);
void event_start(void);
#define WITH_ANGLE  1
#define KEEP_DIGITS 2
void field_start(uint8_t how);
void field_run(void);
void athlete_stand(void);
void athlete_run(void);
void athlete_toggle(void);
uint8_t wait_for_run(uint8_t by_key);
void too_late(void);
void foul_step(uint8_t x);
void foul_poses(uint8_t x);
void head_shakes(uint8_t x);
void digits_add(uint8_t n);
void digits_show(void);
void angle_show(void);
void angle_none(void);
void metres_add(void);
void metres_show(void);
void qualify_digits(uint16_t v);
void attempts_clear(void);
extern uint8_t less_is_better;
void records_draw(void);
void records_test(void);
void result_attempt(void);
void result_show(void);
void score_add(void);
void score_points(uint16_t n);
void event_end(void);
void clear_field(void);
void blink_start(void);
extern uint8_t crowd_there, crowd_scores, crowd_up;
void crowd_cheer(void);
void cheer(uint8_t x);
void podium_cheer(uint8_t x);
void despair(uint8_t x);

/* ---- texts: an equal text that is written again goes away ---- */

/* a: the original's bytes: place, then characters, then 0xFF. */
enum { F_WIDE, F_THIN, F_SMALL, F_HEAVY, F_ROM, F_DIAL, F_COMMA, F_DOT, F_TOP };
#define CELLS 0x80              /* the place is a row and a column, not a pixel row */
void text(uint16_t a, uint8_t font);
void bands(uint16_t a);         /* the colours of the rows */
void big(uint8_t n, uint8_t row, uint8_t col);  /* a digit of two rows */

/* scenes that the view draws */
enum { S_BLACK, S_TITLE, S_NAMES, S_BOARD, S_PODIUM, S_SCORE, S_EVENT, S_FIELD, S_DISCUS, S_DISCUS_FAR };
void scene(uint8_t s);
void speed_bar(uint8_t v, uint8_t row);
void light(uint8_t n, uint8_t on);

/* sounds */
void tune(uint16_t a);          /* the game waits for its end */
void beep(uint8_t n);           /* 0 a letter, 1 a letter that is chosen, 2 a new key */
void gun(void);
void noise(void);               /* the crowd, for one of its two pictures */

/* the machine */
#define KEYS_SELF 1             /* the player's own keys, 2 Kempston, 3 Protek, 4 Sinclair */
uint8_t menu_key(void);         /* 1 to 5 while that key is down, 0 for none */
uint8_t yes_key(void);          /* 1 for Y, 2 for N */
void keys_choose(uint8_t control);
uint8_t key_code(void);         /* the code of the key that is down in the original's order, 0xFF for none */
void key_set(uint8_t n, uint8_t code);

/* ---- the events and the flow ---- */

void hundred_run(void);
void hurdles_run(void);
void four_run(void);
void fifteen_run(void);
void long_jump(void);
void high_jump(void);
void pole_vault(void);
void shot(void);
void javelin(void);
void discus(void);
/* The limit of each event, which gets harder each time round. */
enum { E_HUNDRED, E_LONG, E_SHOT, E_HIGH, E_FOUR, E_HURDLES, E_VAULT, E_DISCUS, E_JAVELIN, E_FIFTEEN };
extern uint16_t most[10];
void limits_first(void);
void event_run(uint8_t event);  /* E_, from any bank */

extern uint8_t name_now, name_at;       /* the letter under the frame, and the place it goes to */
void day_run(void);             /* one day; the machine leaves it when the player does */

#endif
