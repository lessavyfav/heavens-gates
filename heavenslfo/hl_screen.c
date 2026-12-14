/* HEAVEN'S GATES (the LFO): its LFO page (GUI thread), drawn in code over an empty SVG, in the effect's layout:
 *   HEAVENS GATES at the top left, size 12 at (8, 5) (the stock font has no apostrophe); after it CLICK FOR SETTINGS in
 *   dim red, the red encoder's colour (its push opens the settings page), or on the settings page SETTINGS in orange
 *   the pattern window, x 8..312 (19 units a step, 9.5 for the two-bar patterns), the same on both pages: dark blue the
 *   full waveform, light blue the current range (window(), below), a white dot riding the light edge where the gate is
 *   now; under it the 16 (32) steps, the playing one white
 *   the main page's two rows of the four encoders: the page row boxed and bright, the Shift row dim; with Shift held the
 *   box and the colours move to the Shift row. A control a push made random reads ???, one STEP's segments have of
 *   their own CUST (0.27). The settings page: target,
 *   offset, trigger, polarity (as the main page, blue the long list, green amounts, white the short list); its Shift
 *   row is destination 2 (target 2, depth 2, rate 2, polarity 2; off until a target is picked), and with Shift held
 *   the window shows destination 2's range. Destination 2's dot rides at its own position: RATE 2 may differ
 * R246 draws LFO OFF over it while the slot's LFO is off. The page opens on the main page (the settings page closes
 * when the page has been away for 0.6 s: 400 ticks).
 * Copyright (C) 2026 the Heaven's Gates authors. GPL-3.0-or-later with the OP-1 firmware permission (see LICENSE and NOTICE). */
#include "op1_plugin.h"
#include "op1_synth.h"                                   /* the firmware text objects */
#include "seq/seq_text.h"
#include "hg_model.h"
#include "hl_words.h"
#include "hl_lfo.h"
#include "hl_steps.h"
#include "hl_store.h"
#pragma GCC push_options
#pragma GCC optimize("Os", "no-tree-loop-distribute-patterns")   /* GUI code: size, not speed; no memset / memcpy calls */

static const uint8_t C_WHITE[4] = { 0xFF, 0xFF, 0xFF, 0xFF }, C_BLUE[4] = { 0x69, 0x8E, 0xFF, 0xFF },
    C_GREEN[4] = { 0x00, 0xED, 0x95, 0xFF }, C_LGREY[4] = { 0xB0, 0xB0, 0xBC, 0xFF }, C_ORANGE[4] = { 0xFF, 0x5B, 0x37, 0xFF },
    C_GREY[4] = { 0x73, 0x74, 0x7F, 0xFF }, C_LEAK[4] = { 0x36, 0x4B, 0x92, 0xFF },
    C_NOW[4] = { 0x8C, 0x8C, 0x96, 0xFF },   /* the playing step's line, 55 % white (0.44, Tim: the dot is the main feedback) */
    D_BLUE[4] = { 0x44, 0x5C, 0xA6, 0xFF }, D_GREEN[4] = { 0x00, 0x9A, 0x61, 0xFF }, D_LGREY[4] = { 0x72, 0x72, 0x7A, 0xFF },
    D_ORANGE[4] = { 0xA6, 0x3B, 0x24, 0xFF },   /* the dims: 65 % of the brights (0.43, Tim's pick from 0.42's trial) */
    W_DIM[4] = { 0x2A, 0x37, 0x60, 0xFF }, D_LEAK[4] = { 0x15, 0x1C, 0x38, 0xFF };   /* STEP's other segments */
static const uint8_t *const BRIGHT[4] = { C_BLUE, C_GREEN, C_LGREY, C_ORANGE };
/* destination 2's playhead (0.18): quad's lilac, a pale blue-grey, where it is over black; black over the blues (0.19) */
static const uint8_t C_LILAC[4] = { 0xAE, 0xB1, 0xDC, 0xFF };
#ifdef OP1_HOST
const uint8_t *host_dot2 = C_LILAC;                     /* the preview tries other shades */
#define C_DOT2 host_dot2
#else
#define C_DOT2 C_LILAC
#endif
static const uint8_t *const DIM[4] = { D_BLUE, D_GREEN, D_LGREY, D_ORANGE };

/* geometry (screen units), as HEAVEN'S GATES */
#define WX0 8
#define WX1 312
#define WTOP OP1_Q10(35.5)                              /* the top of the window */
#define WFL OP1_Q10(60)                                 /* the floor line's top (1 unit thick) */
#define UL_Y OP1_Q10(63.5)                              /* the step lines */
static const int16_t COL_X[4] = { 14, 99, 183, 268 };
#define T_HEAD 12
#define T_LABEL 11
static const int16_t ROW_Y[2][2] = { { 77, 92 }, { 113, 128 } };
static const int32_t BOX_Y[2][2] = { { OP1_Q10(71), OP1_Q10(107) }, { OP1_Q10(107), OP1_Q10(143) } };
/* the target's knob dot after INST / DRUM / FX: the word's width at size 11 (the OP-1 font), units */
#define KNOB_D OP1_Q10(5.5)                             /* the knob's circle: its diameter, 3.5 units after the word, */
#define KNOB_CY(y) (OP1_Q10(y) + OP1_Q10(5.3))          /* centred on the capitals (0.2 + 10.2 / 2 below the text's y) */

/* the still part's signature (0.47): with dry set, the text and the other still drawing (ntext, back_s, knob_dot, box)
 * only hash what they would draw */
static uint8_t dry;
static uint32_t sig_h;
static void sig(uint32_t v) { sig_h = (sig_h ^ v) * 0x01000193u; }

/* text slots: each keeps its place, size and colour from its first use (both pages share the rows' slots) */
#define S_TITLE 0
#define S_SET 1                                         /* the header (0.34, Tim): SETTINGS lit, */
#define S_HINT 34                                       /* SETTINGS dim, */
#define S_STEPS 35                                      /* STEPS lit, STEPS dim, */
#define S_STEPS_D 36
#define S_LT 37                                         /* the "<" (a unit low: the font's sits a hair high) and PUSH */
#define S_PUSH 38
#define S_LABEL(row, col, part, dim) (2 + ((((row) * 4 + (col)) * 2 + (part)) * 2) + (dim))
#ifdef HL_CPU                                           /* the timing build's readout, in the title's place */
#define S_CPU_A 39
#define S_CPU_S 40
#define S_CPU_K 41                                      /* (0.49) the applies, green */
#define S_CPU_N 42                                      /* (0.49) how many applies, grey */
#define S_CPU_P 43                                      /* (0.49) the probe, orange */
#define NSLOTS 44
#else
#define NSLOTS 39
#endif
#ifdef OP1_HOST
void host_text(int x, int y, int size, int align, const char *s, const uint8_t *c);
#else
static uint32_t tobj[NSLOTS][OP1_TEXT_SIZE / 4];
static uint8_t tmade[NSLOTS];
static char tcache[NSLOTS][20];
static const int32_t ident[9] = { 1024, 0, 0, 0, 1024, 0, 0, 0, 1024 };
#endif
static void ntext(void *r, int slot, int x, int y, int size, int align, const char *s, const uint8_t *c)
{
    char b[20]; int n = 0;                              /* up to 19 characters ("click for settings": 18) */
    for (; s[n] && n < 19; n++) b[n] = (char)(s[n] >= 'A' && s[n] <= 'Z' ? s[n] + 32 : s[n]);
    b[n] = 0;
    if (slot >= NSLOTS) return;
    if (dry) {
        sig((uint32_t)slot << 24 ^ (uint32_t)x << 12 ^ (uint32_t)y); sig((uint32_t)size << 8 ^ (uint32_t)align); sig((uint32_t)(uintptr_t)c);
        for (int i = 0; i < n; i++) sig((uint8_t)b[i]);
        sig(0x100u);
        return;
    }
#ifdef OP1_HOST
    (void)r; if (n) host_text(x, y, size, align, b, c);
#else
    if (!tmade[slot]) { if (!n) return; op1_text_ctor_a(tobj[slot], OP1_Q10(x), y, size, c, align); tmade[slot] = 1; }
    int same = 1;
    for (int i = 0; i <= n; i++) if (tcache[slot][i] != b[i]) { tcache[slot][i] = b[i]; same = 0; }
    if (!same) op1_text_set(tobj[slot], tcache[slot]);
    if (n) op1_text_draw(tobj[slot], r, ident);
#endif
}
/* WAS is SAW played backwards, so the page writes it as SAW in a mirror: WA, then a backward S (0.23, Tim). R246's
 * text draw only moves its glyphs (0.23 drew "saw" through a mirroring matrix and the OP-1 moved the word, unmirrored:
 * Tim's photo), so the S is drawn here with lines, built as the OP-1's S is: two half circles of half its width, top and
 * bottom, joined by a spine; here mirrored, with square ends as the font's strokes. WA and the S are SAW in a
 * mirror, so the S is fitted to Tim's close-ups of 0.25's WAS and of the stock SAW (0.26): the A-to-S centres as the
 * stock S-to-A (8.64 units), the stock S's ink box against the A, its 1.6 px strokes (0.25's 2 px read 26 % heavier
 * than the text; 0.24's 1.2 px grey). 0.24 and 0.25 stood at 21.96 and 20.55. */
