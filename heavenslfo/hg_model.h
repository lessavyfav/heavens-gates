/* HEAVEN'S GATES: the gate model, shared by the effect (heavensgates.c), its screen (hg_screen.c) and the host tests.
 * Plain C, integers only, no OP-1 calls.
 *
 * A pattern marks some of its 16 steps (32 for the two-bar ones). Each marked step starts one cycle of an LFO, which
 * runs until the next marked step (round the end of the pattern to the first one). Within a cycle the LFO plays a shape
 * of a width: SQU stays open for the width; SIN / TRI peak there (0 falls from the top, 100 % rises to it); SAW rises
 * over the whole cycle and WAS (SAW backwards) falls, the width bending the curve: 0 % extreme exponential, 50 %
 * straight, 100 % extreme log. The gain is 1 - depth x (1 - shape). Swing shifts every odd step; rotate slides the
 * pattern by whole steps. MODE: NORM, FLIP (the shape inverted: open where it was shut) or HOLD (the gate held open).
 * A push gives every cycle its own random value for one control (the rolls): shapes, widths or depths, or each pass of
 * the pattern its own rotation (8 passes, then they repeat).
 *
 * Units: positions in a pattern are Q16 steps (one step = 65536, 16 steps = 2^20, 32 steps = 2^21); beats are Q16 beats,
 * counted modulo HG_BEATS (a multiple of every rate's pattern length and of 8 passes, so nothing jumps when they wrap);
 * levels, widths and depths are Q15 (0..32767).
 * Copyright (C) 2026 the Heaven's Gates authors. GPL-3.0-or-later with the OP-1 firmware permission (see LICENSE and NOTICE). */
#ifndef HG_MODEL_H
#define HG_MODEL_H
#include <stdint.h>

#define HG_STEPS   16                        /* a bar */
#define HG_MAXSTEPS 32                       /* the two-bar patterns */
#define HG_ONE     65536                     /* one step, Q16 */
#define HG_BAR     (HG_STEPS * HG_ONE)        /* 2^20 */
#define HG_BEATS   6144                      /* beats are counted modulo this (32 steps at 2/1 x 8 passes = 2048; x 3 for the
                                                triplets); was 1536 before 2/1 and 1/1 (the LFO 0.19) */
#define HG_BEATS_Q (HG_BEATS * 65536)
#define HG_NPAT    35
#define HG_NRATES  9                          /* 1/2 1/4 1/8 1/8T 1/16 1/16T 1/32, then 1/1 and 2/1 (the LFO 0.19) */
#define HG_SHAPE_N 5                         /* SQU, SIN, TRI, SAW, WAS */
#define HG_PASSES  8                         /* random rotations: one per pass, repeating every 8 */
#define HG_SWING_MIN 25                      /* swing 25..75 %: below 50 the odd steps come early */
#define HG_SWING_N 51
#define HG_ROT_N   31                        /* rotate -15..+15: word 7 field 0..30, 15 = 0 (0.14; 0..15 before) */
#define HG_ROT_MAX 15
#define HG_WIDTH_SNAP 344                    /* WIDTH within this of 50 % (1.05 %) reads as 50 %: R246's detents can miss it */
#define HG_HOLD_SAMPLES 220                  /* SAW / WAS hold the top this long (5 ms): the declick (1.2 ms) reaches it */
enum { HG_SQU, HG_SIN, HG_TRI, HG_SAW, HG_WAS };
enum { HG_FLIP, HG_NORM, HG_HOLD };          /* MODE: turn left to FLIP (the gate inverted), right to HOLD (open) */
#define HG_MODE_N 3
enum { HG_R_SHAPE = 1, HG_R_ROT = 2, HG_R_WIDTH = 4, HG_R_DEPTH = 8 };   /* the rolls (a push turns one on) */
#define HG_R_PUSHES (HG_R_SHAPE | HG_R_ROT | HG_R_WIDTH | HG_R_DEPTH)

extern const char *const hg_shape_name[HG_SHAPE_N];
extern const char *const hg_rate_name[HG_NRATES];
const char *hg_pat_name(int i);
uint32_t hg_pat_bits(int i);
int hg_pat_len(int i);                       /* 16 or 32 steps */

typedef struct {                             /* the settings, read from the words */
    uint8_t pat, shape, mode, rate, swing;   /* rate index (1/2 .. 1/32), swing 25..75 % */
    int8_t rot;                              /* rotate -15..+15 steps (later / earlier) */
    int16_t width, depth;                    /* Q15 */
    uint8_t rnd;                             /* HG_R_* rolls in use (pushes) */
    int32_t hold;                            /* SAW / WAS: the top held this long, Q16 steps (0: none; hg_hold_steps) */
} hg_set;

typedef struct {                             /* the rolls of one FX position, indexed by the step that starts a cycle */
    uint8_t shape[HG_MAXSTEPS], rot[HG_PASSES];
    int16_t width[HG_MAXSTEPS], depth[HG_MAXSTEPS];   /* Q15 */
} hg_rolls;

