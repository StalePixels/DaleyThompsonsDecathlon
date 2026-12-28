/* The rules on a computer.
 * usage: host TAPE DAY EVENT KEYS RUN FRAMES [SYNC]
 * KEYS and RUN are as in original.lua, with frames from the start of the event.
 * With a file SYNC, of lines "FRAME ADDRESS GAP COUNT", the time between two
 * places of the log is the original's and not that of the rules.
 * It writes the state at the same places as the original's log. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rules.h"

static uint8_t mem[65536];
static const char *key_text_, *run_text;
static long frames_, last;
static FILE *sync_;
extern uint8_t no_work;

uint8_t g(uint16_t a) { return mem[a]; }
uint16_t g2(uint16_t a) { return mem[a] | mem[(uint16_t)(a + 1)] << 8; }
void p(uint16_t a, uint8_t v) { mem[a] = v; }
void p2(uint16_t a, uint16_t v) { mem[a] = v; mem[a + 1] = v >> 8; }

uint8_t keys(void)
{
    static char down[16];
    long f, t, to, per;
    char k[16];
    const char *s;
    int n;
    uint8_t v = 0;

    strcpy(down, "-");
    for (s = key_text_; sscanf(s, " %ld:%15s%n", &f, k, &n) == 2; s += n)
        if (frames_ >= f)
            strcpy(down, k);
    for (s = run_text; sscanf(s, " %ld-%ld/%ld%n", &t, &to, &per, &n) == 3; s += n)
        if (frames_ >= t && frames_ < to)
            strcpy(down, (frames_ - t) / per % 2 ? "M" : "N");
    if (strchr(down, 'N')) v |= K_LEFT;
    if (strchr(down, 'M')) v |= K_RIGHT;
    if (strchr(down, 'S')) v |= K_JUMP;
    return v;
}

void log_state(uint16_t a)
{
    static int seen;
    int i, gap, count;
    long f;

    if (sync_) {
        if (fscanf(sync_, "%ld %*s %d %d", &f, &gap, &count) != 3) exit(0);
        while (frames_ < f) halts(1);
        if (irq == IRQ_AUTO || irq == IRQ_DEMO) {
            auto_gap = gap;
            auto_count = count;
            if (!seen++) stroke = 0;    /* from the ticks of the line above */
        }
    }
    printf("%ld %04x %02x %04x %02x %02x", frames_, a, speed, passes, line_x, angle);
    printf(" ");
    for (i = 0; i < 5; ++i) printf("%02x", digits[i]);
    for (i = 0; i < 15; ++i) {
        if (i == 2) i = 9;
        printf(" %02x%02x%02x", mover[i].y, mover[i].x, mover[i].phase);
        if (i < 2 || i == 9) printf("%04x", mover[i].pic);
    }
    printf(" %02x%02x\n", mark[0], mark[1]);
}

/* DECATHLON_PICTURES is a file for the pictures that show: address, width, height, ink. */
static void pictures(void)
{
    static uint8_t seen[65536];
    static FILE *f;
    int i;

    if (!getenv("DECATHLON_PICTURES")) return;
    if (!f) f = fopen(getenv("DECATHLON_PICTURES"), "a");
    for (i = 0; i < SHOWN; ++i)
        if (shown[i].kind == T_PICTURE && !seen[shown[i].pic]) {
            seen[shown[i].pic] = 1;
            fprintf(f, "%d %04x %d %d %d\n", day, shown[i].pic, shown[i].a, shown[i].b, shown[i].ink);
        }
}

/* DECATHLON_TICKS is a file for the state at each tick, as test/next reads it. */
static void tick_log(void)
{
    static FILE *f;
    int i;

    if (!getenv("DECATHLON_TICKS")) return;
    if (!f) f = fopen(getenv("DECATHLON_TICKS"), "w");
    fprintf(f, "%u %02x %04x %02x %02x ", ticks, speed, passes, line_x, angle);
    for (i = 0; i < 5; ++i) fprintf(f, "%02x", digits[i]);
    fprintf(f, " %d\n", qualified);
}

void tick(void)
{
    pictures();
    tick_log();
    if (++frames_ > last) exit(0);
}

void text(uint16_t a, uint8_t font) { (void)a; work(font == F_SMALL ? 9000 : 7000); }
void bands(uint16_t a) { (void)a; work(20000); }
void big(uint8_t n, uint8_t row, uint8_t col) { (void)n; (void)row; (void)col; }
void scene(uint8_t s) { (void)s; }
void speed_bar(uint8_t v, uint8_t row) { (void)v; (void)row; work(10000); }
void event_run(uint8_t e) { (void)e; }
void light(uint8_t n, uint8_t on) { (void)n; (void)on; }
void tune(uint16_t a) { (void)a; }
void beep(uint8_t n) { (void)n; }
/* the program's sounds take real time and no ticks */
void gun(void) { }
void noise(void) { }
uint8_t menu_key(void) { return 0; }
uint8_t yes_key(void) { return 2; }
void keys_choose(uint8_t c) { (void)c; }
uint8_t key_code(void) { return 0xFF; }
void key_set(uint8_t n, uint8_t c) { (void)n; (void)c; }


void records_swap(uint16_t a);

int main(int argc, char **argv)
{
    static void (*const event[10])(void) = { hundred_run, long_jump, shot, high_jump, four_run,
        hurdles_run, pole_vault, discus, javelin, fifteen_run };
    static const uint16_t best[10] = { 0x67A1, 0x67C4, 0x67E7, 0x680A, 0x682D, 0x680B, 0x682E, 0x6851, 0x6874, 0x6899 };
    FILE *f;
    int n;

    if (argc < 7) return 2;
    f = fopen(argv[1], "rb");
    day = atoi(argv[2]);
    n = atoi(argv[3]);
    key_text_ = argv[4];
    run_text = argv[5];
    last = atol(argv[6]);
    fseek(f, day == 1 ? 265 : 49083, SEEK_SET);
    if (fread(mem + 0x4000, 1, 48616, f) != 48616) return 2;
    fclose(f);
    if (argc > 7) {
        sync_ = fopen(argv[7], "r");
        no_work = 1;
    }
    rules_first();
    strides_table = 0x7707;
    limits_first();
    foot[0] = foot[1] = 1;
    auto_count = 5;
    runner_set(0x86C0, 0x7627, 0);
    crowd_scores = !getenv("DECATHLON_TICKS") && (n % 5 == 2 || n % 5 == 3);     /* test/next puts each event first */
    if (getenv("DECATHLON_DEMO")) {
        demo = atoi(getenv("DECATHLON_DEMO"));
        auto_gap = 0x27;
        auto_count = 8;
    }
    frames_ = 0;
    records_swap(best[n]);
    if (!demo) mover_get(9, day == 1 ? 0x6373 : 0x6389);
    event[n]();
    log_state(0);
    printf("end %d %d %.7s\n", qualified, result, mem + 0x8624);
    return 0;
}