#define BS_DX OP1_Q10(19.92)
#define BS_W  OP1_Q10(5.7)
#define BS_H  OP1_Q10(11.58)
#define BS_DY (-OP1_Q10(0.68))
#ifdef OP1_HOST
#define BS_LW OP1_Q10(1.65)                             /* line widths are device px: the preview's text weight (1.4 units) */
#else
#define BS_LW OP1_Q10(1.6)                              /* device px: the OLED's text strokes (Tim's close-ups) */
#endif
#define BS_CAP (BS_LW * 1024 / 2408)                    /* half a stroke in units (1.175 device px a unit): the square ends */
static const int16_t ARC_C[13] = { 1024, 989, 887, 724, 512, 265, 0, -265, -512, -724, -887, -989, -1024 };   /* 15 deg */
static const int16_t ARC_S[13] = { 0, 265, 512, 724, 887, 989, 1024, 989, 887, 724, 512, 265, 0 };
static void back_s(void *r, int x, int y, const uint8_t *c)
{
    if (dry) { sig(0xB5000000u ^ (uint32_t)x << 12 ^ (uint32_t)y); sig((uint32_t)(uintptr_t)c); return; }
    const int32_t x0 = OP1_Q10(x) + BS_DX, y0 = OP1_Q10(y) + BS_DY, rr = BS_W / 2;
    op1_pt p[1 + 13 + 8 + 12 + 1];
    int n = 0;
    p[n++] = (op1_pt){ x0 + BS_W, y0 + BS_H - rr - BS_CAP };   /* the lower end's square cap */
    for (int i = 0; i < 13; i++)                        /* the bottom bowl: right, down round, to the left */
        p[n++] = (op1_pt){ x0 + rr + rr * ARC_C[i] / 1024, y0 + BS_H - rr + rr * ARC_S[i] / 1024 };
    const int32_t ax = x0, ay = y0 + BS_H - rr, bx = x0 + BS_W, by = y0 + rr, k = (BS_H - 2 * rr) / 2;
    for (int i = 1; i <= 8; i++) {                      /* the spine: up to the right, upright at both ends (cubic) */
        const int32_t t = i * 128, u = 1024 - t;        /* Q10 */
        const int32_t b0 = u * u / 1024 * u / 1024, b1 = 3 * u * u / 1024 * t / 1024, b2 = 3 * u * t / 1024 * t / 1024, b3 = t * t / 1024 * t / 1024;
        p[n++] = (op1_pt){ (b0 * ax + b1 * ax + b2 * bx + b3 * bx) / 1024,
                           (b0 * ay + b1 * (ay - k) + b2 * (by + k) + b3 * by) / 1024 };
    }
    for (int i = 1; i < 13; i++)                        /* the top bowl: up round, to the left */
        p[n++] = (op1_pt){ x0 + rr + rr * ARC_C[i] / 1024, y0 + rr - rr * ARC_S[i] / 1024 };
    p[n++] = (op1_pt){ x0, y0 + rr + BS_CAP };          /* the upper end's square cap */
    for (int i = 1; i < n; i++) op1_raster_line(r, &p[i - 1], &p[i], BS_LW, c);
}

static int32_t s_scale, s_xoff;
static int px_of(int32_t xq10) { return (int)((xq10 * s_scale / 1024 + s_xoff) >> 10); }
static int row_of(int32_t yq10) { return (int)((yq10 * s_scale / 1024 + 512) >> 10); }
/* device px -> units (sq_unit) from tables, per panel (0.47): sq_unit divides by the panel's scale, a libgcc division
 * (about 190 cycles), and a bar took seven. ut_x[p] / ut_y[r]: whole px; ut_xh[n] / ut_yh[n]: n half px (the bars'
 * middles). bars_ok: every whole px comes back to itself through sq_snap, so a bar of whole px (vbar_px) can hand
 * sq_vbar's own line to the raster without it (else sq_vbar, as before) */
#define UT_X 404                                        /* device columns (400 on the widest panel) */
#define UT_Y 204                                        /* device rows (200) */
static int32_t ut_x[UT_X], ut_y[UT_Y], ut_xh[2 * UT_X], ut_yh[2 * UT_Y], ut_scale = -1, ut_xoff;
static uint8_t bars_ok;
static void unit_tabs(void)
{
    if (ut_scale == s_scale && ut_xoff == s_xoff) return;
    ut_scale = s_scale; ut_xoff = s_xoff; bars_ok = 1;
    for (int i = 0; i < 2 * UT_X; i++) { ut_xh[i] = sq_unit((int32_t)i << 9, 1); if (!(i & 1)) ut_x[i >> 1] = ut_xh[i]; }
    for (int i = 0; i < 2 * UT_Y; i++) { ut_yh[i] = sq_unit((int32_t)i << 9, 0); if (!(i & 1)) ut_y[i >> 1] = ut_yh[i]; }
    for (int i = 0; i < UT_X; i++) if (sq_snap(ut_x[i], 0, 1) != (int32_t)i << 10) bars_ok = 0;
    for (int i = 0; i < UT_Y; i++) if (sq_snap(ut_y[i], 0, 0) != (int32_t)i << 10) bars_ok = 0;
}
static int32_t ux(int px) { return (unsigned)px < UT_X ? ut_x[px] : sq_unit((int32_t)px << 10, 1); }
static int32_t uy(int row) { return (unsigned)row < UT_Y ? ut_y[row] : sq_unit((int32_t)row << 10, 0); }
/* sq_linemin with its sq_unit looked up (0.48: three libgcc divisions a line). sq_snap gives whole or half px, whose
 * sq_unit the half-px tables hold; anything else (off the tables) goes to sq_unit as before */
static int32_t uq(int32_t p, int xa)
{
    const int32_t h = p >> 9;
    if (p >= 0 && !(p & 511) && h < (xa ? 2 * UT_X : 2 * UT_Y)) return xa ? ut_xh[h] : ut_yh[h];
    return sq_unit(p, xa);
}
static void line_min(void *r, int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t w, const uint8_t *c, int32_t min)
{
    int32_t n = (w + 512) >> 10, odd;
    if (n < min) n = min;
    odd = n & 1;
    if (y0 == y1) {
        int32_t a = sq_snap(x0, 0, 1), b = sq_snap(x1, 0, 1);
        if (a == b && x0 != x1) b += x1 > x0 ? 1024 : -1024;
        x0 = uq(a, 1); x1 = uq(b, 1); y0 = y1 = uq(sq_snap(y0, odd, 0), 0);
    } else if (x0 == x1) {
        int32_t a = sq_snap(y0, 0, 0), b = sq_snap(y1, 0, 0);
        if (a == b) b += y1 > y0 ? 1024 : -1024;
        y0 = uq(a, 0); y1 = uq(b, 0); x0 = x1 = uq(sq_snap(x0, odd, 1), 1);
    }
    sq_rline(r, x0, y0, x1, y1, n << 10, c);
}
/* a step's width in units for a pattern of len steps, kept per len (0.48: a libgcc division each frame and playhead) */
static int32_t su_of(int len)
{
    static int32_t t[HG_MAXSTEPS + 1];
    if ((unsigned)len > HG_MAXSTEPS) return OP1_Q10(WX1 - WX0) / len;
    if (!t[len]) t[len] = OP1_Q10(WX1 - WX0) / len;
    return t[len];
}
/* sq_vbar(ux(pa), uy(a), ux(pb), uy(b)) for pa < pb, a < b: the same line to the raster, from the tables */
static void vbar_px(void *r, int pa, int pb, int a, int b, const uint8_t *c)
{
    if (!bars_ok || pa < 0 || a < 0 || pb >= UT_X || b >= UT_Y) { sq_vbar(r, ux(pa), uy(a), ux(pb), uy(b), c); return; }
    if (pb - pa > b - a) sq_rline(r, ut_x[pa], ut_yh[a + b], ut_x[pb], ut_yh[a + b], (int32_t)(b - a) << 10, c);
    else sq_rline(r, ut_xh[pa + pb], ut_y[a], ut_xh[pa + pb], ut_y[b], (int32_t)(pb - pa) << 10, c);
}

static uint8_t gap[420];
#ifdef OP1_HOST
int host_screen;
#define CUR_SCREEN() host_screen
#else
#define CUR_SCREEN() (*(volatile int32_t *)0x018B65C8)          /* the current screen id (op1_input.screen) */
#endif
#ifdef OP1_HOST
int host_heavy;                                         /* the preview: the frame governor's 2-column drawing */
#define GFX_HEAVY() host_heavy
#else
#define GFX_HEAVY() op1_gfx_heavy()
#endif
static int win_wide = 1;                                /* how window() drew this frame: a column, or pairs when heavy */
/* a 1 px gap at each cycle start between two SQU cycles, which would otherwise run together into one block. Not at the
 * other shapes' (0.22, Tim's photos): FLIP turns TRI and SIN over, so their cycles meet at the top and the gap cut a
 * black line down through every peak; NORM's meet at the floor, where it showed nothing */
