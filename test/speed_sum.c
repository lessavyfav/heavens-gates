/* Heaven's Gates (the LFO) old against new (a speed change must not change what the LFO does): random words (every
 * field), random step sets in the 40 places, blocks of the tick and every apply R246 makes (6 voices' passes 1, 0 and 2,
 * the FX passes, the drums), note-ons, the tape, the screen taking the snapshot, turns and step edits mid-block; a
 * checksum of everything the LFO writes. argv: runs, then r (random), d (the defaults), dk (defaults, KEY) or n
 * (random, and note-ons between two applies of a block, 0.50).
 * Build against both sources (OLD: a copy of heavenslfo/ before the change) and diff:
 *   cc -std=gnu99 -O1 -DOP1_HOST -DHL_LFO_C='"'$OLD/hl_lfo.c'"' -I mock -I $OLD -I $SDK speed_sum.c harness.c \
 *      $OLD/hl_words.c $OLD/hg_model.c $OLD/hl_steps.c -lm -o hg_old
 *   (the same with ../heavenslfo for hg_new), then for m in r d dk: ./hg_old 400 $m vs ./hg_new 400 $m, cmp.
 * Divisions a block (each a libgcc call on the Blackfin, about 190 cycles): clang -O0 -DCOUNT_DIV
 * -fsanitize-coverage=trace-pc-guard,trace-div (counts the non-constant ones, on stderr).
 * The mocks below are lfo_test.c's. */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>
#include HL_LFO_C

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
#ifdef HL_MOD_SH
    memset(mod_sh, 0, sizeof mod_sh);                            /* (0.50) */
#endif
    hl_store_clear(); kv_n = 0; toasts = 0; memset(host_slot_words, 0, sizeof host_slot_words);
    memset(hl_ui, 0, sizeof hl_ui); hl_ui[0].step = 1;            /* the playhead in step 2 */
    memset(use_v2, 0, sizeof use_v2); memset(use_s2, 0, sizeof use_s2); memset(use_d, 0, sizeof use_d);
    host_snap_fresh = 1; host_synth_page = 0; memset(host_snap_w, 0, sizeof host_snap_w); memset(host_snap_i, 0, sizeof host_snap_i);
    for (int i = 0; i < 6; i++) use_v[i].g = use_v2[i].g = 32767;
    for (int i = 0; i < 2; i++) use_s[i].g = use_s2[i].g = 32767;
    host_tape_mode = 0; host_pos = 0;
    hl_defaults(host_lfo_words[0]); hl_defaults(host_lfo_words[1]);
    clock_start(120);
}
/* one block: the tick, then voice v's passes (1 then 0, as R246) with a full envelope, then the FX passes */

static uint64_t H = 1469598103934665603ull;
static void mix8(uint64_t v) { for (int i = 0; i < 8; i++) { H ^= (v >> (8 * i)) & 255; H *= 1099511628211ull; } }
static uint32_t sum_rs = 4242;
static uint32_t rn(uint32_t n) { sum_rs = sum_rs * 1664525u + 1013904223u; return n ? (sum_rs >> 8) % n : 0; }
static const int fw[][2] = { { HL_F_PAT }, { HL_F_WIDTH }, { HL_F_SHAPE }, { HL_F_MODE }, { HL_F_RATE }, { HL_F_DEPTH }, { HL_F_ROT },
    { HL_F_SWING }, { HL_F_TRIG }, { HL_F_TGT }, { HL_F_OFS }, { HL_F_POL }, { HL_F_RND }, { HL_F_SEED(0) }, { HL_F_SEED(1) },
    { HL_F_SEED(2) }, { HL_F_SEED(3) }, { HL_F_TGT2 }, { HL_F_DEPTH2 }, { HL_F_RATE2 }, { HL_F_POL2 } };
