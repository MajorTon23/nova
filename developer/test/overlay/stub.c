/* Emulator harness: as test/ready, with the real frame-guide and battery code of feat.c (guide.inc, batt.inc). Not for the camera. */
#define OVERLAY
#include "../ready/stub.c"
volatile int test_rec, test_bars; int p_recording(void) { return test_rec; } int p_battery_bars(void) { return test_bars; }
int fmt_int(char *b, int v) { int n = 0; if (v >= 100) b[n++] = (char)('0' + v / 100); if (v >= 10) b[n++] = (char)('0' + v / 10 % 10); b[n++] = (char)('0' + v % 10); b[n] = 0; return n; }
#include "guide.inc"
#include "batt.inc"
/* the battery tag as one flat colour that carries its value */
void feat_draw_batt(int w, int h, const char *b, int pct) { (void)b; for (int i = 0; i < w * h; i++) tp[i] = 0x0000c000u | (u32)pct << 16 | 0xffu; }
void test_cfg(int guides, int dim, int safe, int frame) { cfg.guides = guides; cfg.guide_dim = dim; cfg.safe = safe; cfg.rec_frame2 = frame; }