static void gaps(const hg_set *st, const hg_rolls *ro, const hg_cycles *c, int p0, int p1)
{
    for (int i = 0; i < p1 - p0 && i < (int)sizeof gap; i++) gap[i] = 0;
    for (int i = 0; i < c->n; i++) {
        const int k = i ? i - 1 : c->n - 1;                             /* the cycle that ends here */
        const int rs = st->rnd & HG_R_SHAPE;
        const int a = rs ? ro->shape[c->src[k]] % HG_SHAPE_N : st->shape, b = rs ? ro->shape[c->src[i]] % HG_SHAPE_N : st->shape;
        if (a != HG_SQU || b != HG_SQU) continue;
        const int g = px_of(OP1_Q10(WX0) + (c->at[i] % c->span) * (WX1 - WX0) / (64 * c->len)) - p0;
        if (g >= 0 && g < (int)sizeof gap) gap[g] = 1;
    }
}
static int32_t q_at(int px, int wide, const hg_cycles *c)   /* the pattern position (Q16 steps) under a column */
{
    const int h = 2 * px + wide;                        /* (px << 10) + 512 x wide: h half px */
    const int32_t t = ((unsigned)h < 2 * UT_X ? ut_xh[h] : sq_unit(((int32_t)px << 10) + 512 * wide, 1)) - OP1_Q10(WX0);
    if (t <= 0) return 0;                               /* (t x 64 x len / 304 <= 0 as C divides: 0 after the clamp) */
    uint32_t a = (uint32_t)t * 64u * c->len;            /* < 2^29 x 2: unsigned, so a multiply, not libgcc (0.47) */
#ifdef __bfin__
    __asm__ ("" : "+d"(a));                             /* (else GCC sees the signed division again) */
#endif
    const int32_t q = (int32_t)(a / (uint32_t)(WX1 - WX0));
    return q > c->span - 1 ? c->span - 1 : q;
}
/* the window, both pages (0.15, Tim's sketch): the gate as a waveform filled from a line, dark blue the full waveform
 * (depth 100 %, no offset), light blue the current range (the set depth and offset). The window's height is the
 * target's whole reach (a knob's range, full level, 24 semitones). Filled from the target's own setting as an audio
 * waveform: the floor for +, the middle for +-, the top for - (0.29, Tim: the full waveform turned over, the light
 * coming down from the top; before, - drew the level up from the floor). Light from the offset's line to the current
 * waveform, dark the rest of the full one and the offset's strip. */
static int rowq(int32_t q15) { return row_of(WFL - ((q15 * (WFL - WTOP)) >> 15)); }   /* 0 = floor, 32767 = top */
static int32_t clamp15(int32_t v) { return v < 0 ? 0 : (v > 32767 ? 32767 : v); }
static void bar(void *r, int pa, int pb, int a, int b, const uint8_t *c) { if (pb > pa && a < b) vbar_px(r, pa, pb, a, b, c); }
static int32_t full_mod(const hl_dest *d, int32_t s)              /* hl_mod at depth 100 %, no offset (no struct copy: */
{                                                                 /* it would call memcpy, which the core doesn't export) */
    return d->pol == HL_NEG ? s - 32767 : d->pol == HL_POS ? s : s - 16384;
}
/* CUSTOM (0.27): each segment drawn with its own polarity, target and depth (hl_seg_dest), one run of columns at a
 * time; in STEP the segments but the selected one (sel: its start step) dimmed */
typedef struct { hl_dest d; int own, neg, off, dim; int32_t z, o; } segv;
static void seg_view(segv *v, const hl_cfg *cf, int which, const hl_steps *st, int src, int sel)
{
    hl_seg_dest(cf, st, which, src, &v->d, &v->own);
    v->off = v->d.target >= HL_OFF;
    v->neg = v->d.pol == HL_NEG;
    v->z = v->neg ? 32767 : v->d.pol == HL_POS ? 0 : 16384;          /* the own setting: levels are z + modulation */
    v->o = v->off ? 0 : hl_div_range(32767 * v->d.offset, hl_range(v->d.target));   /* (no libgcc division, 0.47) */
    v->dim = sel >= 0 && src != sel;
}
/* the full and the current level at q: f, l (Q15 of the window) */
static hg_dm win_dm, look_dm;                          /* hg_gate's divisions stepped (0.48): the window's columns, the looks */
static void levels(const segv *v, const hg_set *g, const hg_rolls *ro, const hg_cycles *c, int32_t q, int32_t *f, int32_t *l, hg_dm *dm)
{
    int32_t gn;
    const int32_t w = hg_gate_m(g, ro, c, q, &gn, dm);
    if (v->off) { *f = *l = v->z; return; }
    *f = clamp15(v->z + full_mod(&v->d, w));
    *l = clamp15(v->z + hl_mod_dest(&v->d, v->own ? (g->mode == HG_HOLD ? 32767 : w) : gn));
}
/* fill()'s rows: [*t, *u) for the levels a, b (Q15); empty when *t >= *u */
static void rows_of(int32_t a, int32_t b, int *t, int *u)
{
    a = clamp15(a); b = clamp15(b);
    if (a == b) { *t = *u = 0; return; }
    *t = rowq(a > b ? a : b); *u = rowq(a > b ? b : a);
}
/* a run of window(): what its three fills drew (the offset's strip and the full waveform dark, the light range over
 * them), as at most two dark bars where the light doesn't go, then the light (0.47: 760 bars a frame became 380 for a
 * TRI at 100 %; the same pixels) */
static void run_fill(void *r, int pa, int pb, int32_t z, int32_t zo, int32_t f, int32_t l, const uint8_t *dark, const uint8_t *lit)
{
    int t1, u1, t2, u2, lt, lu;
    rows_of(z, zo, &t1, &u1); rows_of(z, f, &t2, &u2); rows_of(zo, l, &lt, &lu);
    int dt, du, et = 0, eu = 0;                         /* the dark rows: one span (they meet at z's row), else two */
    if (t1 >= u1) { dt = t2; du = u2; }
    else if (t2 >= u2) { dt = t1; du = u1; }
    else if (t1 <= u2 && t2 <= u1) { dt = t1 < t2 ? t1 : t2; du = u1 > u2 ? u1 : u2; }
    else { dt = t1; du = u1; et = t2; eu = u2; }
    for (int k = 0; k < 2; k++) {
        const int a = k ? et : dt, b = k ? eu : du;
        if (a >= b) continue;
        if (lt >= lu || b <= lt || a >= lu) { bar(r, pa, pb, a, b, dark); continue; }
        bar(r, pa, pb, a, lt, dark); bar(r, pa, pb, lu, b, dark);   /* above and below the light */
    }
    bar(r, pa, pb, lt, lu, lit);
}
static void window(void *r, const hl_cfg *cf, int which, const hl_steps *st, const hg_rolls *ro, const hg_cycles *c, int sel)
{
    const int p0 = px_of(OP1_Q10(WX0)), p1 = px_of(OP1_Q10(WX1));
    const int wide = GFX_HEAVY() ? 2 : 1;
    win_wide = wide;                                    /* (the dots' invert reads the columns as drawn here) */
    gaps(&cf->g, ro, c, p0, p1);                        /* (SQU next to SQU only: 0.19 / 0.22, Tim, slits through the lobes) */
    segv sv[2];                                         /* the run's segment and the next one (no struct copies: memcpy) */
    int pa = p0, src0 = -1, cs = 0, rs = 0, srcc = -1;
    int32_t f0 = -1, l0 = -1;
    for (int px = p0; px <= p1; px += wide) {                           /* runs of equal columns, drawn at their end */
        const int i = px - p0, end = px >= p1;
        int32_t f = -2, l = -2;
        int src = -2;
        if (!end) {
            const int32_t q = q_at(px, wide, c);
            src = c->src[hg_cycle_of(c, q)];
            if (src != srcc) { cs = srcc < 0 ? 0 : cs ^ 1; seg_view(&sv[cs], cf, which, st, src, sel); srcc = src; }
            levels(&sv[cs], &cf->g, ro, c, q, &f, &l, &win_dm);
        }
        const int cut = !end && ((i < (int)sizeof gap && gap[i]) || (wide == 2 && i + 1 < (int)sizeof gap && gap[i + 1]));
        if (end || cut || src != src0 || rowq(f) != rowq(f0) || rowq(l) != rowq(l0)) {
            const segv *v0 = &sv[rs];
            if (f0 != -1 && !v0->off) {
                const uint8_t *lit = v0->dim ? W_DIM : C_BLUE, *dark = v0->dim ? D_LEAK : C_LEAK;
                run_fill(r, pa, px, v0->z, v0->z + v0->o, f0, l0, dark, lit);
            }
            pa = cut ? px + wide : px; f0 = f; l0 = l; src0 = src; rs = cs;
            if (cut) f0 = l0 = -1;
        }
    }
}

/* the playheads (0.15, Tim's idea): a small dot riding the light edge, where the pattern is and what the target gets
 * right now, 3 px on the default panel (2.4 units); not while a SHOT has stopped. 0.31 (Tim): a tail as Snake draws one,
 * TAIL_PX device columns of the path just behind it, as thick as the dot and joined where the path jumps, no fade.
 * Destination 2's (ww >= 0, Tim 0.19 / 0.31) is drawn a device pixel at a time as an invert: lilac over black, black
 * over anything the window drew there; destination 1's is all white. */
