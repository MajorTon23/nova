/* host/test_s9sub.c -- every switch and choice on every sub-page the camera-style menu opens itself (Night mode, NOVA Fn, Snap
 * focus ...): SET opens the pop-up, the pop-up shows the current value, SET stores the new one, Fn2 leaves it alone. Then the
 * same with NOVA's item table full: nothing opens, nothing is overwritten. Run: sh host/test_s9sub.sh */
#include "../src/s9menu.c"
#include <stdio.h>
#include <stdlib.h>
void g_init(u32 *); void pages_init(void); void feat_init(void);
static u32 tk = 5000; static int fails, checks, pages, items; static const char *where = "", *what = "";
static void ck(int ok, const char *m) { checks++; if (!ok && fails++ < 40) printf("FAIL %s > %s: %s\n", where, what, m); }
static void run(void) { for (int i = 0; i < 12; i++) { tk += 33; menu_tick(tk); } }
static void key(u32 k) { menu_key(k, k); run(); }
static int kind(const item *it) { return (it->type == IT_TOGGLE || it->type == IT_CHOICE) && !(it->flags & FL_RESEARCH) && it->val; }
static int inpage;
static void one_page(const page *p, int full)
{
    where = p->title; if (!full) { pages++; inpage += p->n; }
    for (int k = 0, n = 0; k < p->n; k++) { const item *it = &p->items[k]; if (it->type == IT_HEADER) continue; int row = n++; if (!kind(it)) continue;
        what = it->label; if (!full) items++;
        if (!s9_is_open()) { menu_open(); run(); }
        ov = OV_NONE; ssp = -1; screen_push(SS_PAGE, p, p->title); run(); for (int i = 0; i < row; i++) key(K_DOWN);
        ck(ss[0].sel == row, "the row is selected"); int was = *it->val, nn = nnv;
        key(K_MENU);
        if (full) { ck(ov == OV_SCREEN && nnv == NV_MAX && *it->val == was, "table full: stays on the page, value untouched"); continue; }
        ck(ov == OV_POPUP, "SET opens the pop-up"); if (ov != OV_POPUP) continue;
        ck(ov_n == (it->type == IT_TOGGLE ? 2 : it->nch) && pop_vals[ov_sel] == was, "all values, the current one selected");
        ck(nv[pop_r->ref] == it && nvpg[pop_r->ref] == p, "it is this item, on this page"); ck(nnv <= nn + 1, "one entry at most");
        key(K_DOWN); key(K_FN2); ck(ov == OV_SCREEN && *it->val == was, "Fn2: back on the page, value untouched");
        nn = nnv; key(K_MENU); ck(ov == OV_POPUP && nnv == nn, "opened again without a second entry");
        key(K_DOWN); int want = pop_vals[ov_sel]; const char *by = it->type == IT_CHOICE ? menu_choice_taken(it->val, want) : 0; key(K_MENU);
        ck(*it->val == (by ? was : want), by ? "a key in use is refused" : "SET stores the value");
        if (s9_is_open()) ck(ov == OV_SCREEN, "back on the page");
        *it->val = was; if (it->changed) it->changed(it); run(); }
}
static void walk(const page *p, int full)          /* the sub-pages nova_activate() shows itself: no side panel, no library */
{
    for (int k = 0; k < p->n; k++) { const item *it = &p->items[k]; if (it->type != IT_SUB || !it->sub || it->sub->side || s_has(it->sub->title, "librar")) continue;
        one_page(it->sub, full); walk(it->sub, full); }
}
int main(void)
{
    g_init(malloc(720 * 480 * 4)); feat_init(); pages_init(); s9_enabled = 1; menu_open(); run();
    int np = 0, n0 = nnv; const page *const *pg = menu_pages(&np);
    for (int i = 0; i < np; i++) walk(pg[i], 0);
    int used = nnv; while (nnv < NV_MAX) nv_add(&pg[0]->items[0], pg[0]);
    { const item *keep[NV_MAX]; int n = 0; for (int i = 0; i < n0; i++) keep[n++] = nv[i]; for (int i = n0; i < NV_MAX; i++) nv[i] = &pg[0]->items[0];
      for (int i = 0; i < np; i++) walk(pg[i], 1); for (int i = 0; i < n0; i++) ck(nv[i] == keep[i], "table full: the entries stay"); }
    printf("test_s9sub: %d sub-pages, %d switches and choices, table %d at start, %d with all of them, room for %d; %d checks, %d failed\n", pages, items, n0, used, NV_MAX, checks, fails);
    return fails != 0 || items < 8;
}
