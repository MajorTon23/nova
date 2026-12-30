/* Emulator harness: the real hud.c, disp.c, ovl.c and the start-up chip of feat.c (chip.inc, cut out by run.sh). Not for the camera. */
#include "hud.h"
#include "disp.h"
#include "feat.h"
#include "gfx.h"
#include "boot.h"
volatile u32 test_now = 1000, test_note;
config cfg;
u32 p_ticks(void) { return test_now; }
u32 p_peek32(u32 a) { return *(volatile u32 *)a; } u16 p_peek16(u32 a) { return *(volatile u16 *)a; } u8 p_peek8(u32 a) { return *(volatile u8 *)a; }
void *p_memset(void *d, int c, u32 n) { u8 *p = d; while (n--) *p++ = (u8)c; return d; }
void *memset(void *d, int c, unsigned n) { return p_memset(d, c, n); }
void *memcpy(void *d, const void *s, unsigned n) { u8 *a = d; const u8 *b = s; while (n--) *a++ = *b++; return d; }
void p_code_patch(u32 addr, const u8 *b, u32 n) { for (u32 i = 0; i < n; i++) ((volatile u8 *)addr)[i] = b[i]; }
u32 p_call(u32 f, u32 a, u32 b, u32 c, u32 d) { (void)f; (void)a; (void)b; (void)c; (void)d; return 0; }
#ifndef OVERLAY                /* test/overlay brings the real ones */
int p_recording(void) { return 0; }
int feat_guide_lines(int x0, int y0, int x1, int y1, int *a, int *b) { (void)x0; (void)y0; (void)x1; (void)y1; (void)a; (void)b; return 0; }
u32 feat_guide_colour(void) { return 0; }
int batt_mode; int batt_tag(char *b) { (void)b; return 0; } void feat_draw_batt(int w, int h, const char *b, int pct) { (void)w; (void)h; (void)b; (void)pct; }
#endif
/* the chip as one flat colour: green = ready, blue = progress, grey = a note or the look */
static u32 *tp; static int tw, th;
void g_target(u32 *px, int x, int y, int w, int h, int s) { (void)x; (void)y; (void)s; tp = px; tw = w; th = h; }
void g_noclip(void) {}
void g_to_osd(u32 *px, int w, int h, int s) { (void)px; (void)w; (void)h; (void)s; }
void feat_draw_chip(int w, int h, const char *b, int kind) { (void)b; u32 c = (kind & 0xff) == 6 ? 0x00ff0000u | (u32)(kind >> 8 & 0xff) : (kind & 0xff) == 5 ? 0x0000ff80u : 0x80808080u; if (kind >> 8 == 0 && (kind & 0xff) == 6) c = 0; for (int i = 0; i < w * h; i++) tp[i] = c; }
#include "chip.inc"
int feat_chip_text(char *b) { int k, a; b[0] = 0; if (feat_boot_chip(&k, &a)) { b[0] = 'r'; b[1] = (char)('0' + a / 16); b[2] = 0; return k == 5 ? 5 : 6 | a << 8; } if (test_note) { b[0] = 'n'; b[1] = 0; return 1; } return 0; }
void ovl_tick(u32 now);
void test_init(int splash) { cfg.splash = splash; }
void test_led(int s) { boot_led(s); }
void test_progress(int s) { boot_progress(s); }
void test_tick(void) { ovl_tick(test_now); }
int test_pending(void) { return feat_boot_chip_pending(); }
void test_menu(void) { chip_menu_open(1); }
void test_recheck(void) { hud_recheck(); }
int test_installed(void) { return hud_installed(); }
extern unsigned char __bss_start[], __bss_end[];
void __attribute__((section(".text.entry"))) test_entry(void) { for (unsigned char *p = __bss_start; p < __bss_end; p++) *p = 0; }
