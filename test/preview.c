/* writes one HEAVEN'S GATES (the LFO) page frame as a list of lines and texts (opfont_render.py draws it): the plugin's own page
 * code on the host mock. argv[1] = the scene.
 * cc -std=gnu99 -DOP1_HOST -I mock -I ../heavenslfo -I $SDK preview.c harness.c ../heavenslfo/hl_words.c ../heavenslfo/hg_model.c
 *    ../heavenslfo/hl_steps.c -o preview
 * CUSTOM (0.27): cbits=<hex> (16 steps) then own=<start>/<shape|depth|width|pol|target|t2|d2|ofs|p2>/<value>, orig=<pattern>;
 * stepm=1 sel=<start|reset|clear> */
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "../heavenslfo/hl_screen.c"
hl_ui_t hl_ui[2];
uint8_t host_lfo_on[2] = { 1, 1 };                     /* the slots' LFOs on (the page's kept still part, 0.47) */
volatile uint8_t hl_page[2], hl_step[2], hl_sel[2];
volatile int32_t hl_page_screen;
volatile uint32_t hl_page_drawn;
volatile uint8_t hl_latch;                              /* the Shift latch (0.38): the preview holds Shift instead */
hl_hold_t hl_hold;                                      /* hold=<knob>/<shift>/<ms held>, rolled=<ms since> (0.36) */
hl_rolled_t hl_rolled;
static hl_steps cust;                                   /* a CUSTOM set (cbits= / own=, 0.27) */
static int custom;
extern FILE *host_out;
int pat(const char *name);

/* HL_FRAMES=<n> (0.47): n frames into host pixels instead of one frame's list, the playheads moving, a hash of each
 * live frame's pixels; HL_STILL_OFF=1 draws every frame in full (as 0.46). Along the way: the LFO off for 3 frames
 * (n/4), WIDTH turned (n/2), Shift toggled (3n/4), every 7th frame a frame skip's record frame (not compared). */
extern void host_pixels(int on), host_pixels_clear(void);
extern uint16_t *host_rast_pix;
extern int host_still_off, host_still_puts, host_still_keeps, host_still_max;
long host_divs __attribute__((weak)); int host_div_count __attribute__((weak));   /* (divcount.c's, when linked) */
#ifdef HL_CPU
/* the timing build's readout (cpu/, 0.48), for its mock: the audio figures from HL_CPU_A=<now>,<max> (cycles), the
 * page's cycles made up from its drawing calls (900 a line, 4000 a text); HL_CPU_WARM=<n> frames before the one shown */
volatile uint32_t hl_cpu_now, hl_cpu_max, hl_cpu_blocks, hl_cpu_knob, hl_cpu_tick, hl_cpu_app, hl_cpu_calls, hl_cpu_probe;
uint32_t host_cyc(void) { extern long host_nlines, host_ntexts; return (uint32_t)(host_nlines * 900 + host_ntexts * 4000); }
#endif
static int frames(int n, int16_t *w)
{
    host_pixels(1); host_still_off = getenv("HL_STILL_OFF") != 0; host_out = 0;
    hl_cfg cf; hl_read(&cf, w);
    const hl_steps *st = hl_store_get(hl_place_of(cf.g.pat));
    const int len = hl_pat_len(&cf.g, st);
    extern long host_nlines, host_ntexts;
    long nl = 0, nt = 0, ml = 0, live = 0;
    extern long host_divs; extern int host_div_count;        /* divcount.c (0.48): divisions a frame, cached or drawn in full */
    long dv_c = 0, dv_f = 0, n_c = 0, n_f = 0, dv_m = 0;
    for (int f = 0; f < n; f++) {
        const long d0 = host_divs; const int p0 = host_still_puts;
        host_pixels_clear();
        const long l0 = host_nlines, t0 = host_ntexts;
        host_lfo_on[0] = !(f >= n / 4 && f < n / 4 + 3);
        if (f == n / 2) hl_put(w, HL_F_WIDTH, cf.g.width > 16384 ? 20 : 80);
        if (f == 3 * n / 4) host_shift_held ^= 1;
        host_raster_record = f % 7 == 6;
        SCREEN_heavensgates.update(0, 16);
        if (host_div_count) {
            const long d = host_divs - d0;
            if (host_still_puts != p0) { dv_c += d; n_c++; } else { dv_f += d; n_f++; }
            if (d > dv_m) dv_m = d;
        }
        if (!host_raster_record) {
            const long dl = host_nlines - l0 + host_ntexts - t0;
            live++; nl += host_nlines - l0; nt += host_ntexts - t0; if (dl > ml) ml = dl;
            uint32_t h = 0x811C9DC5u, lit = 0;
            for (int i = 0; i < 400 * 256; i++) { h = (h ^ host_rast_pix[i]) * 0x01000193u; lit += host_rast_pix[i] != 0; }
            printf("%d %08x %u\n", f, h, lit);
        }
        hl_ui[0].blocks += 23;
        hl_ui[0].q = (int32_t)(((uint32_t)hl_ui[0].q + 65536u / 6u) % ((uint32_t)len << 16)); hl_ui[0].step = (uint8_t)(hl_ui[0].q >> 16);
        hl_ui[0].q2 = (int32_t)(((uint32_t)hl_ui[0].q2 + 65536u / 5u) % ((uint32_t)len << 16));
    }
    fprintf(stderr, "puts %d keeps %d words %d calls/frame %.1f lines %.1f texts (most %ld)\n", host_still_puts, host_still_keeps,
            host_still_max, (double)nl / (double)live, (double)nt / (double)live, ml);
    if (host_div_count) fprintf(stderr, "divisions a frame: cached %.1f (%ld), full %.1f (%ld), most %ld\n",
                            n_c ? (double)dv_c / (double)n_c : 0.0, n_c, n_f ? (double)dv_f / (double)n_f : 0.0, n_f, dv_m);
    return 0;
}