#define DOT_HEAD OP1_Q10(2.4)
#define TAIL_W OP1_Q10(1.7)                             /* the tail: 2 device px across its path (1.175 px a unit) */
#ifdef OP1_HOST
int host_tail = 10;                                     /* the preview tries other lengths */
#define TAIL_PX host_tail
#else
#define TAIL_PX 10
#endif
typedef struct { int off; int32_t z, o, f, l; } wcol;   /* what window() drew in a column */
static void win_col_do(wcol *wc, const hl_cfg *cf, int which, const hl_steps *st, const hg_rolls *ro, const hg_cycles *c, int32_t q)
{
    segv v;
    seg_view(&v, cf, which, st, c->src[hg_cycle_of(c, q)], -1);
    wc->off = v.off;
    if (v.off) return;
    levels(&v, &cf->g, ro, c, q, &wc->f, &wc->l, &look_dm);
    wc->z = v.z; wc->o = clamp15(v.z + v.o);
}
static int in_fill(int32_t a, int32_t b, int rr)          /* row rr inside what fill(a, b) drew: rows rowq(hi)..rowq(lo) */
{
    a = clamp15(a); b = clamp15(b);
    if (a == b) return 0;
    return rr >= rowq(a > b ? a : b) && rr < rowq(a > b ? b : a);
}
static int win_in(const wcol *w, int rr)                /* device row rr: drawn there by window() (0.32: its own rows) */
{
    if (w->off) return 0;
    return in_fill(w->z, w->o, rr) || in_fill(w->z, w->f, rr) || in_fill(w->o, w->l, rr);
}
static const uint8_t C_BLACK[4] = { 0x00, 0x00, 0x00, 0xFF };
static int32_t edge_y_do(const hl_cfg *cf, int which, const hl_steps *st, const hg_rolls *ro, const hg_cycles *c, int32_t q, int *off)
{                                                       /* the light edge at q (Q10 units), or *off */
    segv v; int32_t f, l;
    seg_view(&v, cf, which, st, c->src[hg_cycle_of(c, q)], -1);
    *off = v.off;
    if (v.off) return 0;
    levels(&v, &cf->g, ro, c, q, &f, &l, &look_dm);
    const int32_t y = WFL - ((l * (WFL - WTOP)) >> 15);
    return y > WFL + OP1_Q10(0.2) ? WFL + OP1_Q10(0.2) : y;
}
/* the playheads' looks at the model (0.48): the tail and the dot ask hg_gate (two or three libgcc divisions a look)
 * about the same columns frame after frame, so the answers are kept, keyed on this frame's still signature (it covers
 * all they read: the words, the steps and their version, the rolls, the page, the panel) and on their own arguments;
 * a miss works it out as before */
static uint32_t look_sig;                               /* this frame's still signature (screen_update) */
#define LOOKS 64
typedef struct { uint32_t sig; const void *c, *ro, *st; int32_t q; int8_t which, ok; } look_key;
static struct { look_key k; int32_t y; int off; } e_look[LOOKS];
static struct { look_key k; wcol w; } w_look[LOOKS];
static unsigned look_at(int32_t q, int which) { return (((uint32_t)q * 2654435761u) >> 26 ^ (uint32_t)which) & (LOOKS - 1); }
static int look_same(const look_key *k, int which, const hl_steps *st, const hg_rolls *ro, const hg_cycles *c, int32_t q)
{
    return k->ok && k->sig == look_sig && k->q == q && k->which == which && k->c == c && k->ro == ro && k->st == st;
}
static void look_set(look_key *k, int which, const hl_steps *st, const hg_rolls *ro, const hg_cycles *c, int32_t q)
{
    k->sig = look_sig; k->q = q; k->which = (int8_t)which; k->c = c; k->ro = ro; k->st = st; k->ok = 1;
}
static void wcol_cp(wcol *d, const wcol *s) { d->off = s->off; d->z = s->z; d->o = s->o; d->f = s->f; d->l = s->l; }   /* (a
                                                        * struct copy is a memcpy call, which the core doesn't export) */
static void win_col(wcol *wc, const hl_cfg *cf, int which, const hl_steps *st, const hg_rolls *ro, const hg_cycles *c, int32_t q)
{
    const unsigned i = look_at(q, which);
    if (look_same(&w_look[i].k, which, st, ro, c, q)) { wcol_cp(wc, &w_look[i].w); return; }
    win_col_do(wc, cf, which, st, ro, c, q);
    wcol_cp(&w_look[i].w, wc); look_set(&w_look[i].k, which, st, ro, c, q);
}
static int32_t edge_y(const hl_cfg *cf, int which, const hl_steps *st, const hg_rolls *ro, const hg_cycles *c, int32_t q, int *off)
{
    const unsigned i = look_at(q, which);
    if (look_same(&e_look[i].k, which, st, ro, c, q)) { *off = e_look[i].off; return e_look[i].y; }
    const int32_t y = edge_y_do(cf, which, st, ro, c, q, off);
    e_look[i].y = y; e_look[i].off = *off; look_set(&e_look[i].k, which, st, ro, c, q);
    return y;
}
/* one device column of the dot or its tail: rows a..b, each its colour (ww: the window's destination, -1: all col) */
static void dot_col(void *r, int pc, int a, int b, const uint8_t *col, int ww, const hl_cfg *cf, const hl_steps *st,
                    const hg_rolls *ro, const hg_cycles *cw)
{
    wcol wc; wc.off = 1;
    if (ww >= 0) {                                      /* the window's column as window() drew it (0.32, Tim's photos: */
        const int p0 = px_of(OP1_Q10(WX0));             /* when heavy it draws pairs, sampled at the pair's middle, and a */
        const int i0 = win_wide == 2 ? (pc - p0) / 2 * 2 : pc - p0;   /* cut leaves both blank; at a SQU or WAS jump a column apart */
        const int cut = (i0 >= 0 && i0 < (int)sizeof gap && gap[i0]) || (win_wide == 2 && i0 + 1 < (int)sizeof gap && gap[i0 + 1]);
        if (!cut) win_col(&wc, cf, ww, st, ro, cw, q_at(p0 + i0, win_wide, cw));   /* showed lilac over blue) */
    }
    for (int rr = a; rr < b; ) {                        /* rows of one colour as one bar (0.47: was a bar a pixel) */
        const uint8_t *k = ww >= 0 && win_in(&wc, rr) ? C_BLACK : col;
        int re = rr + 1;
        while (re < b && (ww >= 0 && win_in(&wc, re) ? C_BLACK : col) == k) re++;
        vbar_px(r, pc, pc + 1, rr, re, k);
        rr = re;
    }
}
static uint8_t d256[257];                               /* 256 / s for s = 2..256 (0.48: steps is 2 or more) */
static void playhead(void *r, const hl_cfg *cf, int which, const hl_steps *st, const hg_rolls *ro, const hg_cycles *c, int32_t q,
                     const uint8_t *col, int ww, const hg_cycles *cw)
{
    if (!d256[2]) for (unsigned k = 2; k <= 256; k++) d256[k] = (uint8_t)(256u / k);
    if (q < 0) q = 0;
    if (q > c->span - 1) q = c->span - 1;
    int off;
    const int32_t y = edge_y(cf, which, st, ro, c, q, &off);
    if (off) return;
    if (ww < 0) cw = c;
    const int32_t su = su_of(c->len);                   /* Q10 units a step (32-bit only: no 64-bit */
    const int32_t x = OP1_Q10(WX0) + (q >> 16) * su + (((q & 0xFFFF) * su) >> 16);   /* division in the core) */
    const int p0 = px_of(OP1_Q10(WX0)), p1 = px_of(OP1_Q10(WX1)), n = p1 - p0;
    int hp = (int)(((DOT_HEAD * s_scale / 1024) + 512) >> 10);       /* the dot's width in device columns */
    if (hp < 1) hp = 1;
    const int h0 = px_of(x - DOT_HEAD / 2);
    /* the snake (0.33, Tim's photos: 0.32's slope-corrected columns stretched a jump's vertical past the top and the
     * floor): a brush TAIL_W square stamped every half device pixel along the path behind, oldest first, so a slope,
     * a flat and a SQU / WAS jump are all TAIL_W wide and end where the path does; each device column then drawn once
     * over the rows its stamps cover; then the dot over its head */
    const int tl = TAIL_PX < 0 ? 0 : (TAIL_PX > 40 ? 40 : TAIL_PX);
    int32_t ys[42]; uint8_t ok[42];
    const int cc = h0 + hp / 2;                                       /* the dot's middle column */
    for (int k = 0; k <= tl; k++) {                                   /* k columns behind it */
        if (!k) { ys[0] = y; ok[0] = 1; continue; }
        int pc = cc - k, o2;
        if (pc < p0) pc += n;                                         /* round the window's start to its end, as Snake */
        ys[k] = edge_y(cf, which, st, ro, c, q_at(pc, 1, c), &o2);   /* through a wall */
        ok[k] = (uint8_t)!o2;
    }
    const int nc = tl + 3;                                            /* columns cc - tl - 1 .. cc + 1 */
    int32_t lo[44], hi[44];
    for (int j = 0; j < nc; j++) { ((volatile int32_t *)lo)[j] = 0x7FFFFFFF; ((volatile int32_t *)hi)[j] = -0x7FFFFFFF; }   /* (no memset) */
    const int32_t hr = TAIL_W / 2, du = (ux(1) - ux(0)) / 2;         /* the brush's half height; half a device row */
    for (int k = tl; k >= 1; k--) {                                   /* the segment from k to k - 1 behind the dot */
        if (!ok[k] || !ok[k - 1]) continue;
        const int32_t ya = ys[k], dy = ys[k - 1] - ya, ady = dy < 0 ? -dy : dy;
        const int32_t dd = du > 0 ? du : 1;
        const int steps = ady < dd ? 2 : 2 + (int)(ady / dd);       /* (a flat or near-flat segment: no division) */
        /* 256 i / steps and dy i / steps as C divides them (towards zero), added up a stamp at a time: whole parts and
         * remainders (0.48: two libgcc divisions a stamp, ~160 a frame, became two a segment; the same stamps) */
        int32_t ys1 = steps == 2 ? ady >> 1 : ady / steps;          /* (ady >= 0: >> 1 is / 2) */
#ifdef __bfin__
        __asm__ ("" : "+d"(ys1));                       /* (else GCC makes the remainder below a second libgcc call) */
#endif
        const int32_t xs = steps <= 256 ? d256[steps] : 0, xr = 256 - xs * steps, yr = ady - ys1 * steps;
        int32_t xf = 0, xm = 0, yf = 0, ym = 0;
        for (int i = 0; i <= steps; i++) {
            const int32_t xq = (int32_t)(cc - k) * 256 + 128 + xf;   /* Q8 columns, unwrapped */
            const int32_t yc = ya + (dy < 0 ? -yf : yf);
            xf += xs; xm += xr; if (xm >= steps) { xm -= steps; xf++; }
            yf += ys1; ym += yr; if (ym >= steps) { ym -= steps; yf++; }
            const int c0 = (int)((xq >> 8) - (cc - tl - 1)) - ((xq & 255) < 128 ? 1 : 0);   /* the brush: 2 columns */
            for (int j = c0; j <= c0 + 1; j++) {
                if (j < 0 || j >= nc) continue;
                if (yc - hr < lo[j]) lo[j] = yc - hr;
                if (yc + hr > hi[j]) hi[j] = yc + hr;
            }
        }
    }
    for (int j = 0; j < nc; j++) {
        if (lo[j] > hi[j]) continue;
        int pc = cc - tl - 1 + j;
        if (pc < p0) pc += n;
        if (pc >= p1) continue;
        int a0 = row_of(lo[j]), b0 = row_of(hi[j]);
        if (b0 <= a0) b0 = a0 + 1;
        dot_col(r, pc, a0, b0, col, ww, cf, st, ro, cw);
    }
    for (int i = 0; i < hp; i++) dot_col(r, h0 + i, row_of(y - DOT_HEAD / 2), row_of(y + DOT_HEAD / 2), col, ww, cf, st, ro, cw);
}

