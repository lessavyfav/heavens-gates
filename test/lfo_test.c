/* HEAVEN'S GATES (the LFO) host tests: the words, the page's controls, the clock, the runs and every target, on the host mock.
 * cc -std=gnu99 -DOP1_HOST -I mock -I ../heavenslfo -I $SDK lfo_test.c harness.c ../heavenslfo/hl_words.c ../heavenslfo/hg_model.c ../heavenslfo/hl_steps.c -lm -o lfo_test */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>
#include "../heavenslfo/hl_lfo.c"             /* one translation unit: the statics are tested directly */

const op1_screen_t SCREEN_heavensgates = { 0, 0 };   /* the page: preview.c */
int16_t host_stage[8], host_env[128], host_bus[64], host_range[3] = { 0, 32767, 32767 };   /* {min, max, scale}: scale = */
int16_t host_eng_range[4] = { 0, 32767, 32767, 0 }, host_env_range[3] = { 0, 32767, 32767 };     /* range, R246's calls 1:1 */
int32_t host_pitch[128];
static int objs[6];
void *host_lfo_obj[6] = { &objs[0], &objs[1], &objs[2], &objs[3], &objs[4], &objs[5] };
uint8_t host_lfo_on[2] = { 1, 1 };
volatile int32_t host_tape_mode;
uint32_t host_rnd = 12345;
extern int16_t host_lfo_words[2][8];
extern int host_pos;
int pat(const char *name);
static int last_knob = -1, calls_knob, calls_env, calls_fx, calls_drum;
static int16_t last_mod;
static void add_sat(int16_t *p, int16_t m) { int32_t v = *p + m; *p = (int16_t)(v < -32768 ? -32768 : (v > 32767 ? 32767 : v)); }
/* as R246's (0.39): the knob / stage word plus the modulation x the range row's scale (R246: / 32768, a Q15 multiply;
 * here / 32767, so a scale equal to the range is exactly 1:1 and the older tests read the modulation as it was) */
static void add_sc(int16_t *p, int16_t m, int16_t sc) { add_sat(p, (int16_t)((int32_t)m * sc / 32767)); }
void host_knob_range_synth(int k, int16_t *m, int e, void *s) { (void)e; add_sc((int16_t *)s + k, *m, host_eng_range[2]); last_knob = k; last_mod = *m; calls_knob++; }
void host_knob_range_drum(int k, int16_t *m, int e, void *s) { (void)e; add_sc((int16_t *)s + k, *m, host_eng_range[2]); last_knob = k; last_mod = *m; calls_drum++; }
void host_fx_knob_mod(int16_t *m, const int16_t *r, int16_t *p) { add_sc(p, *m, r[2]); last_mod = *m; calls_fx++; }
void host_env_mod(int k, int16_t *m, void *s) { add_sc((int16_t *)s + k, *m, host_env_range[2]); last_knob = k; last_mod = *m; calls_env++; }
int16_t host_slot_words[2][8][8];                             /* the other sound keys (STEP's store, 0.27) */
int host_saves, host_screen = 0x1234;                             /* words a hold saved; the screen id (0.35) */
static struct { char k[24], v[170]; } kv[300];                /* op1rsettings */
static int kv_n, toasts;
int op1_setting_get_str(const char *f, const char *k, char *out, int size)
{
    char key[24]; snprintf(key, sizeof key, "%s.%s", f, k);
    for (int i = 0; i < kv_n; i++) if (!strcmp(kv[i].k, key)) { snprintf(out, (size_t)size, "%s", kv[i].v); return (int)strlen(out); }
    return 0;
}
void op1_setting_set_str(const char *f, const char *k, const char *v)
{
    char key[24]; snprintf(key, sizeof key, "%s.%s", f, k);
    if (strlen(v) > 160) return;                              /* as the core: up to 160 */
    for (int i = 0; i < kv_n; i++) if (!strcmp(kv[i].k, key)) { snprintf(kv[i].v, sizeof kv[i].v, "%s", v); return; }
    if (kv_n < 300) { snprintf(kv[kv_n].k, sizeof kv[kv_n].k, "%s", key); snprintf(kv[kv_n].v, sizeof kv[kv_n].v, "%s", v); kv_n++; }
}
void op1_toast(const char *t) { (void)t; toasts++; }
int16_t host_snap_w[8], host_words[3][8];                   /* R246's display snapshot (0.21), the pages' words */
int32_t host_snap_i[3];
uint8_t host_snap_fresh;
int host_synth_page;

static int pass_n, fail_n;
static int32_t clamp15i(int32_t v) { return v < 0 ? 0 : (v > 32767 ? 32767 : v); }
#define CHECK(c, ...) do { if (c) pass_n++; else { fail_n++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

/* the beat clock, real time, not following the tape (as Heaven's Gates' harness) */
static op1_beat_t bt;
static void clock_start(int bpm) { bt.len = (int32_t)(2646000 / bpm) << 14; bt.next = bt.len; bt.step = 0x100000; bt.tape_pos = 0; bt.follows_tape = 0; }
static void metro(void) { bt.next -= bt.step; if (bt.next < 0) bt.next += bt.len; }
static void reset_all(void)
{
    memset(&clk, 0, sizeof clk); clk.nx = -1; clk.run = 0xFF;
    memset(rv, 0, sizeof rv); memset(rs, 0, sizeof rs); memset(fs, 0, sizeof fs); memset(dbp_of, 0, sizeof dbp_of); memset(rv2, 0, sizeof rv2); memset(rs2, 0, sizeof rs2); memset(fs2, 0, sizeof fs2); memset(use_v, 0, sizeof use_v); memset(use_s, 0, sizeof use_s);
    memset(cache, 0, sizeof cache); memset((void *)hl_page, 0, sizeof hl_page); memset((void *)hl_step, 0, sizeof hl_step);
    hl_store_clear(); kv_n = 0; toasts = 0; memset(host_slot_words, 0, sizeof host_slot_words);
    memset(hl_ui, 0, sizeof hl_ui); hl_ui[0].step = 1;            /* the playhead in step 2 */
    memset(use_v2, 0, sizeof use_v2); memset(use_s2, 0, sizeof use_s2); memset(use_d, 0, sizeof use_d); memset(mod_sh, 0, sizeof mod_sh);   /* (0.50) */
    host_snap_fresh = 1; host_synth_page = 0; memset(host_snap_w, 0, sizeof host_snap_w); memset(host_snap_i, 0, sizeof host_snap_i);
    for (int i = 0; i < 6; i++) use_v[i].g = use_v2[i].g = 32767;
    for (int i = 0; i < 2; i++) use_s[i].g = use_s2[i].g = 32767;
    host_tape_mode = 0; host_pos = 0;
    hl_defaults(host_lfo_words[0]); hl_defaults(host_lfo_words[1]);
    clock_start(120);
}
/* one block: the tick, then voice v's passes (1 then 0, as R246) with a full envelope, then the FX passes */
static int32_t env_end;
static void block_voice(int v)
{
    hl_tick(&bt);
    for (int i = 0; i < 128; i++) host_env[i] = 32767;
    hl_apply_synth(host_lfo_obj[v], host_lfo_words[0], 1);
    hl_apply_synth(host_lfo_obj[v], host_lfo_words[0], 0);
    env_end = host_env[127];
    hl_apply_fx(0, host_lfo_words[0], 2);
    metro();
}
static int32_t env_end_of(void) { return host_env[127]; }
static double step_pos(void) { return (double)clk.bp * 4 / 65536.0; }   /* 1/16: 4 steps a beat */

static void test_words(void)
{
    int16_t w[8];
    hl_defaults(w);
    hl_cfg c; hl_read(&c, w);
    CHECK(hl_match(w), "defaults carry the marker");
    CHECK(((uint16_t)w[7] >> 8) == HL_MARK && w[7] < 0, "word 7 high byte 0x96, negative");
    CHECK(c.g.pat == 0 && !strcmp(hg_pat_name(0), "classic"), "classic");
    CHECK(c.g.width == 16384 && c.g.shape == HG_SQU && c.g.mode == HG_NORM && c.g.rate == 4 && c.rate == HL_RATE_SYNC(4) && !c.free, "50 %% SQU NORM 1/16");
    CHECK(c.depth == 100 && c.offset == 0 && c.g.rot == 0 && c.g.swing == 50, "depth 100, offset 0, rotate 0, swing 50");
    CHECK(c.trig == HL_SYNC && c.target == HL_T_VOL && c.pol == HL_NEG && c.g.rnd == 0, "SYNC VOLUME -");
    for (int bit = 0; bit < 120; bit += 7) {                          /* fields across word boundaries */
        int16_t x[8] = { 0 };
        hl_put(x, bit, 8, 0xA5); CHECK(hl_get(x, bit, 8) == 0xA5, "put / get at bit %d", bit);
        hl_put(x, bit, 8, 0x5A); CHECK(hl_get(x, bit, 8) == 0x5A, "overwrite at bit %d", bit);
        int others = 0; for (int i = 0; i < 128; i++) if ((i < bit || i >= bit + 8) && hl_get(x, i, 1)) others++;
        CHECK(!others, "nothing else touched at bit %d", bit);
    }
    int16_t stock[8] = { 1000, 2000, 3000, 4000, 5000, 6000, 7000, 8000 }, quad[8] = { 0, 0, 0, 0, 0, 0, 0, (int16_t)0xA500 };
    CHECK(!hl_match(stock) && !hl_match(quad), "stock MIDI LFO and quad words are not ours");
    char row[64]; hl_row(row);
    char want[64]; snprintf(want, sizeof want, "[%d, %d, %d, %d, %d, %d, %d, %d]", w[0], w[1], w[2], w[3], w[4], w[5], w[6], w[7]);
    CHECK(!strcmp(row, want), "row %s", row);
    CHECK(strlen(HL_NAME) <= 15 && !strchr(HL_NAME, '\''), "list name fits");
    /* PITCH rescales the depth and offset */
    hl_put(w, HL_F_DEPTH, 50); hl_put(w, HL_F_OFS, 100 - 25);
    hl_set_target(w, HL_T_PITCH); hl_read(&c, w);
    CHECK(c.target == HL_T_PITCH && c.depth == 12 && c.offset == -6, "50 %% -> 12 st, -25 %% -> -6 st (%d, %d)", c.depth, c.offset);
    hl_set_target(w, HL_T_ENG0); hl_read(&c, w);
    CHECK(c.depth == 50 && c.offset == -25, "and back (%d, %d)", c.depth, c.offset);
    hl_set_target(w, HL_T_FX0 + 2); hl_read(&c, w);
    CHECK(c.depth == 50 && c.target == HL_T_FX0 + 2, "percent to percent: unchanged");
    /* rates: free (fast .. slow), then synced */
    char t[16];
    const char *want_rates[][2] = { { "0", "80 hz" }, { "14", "8.9 hz" }, { "28", "0.99 hz" }, { "47", "0.05 hz" }, { "48", "1/2" }, { "52", "1/16" }, { "54", "1/32" }, { "55", "1/1" }, { "56", "2/1" } };
    for (int i = 0; i < 9; i++) { hl_rate_text(t, atoi(want_rates[i][0])); CHECK(!strcmp(t, want_rates[i][1]), "rate %s reads %s (%s)", want_rates[i][0], want_rates[i][1], t); }
    for (int k = 1; k < HL_FREE_N; k++) CHECK(hl_free_centi[k] < hl_free_centi[k - 1] && hl_free_dq24[k] < hl_free_dq24[k - 1], "free rates fall, %d", k);
    hl_put(w, HL_F_RATE, 14); hl_read(&c, w);
    CHECK(c.free && c.g.rate == 1, "a free rate runs as 1/4: a step a beat");
}

