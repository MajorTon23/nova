/* host/test_sav.c -- NOVA.SAV on the PC: the real settings code (feat.c) and the real container writer (p_file_update, cut
 * out of fw.c by test_sav.sh) on a card in memory, with power cuts after every possible byte. Run: sh host/test_sav.sh */
#include "../src/feat.c"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <setjmp.h>
/* ---- the card ---- */
typedef struct { char name[24]; unsigned char d[20000]; int len, used; } mfile;
static mfile card[8]; static long budget = -1; static jmp_buf cut; static int fail_open, writes, max_step = 700, trunc_n;
static mfile *mf(const char *p, int mk) { for (int i = 0; i < 8; i++) if (card[i].used && !strcmp(card[i].name, p)) return &card[i];
    if (mk) for (int i = 0; i < 8; i++) if (!card[i].used) { memset(&card[i], 0, sizeof card[i]); card[i].used = 1; strcpy(card[i].name, p); return &card[i]; } return 0; }
typedef struct { mfile *f; int pos; } fs_file;
static struct { u32 heartbeat; } S; static void disp_alive(void) {}
static int fs_open(fs_file *f, const char *p, int mode, int acc) { (void)acc; if (fail_open > 0) { fail_open--; return -1; } f->f = mf(p, mode == 1); f->pos = 0; if (!f->f) return -1; if (mode == 1) { f->f->len = 0; trunc_n++; } return 0; }
static int fs_write(fs_file *f, const void *s, u32 n) { if ((int)n > max_step) n = (u32)max_step;            /* comes back short, as on the camera */
    for (u32 i = 0; i < n; i++) { if (budget == 0) longjmp(cut, 1); if (budget > 0) budget--; f->f->d[f->pos++] = ((const u8 *)s)[i]; if (f->pos > f->f->len) f->f->len = f->pos; } writes++; return (int)n; }