/* the target knob's marker (Tim, 0.17): a filled circle in its encoder's colour, one bar a device column, each as tall
 * as the circle is there (Q4 device px: the square root takes a few dozen steps) */
static void knob_dot(void *r, int32_t cx, int32_t cy, const uint8_t *col)    /* the centre, Q10 units */
{
    if (dry) { sig(0xD0D0D0D0u); sig((uint32_t)cx); sig((uint32_t)cy); sig((uint32_t)(uintptr_t)col); return; }
    const int32_t rq = ((KNOB_D / 2) * s_scale / 1024) >> 6, pcx = (cx * s_scale / 1024 + s_xoff) >> 6;
    for (int c = (pcx - rq) >> 4; c <= (pcx + rq) >> 4; c++) {
        const int32_t dx = (c << 4) + 8 - pcx, h2 = rq * rq - dx * dx;  /* from the column's middle */
        if (h2 <= 0) continue;
        int32_t h = 0;
        while ((h + 1) * (h + 1) <= h2) h++;
        const int32_t hu = (h << 6) * 1024 / s_scale;                  /* back to Q10 units */
        const int a = row_of(cy - hu), b = row_of(cy + hu);
        if (b > a) vbar_px(r, c, c + 1, a, b, col);
    }
}

static void box(void *r, int32_t x0, int32_t y0, int32_t x1, int32_t y1, const uint8_t *c)
{
    if (dry) { sig(0xB0B0B0B0u); sig((uint32_t)x0); sig((uint32_t)y0); sig((uint32_t)x1); sig((uint32_t)y1); sig((uint32_t)(uintptr_t)c); return; }
    const int32_t k = OP1_Q10(2.5);
    line_min(r, x0 + k, y0, x1 - k, y0, 1024, c, 1); line_min(r, x0 + k, y1, x1 - k, y1, 1024, c, 1);
    line_min(r, x0, y0 + k, x0, y1 - k, 1024, c, 1); line_min(r, x1, y0 + k, x1, y1 - k, 1024, c, 1);
    sq_rline(r, x0, y0 + k, x0 + k, y0, 1024, c); sq_rline(r, x1 - k, y0, x1, y0 + k, 1024, c);
    sq_rline(r, x1, y1 - k, x1 - k, y1, 1024, c); sq_rline(r, x0 + k, y1, x0, y1 - k, 1024, c);
}

/* amount / offset: "+100%", "-40%", "0%"; PITCH "+12 st" */
static void signed_val(char *p, int v, int semis)
{
    if (v) p = sq_cat(p, v < 0 ? "-" : "+");
    p = sq_num(p, (uint32_t)(v < 0 ? -v : v), 1);
    sq_cat(p, semis ? " st" : "%");
}
/* the target as a value: VOLUME, PITCH, INST / DRUM / FX + the knob's dot (returns its colour index, else -1), ENV A.. */
static int target_val(char *p, int t, int pos, int *dx)
{
    static const char *const env[4] = { "env a", "env d", "env s", "env r" };
    *dx = 0;
    if (t == HL_T_VOL) { sq_cat(p, "volume"); return -1; }
    if (t == HL_T_PITCH) { sq_cat(p, "pitch"); return -1; }
    if (t < HL_T_ENV0) { sq_cat(p, pos ? "drum" : "inst"); *dx = pos ? 31 : 26; return t - HL_T_ENG0; }
    if (t < HL_T_FX0) { sq_cat(p, env[t - HL_T_ENV0]); return -1; }
    sq_cat(p, "fx"); *dx = 13; return t - HL_T_FX0;
}

/* ---- the still part (0.47, Tim: the page lagged, most of all with much made random) ----
 * The page is mostly still: the header, the labels and values, the box and, since 0.46 (ROTATE moves only destination
 * 1's tracer), the window and its step lines; only the tracers, the playing step's line and ROTATE's marker move. R246
 * drew it all every frame through the raster: up to ~870 bars a frame (a TRI's or random shapes' window: three bars a
 * device column), 21 texts, each bar also seven libgcc divisions. Now, once the still part has drawn the same three
 * frames running, its lit pixels are kept as runs (kennel's opus_art.c keep / put: memory row, y and length, the pixels); the
 * following frames put them back and draw only what moves. Kept only in a live frame (op1_raster_live: not a frame
 * skip's record frame; a record frame gets no pixels put either), not while a held value spins or blinks, while the slot's LFO is on (R246's LFO OFF is drawn over the page), and drawn afresh every
 * STILL_AGE frames (anything foreign kept stays at most that long). What the still part shows is its signature: the
 * words, the steps' place and version, the page's state, the panel, and every text, knob dot and box as they would
 * draw (dry); the put feeds it to the frame hash (op1_screen_hash). Over STILL_WORDS: drawn every frame, as before. */
#define STILL_WORDS 32768u                              /* 64 KB of runs (a page here is ~10k pixels lit) */
#define STILL_AGE 90                                    /* ~3 s at 30 fps */
static uint16_t still[STILL_WORDS];
static int32_t still_n = -1;                            /* words kept; -1: none */
static uint32_t still_sig, still_prev, still_fail;
static int still_age, still_run;                         /* frames shown / frames the same as the one before */
#ifdef OP1_HOST
extern uint16_t *host_rast_pix;                         /* the host raster's pixels (tests; 0: none) */
int host_still_off, host_still_puts, host_still_keeps, host_still_max;  /* tests: 1 = never kept (the page as 0.46 drew it) */
#define RAST_PIX(r) host_rast_pix
#define STILL_OFF() host_still_off
#else
#define RAST_PIX(r) ((uint16_t *)(uintptr_t)((const uint32_t *)(r))[0])
#define STILL_OFF() 0
#endif
/* the lit pixels of device columns x0..x1, rows y0..y1, as runs into still (words, or -1: they don't fit) */
static int32_t still_keep(void *r, int x0, int x1, int y0, int y1)
{
    const uint16_t *pix = RAST_PIX(r);
    if (!pix) return -1;
    const int rows = op1_panel_rows(r), mrows = (int)((const uint32_t *)r)[3];
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > rows - 1) x1 = rows - 1;
    if (y1 > rows / 2 - 1) y1 = rows / 2 - 1;
    if (y1 > 255) y1 = 255;
    uint32_t n = 0;
    for (int x = x0; x <= x1; x++) {
        const int row = rows - 1 - x;                   /* (op1_plugin.h: pixel (x, y) is pixels[(rows - 1 - x) * 256 + y]) */
        if (row < 0 || row >= mrows) continue;
        const uint16_t *col = pix + ((uint32_t)row << 8);
        for (int y = y0; y <= y1; ) {
            if (!col[y]) { y++; continue; }
            int e = y;
            while (e + 1 <= y1 && col[e + 1]) e++;
            const uint32_t len = (uint32_t)(e - y + 1);
            if (n + 2 + len > STILL_WORDS) return -1;
            still[n++] = (uint16_t)row;
            still[n++] = (uint16_t)(y | (len - 1) << 8);
            for (int k = y; k <= e; k++) still[n++] = col[k];
            y = e + 1;
        }
    }
    return (int32_t)n;
}
static void still_put(void *r)
{
    uint16_t *pix = RAST_PIX(r);
    if (!pix) return;
    const uint32_t mrows = ((const uint32_t *)r)[3], used = (uint32_t)still_n;
    for (uint32_t i = 0; i + 2 <= used; ) {
        const uint32_t row = still[i], y = still[i + 1] & 0xFFu, len = (uint32_t)(still[i + 1] >> 8) + 1u;
        i += 2;
        if (row >= mrows || y + len > 256u || i + len > used) return;
        uint16_t *d = pix + (row << 8) + y;
        for (uint32_t k = 0; k < len; k++) d[k] = still[i + k];
        i += len;
    }
}