static void test_mod(void)
{
    hl_cfg c; int16_t w[8]; hl_defaults(w); hl_read(&c, w);
    CHECK(hl_mod(&c, 32767) == 0 && hl_mod(&c, 0) == -32767, "- 100 %%: open 0, shut -full");
    c.pol = HL_POS;
    CHECK(hl_mod(&c, 32767) == 32767 && hl_mod(&c, 0) == 0, "+ 100 %%: open +full, shut 0");
    c.pol = HL_BI;
    CHECK(hl_mod(&c, 32767) == 16383 && hl_mod(&c, 0) == -16384, "+- 100 %%: half each way (%d %d)", hl_mod(&c, 32767), hl_mod(&c, 0));
    c.pol = HL_NEG; c.depth = 50; c.offset = 20;
    CHECK(hl_mod(&c, 32767) == 6553 && hl_mod(&c, 0) == 6553 - 16383, "offset moves it (%d %d)", hl_mod(&c, 32767), hl_mod(&c, 0));
    c.offset = 100; c.pol = HL_POS; c.depth = 100;
    CHECK(hl_mod(&c, 32767) == 32767, "clamped at the reach");
}

static int same_steps(const hl_steps *a, const hl_steps *b)
{
    if (a->starts != b->starts || a->len != b->len || a->orig != b->orig || a->rnd != b->rnd) return 0;
    for (int i = 0; i < a->len; i++) {
        if (!((a->starts >> i) & 1)) continue;
        const int h = a->has[i];
        if (h != b->has[i]) return 0;
        if ((h & HL_S_SHAPE) && a->shape[i] != b->shape[i]) return 0;
        if ((h & HL_S_DEPTH) && a->depth[i] != b->depth[i]) return 0;
        if ((h & HL_S_WIDTH) && a->width[i] != b->width[i]) return 0;
        if ((h & HL_S_TARGET) && a->target[i] != b->target[i]) return 0;
        if ((h & HL_S_POL) && a->pol[i] != b->pol[i]) return 0;
        if ((h & HL_S_TARGET2) && a->target2[i] != b->target2[i]) return 0;
        if ((h & HL_S_DEPTH2) && a->depth2[i] != b->depth2[i]) return 0;
        if ((h & HL_S_OFS) && a->ofs[i] != b->ofs[i]) return 0;
        if ((h & HL_S_POL2) && a->pol2[i] != b->pol2[i]) return 0;
    }
    return 1;
}
static void service(void) { hl_store_service(clk.calls + 100000u); }
#define PLACE(w) hl_place_of(hl_pat_get(w))
static void push(int knob, int shift, int held)                 /* an encoder push on the page, held `held` blocks */
{
    op1_input in = { 0 };
    in.type = OP1_IN_KEY; in.code = (uint8_t)(0x3B + knob); in.pressed = 1; in.shift = (uint8_t)shift; in.screen = host_screen;
    hl_page_screen = host_screen; hl_page_drawn = hl_ui[0].blocks;
    hl_input(&in);
    hl_ui[0].blocks += (uint32_t)held; hl_page_drawn = hl_ui[0].blocks;
    in.pressed = 0; hl_input(&in);
}
/* the Shift latch (0.38): a quick tap of Shift on the page latches the Shift row; turns and holds follow it, quick
 * pushes don't; holding Shift, a slow press or an event elsewhere don't latch; leaving lets it go */
static void shift_key(int pressed, int screen)
{
    op1_input in = { 0 };
    in.type = OP1_IN_KEY; in.code = 0x26; in.pressed = (uint8_t)pressed; in.shift = (uint8_t)pressed; in.screen = screen;
    hl_page_screen = host_screen; hl_page_drawn = hl_ui[0].blocks;
    hl_input(&in);
}
static void shift_tap(int blocks) { shift_key(1, host_screen); hl_ui[0].blocks += (uint32_t)blocks; shift_key(0, host_screen); }
static void test_latch(void)
{
    reset_all();
    int16_t *w = host_lfo_words[0];
    memset(acc, 0, sizeof acc);
    hl_latch = 0; hl_page[0] = 0; hl_step[0] = 0;
    hl_event(OP1_EV_BOOT_DONE, 0);                                /* the step store loaded: holds can roll */
    shift_tap(40); CHECK(hl_latch, "a quick tap of Shift latches");
    { const unsigned wd = hl_get(w, HL_F_WIDTH), dp = hl_get(w, HL_F_DEPTH);
      hl_turn(w, 0, 1, -3 * 1024, 0);
      CHECK(hl_get(w, HL_F_WIDTH) != wd && hl_get(w, HL_F_DEPTH) == dp, "latched: green turns WIDTH, not DEPTH"); }
    push(0, 0, 20); CHECK(hl_step[0], "latched: a quick blue push still opens STEPS");
    push(0, 0, 20); CHECK(!hl_step[0], "and closes it");
    push(1, 0, 300); CHECK(hl_rolled.field == 5, "latched: a green hold rolls the widths (Shift's), field %d", hl_rolled.field);
    shift_tap(40); CHECK(!hl_latch, "another tap lets it go");
    { const unsigned dp = hl_get(w, HL_F_DEPTH); hl_turn(w, 0, 1, -3 * 1024, 0);
      CHECK(hl_get(w, HL_F_DEPTH) != dp, "unlatched: green turns DEPTH again"); }
    /* holding Shift and turning, a slow press, a tap on another screen: no latch */
    { shift_key(1, host_screen);
      op1_input k = { 0 }; k.type = OP1_IN_KNOB; k.code = 1; k.delta = 1024; k.shift = 1; k.screen = host_screen; hl_input(&k);
      hl_ui[0].blocks += 20; shift_key(0, host_screen); CHECK(!hl_latch, "Shift + a turn doesn't latch"); }
    shift_tap(400); CHECK(!hl_latch, "a slow press of Shift doesn't latch");
    shift_key(1, 0x999); hl_ui[0].blocks += 20; shift_key(0, 0x999); CHECK(!hl_latch, "a tap on another screen doesn't latch");
    /* latched, then an event on another screen: off */
    shift_tap(40); CHECK(hl_latch, "latched again");
    { op1_input in = { 0 }; in.type = OP1_IN_KEY; in.code = 0x05; in.pressed = 1; in.screen = 0x999; hl_input(&in); }
    CHECK(!hl_latch, "an event elsewhere lets the latch go");
    hl_latch = 0;
}
static void test_turns(void)
{
    reset_all();
    int16_t *w = host_lfo_words[0];
    hl_cfg c;
    memset(acc, 0, sizeof acc);
    hl_turn(w, 0, 0, -1024, 0); hl_read(&c, w);
    CHECK(c.g.pat == HL_PAT_USER0 + HL_NUSER - 1, "blue left from 01 CLASS wraps to the last place (USER 10, 0.30)");
    hl_turn(w, 0, 0, 512, 0); hl_turn(w, 0, 0, 512, 0); hl_read(&c, w);
    CHECK(c.g.pat == 0, "two half detents = one step");
    hl_turn(w, 0, 1, 3 * 1024, 0); hl_read(&c, w);
    CHECK(c.depth == 100, "green: depth stops at 100 %%");
    hl_turn(w, 0, 1, -30 * 1024, 0); hl_read(&c, w);
    CHECK(c.depth == 70, "green: depth 70");
    hl_turn(w, 0, 1, -300 * 1024, 0); hl_read(&c, w);
    CHECK(c.depth == 0, "depth stops at 0 (no negative)");
    hl_turn(w, 0, 1, 70 * 1024, 0);
    hl_turn(w, 0, 1, 3 * 1024, 1); hl_read(&c, w);
    CHECK(c.g.width == (53 * 32767 + 50) / 100 && c.depth == 70, "Shift green: width +3 %%");
    hl_turn(w, 0, 2, 9 * 1024, 0); hl_read(&c, w);
    CHECK(c.g.shape == HG_WAS, "white clamps at WAS");
    hl_turn(w, 0, 3, -4096, 0); hl_read(&c, w);
    CHECK(c.g.mode == HG_FLIP, "red left: FLIP");
    hl_turn(w, 0, 0, 1024, 1); hl_read(&c, w);
    CHECK(c.g.rate == 3 && !c.free, "Shift blue right from 1/16: 1/8T, slower (0.19)");
    hl_turn(w, 0, 0, -9 * 1024, 1); hl_read(&c, w);
    CHECK(c.rate == HL_RATE_SYNC(6) && c.g.rate == 6, "left stops at 1/32");
    hl_turn(w, 0, 0, 7 * 1024, 1); hl_read(&c, w);
    CHECK(c.rate == HL_RATE_SYNC(7) && c.g.rate == 7, "right: ... 1/2, then 1/1");
    hl_turn(w, 0, 0, 1024, 1); hl_read(&c, w);
    CHECK(c.rate == HL_RATE_SYNC(8) && c.g.rate == 8, "then 2/1");
    hl_turn(w, 0, 0, 1024, 1); hl_read(&c, w);
    CHECK(c.rate == HL_FREE_N - 1 && c.free, "right past 2/1: the slowest free rate");
    hl_turn(w, 0, 0, 99 * 1024, 1); hl_read(&c, w);
    CHECK(c.rate == 0 && c.free, "on right: faster, to 80 Hz");
    hl_turn(w, 0, 0, -54 * 1024, 1); hl_read(&c, w);
    CHECK(c.rate == HL_RATE_SYNC(4), "back to 1/16");
    hl_turn(w, 0, 2, -20 * 1024, 1); hl_read(&c, w);
    CHECK(c.g.rot == -15, "Shift white: rotate clamps at -15");
    hl_turn(w, 0, 3, 8 * 1024, 1); hl_read(&c, w);
    CHECK(c.g.swing == 58, "Shift red: swing 58");
    /* pushes (0.35, Tim): a quick push does the push's job, a hold (0.4 s) randomizes that value in every period */
    hl_event(OP1_EV_BOOT_DONE, 0);
    int16_t keep[8]; memcpy(keep, w, 16);
    int16_t before[8]; memcpy(before, w, 16);
    push(1, 0, 20);
    CHECK(!memcmp(before, w, 16) && !hl_store_custom(PLACE(w)), "a quick green push: nothing");
    push(1, 0, 300);
    const hl_steps *rs = hl_store_get(PLACE(w));
    int inrange = rs != 0, allown = rs != 0;
    for (int a = 0; rs && a < 16; a++) if ((rs->starts >> a) & 1) { allown &= (rs->has[a] & HL_S_DEPTH) != 0; inrange &= rs->depth[a] <= 71; }
    CHECK(rs && (rs->rnd & HL_S_DEPTH) && allown && inrange && !memcmp(before, w, 16), "a green hold: every period its own depth, 0..the set 71 %%, flagged ??? (the words as they were)");
    uint8_t d0[16]; for (int a = 0; a < 16; a++) d0[a] = rs->depth[a];
    push(1, 0, 300);
    int diff = 0; for (int a = 0; a < 16; a++) diff += rs->depth[a] != d0[a];
    CHECK(diff > 0, "again: new depths (%d periods changed)", diff);
    CHECK(hl_rolled.live && hl_rolled.field == 1 && !hl_rolled.settings && hl_rolled.t == hl_ui[0].blocks, "the page blinks DEPTH from the release (0.36)");
    hl_turn(w, 0, 1, 1024, 0);
    CHECK(!hl_steps_any(rs, HL_S_DEPTH) && !(rs->rnd & HL_S_DEPTH), "a green turn evens them");
    push(2, 0, 300);
    CHECK((rs->rnd & HL_S_SHAPE) && hl_steps_any(rs, HL_S_SHAPE), "a white hold: random shapes");
    push(1, 1, 300);
    int wok = 1; for (int a = 0; a < 16; a++) if ((rs->starts >> a) & 1) wok &= rs->width[a] >= 10 && rs->width[a] <= 90;
    CHECK((rs->rnd & HL_S_WIDTH) && wok, "Shift + green hold: random widths, 10..90 %%");
    CHECK(hl_rolled.field == 5, "it blinks WIDTH");
    hl_turn(w, 0, 1, 1024, 1);
    CHECK(!(rs->rnd & HL_S_WIDTH) && !hl_steps_any(rs, HL_S_WIDTH), "a Shift + green turn evens them");
    const int sv = host_saves;
    push(2, 1, 300); hl_read(&c, w);
    CHECK((c.g.rnd & HG_R_ROT) && host_saves == sv + 1, "Shift + white hold: a rotation per pass (the sound's words, saved)");
    CHECK(hl_rolled.field == 6, "it blinks ROTATE");
    { const uint32_t t = hl_rolled.t; push(0, 0, 300); push(3, 0, 300); push(1, 0, 20);
      CHECK(hl_rolled.t == t && !hl_page[0] && !hl_step[0], "main page blue / orange holds, a quick green push: no roll, no blink, no mode"); }
    memcpy(before, w, 16);
    push(0, 1, 20); push(3, 1, 20); push(1, 1, 20); push(2, 1, 20);
    CHECK(!memcmp(before, w, 16) && !hl_step[0] && !hl_page[0], "Shift + quick pushes: nothing");
    push(0, 0, 20);
    CHECK(hl_step[0], "a quick blue push: STEPS");
    push(0, 0, 20);
    CHECK(!hl_step[0], "and out");
    host_screen = 0x999;
    { op1_input in = { 0 }; in.type = OP1_IN_KEY; in.code = 0x3C; in.pressed = 1; in.screen = host_screen;
      CHECK(!hl_input(&in), "another screen: the push isn't taken"); }
    host_screen = 0x1234;
    /* settings page holds */
    push(3, 0, 20);
    CHECK(hl_page[0], "a quick orange push: SETTINGS");
    push(0, 0, 300);
    int tok = 1; for (int a = 0; a < 16; a++) if ((rs->starts >> a) & 1) tok &= (rs->has[a] & HL_S_TARGET) && rs->target[a] < HL_T_N;
    CHECK((rs->rnd & HL_S_TARGET) && tok && hl_page[0] && !hl_step[0], "settings, a blue hold: random targets (no STEPS)");
    CHECK(hl_rolled.field == 0 && hl_rolled.settings, "it blinks TARGET (the settings page's)");
    { const uint32_t t = hl_rolled.t; push(2, 0, 300); CHECK(hl_rolled.t == t, "settings, a white hold: nothing to roll"); }
    push(1, 0, 300);
    int ook = 1; for (int a = 0; a < 16; a++) if ((rs->starts >> a) & 1) { hl_dest dd; int ow; hl_seg_dest(cfg_of(0, w), rs, 0, a, &dd, &ow); ook &= dd.offset * 2 <= hl_range(dd.target) && -dd.offset * 2 <= hl_range(dd.target); }
    CHECK((rs->rnd & HL_S_OFS) && ook, "a green hold: random offsets, within half the reach");
    push(3, 0, 300);
    CHECK((rs->rnd & HL_S_POL) && hl_page[0], "an orange hold: random polarities (the page stays)");
    hl_set_target2(w, HL_T_ENG0 + 1);
    push(0, 1, 300); push(1, 1, 300); push(3, 1, 300);
    int t2ok = 1; for (int a = 0; a < 16; a++) if ((rs->starts >> a) & 1) t2ok &= rs->target2[a] != rs->target[a];
    CHECK((rs->rnd & (HL_S_TARGET2 | HL_S_DEPTH2 | HL_S_POL2)) == (HL_S_TARGET2 | HL_S_DEPTH2 | HL_S_POL2) && t2ok, "Shift holds: targets 2 (never the period's target), depths 2, polarities 2");
    CHECK(hl_rolled.field == 7, "the last blinks POL 2");
    { static const int8_t want[2][4][2] = { { { -1, -1 }, { 1, 5 }, { 2, 6 }, { -1, -1 } }, { { 0, 4 }, { 1, 5 }, { -1, -1 }, { 3, 7 } } };
      int ok = 1; for (int sp = 0; sp < 2; sp++) for (int k = 0; k < 4; k++) for (int sh = 0; sh < 2; sh++) ok &= hl_hold_field(sp, k, sh) == want[sp][k][sh];
      CHECK(ok, "the spinning value for each hold: the one it rolls"); }
    /* a hand edit of one period: CUST, not ??? */
    hl_press(0, 0); hl_sel[0] = 0;
    hl_turn(w, 0, 3, 1024, 0);                                     /* settings in STEP, orange: period 1's polarity */
    CHECK(!(rs->rnd & HL_S_POL) && hl_steps_any(rs, HL_S_POL) && (rs->rnd & HL_S_TARGET), "a hand edit: polarity CUST, the targets still ???");
    hl_step[0] = 0; hl_page[0] = 0;
    service();
    hl_steps kept = *rs;
    hl_store_clear(); hl_event(OP1_EV_BOOT_DONE, 0);
    const hl_steps *rb = hl_store_get(PLACE(w));
    CHECK(rb && rb->rnd == kept.rnd && same_steps(rb, &kept), "??? kept through a power cycle, as CUST");
    reset_all(); memcpy(w, keep, 16);
    /* the settings page */
    hl_press(0, 3);
    CHECK(hl_page[0] == 1, "red push: settings");
    int16_t before2[8]; memcpy(before2, w, 16);
    hl_press(0, 1); hl_press(0, 2); hl_turn(w, 0, 1, 0, 2);
    CHECK(!memcmp(before2, w, 16), "no rolls on the settings page");
    hl_turn(w, 0, 2, 2048, 0); hl_read(&c, w);
    CHECK(c.trig == HL_MONO, "white: trigger MONO");
    hl_turn(w, 0, 0, 1024, 0); hl_read(&c, w);
    CHECK(c.target == HL_T_PITCH && c.depth == 17, "blue: PITCH, depth 71 %% -> 17 st (%d)", c.depth);
    hl_turn(w, 0, 0, 1024, 0); hl_read(&c, w);
    CHECK(c.target == HL_T_ENG0 && c.depth == 71, "INST blue, back to percent (%d)", c.depth);
    hl_turn(w, 0, 0, 99 * 1024, 0); hl_read(&c, w);
    CHECK(c.target == HL_T_N - 1, "target clamps at FX red");
    hl_turn(w, 0, 1, -7 * 1024, 0); hl_read(&c, w);
    CHECK(c.offset == -7, "green: offset -7");
    hl_turn(w, 0, 3, 1024, 0); hl_read(&c, w);
    CHECK(c.pol == HL_BI, "red: +-");
    memcpy(before, w, 16);
    hl_turn(w, 0, 1, 5 * 1024, 1); hl_read(&c, w);
    CHECK(c.d2.target == HL_OFF && hl_get(w, HL_F_DEPTH2) == 55 && c.offset == -7, "Shift turns on the settings page go to destination 2 (0.18)");
    hl_press(0, 3);
    CHECK(hl_page[0] == 0, "red push again: back");
    /* drums: no PITCH */
    int16_t *d = host_lfo_words[1];
    hl_page[1] = 1;
    hl_turn(d, 1, 0, 1024, 0); hl_read(&c, d);
    CHECK(c.target == HL_T_ENG0, "drum: VOLUME -> DRUM blue (PITCH skipped)");
    hl_turn(d, 1, 0, -1024, 0); hl_read(&c, d);
    CHECK(c.target == HL_T_VOL, "and back to VOLUME");
    CHECK(hl_match(w) && hl_match(d), "the marker survives every edit");
}