static int fs_close(fs_file *f) { (void)f; return 0; }
static long long t_seek(fs_file *f, int u, long long off, int wh) { (void)u; f->pos = wh == 2 ? f->f->len + (int)off : (int)off; return f->pos; }
int nova_fs_ok(void);
static u32 fs_done_t; static u32 sys_ticks(void) { return 1; }
#include "test_sav_fw.inc"
static fs_file st; static int st_on;
int p_fopen(const char *p) { st_on = !fs_open(&st, p, 2, 0); return st_on ? 0 : -1; } void p_fclose(void) { st_on = 0; }
int p_fread(void *d, u32 n) { if (!st_on) return -1; int k = st.f->len - st.pos; if (k <= 0) return -1; if (k > (int)n) k = (int)n; memcpy(d, st.f->d + st.pos, (size_t)k); st.pos += k; return k; }
int p_fseek(u32 o) { st.pos = (int)o; return 0; } int p_fsize(void) { return st.f->len; }
int p_file_read(const char *p, void *d, u32 m) { mfile *f = mf(p, 0); if (!f) return -1; int k = f->len < (int)m ? f->len : (int)m; memcpy(d, f->d, (size_t)k); return k; }
int p_file_write(const char *p, const void *s, u32 l) { (void)p; (void)s; return (int)l; } int p_file_write_all(const char *p, const void *s, u32 l) { (void)p; (void)s; return (int)l; }
static int removed; int p_file_remove(const char *p) { (void)p; removed++; return 0; }
static int rec; int p_recording(void) { return rec; } static u32 tick = 1000; u32 p_ticks(void) { return tick; } u32 nova_raw_keys(void) { return 0; }
/* ---- helpers ---- */
static int fails, checks; static void ck(int ok, const char *m) { checks++; if (!ok) { fails++; printf("FAIL %s\n", m); } }
static void put(const char *p, const char *s) { mfile *f = mf(p, 1); f->len = (int)strlen(s); memcpy(f->d, s, (size_t)f->len); }
static void wipe(void) { memset(card, 0, sizeof card); budget = -1; fail_open = 0; }
static void feat_first_tick(void);
static void boot_only(void) { as_init = as_force = 0; as_seen = as_written = as_change_t = as_check_t = as_key_t = as_any_t = as_fail_t = 0; memset((void *)cfg_stats, 0, sizeof cfg_stats); feat_defaults(); s9_cfg_defaults(); feat_load(); }
static void boot(void) { boot_only(); feat_first_tick(); }
/* a start as in fw.c: load, then the first tick takes the state as "saved"; changes by the user come after that */
static void feat_first_tick(void) { tick += 6000; feat_autosave_tick(tick, 0); }
static void run(int secs, int open) { for (int i = 0; i < secs * 4; i++) { tick += 250; feat_autosave_tick(tick, open); } }
#define SAV "a:\\NOVA.SAV"
#define CFG "a:\\NOVA.CFG"
/* 12 s: an idle camera looks for changes every 5 s, then waits 2 s for them to settle */
int main(int argc, char **argv)
{
    static char user[8000]; int un = 0; static mfile snap[8];
    if (argc > 1) { FILE *f = fopen(argv[1], "rb"); if (f) { un = (int)fread(user, 1, sizeof user - 1, f); fclose(f); } }
    if (!un) { strcpy(user, "# NOVA settings v2: x\nlook=5\ngrain=3\nguides=4\nopen_combo=2\nopen_gate=1\nfuture_key=7\nfavfilm=000004100A000000020100000000000000000000000000000000000000000000\nrecent=67,74\nend\n"); un = (int)strlen(user); }
    p_poke32(0x01d6dbd4, 1);
    /* 1. first start: the old file is read, copied unchanged and left in place */
    wipe(); put(CFG, user); boot_only();
    config c0 = cfg; ck(cfg_load_result == 3 && cfg_load_note == 0, "migration: NOVA.CFG loaded, no warning"); ck(!mf(SAV, 0), "nothing written while loading");
    cfg.open_gate = 0; /* could not be applied at this start */ rec = 1; run(20, 0); ck(!mf(SAV, 0), "not while recording"); rec = 0; run(20, 1); ck(!mf(SAV, 0), "not while a menu is open");
    run(20, 0); mfile *s = mf(SAV, 0); ck(s && s->len == 12288, "NOVA.SAV created, 12288 bytes");
    ck(s && !memcmp(s->d, s->d + 6144, 6144) && !memcmp(s->d + SAV_HDR, user, (size_t)un) && !s->d[SAV_HDR + un], "both records hold the old text byte for byte");
    ck(mf(CFG, 0)->len == un && !memcmp(mf(CFG, 0)->d, user, (size_t)un) && !removed, "NOVA.CFG untouched");
    int w = writes; run(60, 0); ck(w == writes, "no further write");
    boot(); ck(cfg_load_result == 1 && !cfg_load_note && !memcmp(&cfg, &c0, sizeof cfg), "second start: every setting as in NOVA.CFG");
    /* 2. saves alternate, in place, never truncating */
    trunc_n = 0; for (int i = 1; i <= 6; i++) { cfg.guides = i; run(12, 0); ck(sav_cur == (i & 1) && sav_gen == (u32)i + 1, "alternates"); ck(s->len == 12288, "size fixed"); }
    ck(!trunc_n && cfg_stats[0] == 6 && !cfg_stats[1], "6 saves, 0 failures, never truncated"); boot(); ck(cfg.guides == 6, "newest wins");
    /* 3. power cut after every byte of a save */
    memcpy(snap, card, sizeof card);
    for (int n = 0; n <= 6144; n++) { memcpy(card, snap, sizeof card); budget = -1; boot(); cfg.guides = 3; budget = n; volatile int done = 0;
        if (!setjmp(cut)) { run(12, 0); done = 1; } budget = -1; boot();
        int ok = (cfg.guides == 6 || cfg.guides == 3) && cfg_load_result > 0; if (done) ok = ok && cfg.guides == 3; cfg.guides = 7; run(12, 0); boot(); ok = ok && cfg.guides == 7 && !cfg_load_note;
        if (!ok) { printf("cut at %d: guides %d result %d note %d\n", n, cfg.guides, cfg_load_result, cfg_load_note); } ck(ok, "power cut during a save: old or new settings, next save heals"); }
    /* 4. power cut after every byte of the first creation */
    for (int n = 0; n <= 12288; n += 7) { wipe(); put(CFG, user); boot(); budget = n; if (!setjmp(cut)) run(20, 0); budget = -1; boot();
        int ok = !memcmp(&cfg, &c0, sizeof cfg) && cfg_load_result > 0; run(20, 0); boot(); ok = ok && !memcmp(&cfg, &c0, sizeof cfg) && cfg_load_result > 0 && cfg_load_result < 3; ck(ok, "power cut during the migration: nothing lost, next start finishes it"); }
    /* 5. one flipped bit anywhere in the newer record */
    memcpy(card, snap, sizeof card); boot(); int cur = sav_cur;
    for (int i = 0; i < 6144; i++) { memcpy(card, snap, sizeof card); mfile *f = mf(SAV, 0); int in = i < SAV_HDR + (int)strlen((char *)f->d + cur * 6144 + SAV_HDR); f->d[cur * 6144 + i] ^= 0x10; boot();   /* the length before the damage */
        if (in || cfg_load_note) ck(cfg.guides == 5 && cfg_load_note == 1, "damaged newer record: the other one, with a warning"); else ck(cfg.guides == 6 && !cfg_load_note, "padding does not matter");
        cfg.guides = 2; run(12, 0); boot(); ck(cfg.guides == 2, "and the next save counts"); }
    /* 6. both records damaged: NOVA.CFG, then defaults */
    memcpy(card, snap, sizeof card); s = mf(SAV, 0); s->d[60] ^= 1; s->d[6144 + 60] ^= 1; boot(); ck(cfg_load_result == 3 && cfg_load_note == 2 && !memcmp(&cfg, &c0, sizeof cfg), "both damaged: the old NOVA.CFG, with a warning");
    run(20, 0); boot(); ck(cfg_load_result == 1 || cfg_load_result == 2, "and NOVA.SAV is repaired from it"); ck(!memcmp(&cfg, &c0, sizeof cfg), "with the same settings");
    memcpy(card, snap, sizeof card); s = mf(SAV, 0); s->d[60] ^= 1; s->d[6144 + 60] ^= 1; mf(CFG, 0)->used = 0; boot(); ck(cfg_load_result == -1 && cfg.guides == 0, "nothing usable: defaults, with a warning");
    cfg.guides = 4; run(12, 0); boot(); ck(cfg.guides == 4 && cfg_load_result > 0, "and saving works again");
    /* 7. the card does not answer at start-up although NOVA.SAV is fine: the stale NOVA.CFG must not replace it */
    memcpy(card, snap, sizeof card); fail_open = 3; boot(); ck(cfg_load_result == 3, "falls back"); run(20, 0); boot(); ck(cfg.guides == 6, "NOVA.SAV kept");
    memcpy(card, snap, sizeof card); fail_open = 2; boot(); ck(cfg.guides == 6 && !cfg_load_note, "two failed opens are retried");
    memcpy(card, snap, sizeof card); fail_open = 3; boot(); cfg.guides = 1; run(20, 0); boot(); ck(cfg.guides == 1, "a change made then is the newest");
    /* 8. fresh card, reset, truncated file */
    wipe(); boot(); ck(cfg_load_result == 0, "no file: defaults, no warning"); run(20, 0); ck(!mf(SAV, 0), "nothing changed: nothing written"); cfg.guides = 3; run(12, 0); boot(); ck(cfg.guides == 3, "first save");
    memcpy(card, snap, sizeof card); boot(); { feat_defaults(); s9_cfg_defaults(); cfg_reset_save(); } run(12, 1); boot(); ck(cfg.guides == 6, "reset waits for the menu to close"); { feat_defaults(); s9_cfg_defaults(); cfg_reset_save(); } run(12, 0); boot(); ck(cfg.guides == 0 && cfg.look == 0 && cfg_load_result > 0, "reset saved"); 
    wipe(); put(CFG, user); boot(); { feat_defaults(); s9_cfg_defaults(); cfg_reset_save(); } run(20, 0); boot(); ck(cfg.look == 0 && cfg.guides == 0, "reset before the migration: the old file does not come back");
    memcpy(card, snap, sizeof card); mf(SAV, 0)->len = 9000; boot(); ck(cfg_load_result == 3 && cfg_load_note == 2, "cut file: NOVA.CFG"); run(20, 0); ck(mf(SAV, 0)->len == 12288, "created again");
    wipe(); { char t[400]; snprintf(t, sizeof t, "%.*s", 60, user); put(CFG, t); put("a:\\NOVA.NEW", user); } boot(); ck(cfg_load_result == 4, "NOVA.CFG cut, NOVA.NEW used"); run(20, 0); boot(); ck(cfg_load_result == 1 && !memcmp(&cfg, &c0, sizeof cfg), "and migrated");
    /* 9. a card that refuses writes: one try every 30 s, "Save now" at once; the restore job's undo copy is left alone */
    wipe(); boot(); cfg.guides = 2; fail_open = 1 << 30; run(12, 0); u32 f0 = cfg_stats[1]; ck(f0 == 1, "first try fails"); run(20, 0); ck(cfg_stats[1] == f0, "not again within 30 s"); run(14, 0); ck(cfg_stats[1] == f0 + 1, "then once more"); feat_save(); run(2, 0); ck(cfg_stats[1] == f0 + 2, "Save now tries at once"); fail_open = 0; run(20, 0); ck(!cfg_stats[0], "still waiting"); run(20, 0); ck(cfg_stats[0] == 1, "saved once the card takes it"); boot(); ck(cfg.guides == 2, "and read back"); cfg.guides = 3; run(12, 0); cfg.guides = 4; run(12, 0); ck(cfg_stats[0] == 2, "no waiting after a success");
    { extern int g9cs_restore_ticket, sim_ui_busy; g9cs_restore_ticket = 5; sim_ui_busy = 1; memset(nova_scratch, 0x77, sizeof nova_scratch); cfg.guides = 5; run(20, 0); int same = 1; for (int i = 0; i < NOVA_SCRATCH; i++) same &= nova_scratch[i] == 0x77; ck(same && g9cs_restore_ticket == 5, "waits for the restore job"); sim_ui_busy = 0; run(12, 0); ck(!g9cs_restore_ticket && cfg_stats[0] == 3, "then saves"); }
    /* 10. the time of the last save: shown, read back, not part of what is compared; a clock that is not set; records of older builds */
    { extern u32 sim_rtc; wipe(); boot(); ck(!strcmp(feat_cfg_state(), "Up to date"), "no file: no time"); cfg.guides = 2; run(12, 0); ck(!strcmp(feat_cfg_state(), "Saved  2026-12-28 09:41"), feat_cfg_state()); sim_rtc += 1u << 11; w = writes; run(60, 0); ck(w == writes, "the clock alone does not cause a save");
      boot(); ck(cfg_load_result > 0 && !strcmp(feat_cfg_state(), "Up to date  2026-12-28 09:41"), feat_cfg_state()); sim_rtc = 0; cfg.guides = 3; run(12, 0); ck(!strcmp(feat_cfg_state(), "Saved"), "clock not set: no time"); boot(); ck(cfg.guides == 3 && !strcmp(feat_cfg_state(), "Up to date"), "older record: no time");
      memset(mf(SAV, 0)->d + 6140, 0xff, 4); memset(mf(SAV, 0)->d + 12284, 0xff, 4); boot(); ck(cfg.guides == 3 && !strcmp(feat_cfg_state(), "Up to date"), "nonsense in the time does no harm"); }
    /* battery tag: off by default and in files from before it, kept once set, a bad value is Off */
    wipe(); boot(); ck(batt_mode == 0, "battery tag: off by default"); batt_mode = 2; run(12, 0); boot(); ck(batt_mode == 2, "battery tag: kept"); batt_mode = 0; run(12, 0); boot(); ck(batt_mode == 0, "battery tag: off again is kept");
    wipe(); batt_mode = 1; put("a:\\NOVA.CFG", "# NOVA settings\nhud=1\nend\n"); boot(); ck(batt_mode == 0, "battery tag: an older file has no such line"); wipe(); put("a:\\NOVA.CFG", "# NOVA settings\nbatt_tag=7\nend\n"); boot(); ck(batt_mode == 0, "battery tag: out of range is Off");
    printf("test_sav: %d checks, %d failed\n", checks, fails); return fails != 0;
}
