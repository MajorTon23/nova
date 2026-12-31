/* host/test_boot.c -- the start marker NOVA.RUN (fw.c boot_*), every sequence of good and cut starts. Run: sh host/test_boot.sh */
#include <stdio.h>
#include <string.h>
typedef unsigned int u32; typedef unsigned char u8;
static struct { u32 t_entry, t_task, t_lv, t_running; } nova_boot = {4294967295u, 4294967295u, 4294967295u, 4294967295u}; static int nova_unhooked = 2147483647; static u32 nova_off_prev = 0x13;
#define OFF_CUT 0x20u
static const char RUN_PATH[] = "a:\\NOVA.RUN"; static char f[256]; static int fl, closed, shortw;
static int p_file_read(const char *p, void *d, u32 m) { (void)p; int k = fl < (int)m ? fl : (int)m; if (!fl) return -1; memcpy(d, f, (size_t)k); return k; }
static int p_file_write(const char *p, const void *s, u32 n) { (void)p; if (closed) return -1; if (shortw && n > 3) n = 3; memcpy(f, s, n); fl = (int)n; return (int)n; }
#include "boot.inc"
static int fails, checks; static void ck(int ok, const char *m) { checks++; if (!ok) { fails++; printf("FAIL %s\n", m); } }
static void put(const char *s) { fl = (int)strlen(s); memcpy(f, s, (size_t)fl); }
/* one power-on: 1 = NOVA came up; good = it stays on long enough for "ready" */
static int on(int good) { int b = boot_marker(), up = boot_begin(b); if (up && good) ck(boot_mark_ready(b), "ready written"); return up; }
static int old_marker(void) { char b[16]; int n = p_file_read(RUN_PATH, b, 15); if (n < 7) return 0; if (!memcmp(b, "skip", 4)) return 2; return n >= 8 && !memcmp(b, "starting", 8); }   /* builds up to .12 */
int main(void)
{
    ck(on(1) && on(1), "no file, then ready"); ck(!strncmp(f, "ready\nentry=4294967295 ", 23) && fl < 128 && f[fl - 1] == '\n', "ready line, largest numbers");
    on(0); ck(on(1), "switched off once after a few seconds: the next start has NOVA (it was skipped before)"); ck(on(0) && on(1) && on(0) && on(1), "every other start cut: never skipped");
    on(0); on(0); ck(!on(1), "two in a row: one start without NOVA"); ck(on(1), "then NOVA again");
    for (int seq = 0; seq < 4096; seq++) { fl = 0; int bad = 0; for (int i = 0; i < 12; i++) { int good = seq >> i & 1, up = on(good); ck(up == (bad < 2), "skipped exactly after two unfinished starts"); if (!up) bad = 0; else bad = good ? 0 : bad + 1; } }
    put("starting\n"); ck(boot_marker() == BM_ONE, "file of an older build: starting"); put("skipped\n"); ck(boot_marker() == BM_SKIPPED, "skipped"); put("ready\n"); ck(boot_marker() == BM_CLEAN, "ready");
    put("starting twice\n"); ck(old_marker() == 1, "older builds read the new marks as before"); boot_mark_ready(0); ck(old_marker() == 0, "and ready");
    closed = 1; ck(!boot_mark_ready(0), "card busy: reported, tried again"); closed = 0; shortw = 1; ck(!boot_mark_ready(0), "cut write: reported"); shortw = 0;
    put("starting\n"); closed = 1; ck(!on(0), "one unfinished start and a card that takes no mark: NOVA stays out"); put("ready\n"); ck(on(0), "a good start before: NOVA comes up"); closed = 0;
    fl = 0; for (int i = 0; i < 20; i++) { ck(on(0), "cut by the power switch every time: NOVA always comes up"); nova_off_prev = 0x23; }
    nova_off_prev = 0; ck(on(0) && !on(1), "after that two real failures still skip one start"); nova_off_prev = 0x23; ck(boot_marker() == BM_SKIPPED, "skipped stays skipped"); nova_off_prev = 0;
    for (int n = 0; n < 24; n++) { memset(f, 0xff, sizeof f); fl = n; ck(boot_marker() == BM_CLEAN, "garbage"); }
    printf("test_boot: %d checks, %d failed\n", checks, fails); return fails != 0;
}