/* the effect's sound as it loads: classic at 1/16, open on the marked steps' first halves */
static void test_sync_volume(void)
{
    reset_all();
    const uint32_t bits = hg_pat_bits(0);
    int checked = 0, wrong = 0;
    for (int b = 0; b < 4 * 1380; b++) {
        block_voice(0);
        const double sp = step_pos(), fr = sp - floor(sp);
        if (b > 4 && fr > 0.2 && fr < 0.3) {
            const int st = (int)floor(sp) % 16, open = (bits >> st) & 1;
            checked++;
            if (open ? env_end < 32000 : env_end > 800) { wrong++; if (wrong < 4) printf("  step %d gain %d\n", st, env_end); }
        }
    }
    CHECK(checked > 200 && !wrong, "SYNC volume follows classic (%d checks, %d wrong)", checked, wrong);
    /* play mid-beat: step 1 at once */
    for (int b = 0; b < 100; b++) block_voice(0);
    host_tape_mode = 2;
    block_voice(0);
    CHECK(clk.bp == 0, "play: the pattern at step 1 (bp %d)", clk.bp);
    CHECK(env_end > 32000, "step 1 is open");
    for (int b = 0; b < 40; b++) block_voice(0);
    host_tape_mode = 1; block_voice(0);
    CHECK(clk.bp > 0, "play -> rec isn't a restart");
    host_tape_mode = 0; block_voice(0);
    for (int b = 0; b < 30; b++) block_voice(0);
    hl_midi_start(); block_voice(0);
    CHECK(clk.bp == 0, "MIDI START: step 1");
    /* the declick: a shut step ramps over one block */
    reset_all();
    int ramp = 0;
    for (int b = 0; b < 400; b++) {
        hl_tick(&bt);
        for (int i = 0; i < 128; i++) host_env[i] = 32767;
        const int32_t g0 = use_v[0].g;
        hl_apply_synth(host_lfo_obj[0], host_lfo_words[0], 0);
        if (g0 > 30000 && use_v[0].g < 1000) { ramp = host_env[0] > 30000 && host_env[64] > 12000 && host_env[64] < 20000 && host_env[127] < 1000; break; }
        metro();
    }
    CHECK(ramp, "open to shut ramps over the block (%d %d %d)", host_env[0], host_env[64], host_env[127]);
    host_lfo_on[0] = 0;
    for (int i = 0; i < 128; i++) host_env[i] = 32767;
    CHECK(!hl_apply_synth(host_lfo_obj[0], host_lfo_words[0], 0) && host_env[64] == 32767, "LFO off: nothing");
    host_lfo_on[0] = 1;
}

static void test_key_shot(void)
{
    reset_all();
    int16_t *w = host_lfo_words[0];
    hl_put(w, HL_F_TRIG, HL_KEY);
    hl_put(w, HL_F_PAT, (unsigned)pat("8th"));                  /* two-step cycles (0.29: CLASSIC's step 2 starts one) */
    for (int b = 0; b < 50; b++) block_voice(0);
    hl_trig_synth(host_lfo_obj[0], w);
    for (int b = 0; b < 43; b++) block_voice(0);
    hl_trig_synth(host_lfo_obj[1], w);
    CHECK(rv[0].bp == 43 * clk.dbp && rv[1].bp == 0, "KEY: each voice from its own note (%d %d)", rv[0].bp, rv[1].bp);
    CHECK(last_v == 1, "the page follows the last voice");
    for (int b = 0; b < 60; b++) { hl_tick(&bt); metro(); }
    /* voice 0 at 103 blocks (1.2 steps: step 2, shut for 8TH); voice 1 at 60 blocks (0.7 steps: step 1's second half, shut) */
    for (int i = 0; i < 128; i++) host_env[i] = 32767;
    hl_apply_synth(host_lfo_obj[0], w, 0);
    CHECK(use_v[0].g <= 1, "voice 0 on its step 2: shut (%d: -90 dB, as the effect)", use_v[0].g);
    for (int b = 0; b < 30; b++) { hl_tick(&bt); metro(); }   /* voice 0 at 133 blocks = 1.54 steps; voice 1 at 1.04: step 2 */
    hl_apply_synth(host_lfo_obj[1], w, 0);
    hl_apply_synth(host_lfo_obj[0], w, 0);
    CHECK(use_v[1].g <= 1, "voice 1 on its step 2: shut");
    hl_trig_synth(host_lfo_obj[0], w);
    hl_tick(&bt); metro();
    hl_apply_synth(host_lfo_obj[0], w, 0);
    CHECK(use_v[0].g == 32767, "a new note: step 1 again, open");
    /* SHOT: one pass, then the target's own setting */
    reset_all();
    hl_put(w, HL_F_TRIG, HL_SHOT);
    hl_trig_synth(host_lfo_obj[0], w);
    int shut_seen = 0;
    for (int b = 0; b < 1378 - 2; b++) { block_voice(0); if (env_end < 800) shut_seen = 1; }
    CHECK(shut_seen && !rv[0].done, "SHOT: the pattern plays its pass");
    for (int b = 0; b < 60; b++) block_voice(0);                 /* the rest of step 16 (its second half is shut) */
    for (int b = 0; b < 400; b++) { block_voice(0); if (env_end < 32000) shut_seen = 2; }
    CHECK(rv[0].done && shut_seen == 1, "then the volume stays up");
    hl_trig_synth(host_lfo_obj[0], w);
    shut_seen = 0;
    for (int b = 0; b < 300; b++) { block_voice(0); if (env_end < 800) shut_seen = 1; }
    CHECK(!rv[0].done && shut_seen, "a new note plays it again");
    /* MONO: one for all, from every note */
    reset_all();
    hl_put(w, HL_F_TRIG, HL_MONO);
    for (int b = 0; b < 77; b++) block_voice(0);
    hl_trig_synth(host_lfo_obj[3], w);
    CHECK(rs[0].bp == 0, "MONO restarts at any voice's note");
    for (int b = 0; b < 10; b++) block_voice(0);
    CHECK(rs[0].bp == 10 * clk.dbp, "and runs on");
}

