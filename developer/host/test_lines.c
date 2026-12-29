/* host/test_lines.c -- the information texts of the menu (NOVA settings, About) are shown whole, in the row and in the panel
 * at its side: on two lines when one is too short. Run: sh host/test_lines.sh */
#include "../src/menu.c"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
void pages_init(void); void feat_init(void); extern volatile u32 g_text_cut;
static int fails, checks; static const char *text;
static void ck(int ok, const char *m) { checks++; if (!ok && fails++ < 40) printf("FAIL \"%s\": %s\n", text, m); }
static const char *info(const item *it) { (void)it; return text; }
static void two(const char *in, const font *f, int w, const char *l1, const char *l2)
{
    char b[64]; text = in; b[0] = 0; s_catn(b, in, b + sizeof b); const char *r = value_two(f, b, sizeof b, w);
    ck(!strcmp(b, l1), b); ck(l2 ? r && !strcmp(r, l2) : !r, r ? r : "one line");
}
int main(void)
{
    g_init(malloc(SCR_W * SCR_H * 4)); feat_init(); pages_init(); menu_open(); for (u32 t = 5000; t < 5500; t += 16) menu_tick(t);
    two("Up to date  2026-12-28 09:41", &F_MD, 230, "Up to date", "2026-12-28 09:41"); two("Saved  2026-12-28 09:41", &F_MD, 230, "Saved", "2026-12-28 09:41");
    two("Up to date", &F_MD, 230, "Up to date", 0); two("Saving after the menu closes", &F_MD, 230, "Saving after the menu", "closes"); two("", &F_MD, 230, "", 0);
    two("1.0.0-cn.20261221", &F_LG, 192, "1.0.0-cn.20261221", 0); two("Saved  ", &F_MD, 230, "Saved  ", 0); two("  x", &F_MD, 230, "  x", 0);
    two("Averyveryverylongwordthatdoesnotfit onone", &F_MD, 100, "Averyveryverylongwordthatdoesnotfit onone", 0);
    /* every state of "NOVA settings", also in the longest translations, and the rows of About */
    static const char *const T[] = { "Up to date  2026-12-28 09:41", "Saved  2026-12-28 09:41", "Atualizadas  2026-12-28 09:41", "Gespeichert  2026-12-28 09:41", "Up to date", "Saved", "Not loaded yet",
        "Saving after the menu closes", "Salvataggio alla chiusura del menu", "Damaged: defaults used", "Restored from a copy", "1.0.0-cn.20261221", "majorton23.25", "1.3 + loader v6" };
    static const item it = {"NOVA settings", IT_INFO, FL_LIVE, IC_SAVE, 0, 0,0, 0,0,0,0, 0, 0, "Saved automatically to NOVA.SAV", info};
    for (unsigned k = 0; k < sizeof T / sizeof T[0]; k++) { char keep[64]; text = T[k]; strcpy(keep, text);
        nvr = 1; memset(&vr[0], 0, sizeof vr[0]); vr[0].it = &it; vr[0].idx = -1; L.n = 1; L.h[0] = ROW_H;
        u32 c = g_text_cut; prow(0, LIST_Y, 1); ck(g_text_cut == c, "cut in the row"); c = g_text_cut; preview_item(&vr[0]); ck(g_text_cut == c, "cut in the panel"); ck(!strcmp(keep, T[k]), "the text itself changed"); }
    printf("test_lines: %d checks, %d failed\n", checks, fails); return fails != 0;
}
