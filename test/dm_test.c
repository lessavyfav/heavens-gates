/* hg_dv_div (hg_model.h, 0.48): the stepped division against C's x / d, over runs shaped as its callers' (a window's
 * columns, a block's advance, the clock's phase with its beat wraps), random jumps, edges, new divisors and x < 0.
 *   cc -std=gnu99 -O1 -I ../heavenslfo dm_test.c -o dm_test && ./dm_test */
#include <stdio.h>
#include <stdint.h>
#include "hg_model.h"

static uint64_t s = 88172645463325252ull;
static uint32_t rnd(void) { s ^= s << 13; s ^= s >> 7; s ^= s << 17; return (uint32_t)(s >> 16); }
static long bad, n;
static void one(hg_dv *m, int32_t x, int32_t d)
{
    const int32_t a = hg_dv_div(m, x, d), b = x / d;
    n++;
    if (a != b) { if (bad < 10) printf("x %d d %d: %d, C %d\n", x, d, a, b); bad++; }
}
int main(void)
{
    static hg_dv m;
    const int32_t D[] = { 1, 2, 3, 7, 64, 255, 256, 257, 1000, 8191, 8192, 65535, 65536, 1 << 21, 0x7FFFFFFF };
    for (unsigned k = 0; k < sizeof D / sizeof D[0]; k++) {         /* edges: around 0, multiples, the top */
        const int32_t d = D[k];
        const int32_t X[] = { 0, 1, d - 1, d, d < 0x7FFFFFFF ? d + 1 : d, d < 0x40000000 ? 2 * d - 1 : 0x7FFFFFFF, 0x7FFFFFFE, 0x7FFFFFFF, -1, -d, 5, 0 };
        for (int r = 0; r < 3; r++)
            for (unsigned j = 0; j < sizeof X / sizeof X[0]; j++) one(&m, X[j], d);
    }
    for (int run = 0; run < 400000; run++) {
        const int kind = (int)(rnd() % 6);
        int32_t d = kind == 5 ? (int32_t)(rnd() % 0x7FFFFFFF) + 1 : (int32_t)(rnd() % (rnd() % 3 ? 8192u : 70000u)) + 1;
        int32_t x = (int32_t)(rnd() % 0x20000000u);
        const int32_t st0 = (int32_t)(rnd() % (kind == 0 ? 4u : kind == 1 ? (uint32_t)d * 3u + 1u : 400000u));
        const int len = 1 + (int)(rnd() % 120);
        for (int i = 0; i < len; i++) {
            one(&m, x, d);
            int32_t st = st0;
            if (kind == 2) st += (int32_t)(rnd() % 2);                 /* a window's columns: the step one more or less */
            if (kind == 3 && rnd() % 8 == 0) st = -(int32_t)(rnd() % 600000u);   /* back: a tail, a beat wrap */
            if (kind == 4 && rnd() % 16 == 0) { x = (int32_t)(rnd() % 0x20000000u); continue; }   /* a jump */
            if (rnd() % 64 == 0) x = -(int32_t)(rnd() % 1000u) - 1;  /* (x < 0: divided, not kept) */
            else if (rnd() % 97 == 0) d = (int32_t)(rnd() % 8192u) + 1;   /* a new cycle length mid-run */
            const int64_t nx = (int64_t)(x < 0 ? 0 : x) + st;
            x = nx < 0 ? 0 : nx > 0x7FFFFFFF ? 0x7FFFFFFF : (int32_t)nx;
        }
    }
    /* the clock's shape: x = len - p, p falling by step a block and wrapping by len at a beat, d = len >> 16 */
    for (int t = 0; t < 2000; t++) {
        const int32_t len = (int32_t)(256u << 14) + (int32_t)(rnd() % (uint32_t)((22050 << 14) - (256 << 14)));
        const int32_t step = (int32_t)(rnd() % 0x400000u) + 1;
        int32_t p = (int32_t)(rnd() % (uint32_t)len);
        for (int b = 0; b < 3000; b++) {
            one(&m, len - p, len >> 16);
            p -= step; if (p < 0) p += len;
            if (p == 0) p = len;
        }
    }
    printf("dm_test: %ld divisions, %ld differ\n", n, bad);
    return bad != 0;
}