static void test_pitch_knobs(void)
{
    reset_all();
    int16_t *w = host_lfo_words[0];
    hl_set_target(w, HL_T_PITCH);
    hl_put(w, HL_F_POL, HL_POS); hl_put(w, HL_F_DEPTH, 7); hl_put(w, HL_F_WIDTH, 100);   /* SQU 100 %: always open */
    hl_tick(&bt);
    for (int i = 0; i < 128; i++) host_pitch[i] = 1000000;
    hl_apply_synth(host_lfo_obj[0], w, 0);
    const double want = 1000000 * pow(2, 7 / 12.0);
    CHECK(fabs(host_pitch[0] - want) / want < 0.001 && host_pitch[127] == host_pitch[0], "+7 st: x %.4f (%d)", want / 1e6, host_pitch[0]);
    metro();
    hl_put(w, HL_F_POL, HL_NEG); hl_put(w, HL_F_DEPTH, 24); hl_put(w, HL_F_MODE, HG_FLIP);   /* FLIP 100 %: always shut */
    hl_tick(&bt);
    for (int i = 0; i < 128; i++) host_pitch[i] = -1000000;
    hl_apply_synth(host_lfo_obj[0], w, 0);
    CHECK(abs(host_pitch[5] + 250000) < 250, "-24 st: a quarter, sign kept (%d)", host_pitch[5]);
    calls_env = calls_knob = 0;
    CHECK(!hl_apply_synth(host_lfo_obj[0], w, 1), "pitch: nothing in the envelope pass");
    /* engine knob: + - 80 %, offset +20 %, TRI */
    reset_all();
    hl_set_target(w, HL_T_ENG0 + 1);
    hl_put(w, HL_F_POL, HL_BI); hl_put(w, HL_F_DEPTH, 80); hl_put(w, HL_F_OFS, 120); hl_put(w, HL_F_SHAPE, HG_TRI); hl_put(w, HL_F_PAT, (unsigned)pat("4th"));
    int ok = 1, n = 0;
    for (int b = 0; b < 700; b++) {
        hl_tick(&bt);
        calls_knob = 0;
        hl_apply_synth(host_lfo_obj[2], w, 1);
        const int none = calls_knob == 0;
        hl_apply_synth(host_lfo_obj[2], w, 0);
        const hl_cfg *cf = cfg_of(0, w);
        hl_dest d1; hl_dest_get(cf, 0, &d1);
        const int32_t want_m = hl_mod(cf, gate_at(0, cf, clk.bp, 0, 0, &d1, 0, 0, 6));
        if (!none || calls_knob != 1 || last_knob != 1 || last_mod != want_m) ok = 0;
        n++;
        metro();
    }
    CHECK(ok && n == 700, "INST green gets the gate in pass 0 only, in knob units");
    /* envelope target: pass 1 */
    hl_set_target(w, HL_T_ENV0 + 2);
    calls_env = 0; hl_tick(&bt);
    hl_apply_synth(host_lfo_obj[2], w, 0);
    hl_apply_synth(host_lfo_obj[2], w, 1);
    CHECK(calls_env == 1 && last_knob == 2, "ENV S in pass 1");
    /* FX target: the FX pass, not the voices */
    hl_set_target(w, HL_T_FX0 + 3);
    calls_fx = 0; hl_tick(&bt);
    CHECK(!hl_apply_synth(host_lfo_obj[2], w, 0) && hl_apply_fx(0, w, 2) && calls_fx == 1, "FX red in pass 2");
    /* no smoothing (0.15): a knob gets the gate as it is, the first block */
    reset_all();
    hl_set_target(w, HL_T_ENG0);
    hl_put(w, HL_F_POL, HL_POS); hl_put(w, HL_F_WIDTH, 100);
    hl_tick(&bt); hl_apply_synth(host_lfo_obj[0], w, 0);
    CHECK(last_mod == 32767, "no smoothing: + 100 %% open is the whole range at once (%d)", last_mod);
}

/* 0.39: 100 % depth is a knob's whole range whatever R246's scale for it (Tim at 0.38: a + square at 100 % on WOOF's
 * MIX, a custom FX's knob, went 0 .. 37 %): with every scale at 37 % of the range, an always-open + gate takes each
 * target from 0 to the top; with the scale as the range, it's one call as before */
static void test_full_range(void)
{
    int16_t *w = host_lfo_words[0], *d = host_lfo_words[1];
    static const struct { int t, drum; const char *name; } T[] = {
        { HL_T_FX0 + 3, 0, "FX red" }, { HL_T_ENG0 + 1, 0, "INST green" }, { HL_T_ENV0 + 2, 0, "ENV S" },
        { HL_T_ENG0 + 3, 1, "DRUM red" }, { HL_T_FX0 + 1, 1, "drum FX green" } };
    for (unsigned i = 0; i < sizeof T / sizeof *T; i++) {
        for (int sc = 0; sc < 2; sc++) {
            host_range[2] = host_eng_range[2] = host_env_range[2] = sc ? 12000 : 32767;
            reset_all();
            int16_t *lw = T[i].drum ? d : w;
            hl_set_target(lw, T[i].t);
            hl_put(lw, HL_F_POL, HL_POS); hl_put(lw, HL_F_WIDTH, 100); hl_put(lw, HL_F_DEPTH, 100);
            hl_tick(&bt);
            calls_fx = calls_knob = calls_env = calls_drum = 0;
            memset(host_stage, 0, sizeof host_stage);
            const int k = T[i].t >= HL_T_FX0 ? T[i].t - HL_T_FX0 : T[i].t >= HL_T_ENV0 ? T[i].t - HL_T_ENV0 : T[i].t - HL_T_ENG0;
            if (!T[i].drum) { if (T[i].t >= HL_T_FX0) hl_apply_fx(0, w, 2); else hl_apply_synth(host_lfo_obj[0], w, T[i].t >= HL_T_ENV0 ? 1 : 0); }
            else { if (T[i].t >= HL_T_FX0) hl_apply_fx(0, d, 5); else hl_apply_drum(0, d, 3); }
            const int v = host_stage[k], calls = calls_fx + calls_knob + calls_env + calls_drum;
            CHECK(v >= 32700, "%s at 100 %% depth reaches %d of 32767 (R246's scale %s)", T[i].name, v, sc ? "37 %" : "1:1");
            CHECK(sc || calls == 1, "%s: R246's scale as its range is one call (%d)", T[i].name, calls);
            printf("  %s, R246's scale %s: 100 %% depth reaches %d of 32767 in %d call%s\n", T[i].name, sc ? "37 %" : "1:1", v, calls, calls == 1 ? "" : "s");
        }
    }
    host_range[2] = host_eng_range[2] = host_env_range[2] = 32767;
}

static void test_drums(void)
{
    reset_all();
    int16_t *d = host_lfo_words[1];
    int checked = 0, wrong = 0;
    const uint32_t bits = hg_pat_bits(0);
    for (int b = 0; b < 1380; b++) {
        hl_tick(&bt);
        hl_apply_drum(0, d, 3); hl_apply_drum(0, d, 4);
        for (int i = 0; i < 64; i++) host_bus[i] = 20000;
        hl_apply_fx(0, d, 5);
        const double sp = step_pos(), fr = sp - floor(sp);
        if (b > 4 && fr > 0.2 && fr < 0.3) {
            const int open = (bits >> ((int)floor(sp) % 16)) & 1;
            checked++;
            if (open ? host_bus[63] < 19500 : host_bus[63] > 500) wrong++;
        }
        metro();
    }
    CHECK(checked > 50 && !wrong, "drum VOLUME gates the drum bus (%d checks, %d wrong)", checked, wrong);
    hl_set_target(d, HL_T_ENG0 + 3);
    calls_drum = 0; hl_tick(&bt);
    CHECK(hl_apply_drum(0, d, 3) && calls_drum == 1 && last_knob == 3 && !hl_apply_drum(0, d, 4), "DRUM red in pass 3");
    hl_put(d, HL_F_TRIG, HL_KEY);
    for (int b = 0; b < 50; b++) { hl_tick(&bt); metro(); }
    hl_trig_drum(0, d);
    CHECK(rs[1].bp == 0, "a drum hit restarts KEY");
    host_lfo_words[1][7] = 1000;                              /* another LFO in the drum slot */
    for (int i = 0; i < 64; i++) host_bus[i] = 20000;
    CHECK(!hl_apply_fx(0, host_lfo_words[1], 5) && host_bus[10] == 20000, "not our words: nothing");
}

