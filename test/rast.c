/* rasterizes a preview's list (stdin: lines "x0 y0 x1 y1 w r g b a", TEXT lines, FRAME) into the host pixels with
 * the harness's stand-in rasterizer: prints the pixels' hash and the lit count, the texts sorted; argv[1]: a .ppm of it */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "op1_plugin.h"
extern void host_pixels(int on), host_pixels_clear(void);
extern uint16_t *host_rast_pix;
void host_line(void *r, const void *a, const void *b, int32_t w, const uint8_t *c);
static char texts[400][96]; static int nt;
static int cmp(const void *a, const void *b) { return strcmp(a, b); }
int main(int argc, char **argv)
{
    host_pixels(1); host_pixels_clear();
    char l[256];
    while (fgets(l, sizeof l, stdin)) {
        if (!strncmp(l, "TEXT", 4)) { if (nt < 400) { strncpy(texts[nt], l, 95); nt++; } continue; }
        int v[9];
        if (sscanf(l, "%d %d %d %d %d %d %d %d %d", &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &v[6], &v[7], &v[8]) != 9) continue;
        op1_pt p = { v[0], v[1] }, q = { v[2], v[3] };
        const uint8_t c[4] = { (uint8_t)v[5], (uint8_t)v[6], (uint8_t)v[7], (uint8_t)v[8] };
        host_line(0, &p, &q, v[4], c);
    }
    uint32_t h = 0x811C9DC5u, lit = 0;
    for (int i = 0; i < 400 * 256; i++) { h = (h ^ host_rast_pix[i]) * 0x01000193u; lit += host_rast_pix[i] != 0; }
    qsort(texts, (size_t)nt, sizeof texts[0], cmp);
    uint32_t th = 0x811C9DC5u;
    for (int i = 0; i < nt; i++) for (const char *s = texts[i]; *s; s++) th = (th ^ (uint8_t)*s) * 0x01000193u;
    printf("%08x %u texts %d %08x\n", h, lit, nt, th);
    if (argc > 1) {
        FILE *f = fopen(argv[1], "wb"); fprintf(f, "P6 400 200 255\n");
        for (int y = 0; y < 200; y++) for (int x = 0; x < 400; x++) {
            const uint16_t px = host_rast_pix[(399 - x) * 256 + y];
            fputc((px >> 11) << 3, f); fputc(((px >> 5) & 63) << 2, f); fputc((px & 31) << 3, f);
        }
        fclose(f);
    }
    return 0;
}