typedef struct {                             /* the cycles of one pattern, for one rotation */
    uint8_t n, len;                          /* cycles; the pattern's steps */
    int32_t span;                            /* len steps, Q16 */
    uint8_t src[HG_MAXSTEPS];                /* the pattern step that starts the cycle (indexes the rolls) */
    int32_t at[HG_MAXSTEPS], end[HG_MAXSTEPS];   /* start and end, Q16 steps; the last ends at the first + span */
} hg_cycles;

typedef struct { int32_t f, lo, pk; uint16_t since; } hg_ear;   /* the KEY listener (levels Q8 of Q15) */

/* the words -> settings: q[0..3] the page-1 knobs (0..32767), w5 / w6 / w7 the Shift words (raw) */
void hg_read(hg_set *s, const int32_t q[4], int32_t w5, int32_t w6, int32_t w7);
int hg_rotation(const hg_set *s, const hg_rolls *r, int pass);  /* the rotation of a pass */
int32_t hg_step_at(int i, int swing);                         /* where step i starts, Q16 steps */
int hg_step_index(int32_t q, int swing, int len);             /* the step under way at q */
void hg_cycles_build(hg_cycles *c, uint32_t bits, int len, int rot, int swing);
/* a division kept to step from (0.48, Chop And Punch's speed lesson 4, widened): x / d exactly as C divides it, for any
 * int32 x and d >= 1. While x >= 0 (and d <= 2^30), the last answer is kept with its remainder (q d + r = x, 0 <= r < d),
 * and so are the last four moves' quotients and remainders (a window's columns move by a few sizes). When the caller's
 * x moves on by one of those again, that is two adds and a carry; a new move, a new d or x < 0 divides. One per caller
 * and thread: hg_gate_m's u (its place in the cycle) and its shape's slope, and the clock's phase */
#define HG_DM_S 4
typedef struct { int32_t d, x, q, r, sa[HG_DM_S], sq[HG_DM_S], sr[HG_DM_S]; uint8_t sn; } hg_dv;
static inline __attribute__((always_inline)) int32_t hg_dv_div(hg_dv *m, int32_t x, int32_t d)
{
    if (x >= 0 && d == m->d) {
        const int32_t diff = x - m->x, a = diff < 0 ? -diff : diff;   /* (x, m->x in 0..2^31 - 1: no overflow) */
        int32_t aq = 0, ar = -1;
        for (int k = 0; k < HG_DM_S; k++) if (a == m->sa[k]) { aq = m->sq[k]; ar = m->sr[k]; break; }
        if (ar < 0) {
            aq = a / d;
#ifdef __bfin__
            __asm__ ("" : "+d"(aq));                    /* (else GCC makes the remainder a second libgcc call) */
#endif
            ar = a - aq * d;
            const int k = m->sn; m->sa[k] = a; m->sq[k] = aq; m->sr[k] = ar; m->sn = (uint8_t)((k + 1) & (HG_DM_S - 1));
        }
        int32_t q = m->q, r = m->r;
        if (diff >= 0) { q += aq; r += ar; if (r >= d) { r -= d; q++; } }
        else { q -= aq; r -= ar; if (r < 0) { r += d; q--; } }
        m->x = x; m->q = q; m->r = r;
        return q;
    }
    int32_t q = x / d;
    if (x < 0 || d > 0x40000000) return q;              /* (not kept: C's remainder is negative there; r + d must fit) */
#ifdef __bfin__
    __asm__ ("" : "+d"(q));
#endif
    m->d = d; m->x = x; m->q = q; m->r = x - q * d;
    for (int k = 0; k < HG_DM_S; k++) m->sa[k] = -1;
    return q;
}
/* the gate at q (Q16 steps in the pattern): returns the shape at full depth (Q15); *gain = the gain at the set depth.
 * hg_gate_m: the same, its divisions stepped from m's (0.48; m: the caller's own, zeroed to start): the place in the
 * cycle (u), the shape's slope (f) and SAW / WAS's hold, kept as its inputs were */
typedef struct { hg_dv u, f; int32_t hk, hd, hv; } hg_dm;
int32_t hg_gate(const hg_set *s, const hg_rolls *r, const hg_cycles *c, int32_t q, int32_t *gain);
int32_t hg_gate_m(const hg_set *s, const hg_rolls *r, const hg_cycles *c, int32_t q, int32_t *gain, hg_dm *m);
int hg_cycle_of(const hg_cycles *c, int32_t q);              /* the cycle under way at q (its start step: c->src[k]) */
/* beats (Q16, 0..HG_BEATS_Q) at a rate, for a pattern of len steps -> the pass (0..7) and the position (Q16 steps) */
void hg_where(int32_t beats, int rate, int len, int *pass, int32_t *q);
/* HG_HOLD_SAMPLES as Q16 steps at a rate, for a beat advance of dbp (Q16 beats a 64-sample block) */
int32_t hg_hold_steps(int rate, int32_t dbp);
uint32_t hg_lcg(uint32_t *seed);
void hg_roll(hg_rolls *r, int what, uint32_t *seed);          /* new values for one HG_R_* control */
void hg_rolls_init(hg_rolls *r, uint32_t *seed);
/* KEY: one 64-sample block's peak (0..32767) -> 1 when it hears a new sound (unused since 0.3) */
int hg_hear(hg_ear *e, int32_t peak);
void hg_ear_reset(hg_ear *e);
#endif
