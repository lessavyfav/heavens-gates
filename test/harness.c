/* what the host mock (mock/harness/op1_host.h) and hl_lfo.h leave to the test programs */
#include <stdio.h>
#include <string.h>
#include "op1_plugin.h"
#include "hl_words.h"
int16_t host_sine[8192], host_vel[8];
int host_pos;
int16_t host_lfo_words[2][8];
FILE *host_out;
void host_line(void *r, const void *a, const void *b, int32_t w, const uint8_t *c)
{
    (void)r; const op1_pt *p = a, *q = b;
    if (host_out) fprintf(host_out, "%d %d %d %d %d %d %d %d %d\n", p->x, p->y, q->x, q->y, w, c[0], c[1], c[2], c[3]);
}
void host_text(int x, int y, int size, int align, const char *s, const uint8_t *c)
{
    if (host_out) fprintf(host_out, "TEXT %d %d %d %d %d %d %d %s\n", x, y, size, align, c[0], c[1], c[2], s);
}
int pat(const char *name)
{
    for (int i = 0; i < HG_NPAT; i++) if (!strcmp(hg_pat_name(i), name)) return i;
    fprintf(stderr, "no pattern %s\n", name);
    return 0;
}