/* destination 2 (0.18) */
static void test_dest2(void)
{
    reset_all();
    int16_t *w = host_lfo_words[0];
    hl_cfg c;
    hl_read(&c, w);
    CHECK(c.d2.target == HL_OFF && c.d2.depth == 50 && c.d2.pol == HL_POS && c.d2.offset == 0 && c.rate2 == HL_SAME, "destination 2: off, + at 50 %%, rate 2 SAME when picked");
    memset(acc, 0, sizeof acc);
    hl_page[0] = 1;
    hl_turn(w, 0, 0, 1024, 1); hl_read(&c, w);
    CHECK(c.d2.target == HL_T_PITCH && c.d2.depth == 12, "Shift blue: OFF -> PITCH (VOLUME is target 1), 50 %% -> 12 st (%d %d)", c.d2.target, c.d2.depth);
    hl_turn(w, 0, 0, 1024, 1); hl_read(&c, w);
    CHECK(c.d2.target == HL_T_ENG0 && c.d2.depth == 50, "then INST blue, back to percent");
    hl_turn(w, 0, 0, -2 * 1024, 1); hl_read(&c, w);
    CHECK(c.d2.target == HL_OFF, "left past PITCH: VOLUME skipped, OFF");
    hl_turn(w, 0, 0, 3 * 1024, 1);
    hl_turn(w, 0, 1, -20 * 1024, 1); hl_turn(w, 0, 3, -1024, 1); hl_read(&c, w);
    CHECK(c.d2.target == HL_T_ENG0 + 1 && c.d2.depth == 30 && c.d2.offset == 0 && c.d2.pol == HL_BI && c.rate2 == HL_SAME && c.d2.rate == c.rate,
          "INST green, depth 2 30, +-, rate 2 SAME (%d %d %d)", c.d2.target, c.d2.depth, c.d2.pol);
    hl_turn(w, 0, 2, 1024, 1); hl_read(&c, w);
    CHECK(c.rate2 == HL_RATE_SYNC(6) && c.d2.grate == 6, "Shift white right from SAME: 1/32");
    hl_turn(w, 0, 2, 2 * 1024, 1); hl_read(&c, w);
    CHECK(c.rate2 == HL_RATE_SYNC(4) && c.d2.rate == HL_RATE_SYNC(4), "then 1/16T, 1/16");
    hl_turn(w, 0, 2, 7 * 1024, 1); hl_read(&c, w);
    CHECK(c.rate2 == HL_FREE_N - 1 && c.d2.free && c.d2.grate == 1, "on past 2/1: the slowest free rate");
    hl_turn(w, 0, 2, -20 * 1024, 1); hl_read(&c, w);
    CHECK(c.rate2 == HL_SAME, "left back to SAME, and it stops there");
    { int16_t y[8]; hl_defaults(y); hl_put(y, HL_F_TGT2, HL_T_ENG0 + 3); hl_put(y, 108, 8, 100); hl_read(&c, y);
      CHECK(c.rate2 == HL_SAME, "0.18's offset 2 of 0 (the field 100) reads as rate 2 SAME"); }
    for (int k = 0; k < HL_RATE_N; k++) { int16_t y[8]; hl_defaults(y); hl_set_rate2(y, k); CHECK(hl_rate2(y) == k, "rate 2 %d round trip", k); }
    { int16_t y[8]; hl_defaults(y); CHECK(hl_rate2(y) == HL_SAME, "defaults: rate 2 SAME"); }
    hl_read(&c, w);
    CHECK(hl_match(w), "still ours");
    hl_turn(w, 0, 0, 1024, 0); hl_read(&c, w);
    CHECK(c.target == HL_T_PITCH, "target 1: VOLUME -> PITCH");
    hl_turn(w, 0, 0, 1024, 0); hl_turn(w, 0, 0, 1024, 0); hl_read(&c, w);
    CHECK(c.target == HL_T_ENG0 + 2, "target 1 skips target 2 (INST green): INST blue, then white (%d)", c.target);
    hl_turn(w, 0, 0, -10 * 1024, 0); hl_set_target(w, HL_T_VOL); hl_read(&c, w);
    int16_t x[8]; memcpy(x, w, 16);
    hl_put(x, HL_F_TGT2, HL_T_VOL + 1); hl_read(&c, x);
    CHECK(c.d2.target == HL_OFF, "a clash in the words reads as off");
    hl_page[0] = 0;
    /* the sound: VOLUME - 100 % and INST green +- 30 %, offset +15 % */
    calls_knob = 0;
    int ok = 1;
    for (int b = 0; b < 300; b++) {
        hl_tick(&bt);
        for (int i = 0; i < 128; i++) host_env[i] = 32767;
        calls_knob = 0;
        hl_apply_synth(host_lfo_obj[0], w, 1);
        hl_apply_synth(host_lfo_obj[0], w, 0);
        const hl_cfg *cf = cfg_of(0, w);
        hl_dest d1; hl_dest_get(cf, 0, &d1);
        const int32_t s0 = gate_at(0, cf, clk.bp, 0, 0, &d1, 0, 0, 6);
        hl_dest d2; hl_dest_get(cf, 1, &d2);
        if (calls_knob != 1 || last_knob != 1 || last_mod != hl_mod_dest(&d2, s0) || use_v[0].g != clamp15i(32767 + hl_mod(cf, s0))) ok = 0;
        metro();
    }
    CHECK(ok, "both destinations every block: the volume and the green knob");
    /* ROTATE moves destination 1 only (0.45, Tim): CLASSIC SQU, the volume and the green knob at the same rate;
     * rotate +4 changes the volume's gate and leaves the knob's exactly as at rotate 0 */
    {
        uint32_t k2[2] = { 0, 0 }, v1[2] = { 0, 0 };
        for (int t = 0; t < 2; t++) {
            reset_all();
            hl_set_target2(w, HL_T_ENG0 + 1); hl_put(w, HL_F_DEPTH2, 100); hl_put(w, HL_F_POL2, HL_POS);
            hl_put(w, HL_F_PAT, (unsigned)pat("drop"));   /* uneven, so a rotation shows */
            hl_put(w, HL_F_ROT, (unsigned)(HG_ROT_MAX + (t ? 4 : 0)));
            for (int b = 0; b < 1380; b++) {
                hl_tick(&bt);
                for (int i = 0; i < 128; i++) host_env[i] = 32767;
                hl_apply_synth(host_lfo_obj[0], w, 0);
                k2[t] = k2[t] * 31u + (uint32_t)last_mod; v1[t] = v1[t] * 31u + (uint32_t)env_end_of();
                metro();
            }
        }
        CHECK(k2[0] == k2[1], "rotate +4: destination 2 (the green knob) exactly as at rotate 0");
        CHECK(v1[0] != v1[1], "rotate +4: destination 1 (the volume) moves");
    }
    {                                                             /* 0.46: ROTATE +4 starts destination 1 on step 5 */
        int same = 1;
        for (int t = 0; t < 2; t++) {
            static int32_t g0[48];
            reset_all();
            hl_put(w, HL_F_PAT, (unsigned)pat("drop")); hl_put(w, HL_F_POL, HL_POS); hl_put(w, HL_F_SHAPE, HG_TRI);
            hl_put(w, HL_F_ROT, (unsigned)(HG_ROT_MAX + (t ? 4 : 0)));
            const hl_cfg *cf = cfg_of(0, w);
            hl_dest d; hl_dest_get(cf, 0, &d);
            for (int i = 0; i < 48; i++) {                        /* 1/16: a step is 16384 (Q16 beats); quarter steps */
                const int32_t g = gate_at(0, cf, (t ? 0 : 4 * 16384) + i * 4096 + 1000, 0, 0, &d, 0, 0, 6);
                if (!t) g0[i] = g; else if (g != g0[i]) same = 0;
            }
        }
        CHECK(same, "rotate +4: destination 1 at time t plays rotate 0's t + 4 steps (the pattern as written, from step 5)");
    }
    /* rate 2 (0.20): 16TH SQU 50 %, the volume at 1/16, the green knob at 1/8: the knob opens on every other step */
    reset_all();
    hl_put(w, HL_F_PAT, (unsigned)pat("16th"));
    hl_set_target2(w, HL_T_ENG0 + 1); hl_put(w, HL_F_DEPTH2, 100); hl_put(w, HL_F_POL2, HL_POS); hl_set_rate2(w, HL_RATE_SYNC(2));
    int checked = 0, wrong = 0, qok = 1;
    for (int b = 0; b < 1380; b++) {
        hl_tick(&bt);
        for (int i = 0; i < 128; i++) host_env[i] = 32767;
        hl_apply_synth(host_lfo_obj[0], w, 0);
        const double sp = step_pos(), fr = sp - floor(sp);
        if (b > 4 && fr > 0.2 && fr < 0.4) {
            const int k = (int)floor(sp), open2 = (k & 1) == 0;
            checked++;
            if (env_end_of() < 32000 || (open2 ? last_mod < 32000 : last_mod > 800)) wrong++;
        }
        const int32_t span = 16 * 65536, q2x2 = (2 * hl_ui[0].q2) % span, dq = q2x2 - hl_ui[0].q;
        if (b > 4 && (dq < -2 * 65536 || dq > 2 * 65536) && (dq + span > 2 * 65536) && (dq - span < -2 * 65536)) qok = 0;
        metro();
    }
    CHECK(checked > 200 && !wrong, "rate 2 1/8: the volume opens every step, the knob every other (%d checks, %d wrong)", checked, wrong);
    CHECK(qok, "destination 2's playhead moves at half the speed");
    /* rate 2 free while RATE is synced: destination 2 runs its own free run from a tape start */
    reset_all();
    hl_set_target2(w, HL_T_ENG0 + 1); hl_set_rate2(w, 14);   /* 8.89 Hz */
    for (int b = 0; b < 20; b++) block_voice(0);
    host_tape_mode = 2; block_voice(0); host_tape_mode = 0;
    for (int b = 0; b < 688; b++) block_voice(0);
    CHECK(fabs(fs2[0].bp / 65536.0 - 8.89 * 689 / 689.0625) < 0.01 && clk.bp < 65536 * 3, "rate 2 free 8.89 Hz: its own run (%.3f steps)", fs2[0].bp / 65536.0);
    hl_page[0] = 1; hl_turn(w, 0, 0, 8 * 1024, 1); hl_page[0] = 0; hl_read(&c, w);
    CHECK(c.d2.target == HL_T_FX0 + 1, "destination 2: FX green (%d)", c.d2.target);
    calls_fx = 0; hl_tick(&bt);
    CHECK(hl_apply_fx(0, w, 2) && calls_fx == 1, "FX green in pass 2 while VOLUME is in pass 0");
    /* drums: VOLUME on the bus and DRUM white */
    int16_t *d = host_lfo_words[1];
    hl_page[1] = 1; hl_turn(d, 1, 0, 3 * 1024, 1); hl_page[1] = 0; hl_read(&c, d);
    CHECK(c.d2.target == HL_T_ENG0 + 2, "drum destination 2: OFF -> DRUM white (VOLUME taken, no PITCH) (%d)", c.d2.target);
    calls_drum = 0; hl_tick(&bt);
    for (int i = 0; i < 64; i++) host_bus[i] = 20000;
    CHECK(hl_apply_drum(0, d, 3) && calls_drum == 1 && last_knob == 2 && hl_apply_fx(0, d, 5), "DRUM white in pass 3, the bus in pass 5");
}

static void test_slow(void)                                   /* 1/1 and 2/1 (0.19): a step a bar, a step two bars */
{
    reset_all();
    int16_t *w = host_lfo_words[0];
    hl_put(w, HL_F_RATE, HL_RATE_SYNC(8));
    const hl_cfg *cf = cfg_of(0, w);
    int pass; int32_t q;
    hg_where(8 * 65536 * 3 + 4 * 65536, cf->g.rate, 16, &pass, &q);
    CHECK(pass == 0 && q == 3 * 65536 + 32768, "2/1: 28 beats = step 3.5 (%d %d)", pass, q);
    hg_where(HG_BEATS_Q - 1, HL_RATE_SYNC(8) - HL_FREE_N, 32, &pass, &q);
    CHECK(pass == 7 && q > 31 * 65536, "2/1, 32 steps: the beat count wraps at the end of pass 8 (%d)", pass);
    hg_where(HG_BEATS_Q - 1, 6, 32, &pass, &q);
    CHECK(pass == 7 && q > 31 * 65536, "1/32 still wraps cleanly (unsigned steps)");
    hg_where(HG_BEATS_Q - 1, 5, 16, &pass, &q);
    CHECK(pass == 7 && q > 15 * 65536, "1/16T too");
}

static void test_free(void)
{
    reset_all();
    int16_t *w = host_lfo_words[0];
    hl_put(w, HL_F_RATE, 14);                                 /* 8.89 Hz */
    for (int b = 0; b < 30; b++) block_voice(0);
    host_tape_mode = 2; block_voice(0);
    CHECK(fs[0].bp == dbp_of[0][0] || fs[0].bp == dbp_of[0][0] + 1, "free SYNC: a tape start is step 1 (%d)", fs[0].bp);
    host_tape_mode = 0;
    for (int b = 0; b < 689 - 1; b++) block_voice(0);       /* a second (689.06 blocks) */
    const double steps = fs[0].bp / 65536.0;
    CHECK(fabs(steps - 8.89 * 689 / 689.0625) < 0.01, "free 8.89 Hz: %.4f steps in 689 blocks", steps);
    hl_put(w, HL_F_TRIG, HL_KEY);
    hl_trig_synth(host_lfo_obj[2], w);
    for (int b = 0; b < 100; b++) block_voice(0);
    CHECK(abs(rv[2].bp - (int)(100 * (hl_free_dq24[14] / 256.0))) < 2, "KEY at a free rate (%d)", rv[2].bp);
    /* the gate at 8.9 Hz on 16TH SQU 50 %: open, shut, about 8.9 times a second */
    reset_all();
    hl_put(w, HL_F_RATE, 14); hl_put(w, HL_F_PAT, (unsigned)pat("16th"));
    int opens = 0, was = 0;
    for (int b = 0; b < 689; b++) { block_voice(0); const int o = env_end > 16000; if (o && !was) opens++; was = o; }
    CHECK(opens >= 8 && opens <= 10, "8.9 Hz on 16TH: %d openings a second", opens);
}