static hg_rolls rolls, erolls;
static uint8_t rolls_seed[4], rolls_ok;
static uint8_t erolls_ok, erolls_rnd, erolls_in[2];     /* erolls, built for these (0.47: was every frame, 32 divisions) */
static int16_t erolls_w;
static const hl_steps *erolls_st;
static uint16_t erolls_ver;
static void screen_init(void *scr) { (void)scr; }
static const uint8_t ON_MAIN[8] = { 1, 1, 1, 0, 1, 1, 0, 0 }, ON_SET[8] = { 1, 1, 1, 1, 1, 1, 1, 1 };   /* STEP's own (0.27; 0.29
                                                                                                        * offset, pol 2) */
static const uint8_t ON_SPEC[8] = { 1, 0, 0, 0, 0, 0, 0, 0 }, ON_SPEC_SET[8] = { 0, 0, 1, 0, 0, 0, 1, 0 };   /* on RESET / CLEAR */
/* a value periods have of their own reads CUST, ??? while every period's came from a hold (0.35, Tim) or an older
 * version's push made it random (the rolls); 0: the knob's */
#define BLINK_BLOCKS 83u                                /* 120 ms */
static uint32_t mix32(uint32_t x) { x ^= x >> 16; x *= 0x7FEB352Du; x ^= x >> 15; x *= 0x846CA68Bu; x ^= x >> 16; return x; }
static const char *mixed(const hl_steps *st, int rn, int rbit, int what)
{
    if (st && hl_steps_any(st, what)) return (st->rnd & what) ? "???" : "cust";
    return (rn & rbit) ? "???" : 0;
}
static void depth_val(char *p, int v, int semis) { p = sq_num(p, (uint32_t)v, 1); sq_cat(p, semis ? " st" : "%"); }
/* what the text part draws (worked out before any drawing since 0.47: its dry run is part of the still's signature) */
typedef struct {
    const char *const *names;
    const uint8_t *on;
    char v[8][12];
    int dot, dot_dx, dot2, dot2_dx, shape_shown, sh, settings, step;
} page_text;
static void text_part(void *r, const page_text *t)
{
    const int step = t->step, settings = t->settings, sh = t->sh;
#ifndef HL_CPU                                          /* (the timing build has its readout here) */
    ntext(r, S_TITLE, 8, 5, T_HEAD, 0, "heavens gates", C_WHITE);              /* ends at x 120 */
#endif
    /* the header (0.34, Tim): what the pushes toggle, bright while on: STEPS (blue), SETTINGS (red), then <PUSH in dark
     * grey; the size and height of 0.33's CLICK FOR SETTINGS. STEPS at 129, <PUSH ending at the window's right edge,
     * SETTINGS in the middle (widths from the font model: steps 38.6, settings 60.2, <push 36.0) */
    ntext(r, S_STEPS, 129, 6, T_LABEL, 0, step ? "steps" : "", C_BLUE);
    ntext(r, S_STEPS_D, 129, 6, T_LABEL, 0, step ? "" : "steps", D_BLUE);
    ntext(r, S_SET, 191, 6, T_LABEL, 0, settings ? "settings" : "", C_ORANGE);
    ntext(r, S_HINT, 191, 6, T_LABEL, 0, settings ? "" : "settings", D_ORANGE);
    ntext(r, S_LT, 275, 7, T_LABEL, 0, "<", D_LGREY);
    ntext(r, S_PUSH, 281, 6, T_LABEL, 0, "push", D_LGREY);
    for (int row = 0; row < 2; row++) {
        for (int i = 0; i < 4; i++) {
            const int lit = row == sh && (!t->on || t->on[row * 4 + i]);
            const uint8_t *col = lit ? BRIGHT[i] : DIM[i];
            ntext(r, S_LABEL(row, i, 0, !lit), COL_X[i], ROW_Y[row][0], T_LABEL, 0, t->names[row * 4 + i], col);
            const int mir = !settings && row == 0 && i == 2 && t->shape_shown == HG_WAS;
            ntext(r, S_LABEL(row, i, 1, !lit), COL_X[i], ROW_Y[row][1], T_LABEL, 0, mir ? "wa" : t->v[row * 4 + i], col);
            if (mir) back_s(r, COL_X[i], ROW_Y[row][1], col);   /* WA, then the backward S */
        }
    }
    if (t->dot >= 0)                                    /* the target knob's circle, in its encoder's colour (0.48: */
        /* OP1_Q10(COL_X[0] + dot_dx + 3.5) was soft-float doubles each frame; the same as this, all whole) */
        knob_dot(r, OP1_Q10(COL_X[0] + 3.5) + t->dot_dx * 1024 + KNOB_D / 2, KNOB_CY(ROW_Y[0][1]), sh ? DIM[t->dot] : BRIGHT[t->dot]);
    if (t->dot2 >= 0)
        knob_dot(r, OP1_Q10(COL_X[0] + 3.5) + t->dot2_dx * 1024 + KNOB_D / 2, KNOB_CY(ROW_Y[1][1]), sh ? BRIGHT[t->dot2] : DIM[t->dot2]);
    box(r, OP1_Q10(WX0) - OP1_Q10(0.5), BOX_Y[sh][0], OP1_Q10(WX1) + OP1_Q10(0.5), BOX_Y[sh][1], C_LGREY);
}
#ifdef HL_CPU
static uint8_t sc_drawn, sc_kept;                       /* this frame drew the page; it kept the still part */
#endif
static void page_frame(void *scr, int dt)
{
    op1_screen_draw(scr, dt);
    void *r = op1_raster();
    s_scale = op1_dev_scale(); s_xoff = op1_dev_xoff();
    unit_tabs();
    const int pos = HL_PAGE_POS() & 1;
    const int16_t *w = HL_PAGE_WORDS(pos);
    if (!hl_match(w)) return;                           /* (the core shows this page only for our words) */
#ifdef HL_CPU
    sc_drawn = 1;
#endif
    hl_cfg cf;
    hl_read(&cf, w);
    if (!rolls_ok || rolls_seed[0] != cf.seed[0] || rolls_seed[1] != cf.seed[1] || rolls_seed[2] != cf.seed[2] || rolls_seed[3] != cf.seed[3]) {
        hl_rolls(&rolls, cf.seed);
        for (int k = 0; k < 4; k++) rolls_seed[k] = cf.seed[k];
        rolls_ok = 1;
        erolls_ok = 0;
    }
    const hl_ui_t *u = &hl_ui[pos];
    static uint32_t seen[2];                            /* the page opens on the main page: away for over 0.6 s */
    if (u->blocks - seen[pos] > 400u) { hl_page[pos] = 0; hl_step[pos] = 0; }
    seen[pos] = u->blocks;
    const int settings = hl_page[pos], step = hl_step[pos];
    /* CUSTOM (0.27): the sound's step set; the steps STEP shows (a named pattern's when it isn't CUSTOM) */
    const int place = hl_place_of(cf.g.pat);              /* (0.30: the steps are the place's, shared by every sound) */
    const hl_steps *st = hl_store_get(place);
    if (hl_ui[pos].blocks - hl_page_drawn >= 300u || hl_page_screen != CUR_SCREEN()) hl_latch = 0;   /* back: no latch */
    hl_page_screen = CUR_SCREEN(); hl_page_drawn = hl_ui[pos].blocks;   /* (the hold's input: this page is up) */
    static hl_steps named, cleared;
    const int spec = step && hl_sel[pos] >= HL_SEL_RESET ? hl_sel[pos] : 0;   /* STEP on RESET / CLEAR: the window */
    if (spec == HL_SEL_RESET) st = place < HL_NPAT ? 0 : hl_store_blank();   /* shows what the push gives */
    if (spec == HL_SEL_CLEAR) {                         /* (every step a period of its own) */
        const int n = st ? st->len : hl_pat_len(&cf.g, 0);
        hl_steps_init(&cleared, hl_steps_mask(n), n); st = &cleared;
        cf.depth = 0; cf.d2.depth = 0;                  /* (both depths 0) */
    }
    const hl_steps *vs = st;
    if (!vs) { hl_steps_init(&named, hl_pat_bits(&cf.g, 0), hl_pat_len(&cf.g, 0)); vs = &named; }
    const int rn = cf.g.rnd;                            /* the pushes' (???) */
    const hg_rolls *ro = &rolls;
    if (st) {                                           /* the segments' own shapes, widths (kept while the same, 0.47) */
        if (!erolls_ok || erolls_st != st || erolls_ver != st->ver || erolls_in[0] != cf.g.rnd || erolls_in[1] != cf.g.shape
            || erolls_w != cf.g.width) {
            erolls_in[0] = cf.g.rnd; erolls_in[1] = cf.g.shape; erolls_w = cf.g.width; erolls_st = st; erolls_ver = st->ver;
            hl_steps_rolls(&erolls, &erolls_rnd, &cf.g, &rolls, st);
            erolls_ok = 1;
        }
        cf.g.rnd = erolls_rnd; ro = &erolls;
    }
    const int hs = hl_sel[pos];                         /* (read once: the key thread sets it) */
    const int sel = step && !spec ? hl_seg_start(vs, hs < vs->len ? hs : hs % vs->len) : -1;
    static hg_cycles c, c2;                             /* the pattern, for destination 1's pass and for destination 2's */
    const uint32_t bits = hl_pat_bits(&cf.g, st);
    const int len = hl_pat_len(&cf.g, st);
    const int mk = hg_rotation(&cf.g, &rolls, u->pass) & (len - 1);   /* ROTATE: destination 1's start, the marker (0.46) */
    const int rot = 0;                                  /* the window: the pattern as written (0.46, Tim) */
    const int on2 = cf.d2.target != HL_OFF || (st && hl_steps_any(st, HL_S_TARGET2));
    hg_cycles_build(&c, bits, len, rot, cf.g.swing);
    if (on2) hg_cycles_build(&c2, bits, len, 0, cf.g.swing);
    const int sh = op1_shift_held() || hl_latch ? 1 : 0;   /* held, or latched (0.38) */
    const int show2 = settings && sh && on2;            /* settings + Shift: destination 2's range */
    const hg_cycles *cw = show2 ? &c2 : &c;
    const int32_t su = su_of(len);                      /* a step (units) */

    /* the text part's values */
    static page_text t;                                 /* (static: a 0.4 KB frame) */
    for (int i = 0; i < 8; i++) t.v[i][0] = 0;
    char (*const v)[12] = t.v;
    t.on = 0;                                           /* STEP: what turns here (the rest dimmed) */
    t.dot = -1; t.dot_dx = 0; t.dot2 = -1; t.dot2_dx = 0; t.shape_shown = -1;
    t.sh = sh; t.settings = settings; t.step = step;
    static const char *const pol[HL_POL_N] = { "-", "+-", "+" };
    hl_dest s1, s2; int own1 = 0, own2 = 0;              /* STEP: the selected segment's destinations */
    if (sel >= 0) { hl_seg_dest(&cf, st, 0, sel, &s1, &own1); hl_seg_dest(&cf, st, 1, sel, &s2, &own2); }
    const int ha = sel >= 0 && st ? st->has[sel] : 0;
    const int rd = st ? st->rnd & ha : 0;               /* STEP: the period's values from a hold read ??? too (0.36, Tim) */
    const char *x;
    char sv[12]; sv[0] = 0;                             /* STEP: the period picked, "2 of 5" (Tim), counted as the window */
    if (spec) sq_cat(sv, spec == HL_SEL_RESET ? "reset" : "clear");   /* has them, or RESET / CLEAR */
    else if (step) {
        int n = 1;
        for (int a = 0; a < vs->len; a++) if (((vs->starts >> a) & 1) && ((a + rot) & (len - 1)) < ((sel + rot) & (len - 1))) n++;
        char *p = sq_num(sv, (uint32_t)n, 1); p = sq_cat(p, " of "); sq_num(p, (uint32_t)hl_seg_count(vs), 1);
    }
    if (!settings) {
        static const char *const main_names[8] = { "pattern", "depth", "shape", "mode", "rate", "width", "rotate", "swing" };
        static const char *const step_names[8] = { "step", "depth", "shape", "mode", "tie", "width", "rotate", "swing" };   /* (Tim: steps on the page, periods in the manual) */
        static const char *const modes[HG_MODE_N] = { "flip", "norm", "hold" };
        t.names = step ? step_names : main_names;
        sq_cat(v[3], modes[cf.g.mode % HG_MODE_N]);
        if (rn & HG_R_ROT) sq_cat(v[6], "???");
        else { char *p = cf.g.rot ? sq_cat(v[6], cf.g.rot < 0 ? "-" : "+") : v[6]; sq_num(p, (uint32_t)(cf.g.rot < 0 ? -cf.g.rot : cf.g.rot), 1); }
        { char *p = sq_num(v[7], cf.g.swing, 1); sq_cat(p, "%"); }
        if (spec) { t.on = ON_SPEC; sq_cat(v[0], sv); }   /* (the periods' values blank) */
        else if (step) {                                /* the selected period: its own values or what it plays */
            t.on = ON_MAIN;
            const int L = hl_seg_len(vs, sel);
            char *p = sq_cat(v[0], sv);
            if ((rd & HL_S_DEPTH) || (!own1 && (rn & HG_R_DEPTH))) sq_cat(v[1], "???");   /* (an older sound's roll too) */
            else depth_val(v[1], s1.depth, s1.target == HL_T_PITCH);
            if ((rd & HL_S_SHAPE) || (!(ha & HL_S_SHAPE) && (rn & HG_R_SHAPE))) sq_cat(v[2], "???");
            else { t.shape_shown = (ha & HL_S_SHAPE) ? st->shape[sel] : cf.g.shape; sq_cat(v[2], hg_shape_name[t.shape_shown]); }
            p = sq_num(v[4], (uint32_t)L, 1); sq_cat(p, L == 1 ? " step" : " steps");
            if ((rd & HL_S_WIDTH) || (!(ha & HL_S_WIDTH) && (rn & HG_R_WIDTH))) sq_cat(v[5], "???");
            else { p = sq_num(v[5], (uint32_t)((ha & HL_S_WIDTH) ? st->width[sel] : (cf.g.width * 100 + 16383) >> 15), 1); sq_cat(p, "%"); }
        } else {                                        /* a value some segments have of their own reads CUST (0.27, Tim) */
            {                                           /* "01 class", "08 cust" edited, "user 03" (Tim, 0.30) */
                char *p = v[0];
                if (place >= HL_NPAT) { p = sq_cat(p, "user "); sq_num(p, (uint32_t)(place - HL_NPAT + 1), 2); }
                else { p = sq_num(p, (uint32_t)(place + 1), 2); p = sq_cat(p, " "); sq_cat(p, hl_store_custom(place) ? "cust" : hl_place_name(place)); }
            }
            if ((x = mixed(st, rn, HG_R_DEPTH, HL_S_DEPTH))) sq_cat(v[1], x);
            else depth_val(v[1], cf.depth, cf.target == HL_T_PITCH);
            if ((x = mixed(st, rn, HG_R_SHAPE, HL_S_SHAPE))) sq_cat(v[2], x);
            else { t.shape_shown = cf.g.shape; sq_cat(v[2], hg_shape_name[cf.g.shape]); }
            hl_rate_text(v[4], cf.rate);
            if ((x = mixed(st, rn, HG_R_WIDTH, HL_S_WIDTH))) sq_cat(v[5], x);
            else { char *p = sq_num(v[5], (uint32_t)((cf.g.width * 100 + 16383) >> 15), 1); sq_cat(p, "%"); }
        }
    } else {
        static const char *const set_names[8] = { "target", "offset", "trigger", "pol 1",   /* as the main page (0.17): blue */
                                                  "target 2", "depth 2", "rate 2", "pol 2" };   /* the long list, green amounts, white the short list; Shift: destination 2 (0.18) */
        static const char *const trig[HL_TRIG_N] = { "sync", "key", "mono", "shot" };
        static const char *const set_step_names[8] = { "target", "offset", "step", "pol 1", "target 2", "depth 2", "step", "pol 2" };
        t.names = step ? set_step_names : set_names;    /* STEP: white picks the period, on both rows (Tim, 0.31) */
        sq_cat(v[2], cf.trig == HL_SYNC && cf.free ? "free" : trig[cf.trig]);   /* SYNC at a free rate runs on its own */
        signed_val(v[1], cf.offset, cf.target == HL_T_PITCH);
        if (cf.rate2 == HL_SAME) sq_cat(v[6], "same"); else hl_rate_text(v[6], cf.rate2);   /* rate 2 (0.20) */
        sq_cat(v[7], pol[cf.d2.pol]);
        if (step) { sq_cat(v[2], sv); sq_cat(v[6], sv); }   /* (TRIGGER and RATE 2 are the pattern's: not here) */
        if (spec) { t.on = ON_SPEC_SET; v[1][0] = v[7][0] = 0; }   /* RESET / CLEAR: the periods' values blank */
        else if (step) {                                /* the selected period's target, offset, polarity, target 2, depth 2,
                                                         * polarity 2 */
            t.on = ON_SET;
            if (rd & HL_S_TARGET) sq_cat(v[0], "???"); else t.dot = target_val(v[0], s1.target, pos, &t.dot_dx);
            if (rd & HL_S_OFS) sq_cat(v[1], "???"); else signed_val(v[1], s1.offset, s1.target == HL_T_PITCH);
            sq_cat(v[3], (rd & HL_S_POL) ? "???" : pol[s1.pol]);
            sq_cat(v[7], (rd & HL_S_POL2) ? "???" : pol[s2.pol]);
            if (rd & HL_S_TARGET2) sq_cat(v[4], "???");
            else if (s2.target >= HL_OFF) sq_cat(v[4], "off");
            else t.dot2 = target_val(v[4], s2.target, pos, &t.dot2_dx);
            if (s2.target < HL_OFF) { if (rd & HL_S_DEPTH2) sq_cat(v[5], "???"); else depth_val(v[5], s2.depth, s2.target == HL_T_PITCH); }
        } else {
            if ((x = mixed(st, 0, 0, HL_S_TARGET))) sq_cat(v[0], x);
            else t.dot = target_val(v[0], cf.target, pos, &t.dot_dx);
            if ((x = mixed(st, 0, 0, HL_S_OFS))) sq_cat(v[1], x);
            if ((x = mixed(st, 0, 0, HL_S_POL2))) sq_cat(v[7], x);
            sq_cat(v[3], (x = mixed(st, 0, 0, HL_S_POL)) ? x : pol[cf.pol]);
            if ((x = mixed(st, 0, 0, HL_S_TARGET2))) sq_cat(v[4], x);
            else if (cf.d2.target == HL_OFF) sq_cat(v[4], "off");   /* destination 2: off until a target is picked */
            else t.dot2 = target_val(v[4], cf.d2.target, pos, &t.dot2_dx);
            if ((x = mixed(st, 0, 0, HL_S_DEPTH2))) sq_cat(v[5], x);
            else if (cf.d2.target != HL_OFF) depth_val(v[5], cf.d2.depth, cf.d2.target == HL_T_PITCH);
        }
        if (!on2) { if (!step) v[6][0] = 0; v[7][0] = 0; }                /* destination 2 off everywhere: its rate and polarity blank */
    }
    int busy = 0;                                       /* a held value spinning or blinking: not kept */
    {   /* the holds (0.36, Tim): past 0.4 s the held value spins, three random characters about 17 times a second (a
         * slot machine); its release blinks it off twice, 120 ms off, on, off (the first time too) */
        const uint32_t now = u->blocks;
        int f = -1;
        if (hl_hold.down && hl_hold.pos == pos && now - hl_hold.t0 >= HL_HOLD_BLOCKS) {
            f = hl_hold_field(settings, hl_hold.knob, hl_hold.shift);
            if (f >= 0) {
                static const char spin[] = "!#%*+-/0123456789:<=>?abcdefghijklmnopqrstuvwxyz";   /* the font's (no , .) */
                const uint32_t tick = now / 40u;          /* 58 ms */
                for (int k = 0; k < 3; k++) v[f][k] = spin[mix32(tick * 3u + (uint32_t)k + 1u) % (sizeof spin - 1)];
                v[f][3] = 0;
            }
        } else if (hl_rolled.live && hl_rolled.pos == pos && hl_rolled.settings == settings && hl_rolled.field < 8) {
            const uint32_t d = now - hl_rolled.t;
            if (d < BLINK_BLOCKS || (d >= 2 * BLINK_BLOCKS && d < 3 * BLINK_BLOCKS)) { f = hl_rolled.field; v[f][0] = 0; }
        }
        busy = f >= 0;
        if (f >= 0) {                                   /* (its own drawing goes with the text: WAS's S, a target's circle) */
            if (!settings && f == 2) t.shape_shown = -1;
            if (settings && f == 0) t.dot = -1;
            if (settings && f == 4) t.dot2 = -1;
        }
    }

    /* the still part: kept, or drawn (0.47) */
    sig_h = 0x811C9DC5u;
    for (int i = 0; i < 8; i++) sig((uint16_t)w[i]);
    sig((uint32_t)pos << 24 ^ (uint32_t)place << 8 ^ (uint32_t)(st ? st->ver : 0xFFFFu) << 12); sig((uint32_t)(uintptr_t)st);
    sig((uint32_t)settings | (uint32_t)step << 1 | (uint32_t)sh << 2 | (uint32_t)on2 << 3 | (uint32_t)show2 << 4 | (uint32_t)spec << 8);
    sig((uint32_t)sel); sig((uint32_t)GFX_HEAVY()); sig((uint32_t)s_scale); sig((uint32_t)s_xoff); sig((uint32_t)op1_panel_rows(r));
    dry = 1; text_part(r, &t); dry = 0;
    const uint32_t S = sig_h;
    look_sig = S;                                       /* (the playheads' looks, 0.48) */
    const int can = !STILL_OFF() && HL_PAGE_LFO_ON(pos);
    if (can && still_n >= 0 && S == still_sig && still_age < STILL_AGE) {
        if (op1_raster_live(r)) still_put(r);           /* (a record frame's pixels are thrown away) */
        still_age++;
        op1_screen_hash(scr, S);                        /* (the frame skip: these pixels aren't drawn through the raster) */
#ifdef HL_CPU
        sc_kept = 1;
#endif
#ifdef OP1_HOST
        host_still_puts++;
#endif
    } else {
        still_n = -1;
        text_part(r, &t);
        window(r, &cf, show2, st, ro, cw, sel);
        /* the step lines (0.27, Tim): one line a segment, the steps it ties joined, a gap where the next one starts (the
         * pattern's starts on the grid as the window has them: step g starts one when bit (g - rotate) is set); in STEP
         * the selected segment's line blue instead */
        const int m = len - 1, lr = show2 ? 0 : rot;    /* the grid of the window shown (0.45) */
#define STARTS(g) ((bits >> (((g) - lr) & m)) & 1)
        for (int a = 0; a < len; ) {
            int b = a + 1;
            while (b < len && !STARTS(b)) b++;
            const int mine = step && (((a - lr) & m) == sel || (!STARTS(a) && hl_seg_start(vs, (a - lr) & m) == sel));
            if (mine) line_min(r, OP1_Q10(WX0) + a * su, UL_Y, OP1_Q10(WX0) + b * su - OP1_Q10(1), UL_Y, 2048, C_BLUE, 2);
            else line_min(r, OP1_Q10(WX0) + a * su, UL_Y, OP1_Q10(WX0) + b * su - OP1_Q10(1), UL_Y, 1024, C_GREY, 1);
            a = b;
        }
#undef STARTS
        if (can && !busy && S == still_prev && still_run >= 1 && S != still_fail && op1_raster_live(r)) {   /* the same three frames running: keep it */
            const int32_t n = still_keep(r, px_of(OP1_Q10(5)), px_of(OP1_Q10(315)), row_of(OP1_Q10(2)), row_of(OP1_Q10(148)));
            if (n >= 0) { still_n = n; still_sig = S; still_age = 0; }
            else still_fail = S;                        /* (too many: not tried again for this picture) */
#ifdef OP1_HOST
            if (n >= 0) host_still_keeps++;
            if (n > host_still_max) host_still_max = n;
#endif
        }
    }
    still_run = S == still_prev ? (still_run < 255 ? still_run + 1 : 255) : 0; still_prev = S;

    /* what moves: the playheads, destination 2's first, destination 1's (white) over it */
    if (on2 && !u->still2) playhead(r, &cf, 1, st, ro, &c2, u->q2, C_DOT2, show2, cw);   /* at its own position (RATE 2) */
    if (!u->still) playhead(r, &cf, 0, st, ro, &c, u->q, C_WHITE, -1, 0);
    if (!step && u->step < len) {                       /* the playing step's line over the step lines (C_NOW, 0.44) */
        const int i = u->step, m = len - 1, lr = show2 ? 0 : rot;
        const int gap = i + 1 >= len || ((bits >> ((i + 1 - lr) & m)) & 1);
        line_min(r, OP1_Q10(WX0) + i * su, UL_Y, OP1_Q10(WX0) + (i + 1) * su - (gap ? OP1_Q10(1) : 0), UL_Y, 2048, C_NOW, 2);
    }
    if (!show2) {                                       /* the marker (0.46, Tim's mock-up): a small white triangle on the
                                                         * step lines where destination 1 starts, at ROTATE's step */
        const int cx = px_of(OP1_Q10(WX0) + mk * su), r0 = row_of(UL_Y);
        for (int i = 0; i < 3; i++) bar(r, cx - 2 + i, cx + 3 - i, r0 - i, r0 - i + 1, C_WHITE);
    }
}
#ifdef HL_CPU
/* the timing build (cpu/, 0.48): the readout in the title's place, in thousands of cycles, refreshed as the peaks
 * roll over (~0.4 s and ~1 s). White, the LFO's audio work a block (hl_lfo.c): the peak of the last 256 blocks, then
 * the peak since either position's words changed. Grey, this page a frame, from the top of screen_update to the
 * playheads' last dot (the readout's own text not counted), only frames no audio block cut into (else that block's
 * whole audio work would count too): the peak of the last 32 frames that kept the still part, then the peak of the
 * full redraws since the still part last changed; "-" for none yet */
