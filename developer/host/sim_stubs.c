/* sim_stubs.c -- HOST/PC-SIMULATOR ONLY (built with -DCUBE_HOST). Not part of any camera build.
 *
 * The PC simulator compiles only NOVA's UI/render/colour subset and stands in for the camera side.
 * The Elaina base references a few camera/hardware functions that the simulator does not compile
 * (they are defined under #ifndef CUBE_HOST or in files the sim omits). These benign stubs let the
 * harness link on x86. No camera behaviour is affected: none of this is in the ARM build.
 */
typedef unsigned int u32;

/* --- camera/hardware functions referenced by the compiled UI subset --- */
int  c24_fix_extra(void)        { return 0; }
int  cn_bits_blob(const void *p){ (void)p; return 0; }   /* weak in src; host no-op */
u32  g9cs_file_crc(int slot)    { (void)slot; return 0; }
int  g9cs_payload_crc(int w, u32 *crc) { (void)w; if (crc) *crc = 0; return 0; }
int  g9cs_restore(int slot, int w)     { (void)slot; (void)w; return 0; }
int  g9g_hook_cfg(u32 flags)    { (void)flags; return 0; }
int  livend_busy(void)          { return 0; }
void nova_card_events(void)     { }
int  nova_fs_ok(void)           { return 1; }             /* pretend the card FS is ready */
void og_disp_height_tramp(void) { }
void lens_tramp(void)           { }   /* Snap Focus lens-hook trampoline (asm on camera) */
int  p_file_write_all(const char *path, const void *src, u32 len) { (void)path; (void)src; (void)len; return 0; }

int  p_file_update(const char *path, const void *rec, u32 rl, u32 off, u32 total) { (void)path; (void)rec; (void)rl; (void)off; (void)total; return -1; }

/* --- data symbol updated by the NOVA task on the camera --- */
volatile u32 nova_rtc_ymd = 20261227u;
#include "../src/g9_rating.h"
void g9_meta_tick(u32 now, int open, int on, u32 card, int keys) { (void)now; (void)open; (void)on; (void)card; (void)keys; }
int pb_hq_set(int on) { (void)on; return 0; }
const char *shutsnd_text(void) { return "Camera sound"; }
int g9cs_restore_ticket, sim_ui_busy; int ui_wait(int t, u32 ms, u32 *ret, void (*sl)(u32)) { (void)t; (void)ms; (void)ret; (void)sl; return sim_ui_busy ? -1 : 0; }
u32 sim_rtc = (26u << 25) | (12u << 21) | (28u << 16) | (9u << 11) | (41u << 5); u32 p_rtc_stamp(void) { return sim_rtc; }