/* 0.21: the other pages' snapshot, posted by the LFO for the page in view, idle or with keys held */
static int snap_words_are(const int16_t *base, int k, int32_t m)
{
    for (int i = 0; i < 8; i++) {
        int32_t want = base[i];
        if (i == k) want = want + m < -32768 ? -32768 : (want + m > 32767 ? 32767 : want + m);
        if (host_snap_w[i] != want) return 0;
    }
    return 1;
}
static void test_view(void)
{
    reset_all();
    int16_t *w = host_lfo_words[0];
    for (int i = 0; i < 8; i++) { host_words[0][i] = (int16_t)(1000 * (i + 1)); host_words[1][i] = (int16_t)(100 * (i + 1)); host_words[2][i] = (int16_t)(10 * (i + 1)); }
    hl_set_target(w, HL_T_ENG0);                                  /* blue */
    host_snap_fresh = 0;
    hl_tick(&bt);
    CHECK(host_snap_fresh == 1 && host_snap_i[0] == 3 && host_snap_i[1] == 14 && host_snap_i[2] == 0, "engine page: pass 0, slot, engine (%d %d %d %d)", host_snap_fresh, host_snap_i[0], host_snap_i[1], host_snap_i[2]);
    CHECK(snap_words_are(host_words[0], 0, use_d[0][0].m), "the knob words, blue with this block's modulation (%d)", use_d[0][0].m);
    calls_knob = 0; hl_apply_synth(host_lfo_obj[0], w, 0);
    CHECK(calls_knob == 1 && last_mod == use_d[0][0].m, "the same modulation the voices get (%d %d)", last_mod, use_d[0][0].m);
    host_snap_w[0] = 777; metro(); hl_tick(&bt);
    CHECK(host_snap_w[0] == 777, "not taken yet: left alone");
    /* the gate moves on the page, idle and with a key held, each time the screen takes one */
    int lo = 99999, hi = -99999, posts = 0, posts_in_calls = 0, ok = 1;
    for (int b = 0; b < 400; b++) {
        if (b == 200) hl_trig_synth(host_lfo_obj[2], w);        /* a key goes down and stays */
        host_snap_fresh = 0;
        if (b < 200) { hl_tick(&bt); metro(); }
        else {                                                    /* the screen takes it between the tick and the voice */
            hl_tick(&bt); host_snap_fresh = 0;
            for (int i = 0; i < 128; i++) host_env[i] = 32767;
            hl_apply_synth(host_lfo_obj[2], w, 1);
            if (host_snap_fresh) posts_in_calls++;
            hl_apply_synth(host_lfo_obj[2], w, 0);
            hl_apply_fx(0, w, 2);
            metro();
        }
        if (!host_snap_fresh || host_snap_i[2] != 0) { ok = 0; continue; }
        posts++;
        if (host_snap_w[0] < lo) lo = host_snap_w[0];
        if (host_snap_w[0] > hi) hi = host_snap_w[0];
    }
    CHECK(ok && posts == 400 && posts_in_calls == 200, "a fresh pass 0 every time, in the voice's calls with a key held (%d %d)", posts, posts_in_calls);
    CHECK(hi == 1000 && lo < -31000, "open and shut on the page (%d .. %d)", lo, hi);
    /* other pages, other passes */
    host_synth_page = 2; host_snap_fresh = 0; hl_tick(&bt);
    CHECK(!host_snap_fresh, "FX page, target on the engine: nothing posted (R246's raw words)");
    hl_set_target2(w, HL_T_FX0 + 1); host_snap_fresh = 0; metro(); hl_tick(&bt);
    CHECK(host_snap_fresh && host_snap_i[2] == 2 && host_snap_i[1] == 5 && snap_words_are(host_words[2], 1, use_d[1][0].m), "FX page: pass 2, FX type, green with destination 2's modulation");
    hl_set_target(w, HL_T_ENV0 + 2); host_synth_page = 1; host_snap_fresh = 0; metro(); hl_tick(&bt);
    CHECK(host_snap_fresh && host_snap_i[2] == 1 && snap_words_are(host_words[1], 2, use_d[0][0].m), "envelope page: pass 1, S with destination 1's");
    host_synth_page = 3; host_snap_fresh = 0; metro(); hl_tick(&bt);
    CHECK(!host_snap_fresh, "the LFO page: nothing");
    host_synth_page = 0; host_lfo_on[0] = 0; hl_set_target(w, HL_T_ENG0); host_snap_fresh = 0; metro(); hl_tick(&bt);
    CHECK(!host_snap_fresh, "LFO off: nothing"); host_lfo_on[0] = 1;
    int16_t keep[8]; for (int i = 0; i < 8; i++) keep[i] = w[i];
    const int16_t stock[8] = { 1000, 2000, 3000, 4000, 5000, 6000, 7000, 8000 };
    for (int i = 0; i < 8; i++) w[i] = stock[i];
    host_snap_fresh = 0; metro(); hl_tick(&bt);
    CHECK(!host_snap_fresh, "another LFO type: nothing (R246 posts its)");
    for (int i = 0; i < 8; i++) w[i] = keep[i];
    hl_set_target(w, HL_T_VOL); hl_set_target2(w, HL_OFF); host_snap_fresh = 0; metro(); hl_tick(&bt);
    CHECK(!host_snap_fresh, "VOLUME: no knob to show");
    /* drums: the FX page's, unless a destination is on a drum's knobs or envelope */
    int16_t *dw = host_lfo_words[1];
    host_pos = 1; hl_set_target(dw, HL_T_FX0 + 3); host_snap_fresh = 0; metro(); hl_tick(&bt);
    CHECK(host_snap_fresh && host_snap_i[2] == 5 && host_snap_i[0] == 5 && host_snap_i[1] == 5 && snap_words_are(host_words[2], 3, use_d[0][1].m), "drums: pass 5, the drum slot, red");
    hl_set_target2(dw, HL_T_ENG0 + 1); host_snap_fresh = 0; metro(); hl_tick(&bt);
    CHECK(!host_snap_fresh, "drums with a knob destination: left to R246");
    host_pos = 0;
}

/* 0.27: STEP mode: the step sets (custom patterns, the segments' own values), their store, the engine and the knobs */
static uint32_t lcg_t = 77;
static unsigned rnd_t(unsigned n) { lcg_t = lcg_t * 1664525u + 1013904223u; return (lcg_t >> 8) % n; }