static uint32_t sc_win, sc_now, sc_full, sc_key; static uint8_t sc_n, sc_now_ok, sc_win_ok, sc_full_ok;
static char *kc(char *p, uint32_t c, int ok)            /* cycles as thousands, rounded */
{
    if (!ok) return sq_cat(p, "-");
    return sq_num(p, (c + 500u) / 1000u, 1);
}
static void screen_update(void *scr, int dt)
{
    const uint32_t c0 = hl_cyc(), b0 = hl_cpu_blocks;
    sc_drawn = sc_kept = 0;
    page_frame(scr, dt);
    const uint32_t c = hl_cyc() - c0, clean = hl_cpu_blocks == b0;
    if (!sc_drawn) return;
    if (look_sig != sc_key) { sc_key = look_sig; sc_win = sc_now = sc_full = 0; sc_n = 0; sc_now_ok = sc_win_ok = sc_full_ok = 0; }
    if (sc_kept) {
        if (clean && (!sc_win_ok || c > sc_win)) { sc_win = c; sc_win_ok = 1; }
        if (++sc_n >= 32) { sc_now = sc_win; sc_now_ok = sc_win_ok; sc_win = 0; sc_win_ok = 0; sc_n = 0; }
    } else if (clean && (!sc_full_ok || c > sc_full)) { sc_full = c; sc_full_ok = 1; }
    /* (0.49, third timing build) of the white block: blue the tick, green the applies (thousands), grey how many
     * applies; orange the probe's peak (thousands; 4 when nothing cuts in). The page's own numbers aren't shown */
    char a[12], t[12], g[12], n[12], o[12];
    kc(a, hl_cpu_now, 1); kc(t, hl_cpu_tick, 1); kc(g, hl_cpu_app, 1); sq_num(n, hl_cpu_calls, 1); kc(o, hl_cpu_probe, 1);
    void *r = op1_raster();
    ntext(r, S_CPU_A, 8, 6, T_LABEL, 0, a, C_WHITE);
    ntext(r, S_CPU_S, 32, 6, T_LABEL, 0, t, C_BLUE);
    ntext(r, S_CPU_K, 56, 6, T_LABEL, 0, g, C_GREEN);
    ntext(r, S_CPU_N, 80, 6, T_LABEL, 0, n, C_LGREY);
    ntext(r, S_CPU_P, 104, 6, T_LABEL, 0, o, C_ORANGE);
}
#else
#define screen_update page_frame
#endif
#pragma GCC pop_options

const op1_screen_t SCREEN_heavensgates = { screen_init, screen_update };
