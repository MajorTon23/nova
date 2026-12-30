/* host/test_night.c -- Night mode from a NOVA Fn button and from the menu, with the real g9_night.c on simulated camera memory.
 * Run: sh host/test_night.sh */
#include "night_real.inc"
#include "g9menu_nostub.inc"
#include <stdio.h>
#include <string.h>
void pages_init(void); void feat_init(void);
static int fails, checks; static void ck(int ok, const char *m) { checks++; if (!ok && fails++ < 30) printf("FAIL %s\n", m); }
static u32 tabw(int i, int out) { return p_peek32(MTX_TABLE + i * 8 + out * 4); }
static int red(int out) { return tabw(0, out) == 1 && tabw(3, out) && tabw(11, out) == 1 && !tabw(14, out) && tabw(22, out) == 1 && !tabw(25, out); }
static int stock(int out) { for (int i = 0; i < 33; i++) if (tabw(i, out) != (u32)(i % 11 ? 0x100 + i : 0)) return 0; return 1; }
static void press(void) { static u32 now = 5000; g9p_fn_key(0, 1); fn_run(0); g9p_fn_key(0, 0); g9p_tick(now += 200, 0); }   /* fn_run: what the queued UI job does */
int main(void)
{
    feat_init(); pages_init(); booted = 1; cfg.g9_boot = 0;
    for (int o = 0; o < 2; o++) for (int i = 0; i < 33; i++) p_poke32(MTX_TABLE + i * 8 + o * 4, i % 11 ? 0x100 + i : 0);
    p_poke32(HW_SAT, 0x40); p_poke32(ACT_OUT, 0);
    /* another firmware: refused, nothing written, the settings stay off */
    cfg.g9_fna_btn = 4; cfg.g9_fna_fn = 2; press(); ck(stock(0) && stock(1), "refused: nothing written"); ck(!cfg.g9_night_lcd && !cfg.g9_night_evf, "refused: off"); night_init = 1;
    for (unsigned i = 0; i < sizeof checks_fw / sizeof checks_fw[0]; i++) p_poke32(checks_fw[i].addr, checks_fw[i].val);
    ck(g9_night_toggle() < 0, "the module alone refuses until it was initialised: what the Fn button ran into");
    for (int n = 0; n < 3; n++) {
        press(); ck(red(0) && red(1), "Fn: monitor and viewfinder red, the menu never used"); ck(cfg.g9_night_lcd && cfg.g9_night_evf && !strcmp(g9p_inf_night(0), "On"), "the menu shows On"); ck(p_peek16(HW_SAT) == 0, "brightness to red");
        press(); ck(stock(0) && stock(1), "Fn again: stock table back"); ck(!cfg.g9_night_lcd && !cfg.g9_night_evf && !strcmp(g9p_inf_night(0), "Off"), "the menu shows Off"); ck(p_peek16(HW_SAT) == 0x40, "colour back"); }
    press(); cfg.g9_night_lcd = cfg.g9_night_evf = 0; night_apply(); ck(stock(0) && stock(1) && !g9_night_active(), "on by Fn, off by the menu");
    cfg.g9_night_lcd = 1; night_apply(); ck(red(0) && stock(1), "menu: monitor only");
    press(); ck(stock(0) && stock(1) && !cfg.g9_night_lcd, "on by the menu, off by Fn");
    press(); ck(red(0) && stock(1) && !cfg.g9_night_evf, "Fn brings back the monitor only");
    g9p_remove_all(); ck(stock(0) && stock(1), "remove all");
    printf("test_night: %d checks, %d failed\n", checks, fails); return fails != 0;
}