static void test_step(void)
{
    /* the text: every field, both lengths, the longest set (every step a segment, everything its own) */
    int ok = 1, longest = 0;
    for (int n = 0; n < 300; n++) {
        hl_steps a, b;
        const int len = 16;                                         /* (0.29: every set a bar) */
        hl_steps_init(&a, n == 0 ? 0xFFFFFFFFu : ((uint32_t)rnd_t(65536) << 16 | rnd_t(65536)), len);
        a.orig = (uint8_t)(n % 7 == 3 ? HL_ORIG_NONE : rnd_t(HL_NPAT));
        a.rnd = (uint16_t)rnd_t(512);
        for (int i = 0; i < len; i++) {
            a.has[i] = (uint16_t)(n == 0 ? HL_S_ALL : rnd_t(512));
            a.ofs[i] = (uint8_t)rnd_t(201); a.pol2[i] = (uint8_t)rnd_t(3);
            a.shape[i] = (uint8_t)rnd_t(5); a.depth[i] = (uint8_t)rnd_t(101); a.width[i] = (uint8_t)rnd_t(101);
            a.target[i] = (uint8_t)rnd_t(HL_T_N); a.pol[i] = (uint8_t)rnd_t(3); a.target2[i] = (uint8_t)rnd_t(HL_OFF + 1); a.depth2[i] = (uint8_t)rnd_t(101);
        }
        char t[400];
        const int k = hl_steps_encode(&a, t, sizeof t);
        if (k > longest) longest = k;
        for (int i = 0; t[i]; i++) if (!strchr("0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz._", t[i])) ok = 0;
        if (k < 0 || !hl_steps_decode(&b, t) || !same_steps(&a, &b)) ok = 0;
    }
    CHECK(ok, "300 step sets through the text and back, letters op1rsettings takes");
    CHECK(longest <= 300, "the longest set fits two settings of 150 letters (%d)", longest);
    hl_steps x;
    CHECK(!hl_steps_decode(&x, "") && !hl_steps_decode(&x, "-") && !hl_steps_decode(&x, "4000"), "nothing, a dash, another version: not a set");
    /* 0.27 / 0.28's text (version 1, made by 0.28's code): read, and a 32-step one keeps its first bar */
    CHECK(hl_steps_decode(&x, "XX8Z0mWn306A0") && x.starts == 0x1191 && x.len == 16 && x.orig == 3
          && x.has[4] == (HL_S_SHAPE | HL_S_DEPTH) && x.shape[4] == HG_SAW && x.depth[4] == 60
          && x.has[8] == (HL_S_TARGET | HL_S_POL) && x.target[8] == HL_T_ENG0 + 2 && x.pol[8] == HL_BI && !x.has[0],
          "a 0.28 set reads back the same");
    CHECK(hl_steps_decode(&x, "HW828Y80Gm300004G") && x.len == 16 && x.starts == 0x0111 && x.has[4] == HL_S_WIDTH && x.width[4] == 30 && !x.has[12],
          "a 0.27 set of 32 steps: its first bar, its own values there");
    CHECK(hl_steps_decode(&x, "YX8Z001Uu500000") && x.starts == 0x1191 && x.orig == 3 && !x.rnd && x.has[4] == (HL_S_SHAPE | HL_S_OFS | HL_S_POL2)
          && x.shape[4] == HG_SAW && x.ofs[4] == 120 && x.pol2[4] == HL_BI, "a 0.29..0.34 set (version 2) reads back, nothing ???");

    /* tie / untie: 4 3 1 4 4 */
    hl_steps s; hl_steps_init(&s, 0x1191, 16);
    s.has[4] = HL_S_SHAPE; s.shape[4] = HG_SAW; s.has[8] = HL_S_DEPTH; s.depth[8] = 30;
    CHECK(hl_seg_count(&s) == 5 && hl_seg_len(&s, 4) == 3 && hl_seg_len(&s, 7) == 1 && hl_seg_len(&s, 12) == 4, "4 3 1 4 4");
    CHECK(hl_seg_start(&s, 6) == 4 && hl_seg_next(&s, 12) == 0 && hl_seg_prev(&s, 0) == 12, "segments round the end");
    hl_steps t2 = s;
    CHECK(hl_seg_tie(&t2, 4, 1) && t2.starts == 0x1111 && hl_seg_len(&t2, 4) == 4, "tie: the 1-step segment joins (4 4 4 4)");
    t2 = s;
    CHECK(hl_seg_tie(&t2, 0, 1) && t2.starts == 0x11A1 && hl_seg_len(&t2, 0) == 5 && hl_seg_len(&t2, 5) == 2, "tie: the next segment a step later (5 2 1 4 4)");
    CHECK(t2.has[5] == HL_S_SHAPE && t2.shape[5] == HG_SAW && !t2.has[4], "its own values go with it");
    t2 = s;
    CHECK(hl_seg_tie(&t2, 4, -1) && t2.starts == 0x11D1 && hl_seg_len(&t2, 4) == 2 && hl_seg_len(&t2, 6) == 1, "untie: its last step a segment of its own (4 2 1 1 4 4)");
    CHECK(t2.has[6] == HL_S_SHAPE && t2.shape[6] == HG_SAW, "with the segment's values");
    t2 = s;
    CHECK(!hl_seg_tie(&t2, 7, -1) && t2.starts == s.starts, "a 1-step segment doesn't untie");
    t2 = s;
    CHECK(hl_seg_tie(&t2, 12, 1) && t2.starts == (0x1190 | 0x2) && hl_seg_len(&t2, 12) == 5, "tie round the end: step 1 starts the first segment");
    hl_steps one; hl_steps_init(&one, 1, 16);
    CHECK(!hl_seg_tie(&one, 0, 1) && hl_seg_tie(&one, 0, -1) && one.starts == 0x8001, "one segment: no tie; untie splits off step 16");

    reset_all();
    int16_t *w = host_lfo_words[0];
    hl_cfg c;
    /* the store (0.30, Tim): a STEP change edits the pattern's place, for every sound; saved on the main loop */
    hl_event(OP1_EV_BOOT_DONE, 0);
    hl_put(w, HL_F_PAT, (unsigned)pat("4th"));
    const int p4 = PLACE(w);
    CHECK(p4 == 3 && !hl_store_get(p4) && !hl_store_custom(p4), "04 4TH: its named steps, not edited");
    hl_press(0, 0);
    CHECK(hl_step[0] && hl_sel[0] == 0, "blue push: STEP, on the period the playhead is in");
    hl_turn(w, 0, 0, 1024, 0);
    CHECK(hl_sel[0] == 4 && hl_get(w, HL_F_PAT) == (unsigned)pat("4th"), "blue: the next period; the pattern still 4TH");
    int16_t wb[8]; for (int i = 0; i < 8; i++) wb[i] = w[i];
    hl_turn(w, 0, 2, 3 * 1024, 0);                                    /* white: its shape, SQU + 3 = SAW */
    const hl_steps *g = hl_store_get(p4);
    int wsame = 1; for (int i = 0; i < 8; i++) wsame &= wb[i] == w[i];
    CHECK(g && hl_store_custom(p4) && g->starts == 0x1111 && wsame, "the first change: 04 edited (04 CUST), 4TH's steps; the sound's words as they were");
    CHECK(g && g->has[4] == HL_S_SHAPE && g->shape[4] == HG_SAW, "period 2's own shape SAW");
    hl_turn(w, 0, 1, -40 * 1024, 0);
    CHECK(hl_store_get(p4) == g && g->has[4] == (HL_S_SHAPE | HL_S_DEPTH) && g->depth[4] == 60, "green: its own depth 60 %%, in place");
    hl_turn(w, 0, 0, 1024, 1);
    CHECK(g->starts == 0x1211 && hl_seg_len(g, 4) == 5, "Shift + blue right: tie (4 5 3 4)");
    hl_turn(w, 0, 0, -2 * 1024, 1);
    CHECK(g->starts == 0x1391 && hl_seg_len(g, 4) == 3 && hl_seg_len(g, 7) == 1, "Shift + blue left twice: untie (4 3 1 1 3 4)");
    CHECK(kv_n == 0, "nothing written while turning");
    service();
    char t[200];
    CHECK(op1_setting_get_str("hvnsg8s", "p4", t, sizeof t) > 0 && t[0] != '-', "the main loop writes place 04 (hvnsg8s.p4)");
    hl_steps saved = *g;
    hl_store_clear();                                                 /* a power cycle */
    CHECK(!hl_store_custom(p4), "after a power cycle: not in RAM");
    hl_event(OP1_EV_BOOT_DONE, 0);
    g = hl_store_get(p4);
    CHECK(g && hl_store_custom(p4) && same_steps(g, &saved), "read back at the next boot, the same");
    /* every sound on 04 plays them, and edits them (Tim) */
    int16_t *o = host_lfo_words[1];
    hl_defaults(o); hl_put(o, HL_F_PAT, (unsigned)pat("4th"));
    cfg_of(0, w); cfg_of(1, o);
    CHECK(steps_of(1) == g && steps_of(0) == g, "the drum sound on 04: the same edited steps");
    hl_step[0] = 0;
    hl_step[1] = 1; hl_sel[1] = 0; hl_page[1] = 0;
    hl_turn(o, 1, 2, 2 * 1024, 0);
    CHECK((g->has[0] & HL_S_SHAPE) && g->shape[0] == HG_TRI, "an edit from the drum sound: 04's period 1 TRI, for the synth too");
    hl_step[1] = 0;
    /* PATTERN (0.30, Tim): 40 places, 01..30 then USER 01..10; an edited one keeps its place and number */
    hl_put(w, HL_F_PAT, (unsigned)pat("8th"));
    hl_turn(w, 0, 0, 1024, 0);
    CHECK(hl_get(w, HL_F_PAT) == (unsigned)pat("4th") && hl_store_custom(PLACE(w)), "PATTERN right from 03 8TH: 04, edited (04 CUST)");
    hl_put(w, HL_F_PAT, (unsigned)pat("drop")); hl_turn(w, 0, 0, 1024, 0);
    CHECK(hl_get(w, HL_F_PAT) == HL_PAT_USER0 && PLACE(w) == 30, "right from 30 DROP: USER 01");
    hl_turn(w, 0, 0, 9 * 1024, 0);
    CHECK(PLACE(w) == 39, "on to USER 10");
    hl_turn(w, 0, 0, 1024, 0);
    CHECK(hl_get(w, HL_F_PAT) == 0, "and round to 01 CLASS");
    hl_turn(w, 0, 0, -1024, 0);
    CHECK(PLACE(w) == 39, "left from 01: USER 10");
    uint64_t seenp = 0;
    for (int i = 0; i < 40; i++) { hl_turn(w, 0, 0, 1024, 0); seenp |= 1ull << PLACE(w); }
    CHECK(seenp == (1ull << 40) - 1 && PLACE(w) == 39, "round the list: all 40 places");
    CHECK(!strcmp(hl_place_name(0), "class") && !strcmp(hl_place_name(6), "upbt") && !strcmp(hl_place_name(8), "tree") && !strcmp(hl_place_name(29), "drop"),
          "the names: 01 CLASS, 07 UPBT, 09 TREE, 30 DROP");
    hl_put(w, HL_F_PAT, HL_PAT_USER0 + 2);
    const hl_steps *us = hl_store_get(PLACE(w));
    CHECK(PLACE(w) == 32 && us && us->starts == 0xFFFF && !hl_store_custom(32), "USER 03: 16 single steps until edited");
    hl_press(0, 0); hl_turn(w, 0, 0, 1024, 1); hl_press(0, 0);
    us = hl_store_get(32);
    CHECK(hl_store_custom(32) && hl_seg_count(us) == 15 && hl_get(w, HL_F_PAT) == HL_PAT_USER0 + 2, "USER 03 edited (a tie): its own steps, still USER 03");
    hl_put(w, HL_F_PAT, 35); hl_read(&c, w);
    CHECK(c.g.pat == 0, "a sound saved with 0.27..0.29's CUSTOM plays 01 CLASS");

    /* the engine: CUSTOM's steps and a segment's own shape (4TH; segment 2 SAW, segment 1 the knob's SQU) */
    reset_all(); hl_event(OP1_EV_BOOT_DONE, 0);
    hl_put(w, HL_F_PAT, (unsigned)pat("4th")); hl_put(w, HL_F_POL, HL_POS);
    hl_press(0, 0); hl_turn(w, 0, 0, 1024, 0); hl_turn(w, 0, 2, 3 * 1024, 0); hl_step[0] = 0;
    const hl_cfg *cf = cfg_of(0, w);
    hl_dest d; hl_dest_get(cf, 0, &d);
    int src; int32_t full;
    const int32_t a0 = gate_at(0, cf, 65536 / 4 * 1, 0, 0, &d, &src, &full, 6);   /* beat 1/4 = step 1 (1/16): segment 1 */
    CHECK(src == 0 && a0 == 32767, "segment 1: SQU, open (%d)", a0);
    const int32_t a1 = gate_at(0, cf, 65536 + 65536 / 2, 0, 0, &d, &src, &full, 6);   /* step 6: segment 2, halfway */
    CHECK(src == 4 && a1 > 14000 && a1 < 19000, "segment 2: SAW halfway up (%d)", a1);
    /* a segment's own target: segment 3 on the blue knob, the rest VOLUME (-) */
    hl_put(w, HL_F_POL, HL_NEG);
    hl_page[0] = 1; hl_step[0] = 1; hl_sel[0] = 8;
    hl_turn(w, 0, 0, 2 * 1024, 0);                                   /* settings, blue: VOLUME -> PITCH -> INST blue */
    hl_page[0] = 0; hl_step[0] = 0;
    const hl_steps *gg = hl_store_get(PLACE(w));
    CHECK(gg && (gg->has[8] & HL_S_TARGET) && gg->target[8] == HL_T_ENG0, "settings in STEP: segment 3's own target INST (blue)");
    int knob_in3 = 0, knob_out = 0, gain_in3 = 0, gain_out = 0;
    for (int b = 0; b < 1400; b++) {
        calls_knob = 0;
        block_voice(0);
        const int in3 = ((hl_ui[0].step >> 2) & 3) == 2;
        if (calls_knob) { if (in3) knob_in3++; else knob_out++; }
        if (env_end < 32767) { if (in3) gain_in3++; else gain_out++; }
    }
    CHECK(knob_in3 > 100 && !knob_out, "the blue knob moves only in segment 3 (%d / %d blocks)", knob_in3, knob_out);
    CHECK(gain_out > 100 && gain_in3 < 3, "the volume only outside it (%d / %d)", gain_out, gain_in3);
    /* its own depth is the depth, whatever the random depths */
    reset_all(); hl_event(OP1_EV_BOOT_DONE, 0);
    hl_put(w, HL_F_PAT, (unsigned)pat("4th")); hl_put(w, HL_F_POL, HL_POS);
    hl_put(w, HL_F_RND, HG_R_DEPTH); hl_put(w, HL_F_SEED(3), 77);    /* an older sound's random depths (the rolls) */
    hl_press(0, 0); hl_turn(w, 0, 1, -40 * 1024, 0); hl_step[0] = 0;  /* segment 1's own depth: 40 below what it played */
    cf = cfg_of(0, w); hl_dest_get(cf, 0, &d);
    const int own = hl_store_get(PLACE(w))->depth[0];
    hl_run u = { 0 };
    clk.bp = 65536 / 8; clk.calls = 5;                               /* step 0.5: open */
    CHECK(own < 61 && mod_now(0, cf, 0, &u, &d) == 32767 * own / 100, "its own depth %d %%, open: that share of the reach (%d)", own, u.m);
    clk.bp = 4 * 65536 + 65536 / 8; clk.calls = 6;                   /* segment 1 next bar: the same */
    CHECK(mod_now(0, cf, 0, &u, &d) == 32767 * own / 100, "random depths don't scale it");

    /* outside STEP: the knob evens what segments had of their own (as a push's ??? goes) */
    reset_all(); hl_event(OP1_EV_BOOT_DONE, 0);
    hl_put(w, HL_F_PAT, (unsigned)pat("4th"));
    hl_press(0, 0); hl_turn(w, 0, 1, -30 * 1024, 0); hl_turn(w, 0, 2, 1024, 0); hl_turn(w, 0, 0, 1024, 0); hl_turn(w, 0, 1, -10 * 1024, 0);
    hl_press(0, 0);
    CHECK(!hl_step[0], "blue push again: out of STEP");
    gg = hl_store_get(PLACE(w));
    CHECK(gg && hl_steps_any(gg, HL_S_DEPTH) && hl_steps_any(gg, HL_S_SHAPE), "two segments' own depths, one own shape");
    hl_turn(w, 0, 1, -1024, 0);
    gg = hl_store_get(PLACE(w));
    CHECK(gg && !hl_steps_any(gg, HL_S_DEPTH) && hl_steps_any(gg, HL_S_SHAPE) && hl_get(w, HL_F_DEPTH) == 99, "DEPTH turned: every segment at 99 %%; the shape stays its own");
    /* the knobs STEP leaves as the whole pattern's: MODE, ROTATE, SWING; TRIGGER, RATE 2 */
    reset_all(); hl_event(OP1_EV_BOOT_DONE, 0);
    int16_t before[8]; for (int i = 0; i < 8; i++) before[i] = w[i];
    hl_press(0, 0); hl_turn(w, 0, 3, 1024, 0); hl_turn(w, 0, 2, 1024, 1); hl_turn(w, 0, 3, 1024, 1);
    hl_page[0] = 1; hl_turn(w, 0, 2, 1024, 0); hl_turn(w, 0, 2, 1024, 1);   /* (0.29: offset and pol 2 are the period's) */
    int same = 1; for (int i = 0; i < 8; i++) same &= before[i] == w[i];
    CHECK(same && !hl_store_custom(PLACE(w)), "in STEP the global knobs don't turn");

    /* RESET and CLEAR (Tim): blue left of the first period; the blue push out does them, for every sound (0.30) */
    reset_all(); hl_event(OP1_EV_BOOT_DONE, 0);
    hl_put(w, HL_F_PAT, (unsigned)pat("4th"));
    hl_press(0, 0); hl_turn(w, 0, 0, 1024, 0); hl_turn(w, 0, 2, 3 * 1024, 0);   /* period 2 SAW: 04 edited */
    const int rp = PLACE(w);
    CHECK(hl_store_custom(rp) && hl_store_get(rp)->orig == (unsigned)pat("4th"), "04 edited, from 4TH");
    hl_turn(w, 0, 0, -1024, 0);
    CHECK(hl_sel[0] == 0, "blue left: the first period");
    hl_turn(w, 0, 0, -1024, 0);
    CHECK(hl_sel[0] == HL_SEL_RESET, "left of it: RESET");
    hl_turn(w, 0, 0, -1024, 0);
    CHECK(hl_sel[0] == HL_SEL_CLEAR, "then CLEAR");
    hl_turn(w, 0, 0, -3 * 1024, 0);
    CHECK(hl_sel[0] == HL_SEL_CLEAR, "and no further");
    hl_turn(w, 0, 0, 2 * 1024, 0);
    CHECK(hl_sel[0] == 0, "right twice: the first period again");
    hl_turn(w, 0, 0, 3 * 1024, 0);
    CHECK(hl_sel[0] == 12, "right three: the last period");
    hl_turn(w, 0, 0, 1024, 0);
    CHECK(hl_sel[0] == 0, "right again: round to the first (Tim)");
    hl_turn(w, 0, 0, 6 * 1024, 0);
    CHECK(hl_sel[0] == 8, "six right: round to the third");
    hl_sel[0] = HL_SEL_RESET;
    hl_turn(w, 0, 1, 1024, 0); hl_turn(w, 0, 0, 1024, 1);
    CHECK(hl_store_get(rp)->starts == 0x1111 && !(hl_store_get(rp)->has[0] & HL_S_DEPTH), "on RESET the knobs change no period");
    hl_press(0, 0);
    CHECK(!hl_step[0] && hl_get(w, HL_F_PAT) == (unsigned)pat("4th") && !hl_store_custom(rp) && !hl_store_get(rp), "blue push on RESET: out, 04 4TH as it came");
    service();
    CHECK(op1_setting_get_str("hvnsg8s", "p4", t, sizeof t) > 0 && t[0] == '-', "saved: 04 has no steps of its own");
    hl_put(w, HL_F_DEPTH, 80); hl_set_target2(w, HL_T_ENG0 + 1); hl_put(w, HL_F_DEPTH2, 60);
    hl_press(0, 0); hl_sel[0] = HL_SEL_CLEAR; hl_press(0, 0);
    const hl_steps *cl = hl_store_get(rp);
    CHECK(!hl_step[0] && hl_store_custom(rp) && cl && cl->starts == 0xFFFF && !hl_steps_any(cl, HL_S_ALL), "blue push on CLEAR: 04 is 16 single steps, nothing their own");
    CHECK(hl_get(w, HL_F_DEPTH) == 0 && hl_get(w, HL_F_DEPTH2) == 0, "CLEAR: this sound's DEPTH and DEPTH 2 at 0");
    hl_press(0, 0); hl_sel[0] = HL_SEL_RESET; hl_press(0, 0);
    CHECK(!hl_store_custom(rp), "then RESET: 4TH");
    hl_put(w, HL_F_PAT, HL_PAT_USER0);                               /* USER 01: RESET is its 16 single steps */
    hl_press(0, 0); hl_turn(w, 0, 0, 1024, 1); hl_press(0, 0);
    CHECK(hl_store_custom(30) && hl_store_get(30)->starts != 0xFFFF, "USER 01 edited");
    hl_press(0, 0); hl_sel[0] = HL_SEL_RESET; hl_press(0, 0);
    CHECK(!hl_store_custom(30) && hl_store_get(30)->starts == 0xFFFF, "RESET on USER 01: 16 single steps again");

    /* 0.29 (Tim): a period's own offset and polarity 2, on the settings page in STEP */
    reset_all(); hl_event(OP1_EV_BOOT_DONE, 0);
    hl_put(w, HL_F_PAT, (unsigned)pat("4th")); hl_set_target(w, HL_T_ENG0); hl_put(w, HL_F_POL, HL_POS); hl_put(w, HL_F_DEPTH, 0);
    hl_set_target2(w, HL_T_ENG0 + 1);
    hl_press(0, 0); hl_turn(w, 0, 0, 1024, 0);                       /* period 2 */
    hl_page[0] = 1;
    hl_turn(w, 0, 1, 40 * 1024, 0);                                  /* green: its offset +40 % */
    hl_turn(w, 0, 3, -1024, 1);                                      /* Shift + orange: its polarity 2, + -> +- */
    const hl_steps *po = hl_store_get(PLACE(w));
    CHECK(po && (po->has[4] & HL_S_OFS) && po->ofs[4] == 140 && !(po->has[0] & HL_S_OFS), "STEP settings, green: period 2's own offset +40 %%");
    CHECK(po && (po->has[4] & HL_S_POL2) && po->pol2[4] == HL_BI, "Shift + orange: its own polarity 2 (+-)");
    hl_page[0] = 0; hl_step[0] = 0;
    cf = cfg_of(0, w);
    hl_dest dd; int own_d; hl_seg_dest(cf, po, 1, 4, &dd, &own_d);
    CHECK(dd.pol == HL_BI, "destination 2 in period 2: +-");
    hl_seg_dest(cf, po, 1, 0, &dd, &own_d);
    CHECK(dd.pol == HL_POS, "in period 1: the knob's +");
    hl_dest_get(cf, 0, &d);
    hl_run uo = { 0 };
    clk.bp = 65536 / 8; clk.calls = 11;                              /* period 1 (depth 0): no offset */
    const int32_t m1 = mod_now(0, cf, 0, &uo, &d);
    clk.bp = 65536 + 65536 / 8; clk.calls = 12;                      /* period 2: its +40 % */
    const int32_t m2 = mod_now(0, cf, 0, &uo, &d);
    CHECK(m1 == 0 && m2 > 13000 && m2 < 13300, "the gate: 0 in period 1, +40 %% of the reach in period 2 (%d %d)", m1, m2);
    hl_page[0] = 1;
    hl_turn(w, 0, 1, 1024, 0);                                       /* OFFSET outside STEP: every period even */
    po = hl_store_get(PLACE(w));
    CHECK(po && !hl_steps_any(po, HL_S_OFS) && hl_steps_any(po, HL_S_POL2), "OFFSET turned outside STEP: the own offset goes, polarity 2 stays");
    hl_turn(w, 0, 3, 1024, 1);
    po = hl_store_get(PLACE(w));
    CHECK(po && !hl_steps_any(po, HL_S_POL2), "POL 2 turned: that goes too");
    hl_page[0] = 0;
    /* 0.31 (Tim): on the settings page in STEP, white picks the period too, with or without Shift */
    reset_all(); hl_event(OP1_EV_BOOT_DONE, 0);
    hl_put(w, HL_F_PAT, (unsigned)pat("4th")); hl_set_target2(w, HL_T_ENG0 + 1);
    hl_press(0, 0); hl_page[0] = 1;
    int16_t wt[8]; for (int i = 0; i < 8; i++) wt[i] = w[i];
    hl_turn(w, 0, 2, 1024, 0);
    CHECK(hl_sel[0] == 4, "settings, white: the next period");
    hl_turn(w, 0, 2, 1024, 1);
    CHECK(hl_sel[0] == 8, "Shift + white: the next again");
    hl_turn(w, 0, 1, -10 * 1024, 1);                                 /* Shift + green: its depth 2, 50 -> 40 */
    hl_turn(w, 0, 2, 1024, 1); hl_turn(w, 0, 1, -20 * 1024, 1);      /* the next period, its depth 2 */
    const hl_steps *ps = hl_store_get(PLACE(w));
    CHECK(ps && ps->depth2[8] == 40 && ps->depth2[12] == 30 && !(ps->has[4] & HL_S_DEPTH2), "depth 2 on two periods without leaving the page (40, 30 %%)");
    CHECK(hl_get(w, HL_F_TRIG) == hl_get(wt, HL_F_TRIG) && hl_rate2(w) == hl_rate2(wt), "TRIGGER and RATE 2 untouched");
    hl_turn(w, 0, 2, -5 * 1024, 0);
    CHECK(hl_sel[0] == HL_SEL_CLEAR, "white left past the first: RESET, CLEAR, as blue");
    hl_page[0] = 0; hl_step[0] = 0;
    /* a period's own offset keeps its share when its target changes range (INST -> PITCH: 40 % -> 10 st) */
    reset_all(); hl_event(OP1_EV_BOOT_DONE, 0);
    hl_put(w, HL_F_PAT, (unsigned)pat("4th")); hl_set_target(w, HL_T_ENG0);
    hl_press(0, 0); hl_page[0] = 1;
    hl_turn(w, 0, 1, 40 * 1024, 0);
    hl_turn(w, 0, 0, -1024, 0);                                      /* its own target: INST -> PITCH */
    po = hl_store_get(PLACE(w));
    CHECK(po && po->target[0] == HL_T_PITCH && po->ofs[0] == 110, "its own target PITCH: the offset +10 st (%d)", po ? po->ofs[0] - 100 : 0);
    hl_page[0] = 0; hl_step[0] = 0;

    /* 0.28 (Tim): no two-bar patterns; a sound saved with one plays its first bar */
    reset_all();
    static const char *const two[4] = { "roll", "galroll", "riser", "drift" }, *const first[4] = { "classic", "gallop", "half", "threes" };
    int mapped = 1;
    for (int i = 0; i < 4; i++) {
        hl_put(w, HL_F_PAT, (unsigned)pat(two[i]));
        hl_read(&c, w);
        if (c.g.pat != (unsigned)pat(first[i]) || hg_pat_len(c.g.pat) != 16) mapped = 0;
    }
    CHECK(mapped, "ROLL, GALROLL, RISER, DRIFT play CLASSIC, GALLOP, HALF, THREES (16 steps)");
    hl_put(w, HL_F_PAT, (unsigned)pat("galroll")); hl_turn(w, 0, 0, 1024, 0);
    CHECK(hl_get(w, HL_F_PAT) == (unsigned)pat("threes"), "PATTERN turns on from there (GALLOP -> THREES)");
    int seen32 = 0, seen_rg = 0, back = 0;
    hl_put(w, HL_F_PAT, 0);
    for (int i = 1; i <= 40; i++) {
        hl_turn(w, 0, 0, 1024, 0); hl_read(&c, w);
        if ((c.g.pat < HL_PAT_USER0 && (hg_pat_len(c.g.pat) != 16 || c.g.pat >= HL_PAT_CODES)) || hl_pat_len(&c.g, hl_store_get(PLACE(w))) != 16) seen32 = 1;
        if (hl_get(w, HL_F_PAT) == HL_PAT_REVGAL) seen_rg = 1;
        if (!c.g.pat) back = i;
    }
    CHECK(!seen32 && !seen_rg && back == 40, "PATTERN round the list: 40 places, no REV GAL, none two bars (round in %d)", back);
    /* 0.29 (Tim): CLASSIC is REV GAL's short, short, long; a REV GAL sound plays CLASSIC */
    CHECK(hg_pat_bits(0) == 0x7777 && hg_pat_len(0) == 16, "CLASSIC: xxx.xxx.xxx.xxx.");
    hl_put(w, HL_F_PAT, HL_PAT_REVGAL); hl_read(&c, w);
    CHECK(c.g.pat == 0, "a sound saved with REV GAL plays CLASSIC");
    hl_turn(w, 0, 0, 1024, 0);
    CHECK(hl_get(w, HL_F_PAT) == (unsigned)pat("16th"), "and PATTERN turns on from CLASSIC (16TH)");
    hl_put(w, HL_F_PAT, (unsigned)pat("riser")); hl_event(OP1_EV_BOOT_DONE, 0);
    hl_press(0, 0); hl_turn(w, 0, 2, 1024, 0); hl_step[0] = 0;
    const hl_steps *rs = hl_store_get(PLACE(w));
    CHECK(rs && rs->len == 16 && rs->starts == 0x0101 && rs->orig == (unsigned)pat("half"), "step editing a RISER sound: HALF's 16 steps");
}

int main(void)
{
    test_words(); test_mod(); test_turns(); test_latch(); test_sync_volume(); test_key_shot(); test_pitch_knobs(); test_drums(); test_full_range(); test_free(); test_dest2(); test_slow(); test_view(); test_step();
    printf("lfo_test: %d passed, %d failed\n", pass_n, fail_n);
    return fail_n != 0;
}