#define NF (int)(sizeof fw / sizeof fw[0])
static void field(int16_t *w, int f) { hl_put(w, fw[f][0], fw[f][1], rn(1u << fw[f][1])); }
static void rand_words(int16_t *w)
{
    hl_defaults(w);
    for (int f = 0; f < NF; f++) if (rn(3)) field(w, f);
    if (rn(3) == 0) hl_put(w, HL_F_TRIG, rn(4));
    if (rn(4) == 0) hl_put(w, HL_F_PAT, 36 + rn(10));          /* a USER place */
}
static void rand_steps(void)
{
    for (int n = rn(6); n--; ) {
        hl_steps a;
        hl_steps_init(&a, (uint32_t)rn(65535) + 1, 16);
        a.orig = (uint8_t)rn(HL_NPAT); a.rnd = (uint16_t)(rn(4) ? 0 : rn(512));
        for (int i = 0; i < 16; i++) {
            a.has[i] = (uint16_t)(rn(2) ? 0 : rn(512));
            a.ofs[i] = (uint8_t)rn(201); a.pol2[i] = (uint8_t)rn(3);
            a.shape[i] = (uint8_t)rn(5); a.depth[i] = (uint8_t)rn(101); a.width[i] = (uint8_t)rn(101);
            a.target[i] = (uint8_t)rn(HL_T_N); a.pol[i] = (uint8_t)rn(3); a.target2[i] = (uint8_t)rn(HL_OFF + 1); a.depth2[i] = (uint8_t)rn(101);
        }
        hl_store_put((int)rn(40), &a);
    }
}
#ifdef COUNT_DIV
static unsigned long divs;
void __sanitizer_cov_trace_div4(uint32_t v) { (void)v; divs++; }
void __sanitizer_cov_trace_pc_guard_init(uint32_t *a, uint32_t *b) { (void)a; (void)b; }
void __sanitizer_cov_trace_pc_guard(uint32_t *g) { (void)g; }
void __sanitizer_cov_trace_div8(uint64_t v) { (void)v; divs++; }
#endif
int main(int argc, char **argv)
{
    const int N = argc > 1 ? atoi(argv[1]) : 400;
    uint64_t total = 0;
#ifdef COUNT_DIV
    unsigned long blocks_all = 0;
#endif
    for (int run = 0; run < N; run++) {
        reset_all();
        sum_rs ^= (uint32_t)run * 2654435761u;
        const int dflt = argc > 2 && argv[2][0] == 'd';
        const int midn = argc > 2 && argv[2][0] == 'n';             /* (0.50) n: random, and note-ons between two applies */             /* the defaults: SYNC, VOLUME, 1/16 (a profile) */
        if (dflt) { hl_defaults(host_lfo_words[0]); hl_defaults(host_lfo_words[1]); if (argv[2][1] == 'k') hl_put(host_lfo_words[0], HL_F_TRIG, HL_KEY); }
        else { rand_words(host_lfo_words[0]); rand_words(host_lfo_words[1]); if (rn(2)) rand_steps(); }
        clock_start(60 + (int)rn(140));
        host_eng_range[2] = rn(3) ? 32767 : (int16_t)rn(32767); host_range[2] = rn(3) ? 32767 : (int16_t)(1000 + rn(30000));
        H = 1469598103934665603ull;
        const int B = 100 + (int)rn(900);
        for (int b = 0; b < B; b++) {
            if (rn(200) == 0) host_tape_mode = (int32_t)rn(4);
            if (rn(300) == 0) hl_midi_start();
            if (!dflt && rn(150) == 0) field(host_lfo_words[rn(2)], (int)rn(NF));   /* a knob turned */
            if (rn(3) == 0) host_snap_fresh = 0;                         /* the screen took the snapshot */
            host_synth_page = (int)rn(4); host_pos = (int)rn(2);
            if (rn(40) == 0) { const int v = (int)rn(6); hl_trig_synth(host_lfo_obj[v], host_lfo_words[0]); }
            if (rn(60) == 0) hl_trig_drum(0, host_lfo_words[1]);
            hl_tick(&bt);
            uint32_t r = 0;
            for (int v = 0; v < 6; v++) {
                if (!dflt && rn(97) == 0) field(host_lfo_words[0], (int)rn(NF));   /* a turn mid-block (KeyHandler) */
                if (!dflt && rn(97) == 0) {                                      /* a step edit mid-block, in place */
                    const int pl = hl_place_of(hl_pat_get(host_lfo_words[0]));
                    const hl_steps *c = hl_store_get(pl);
                    if (c) { hl_steps a; hl_steps_copy(&a, c); a.starts ^= 1u << rn(16); if (!a.starts) a.starts = 1; a.shape[rn(16)] = (uint8_t)rn(5); a.has[rn(16)] ^= (uint16_t)rn(512); hl_store_put(pl, &a); }
                }
                for (int i = 0; i < 128; i++) host_env[i] = (int16_t)(rn(4) ? 32767 - (int)rn(64) * i : (int)rn(32768));
                const int32_t ps = (int32_t)(rn(2) ? rn(1u << 24) : (uint32_t)-(int32_t)rn(1u << 24));
                for (int i = 0; i < 128; i++) host_pitch[i] = rn(16) ? ps : (int32_t)(rn(1u << 31) - (1u << 30));
                for (int i = 0; i < 8; i++) host_stage[i] = (int16_t)rn(32768);
                if (midn && rn(5) == 0) hl_trig_synth(host_lfo_obj[rn(6)], host_lfo_words[0]);   /* the key thread */
                r = r * 3u + (uint32_t)hl_apply_synth(host_lfo_obj[v], host_lfo_words[0], 1);
                r = r * 3u + (uint32_t)hl_apply_synth(host_lfo_obj[v], host_lfo_words[0], 0);
                r = r * 3u + (uint32_t)hl_apply_synth(host_lfo_obj[v], host_lfo_words[0], 2);
                for (int i = 0; i < 128; i++) mix8((uint16_t)host_env[i] | (uint64_t)(uint32_t)host_pitch[i] << 16);
                for (int i = 0; i < 8; i++) mix8((uint16_t)host_stage[i]);
            }
            for (int i = 0; i < 8; i++) host_stage[i] = (int16_t)rn(32768);
            r = r * 3u + (uint32_t)hl_apply_fx(0, host_lfo_words[0], 2);
            r = r * 3u + (uint32_t)hl_apply_drum(0, host_lfo_words[1], 3);
            if (midn && rn(4) == 0) hl_trig_drum(0, host_lfo_words[1]);
            r = r * 3u + (uint32_t)hl_apply_drum(0, host_lfo_words[1], 4);
            for (int i = 0; i < 64; i++) host_bus[i] = (int16_t)(rn(65536) - 32768);
            if (midn && rn(4) == 0) hl_trig_drum(0, host_lfo_words[1]);
            r = r * 3u + (uint32_t)hl_apply_fx(0, host_lfo_words[1], 5);
            r = r * 3u + (uint32_t)hl_apply_fx(0, host_lfo_words[1], 3);
            for (int i = 0; i < 64; i++) mix8((uint16_t)host_bus[i]);
            for (int i = 0; i < 8; i++) mix8((uint16_t)host_stage[i] | (uint64_t)(uint16_t)host_snap_w[i] << 16);
            mix8((uint32_t)r); mix8(host_snap_fresh | (uint64_t)(uint32_t)host_snap_i[0] << 8 | (uint64_t)(uint32_t)host_snap_i[2] << 40);
            mix8((uint32_t)calls_knob | (uint64_t)(uint32_t)calls_env << 32); mix8((uint32_t)calls_fx | (uint64_t)(uint32_t)calls_drum << 32);
            for (int p = 0; p < 2; p++) {
                mix8(hl_ui[p].step | hl_ui[p].pass << 8 | (uint64_t)(uint32_t)hl_ui[p].q << 16 | (uint64_t)hl_ui[p].still << 48);
                mix8(hl_ui[p].pass2 | (uint64_t)(uint32_t)hl_ui[p].q2 << 8 | (uint64_t)hl_ui[p].still2 << 40);
            }
            metro();
        }
#ifdef COUNT_DIV
        blocks_all += (unsigned long)B;
#endif
        printf("%d %016llx\n", run, (unsigned long long)H);
        total ^= H; total *= 1099511628211ull;
    }
    printf("total %016llx\n", (unsigned long long)total);
#ifdef COUNT_DIV
    fprintf(stderr, "non-constant divisions: %.1f a block\n", (double)divs / (double)blocks_all);
#endif
    return 0;
}