int main(int argc, char **argv)
{
    const char *sc = argc > 1 ? argv[1] : "main";
    int16_t *w = host_lfo_words[0];
    int rolled_ms = -1;
    host_pos = 0;
    hl_defaults(w);
    hl_ui[0].step = 5; hl_ui[0].pass = 0; hl_ui[0].q = 5 * 65536 + 13107;   /* the playhead early in step 6, where CLASSIC is open */
    if (!strcmp(sc, "main")) { }
    else if (!strcmp(sc, "main-shift")) { hl_put(w, HL_F_PAT, (unsigned)pat("son")); hl_put(w, HL_F_SHAPE, HG_SIN);
        hl_put(w, HL_F_DEPTH, 60); hl_put(w, HL_F_ROT, HG_ROT_MAX - 2); hl_put(w, HL_F_SWING, 58 - HG_SWING_MIN); host_shift_held = 1; }
    else if (!strcmp(sc, "neg50")) hl_put(w, HL_F_DEPTH, 50);
    else if (!strcmp(sc, "pos50")) { hl_put(w, HL_F_DEPTH, 50); hl_put(w, HL_F_POL, HL_POS); }
    else if (!strcmp(sc, "bi70")) { hl_put(w, HL_F_PAT, (unsigned)pat("son")); hl_put(w, HL_F_SHAPE, HG_SIN);
        hl_put(w, HL_F_DEPTH, 70); hl_put(w, HL_F_POL, HL_BI); hl_set_target(w, HL_T_ENG0 + 1); }
    else if (!strcmp(sc, "bi70-ofs")) { hl_put(w, HL_F_PAT, (unsigned)pat("son")); hl_put(w, HL_F_SHAPE, HG_SIN);
        hl_put(w, HL_F_DEPTH, 70); hl_put(w, HL_F_POL, HL_BI); hl_set_target(w, HL_T_ENG0 + 1); hl_put(w, HL_F_OFS, 100 + 15); hl_page[0] = 1; }
    else if (!strcmp(sc, "free")) { hl_put(w, HL_F_PAT, (unsigned)pat("16th")); hl_put(w, HL_F_SHAPE, HG_TRI); hl_put(w, HL_F_RATE, 14);
        hl_put(w, HL_F_DEPTH, 60); hl_put(w, HL_F_POL, HL_BI); hl_set_target(w, HL_T_PITCH); host_shift_held = 1; }
    else if (!strcmp(sc, "settings-free")) { hl_put(w, HL_F_PAT, (unsigned)pat("16th")); hl_put(w, HL_F_SHAPE, HG_TRI); hl_put(w, HL_F_RATE, 14);
        hl_put(w, HL_F_DEPTH, 60); hl_put(w, HL_F_POL, HL_BI); hl_set_target(w, HL_T_PITCH); hl_page[0] = 1; }
    else if (!strcmp(sc, "ex")) {                           /* any settings: key=value, the last word the file's name */
        static const char *const shapes[5] = { "squ", "sin", "tri", "saw", "was" }, *const modes[3] = { "flip", "norm", "hold" };
        for (int pass = 0; pass < 2; pass++)                   /* the target first: it sets the depth's units */
            for (int i = 2; i < argc; i++) {
                char k[16]; const char *e = strchr(argv[i], '='); if (!e || e - argv[i] > 15) continue;
                memcpy(k, argv[i], (size_t)(e - argv[i])); k[e - argv[i]] = 0; const char *v = e + 1;
                if (pass == 0) {
                    if (!strcmp(k, "tgt")) {
                        int t = !strcmp(v, "vol") ? HL_T_VOL : !strcmp(v, "pitch") ? HL_T_PITCH : -1;
                        if (t < 0) t = (v[0] == 'i' ? HL_T_ENG0 : v[0] == 'e' ? HL_T_ENV0 : HL_T_FX0) + atoi(v + strlen(v) - 1);
                        hl_set_target(w, t);
                    }
                    if (!strcmp(k, "t2")) {                    /* destination 2 (after tgt) */
                        int t = !strcmp(v, "off") ? HL_OFF : !strcmp(v, "vol") ? HL_T_VOL : !strcmp(v, "pitch") ? HL_T_PITCH : -1;
                        if (t < 0) t = (v[0] == 'i' ? HL_T_ENG0 : v[0] == 'e' ? HL_T_ENV0 : HL_T_FX0) + atoi(v + strlen(v) - 1);
                        hl_set_target2(w, t);
                    }
                    continue;
                }
                if (!strcmp(k, "pat")) hl_put(w, HL_F_PAT, (unsigned)pat(v));
                else if (!strcmp(k, "code")) hl_put(w, HL_F_PAT, (unsigned)atoi(v));   /* a PATTERN code (USER 01 = 36) */
                else if (!strcmp(k, "tail")) { extern int host_tail; host_tail = atoi(v); }   /* the dots' tails, device px (0.31) */
                else if (!strcmp(k, "heavy")) { extern int host_heavy; host_heavy = atoi(v); }   /* the 2-column drawing (0.32) */
                else if (!strcmp(k, "cbits")) { hl_steps_init(&cust, (uint32_t)strtoul(v, 0, 16), 16); custom = 1; }   /* CUSTOM (0.27) */
                else if (!strcmp(k, "own")) {                  /* own=<start>/<field>/<value>: a segment's own value */
                    char f[12]; int a = atoi(v); const char *x = strchr(v, '/'); if (!x) continue;
                    const char *y = strchr(x + 1, '/'); if (!y || y - x - 1 > 11) continue;
                    memcpy(f, x + 1, (size_t)(y - x - 1)); f[y - x - 1] = 0; y++;
                    int t = !strcmp(y, "vol") ? HL_T_VOL : !strcmp(y, "pitch") ? HL_T_PITCH : !strcmp(y, "off") ? HL_OFF
                          : y[0] == 'i' ? HL_T_ENG0 + atoi(y + 4) : y[0] == 'e' ? HL_T_ENV0 + atoi(y + 3) : HL_T_FX0 + atoi(y + 2);
                    a &= 15;
                    if (!strcmp(f, "shape")) { for (int j = 0; j < 5; j++) if (!strcmp(y, shapes[j])) cust.shape[a] = (uint8_t)j; cust.has[a] |= HL_S_SHAPE; }
                    else if (!strcmp(f, "depth")) { cust.depth[a] = (uint8_t)atoi(y); cust.has[a] |= HL_S_DEPTH; }
                    else if (!strcmp(f, "width")) { cust.width[a] = (uint8_t)atoi(y); cust.has[a] |= HL_S_WIDTH; }
                    else if (!strcmp(f, "pol")) { cust.pol[a] = (uint8_t)(y[0] == 'b' ? HL_BI : y[0] == 'p' ? HL_POS : HL_NEG); cust.has[a] |= HL_S_POL; }
                    else if (!strcmp(f, "target")) { cust.target[a] = (uint8_t)t; cust.has[a] |= HL_S_TARGET; }
                    else if (!strcmp(f, "t2")) { cust.target2[a] = (uint8_t)t; cust.has[a] |= HL_S_TARGET2; }
                    else if (!strcmp(f, "d2")) { cust.depth2[a] = (uint8_t)atoi(y); cust.has[a] |= HL_S_DEPTH2; }
                    else if (!strcmp(f, "ofs")) { cust.ofs[a] = (uint8_t)(100 + atoi(y)); cust.has[a] |= HL_S_OFS; }
                    else if (!strcmp(f, "p2")) { cust.pol2[a] = (uint8_t)(y[0] == 'b' ? HL_BI : y[0] == 'p' ? HL_POS : HL_NEG); cust.has[a] |= HL_S_POL2; }
                }
                else if (!strcmp(k, "crnd")) cust.rnd = (uint16_t)strtoul(v, 0, 16);   /* the values from a hold (???, 0.35) */
                else if (!strcmp(k, "hold")) { int kn = 0, sh = 0, ms = 0; sscanf(v, "%d/%d/%d", &kn, &sh, &ms);
                    hl_hold.knob = (uint8_t)kn; hl_hold.shift = (uint8_t)sh; hl_hold.pos = 0; hl_hold.down = 1;
                    hl_hold.t0 = hl_ui[0].blocks - (uint32_t)(ms * 689 / 1000); }
                else if (!strcmp(k, "rolled")) { rolled_ms = atoi(v); }
                else if (!strcmp(k, "now")) hl_ui[0].blocks = (uint32_t)(atoi(v) * 689 / 1000);   /* the page's clock (first) */
                else if (!strcmp(k, "orig")) cust.orig = (uint8_t)pat(v);   /* the named pattern it came from (after cbits) */
                else if (!strcmp(k, "stepm")) hl_step[0] = (uint8_t)atoi(v);   /* STEP mode (0.27) */
                else if (!strcmp(k, "sel")) hl_sel[0] = (uint8_t)(!strcmp(v, "reset") ? HL_SEL_RESET : !strcmp(v, "clear") ? HL_SEL_CLEAR : atoi(v));
                else if (!strcmp(k, "bits")) { extern uint32_t host_pat_bits; host_pat_bits = (uint32_t)strtoul(v, 0, 16); }   /* any steps (16) */
                else if (!strcmp(k, "shape")) { for (int j = 0; j < 5; j++) if (!strcmp(v, shapes[j])) hl_put(w, HL_F_SHAPE, (unsigned)j); }
                else if (!strcmp(k, "mode")) { for (int j = 0; j < 3; j++) if (!strcmp(v, modes[j])) hl_put(w, HL_F_MODE, (unsigned)j); }
                else if (!strcmp(k, "width")) hl_put(w, HL_F_WIDTH, (unsigned)atoi(v));
                else if (!strcmp(k, "depth")) hl_put(w, HL_F_DEPTH, (unsigned)atoi(v));
                else if (!strcmp(k, "ofs")) hl_put(w, HL_F_OFS, (unsigned)(100 + atoi(v)));
                else if (!strcmp(k, "pol")) hl_put(w, HL_F_POL, (unsigned)(v[0] == 'b' ? HL_BI : v[0] == 'p' ? HL_POS : HL_NEG));
                else if (!strcmp(k, "rate")) hl_put(w, HL_F_RATE, (unsigned)atoi(v));
                else if (!strcmp(k, "rot")) hl_put(w, HL_F_ROT, (unsigned)(HG_ROT_MAX + atoi(v)));
                else if (!strcmp(k, "rnd")) { hl_put(w, HL_F_RND, (unsigned)atoi(v)); for (int j = 0; j < 4; j++) hl_put(w, HL_F_SEED(j), (unsigned)(37 + 61 * j)); }
                else if (!strcmp(k, "step")) { hl_ui[0].step = (uint8_t)atoi(v); hl_ui[0].q = atoi(v) * 65536 + 13107; }
                else if (!strcmp(k, "at")) { hl_ui[0].q = atoi(v) * 65536 / 100; hl_ui[0].step = (uint8_t)(atoi(v) / 100); }
                else if (!strcmp(k, "set")) hl_page[0] = (uint8_t)atoi(v);
                else if (!strcmp(k, "d2")) hl_put(w, HL_F_DEPTH2, (unsigned)atoi(v));
                else if (!strcmp(k, "rt2")) { hl_set_rate2(w, !strcmp(v, "same") ? HL_SAME : atoi(v)); }
                else if (!strcmp(k, "at2")) { hl_ui[0].q2 = atoi(v) * 65536 / 100; }
                else if (!strcmp(k, "p2")) hl_put(w, HL_F_POL2, (unsigned)(v[0] == 'b' ? HL_BI : v[0] == 'p' ? HL_POS : HL_NEG));
                else if (!strcmp(k, "shift")) host_shift_held = (uint8_t)atoi(v);
                else if (!strcmp(k, "dot2")) {                 /* destination 2's playhead shade: r.g.b */
                    static uint8_t c2[4] = { 0, 0, 0, 255 }; extern const uint8_t *host_dot2;
                    unsigned a, b2, cc; if (sscanf(v, "%u.%u.%u", &a, &b2, &cc) == 3) { c2[0] = (uint8_t)a; c2[1] = (uint8_t)b2; c2[2] = (uint8_t)cc; host_dot2 = c2; }
                }
            }
        if (custom) hl_store_put(hl_place_of(hl_pat_get(w)), &cust);   /* the sound's place, edited (0.30) */
        {                                                      /* at= is the time: destination 1 plays ROTATE steps on (0.46) */
            hl_cfg rc; hl_read(&rc, w);
            const int rr = rc.g.rot, n = hg_pat_len(rc.g.pat);
            hl_ui[0].q = (hl_ui[0].q + rr * 65536 + n * 65536) % (n * 65536); hl_ui[0].step = (uint8_t)(hl_ui[0].q >> 16);
        }
        if (rolled_ms >= 0) {                                  /* the last hold's value (as held), released rolled_ms ago */
            hl_rolled.pos = 0; hl_rolled.settings = hl_page[0] ? 1 : 0; hl_rolled.t = hl_ui[0].blocks - (uint32_t)(rolled_ms * 689 / 1000);
            hl_rolled.field = (uint8_t)hl_hold_field(hl_rolled.settings, hl_hold.knob, hl_hold.shift); hl_hold.down = 0; hl_rolled.live = 1;
        }
    }
    else if (!strcmp(sc, "settings")) hl_page[0] = 1;
    else if (!strcmp(sc, "settings-knob")) { hl_page[0] = 1; hl_put(w, HL_F_PAT, (unsigned)pat("gallop")); hl_put(w, HL_F_SHAPE, HG_TRI);
        hl_put(w, HL_F_WIDTH, 30); hl_set_target(w, HL_T_ENG0 + 1); hl_put(w, HL_F_POL, HL_BI); hl_put(w, HL_F_DEPTH, 80);
        hl_put(w, HL_F_OFS, 100 + 20); }
    else if (!strcmp(sc, "settings-pitch")) { hl_page[0] = 1; hl_put(w, HL_F_PAT, (unsigned)pat("4th")); hl_put(w, HL_F_TRIG, HL_KEY);
        hl_set_target(w, HL_T_PITCH); hl_put(w, HL_F_POL, HL_POS); hl_put(w, HL_F_DEPTH, 7); }
    else if (!strcmp(sc, "random")) { hl_put(w, HL_F_RND, HG_R_SHAPE | HG_R_WIDTH | HG_R_DEPTH);   /* white, green, Shift + green */
        hl_put(w, HL_F_SEED(0), 77); hl_put(w, HL_F_SEED(2), 141); hl_put(w, HL_F_SEED(3), 203); }
    else { fprintf(stderr, "no scene %s\n", sc); return 1; }
    if (hl_ui[0].blocks) {                              /* a clock: the page has been up (a silent frame first) */
        const uint8_t p = hl_page[0], st = hl_step[0], se = hl_sel[0];
        host_out = 0; SCREEN_heavensgates.update(0, 16); hl_page[0] = p; hl_step[0] = st; hl_sel[0] = se;
    }
    if (getenv("HL_FRAMES")) return frames(atoi(getenv("HL_FRAMES")), w);
#ifdef HL_CPU
    if (getenv("HL_CPU_A")) { unsigned a = 0, b = 0, k = 0, t = 0, ap = 0, n = 0, pr = 0; sscanf(getenv("HL_CPU_A"), "%u,%u,%u,%u,%u,%u,%u", &a, &b, &k, &t, &ap, &n, &pr); hl_cpu_now = a; hl_cpu_max = b; hl_cpu_knob = k; hl_cpu_tick = t; hl_cpu_app = ap; hl_cpu_calls = n; hl_cpu_probe = pr; }
    if (getenv("HL_CPU_WARM")) {
        host_pixels(1); host_out = 0;
        for (int f = atoi(getenv("HL_CPU_WARM")); f > 0; f--) {
            host_pixels_clear(); SCREEN_heavensgates.update(0, 16); hl_ui[0].blocks += 23;
            hl_ui[0].q = (int32_t)(((uint32_t)hl_ui[0].q + 65536u / 6u) % (8u << 16)); hl_ui[0].step = (uint8_t)(hl_ui[0].q >> 16);
        }
        host_still_off = 1;                             /* (the frame shown drawn in full: the list has every call) */
    }
#endif
    host_out = stdout;
    printf("FRAME\n");
    SCREEN_heavensgates.update(0, 16);
    return 0;
}
