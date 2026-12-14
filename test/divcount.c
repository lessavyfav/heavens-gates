/* divcount.c (0.48): the divisions the page makes a frame, for preview's HL_FRAMES. Build preview.c and the page's sources
 * with clang -fsanitize-coverage=trace-pc-guard,trace-div (it reports divisions by a non-constant), harness.c without:
 *   cc -std=gnu99 -O0 -DOP1_HOST -fsanitize-coverage=trace-pc-guard,trace-div -I mock -I ../heavenslfo -I $SDK -c preview.c \
 *      ../heavenslfo/hl_words.c ../heavenslfo/hg_model.c ../heavenslfo/hl_steps.c; cc -c -I mock -I $SDK harness.c divcount.c
 *   cc *.o -lm -o preview_div; HL_FRAMES=300 ./preview_div <scene>   (stderr: cached, full, most)
 * On the Blackfin each is a libgcc call (~190 cycles). Divisions by a constant that GCC there makes signed library calls
 * (hl_words.c's num) aren't counted. */
#include <stdint.h>
long host_divs; int host_div_count = 1;
void __sanitizer_cov_trace_div4(uint32_t v) { (void)v; host_divs++; }
void __sanitizer_cov_trace_div8(uint64_t v) { (void)v; host_divs++; }
void __sanitizer_cov_trace_pc_guard_init(uint32_t *a, uint32_t *b) { (void)a; (void)b; }
void __sanitizer_cov_trace_pc_guard(uint32_t *g) { (void)g; }
