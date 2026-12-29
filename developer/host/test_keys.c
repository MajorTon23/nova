/* host/test_keys.c -- key_after() of fw.c on the PC (cut out by test_keys.sh): the three "Open ... with" shortcuts.
 * KEYS_OLD: also the version before them; with Film / LUT off both must do exactly the same for any key sequence. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef unsigned int u32; typedef unsigned char u8; typedef unsigned short u16; typedef short i16;
enum { K_HALF = 1, K_FULL = 2, K_UP = 0x10, K_DOWN = 0x20, K_LEFT = 0x40, K_RIGHT = 0x80, K_DISP = 0x800, K_MENU = 0x1000, K_FN1 = 0x80000, K_FN2 = 0x80000000, K_FN4 = 0x4000, K_FN3 = 0x20000 };
enum { NB_RUNNING = 4, NB_SKIPPED = 8 };
static struct { int open_combo, open_film, open_lut; } cfg; static struct { int stage; } nova_boot = { NB_RUNNING };
static int s9_enabled, app = 1, native; static u32 g9_fn_hold_mask;
static int st_ui_app(void) { return app; } static int s9_native_active(void) { return native; } static int menu_compact(void) { return 0; }
static void g9_fnx_key_filter(u32 *k, u32 m) { (void)k; (void)m; } static void snap_key_filter(u32 *k) { (void)k; } static void disp_task_dead(void) {} static void hud_suspend(int a) { (void)a; }
static u32 g9p_fn_keys[2]; static int fnp[2], fnr[2]; static void (*fn_req)(void); static void g9p_fn_key(int k, int p) { if (p) { fnp[k]++; if (fn_req) fn_req(); } else fnr[k]++; }
typedef struct { u32 scans, raw_keys, keys_seen, heartbeat, open; } st;
#define S S_new
#include "keys_new.inc"
#undef S
static int g_open; static u32 shown; static int menu_is_open(void) { return g_open; } static void menu_close(void) { g_open = 0; shown = 0; }
static void show(u32 w) { g_open = 1; shown = w; } static void menu_open_key(int c) { show(c ? 2 : 1); } static void menu_open_at(int l) { show(l ? 4 : 3); } static int menu_recipe_open(void) { show(5); return 1; }
static void menu_touch(int x, int y, int d) { (void)x; (void)y; (void)d; } static void menu_key(u32 k, u32 r) { (void)k; (void)r; } static void menu_open(void) { show(1); } static void p_psave_poke(u32 t) { (void)t; } static int s9_native_poll(u32 t) { (void)t; return 0; }
#define S S_new
#include "req.inc"
static void task(void) { u32 now = 0; int dirty = 0;
#include "loop.inc"
}
#undef S
static int fails, checks; static void ck(int ok, const char *m) { checks++; if (!ok) { fails++; printf("FAIL %s\n", m); } }
static u32 ks[16]; static u32 scan(u32 k) { memset(ks, 0, sizeof ks); ks[0] = ks[1] = k; S_new.heartbeat = 0; new_key_after(ks); return ks[0]; }
static u32 seen; static u32 hold(u32 k, int n) { seen = 0; for (int i = 0; i < n; i++) seen |= scan(k); return seen; }
static u32 pop(void) { return new_q_tail == new_q_head ? 0 : new_q_keys[new_q_tail++ % 32]; }
static void idle(void) { S_new.open = 0; while (pop()) {} hold(0, 30); }
#ifdef KEYS_OLD
#define S S_old
#include "keys_old.inc"
#undef S
#endif
int main(void)
{
    static const u32 KEY[4] = { 0, K_MENU, K_DISP, K_FN1 };
    for (int n = 0; n < 3; n++) for (int f = 0; f < 4; f++) for (int l = 0; l < 4; l++) {
        if (f == n + 1 || l == n + 1 || (f && f == l)) continue;
        cfg.open_combo = n; cfg.open_film = f; cfg.open_lut = l; idle();
        for (int k = 1; k < 4; k++) { u32 want = k == n + 1 ? 0x80000000u : k == f ? 0x80000002u : k == l ? 0x80000003u : 0;
            u32 cam = hold(KEY[k], 80); u32 got = pop(); ck(got == want && !pop(), "a held key opens its screen, once"); ck(want ? !cam : cam == KEY[k], "the camera sees only a key without a shortcut"); ck(!!S_new.open == !!want, "open"); idle();
            cam = hold(KEY[k], 20); u32 after = hold(0, 20); ck(want ? !cam && after == KEY[k] : cam == KEY[k] && !after, "a short press reaches the camera"); ck(!pop() && !S_new.open, "and opens nothing"); idle(); }
        if (f && l) {   /* two keys: released early, the first must not go on counting with the second */
            hold(KEY[f], 30); hold(KEY[f] | KEY[l], 5); hold(KEY[l], 40); ck(!S_new.open && !pop(), "30 scans of one + 40 of the other open nothing"); hold(KEY[l], 30); ck(pop() == 0x80000003u, "the second key counts for itself"); idle();
            hold(KEY[f], 10); hold(KEY[f] | KEY[l], 60); ck(pop() == 0x80000002u && !pop(), "both held: the one pressed first"); idle(); }
    }
    s9_enabled = 1; cfg.open_combo = 0; cfg.open_film = 3; cfg.open_lut = 0; idle();
    hold(K_MENU, 80); ck(pop() == 0x80000001u, "S9 style: held MENU = NOVA's own menu"); idle(); hold(K_MENU, 10); hold(0, 2); ck(pop() == 0x80000000u, "S9 style: short MENU = S9 menu"); idle(); hold(K_FN1, 80); ck(pop() == 0x80000002u, "S9 style: film shelf"); idle();
    cfg.open_combo = 2; cfg.open_film = 1; idle(); hold(K_MENU, 80); ck(pop() == 0x80000002u, "S9 style, film on MENU: held"); idle(); hold(K_MENU, 10); hold(0, 2); ck(pop() == 0x80000000u, "S9 style, film on MENU: short = S9 menu"); idle();
    /* NOVA Fn A / B on a held button: runs once, the camera gets only short presses; NOVA does not open */
    s9_enabled = 0; cfg.open_combo = 0; cfg.open_film = 3; cfg.open_lut = 2; idle();
    static const u32 FK[2] = { K_FN3, K_FN4 };
    for (int sw = 0; sw < 2; sw++) for (int k = 0; k < 2; k++) { g9p_fn_keys[0] = FK[sw]; g9p_fn_keys[1] = FK[!sw]; u32 key = g9p_fn_keys[k]; memset(fnp, 0, sizeof fnp); memset(fnr, 0, sizeof fnr);
        u32 cam = hold(key, 200); ck(!cam && fnp[k] == 1 && !fnp[!k] && !fnr[k], "held: its function once, hidden from the camera"); ck(!pop() && !S_new.open, "NOVA stays closed");
        cam = hold(0, 30); ck(!cam && fnr[k] == 1 && !fnr[!k], "released: told once, nothing replayed");
        cam = hold(key, 20); u32 after = hold(0, 20); ck(!cam && after == key && fnp[k] == 1 && fnr[k] == 1, "a short press is the camera's own"); ck(!hold(0, 30), "and only once");
        cam = hold(key | K_HALF, 80); ck(cam == K_HALF && fnp[k] == 2, "the shutter button is not held back"); hold(0, 30);
        app = 2; cam = hold(key, 80); ck(cam == key && fnp[k] == 2, "playback: the button is the camera's"); hold(0, 30); app = 1;
        hold(K_MENU, 80); ck(pop() == 0x80000000u && fnp[k] == 2, "Open NOVA still works"); hold(key, 80); ck(fnp[k] == 2 && pop() == key, "in the menu the button is the menu's"); idle(); }
    g9p_fn_keys[0] = K_FN1; g9p_fn_keys[1] = 0; memset(fnp, 0, sizeof fnp); hold(K_FN1, 80); ck(pop() == 0x80000002u && !fnp[0], "Open Film with goes first"); idle();
    /* the key filter and NOVA's task together: what a held button opens stays open, while it is held and after it is let go */
    { static const struct { u32 key; int fn, want; } T[] = { { K_MENU, 0, 1 }, { K_FN1, 0, 3 }, { K_DISP, 0, 4 }, { K_FN3, 1, 1 }, { K_FN3, 2, 5 }, { K_FN4, 1, 1 }, { K_FN4, 2, 5 } };
      for (int gap = 1; gap <= 8; gap += 7) for (int i = 0; i < 7; i++) { idle(); menu_close(); g9p_fn_keys[0] = K_FN3; g9p_fn_keys[1] = K_FN4; fn_req = T[i].fn == 1 ? nova_request_open : T[i].fn == 2 ? nova_request_recipe : 0;
          int lost = 0, up = 0; u32 cam = 0; for (int n = 0; n < 600; n++) { cam |= scan(n < 200 ? T[i].key : 0); if (n % gap == 0) task(); if (g_open) up = 1; else if (up) lost = 1; }
          ck(up && !lost && shown == T[i].want && S_new.open, "the screen a held button opens stays"); ck(!cam, "and the camera sees nothing of it"); S_new.open = 0; task(); ck(!g_open, "it closes with the menu"); }
      idle(); show(5); task(); ck(!g_open, "a menu without S.open is closed at once: it must be asked for through the queue"); fn_req = 0; menu_close(); idle(); }
    g9p_fn_keys[0] = g9p_fn_keys[1] = 0; ck(hold(K_FN3, 80) == K_FN3, "off: the button is the camera's again"); hold(0, 20);
