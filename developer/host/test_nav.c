/* host/test_nav.c -- the highlight follows the cursor on every list of the menu (all sections, their sub-pages, Fine-tune,
 * every Live LUT level): up from the first row to the last, down again to the first, all the way through both ways, and keys
 * pressed while it is still gliding. A jump of more than 1,860 px used to leave the highlight bouncing out of sight for ever.
 * Run: sh host/test_nav.sh */
#include "../src/menu.c"
#include <stdio.h>
#include <stdlib.h>
void pages_init(void); void feat_init(void);
static u32 tk = 5000; static int fails, checks, lists, longest; static const char *where;
static void ck(int ok, const char *m) { checks++; if (!ok && fails++ < 40) printf("FAIL %s (%d rows, %d px): %s\n", where, L.n, L.y[L.n], m); }
static void run(int ms, int dt) { for (int t = 0; t < ms; t += dt) { tk += dt; menu_tick(tk); } }
static void key(u32 k, int n, int ms, int dt) { while (n--) { menu_key(k, 0); run(ms, dt); } }
static void at(int row, const char *m)
{
    if (row >= 0) ck(L.sel == row, "the wrong row is selected");
    int s = L.scroll.x >> 16;
    ck(L.hl.x == L.y[L.sel] << 16 && L.hlh.x == L.h[L.sel] << 16, m); ck(L.scroll.x == L.scroll_to << 16, "the list came to rest");
    ck(L.y[L.sel] >= s && L.y[L.sel + 1] <= s + LIST_H, "the selected row is on the screen");
}
static void one(const char *name)
{
    where = name; int a = -1, b = -1, n = 0; for (int i = 0; i < L.n; i++) if (list_ok(i)) { if (a < 0) a = i; b = i; n++; }
    if (n < 2) return; lists++; if (L.y[L.n] > longest) longest = L.y[L.n];
    static const int DT[] = { 16, 33, 60 };
    for (int d = 0; d < 3; d++) { int dt = DT[d];
        L.sel = a; list_show(a, 1); run(600, dt);
        for (int rep = 0; rep < 2; rep++) {
            key(K_UP, 1, 1200, dt); at(b, "up from the first row: the highlight is on the last"); key(K_UP, 1, 1200, dt); at(-1, "and goes on up"); key(K_DOWN, 1, 1200, dt); at(b, "back on the last");
            key(K_DOWN, 1, 1200, dt); at(a, "down from the last row: the highlight is on the first"); }
        key(K_DOWN, n, 120, dt); run(1200, dt); at(a, "all the way down and round"); key(K_UP, n, 120, dt); run(1200, dt); at(a, "all the way up and round");
        srand(lists); for (int i = 0; i < 60; i++) key(rand() % 3 ? K_UP : K_DOWN, 1 + rand() % 2, dt, dt); run(1500, dt); at(-1, "after keys during the glide"); }
}
static void subs(int depth)
{
    if (depth > 4) return;
    for (int i = 0; i < nvr; i++) { const item *it = vr[i].it; if (it->type != IT_SUB || !it->sub) continue;
        int s = sp; push(SC_PAGE, -1, it->sub); run(300, 16); one(it->sub->title); subs(depth + 1); while (sp > s) pop(); run(100, 16); }
}
int main(void)
{
    g_init(malloc(SCR_W * SCR_H * 4)); feat_init(); pages_init(); s9_enabled = 0; n_luts = 330; for (int i = 0; i < n_luts; i++) { lut_group[i] = i < 300 ? 1 : i < 325 ? 2 : 3; lut_name[i][0] = 'L'; }   /* as many as a full card: 300 in one category */
    menu_open(); run(500, 16);
    for (int i = 0; i < nsects; i++) { if (sects[i].kind == SK_SHELF) continue; open_section(i); run(300, 16); one(sects[i].title);
        if (sects[i].kind == SK_LUT) { int c[MAXR], n = 0; for (int k = 0; k < nlr; k++) if (lr_kind[k] == LR_CAT) c[n++] = lr_val[k];
            for (int k = 0; k < n; k++) { lut_level_go(1, c[k]); run(300, 16); one("LUT category"); } lut_level_go(2, 0); run(300, 16); one("LUT settings"); lut_level_go(0, -3); }
        else subs(0);
        while (sp) pop(); run(300, 16); }
    push(SC_PAGE, -1, 0); run(300, 16); one("Fine-tune"); subs(0); while (sp) pop();
    printf("test_nav: %d lists, the longest %d px, %d checks, %d failed\n", lists, longest, checks, fails); return fails != 0 || longest < 20000;
}
