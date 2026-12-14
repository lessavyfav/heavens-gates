/* HEAVEN'S GATES (the LFO): how often each function runs per audio block (host, -finstrument-functions), for a speed
 * pass: a scene's words, N blocks with every voice played (KEY), then the calls per block, named from the binary's
 * symbols (cpu_count.py). With the division call sites per function (bfin-elf-gcc -S) this ranks the hot spots.
 * cc -std=gnu99 -O0 -DOP1_HOST -finstrument-functions -I mock -I ../heavenslfo -I $SDK cpu_count.c harness.c \
 *    ../heavenslfo/hl_words.c ../heavenslfo/hg_model.c ../heavenslfo/hl_steps.c -o cpu_count
 * ./cpu_count <scene> (default | random | keyrand | custom) */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "../heavenslfo/hl_lfo.c"
const op1_screen_t SCREEN_heavensgates = { 0, 0 };
int16_t host_stage[8], host_env[128], host_bus[64], host_range[3] = { 0, 32767, 32767 };
int16_t host_eng_range[4] = { 0, 32767, 32767, 0 }, host_env_range[3] = { 0, 32767, 32767 };
int32_t host_pitch[128];
static int objs[6];
void *host_lfo_obj[6] = { &objs[0], &objs[1], &objs[2], &objs[3], &objs[4], &objs[5] };
uint8_t host_lfo_on[2] = { 1, 1 };
volatile int32_t host_tape_mode;
uint32_t host_rnd = 12345;
extern int16_t host_lfo_words[2][8];
extern int host_pos;
int pat(const char *name);
void host_knob_range_synth(int k, int16_t *m, int e, void *s) { (void)k; (void)m; (void)e; (void)s; }
void host_knob_range_drum(int k, int16_t *m, int e, void *s) { (void)k; (void)m; (void)e; (void)s; }
void host_fx_knob_mod(int16_t *m, const int16_t *r, int16_t *p) { (void)m; (void)r; (void)p; }
void host_env_mod(int k, int16_t *m, void *s) { (void)k; (void)m; (void)s; }
int16_t host_slot_words[2][8][8];
int host_saves, host_screen = 0x1234;
int op1_setting_get_str(const char *f, const char *k, char *out, int size) { (void)f; (void)k; (void)out; (void)size; return 0; }
void op1_setting_set_str(const char *f, const char *k, const char *v) { (void)f; (void)k; (void)v; }
void op1_toast(const char *t) { (void)t; }
int16_t host_snap_w[8], host_words[3][8];
int32_t host_snap_i[3];
uint8_t host_snap_fresh;
int host_synth_page;

#define NF 4096
static struct { void *f; unsigned long n; } fc[NF];
static int counting;
__attribute__((no_instrument_function)) void __cyg_profile_func_enter(void *fn, void *site)
{
    (void)site;
    if (!counting) return;
    unsigned h = (unsigned)(((uintptr_t)fn >> 4) % NF);
    while (fc[h].f && fc[h].f != fn) h = (h + 1) % NF;
    fc[h].f = fn; fc[h].n++;
}
__attribute__((no_instrument_function)) void __cyg_profile_func_exit(void *fn, void *site) { (void)fn; (void)site; }

static op1_beat_t bt;
int main(int argc, char **argv)
{
    const char *sc = argc > 1 ? argv[1] : "default";
    int16_t *w = host_lfo_words[0];
    hl_defaults(w); hl_defaults(host_lfo_words[1]);
    bt.len = (int32_t)(2646000 / 120) << 14; bt.next = bt.len; bt.step = 0x100000;
    clk.nx = -1; clk.run = 0xFF;
    for (int i = 0; i < 6; i++) use_v[i].g = use_v2[i].g = 32767;
    host_snap_fresh = 0; host_synth_page = 0;
    if (strcmp(sc, "default")) {
        hl_put(w, HL_F_PAT, (unsigned)pat("16th"));
        hl_put(w, HL_F_RND, HG_R_SHAPE | HG_R_WIDTH | HG_R_DEPTH | HG_R_ROT);
        for (int j = 0; j < 4; j++) hl_put(w, HL_F_SEED(j), (unsigned)(37 + 61 * j));
        hl_set_target2(w, HL_T_PITCH); hl_put(w, HL_F_DEPTH2, 7); hl_put(w, HL_F_POL2, HL_POS);
        hl_put(w, HL_F_RATE2, (unsigned)((50 + 1 + 36) & 63));
    }
    if (!strcmp(sc, "keyrand")) hl_put(w, HL_F_TRIG, HL_KEY);
    const int N = 2000;
    printf("main %p\n", (void *)main);
    counting = 1;
    for (int b = 0; b < N; b++) {
        if (!strcmp(sc, "keyrand") && b % 50 < 6) hl_trig_synth(host_lfo_obj[b % 50], w);
        hl_tick(&bt);
        for (int v = 0; v < 6; v++) {
            for (int i = 0; i < 128; i++) host_env[i] = 32767;
            hl_apply_synth(host_lfo_obj[v], w, 1);
            hl_apply_synth(host_lfo_obj[v], w, 0);
        }
        hl_apply_fx(0, w, 2);
        hl_apply_fx(0, host_lfo_words[1], 5);
        bt.next -= bt.step; if (bt.next < 0) bt.next += bt.len;
    }
    counting = 0;
    for (int i = 0; i < NF; i++) if (fc[i].f) printf("%p %.2f\n", fc[i].f, (double)fc[i].n / N);
    return 0;
}