#ifdef KEYS_OLD
    static const u32 R[8] = { 0, 0, K_MENU, K_DISP, K_FN1, K_HALF, K_UP, K_MENU | K_HALF }; srand(23); long diff = 0; cfg.open_film = cfg.open_lut = 0;
    for (int round = 0; round < 600; round++) { cfg.open_combo = round % 3; s9_enabled = (round / 3) & 1; idle(); memset(&S_old, 0, sizeof S_old); S_old = S_new;
        old_q_head = old_q_tail = new_q_head = new_q_tail = 0; old_prev_raw = new_prev_raw; old_hold_scans = old_replay_scans = old_wait_release = old_combo_fired = old_rep_scans = 0; new_rep_scans = 0;
        for (int i = 0; i < 300; i++) { u32 k = R[rand() & 7]; int n = rand() % 80 + 1; if (rand() % 6 == 0) native ^= 1; if (rand() % 9 == 0) app = rand() % 3; if (rand() % 4 == 0) S_old.open = S_new.open = 0;
            while (n--) { u32 a[16] = {k, k}, b[16] = {k, k}; S_old.heartbeat = S_new.heartbeat = 0; old_key_after(a); new_key_after(b); if (memcmp(a, b, sizeof a) || S_old.open != S_new.open || old_q_head != new_q_head) diff++; old_q_tail = old_q_head; new_q_tail = new_q_head; } }
        native = 0; app = 1; }
    for (int i = 0; i < 32; i++) if (old_q_keys[i] != new_q_keys[i]) diff++;
    ck(!diff, "Film / LUT off: same as before for random keys"); 
#endif
    printf("test_keys: %d checks, %d failed\n", checks, fails); return fails != 0;
}
