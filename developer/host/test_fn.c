/* host/test_fn.c -- NOVA Fn (g9menu.c): which button runs what. Fn1-Fn4 held never touch the camera's Fn table; touch Fn and
 * "Short press" write the table's RAM copy and give it back. Run: sh host/test_fn.sh */
#include "../src/g9menu.c"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
void pages_init(void); void feat_init(void); extern int sim_fnq[2], sim_recipe_req;
static int fails, checks; static void ck(int ok, const char *m) { checks++; if (!ok && fails++ < 30) printf("FAIL %s\n", m); }
static void table(void) { for (int i = 0; i < 9; i++) p_poke8(FN_MIRROR + i, (u8)(0x10 + i)); }
static int clean(void) { for (int i = 0; i < 9; i++) if (p_peek8(FN_MIRROR + i) != 0x10 + i) return 0; return 1; }
static void set(int a, int fa, int b, int fb) { cfg.g9_fna_btn = a; cfg.g9_fna_fn = fa; cfg.g9_fnb_btn = b; cfg.g9_fnb_fn = fb; fn_apply(); }
int main(void)
{
    static const u32 KEY[5] = { 0, K_FN1, K_FN2, K_FN3, K_FN4 };
    feat_init(); pages_init(); table(); cfg.open_combo = 0; cfg.open_film = cfg.open_lut = 0; ck(cfg.g9_fn_press == 0, "Hold is the default");
    for (int a = 0; a <= 9; a++) for (int b = 0; b <= 9; b++) for (int fa = 0; fa < 2; fa++) for (int press = 0; press < 2; press++) {
        cfg.g9_fn_press = press; set(a, fa * 30, b, 3); int ha = !press && a >= 1 && a <= 4 && fa, hb = !press && b >= 1 && b <= 4;
        ck(g9p_fn_keys[0] == (ha ? KEY[a] : 0), "key A"); ck(g9p_fn_keys[1] == (hb && !(ha && a == b) ? KEY[b] : 0), "key B");
        for (int i = 0; i < 9; i++) { int m = p_peek8(FN_MIRROR + i), wa = !ha && fa && a == i + 1, wb = !hb && b == i + 1 && !(wa); ck(m == (wa ? 0x63 : wb ? 0x64 : 0x10 + i), "Fn table"); }
        g9p_tick(1000, 0); set(0, 30, 0, 3); ck(clean() && !g9p_fn_keys[0] && !g9p_fn_keys[1] && !fn_on_any, "Off gives everything back"); }
    cfg.g9_fn_press = 0;
    for (int n = 0; n < 3; n++) for (int f = 0; f < 4; f++) for (int l = 0; l < 4; l++) { cfg.open_combo = n; cfg.open_film = f; cfg.open_lut = l; set(1, 30, 3, 30);
        ck(!!g9p_fn_keys[0] == !(n == 2 || f == 3 || l == 3), "Fn1 is refused when it opens NOVA, Film or LUT"); ck(g9p_fn_keys[1] == K_FN3, "Fn3 is always free"); }
    cfg.open_combo = 0; cfg.open_film = cfg.open_lut = 0;
    set(3, 30, 4, 1); sim_recipe_req = 0; g9p_fn_key(0, 1); ck(sim_recipe_req == 1, "Recipe picker asked for"); g9p_fn_key(0, 0); ck(sim_recipe_req == 1, "its release does nothing");
    sim_fnq[0] = 0; cfg.g9_af_hold = 0; g9p_fn_key(1, 0); ck(!sim_fnq[0], "AF scope, toggle: the release does nothing"); cfg.g9_af_hold = 1; g9p_fn_key(1, 0); ck(sim_fnq[0] == G9FN_AF_SCOPE && !sim_fnq[1], "AF scope, hold: the release closes it");
    ck(!strcmp(g9p_inf_fn(0), "Fn3, Fn4"), g9p_inf_fn(0)); g9p_remove_all(); ck(clean() && !g9p_fn_keys[0] && !g9p_fn_keys[1], "remove all"); ck(!strcmp(g9p_inf_fn(0), "Not applied"), "Not applied");
    printf("test_fn: %d checks, %d failed\n", checks, fails); return fails != 0;
}
