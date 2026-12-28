/* host/test_looks.c -- the saved film by name and the film numbers of the settings file, with the film list of this build and
 * a longer one. looks[] / n_looks are replaced by a table of this test (test_looks.sh). Run: sh host/test_looks.sh */
#include "../src/feat.c"
#include <stdio.h>
#include <string.h>
static char sav[20000]; static int fs_len;
int p_fopen(const char *p) { return -1; } void p_fclose(void) {} int p_fread(void *d, u32 n) { return -1; } int p_fseek(u32 o) { return -1; } int p_fsize(void) { return 0; }
int p_file_read(const char *p, void *d, u32 m) { return -1; } int p_file_write(const char *p, const void *s, u32 l) { return -1; } int p_file_write_all(const char *p, const void *s, u32 l) { return -1; }
int p_file_update(const char *p, const void *s, u32 l, u32 o, u32 t) { return -1; } int p_file_remove(const char *p) { return -1; } int p_recording(void) { return 0; } u32 p_ticks(void) { return 1000; } u32 nova_raw_keys(void) { return 0; }
extern look tlooks_w[] __asm__("_tlooks"); extern int tn_w __asm__("_tn_looks");
static int fails, checks; static void ck(int ok, const char *m) { checks++; if (!ok) { fails++; printf("FAIL %s (look %d)\n", m, cfg.look); } }
static char names[140][20];
/* a build with n films; ins > 0: one more film pushed in at that place, so later ones move */
static void build(int n, int ins) { tn_w = n; memset(tlooks_w, 0, 140 * sizeof(look)); for (int i = 0; i < n; i++) { int id = !ins || i < ins ? i : i == ins ? 135 : i - 1; sprintf(names[i], "Film %d", id + 1); tlooks_w[i].name = names[i]; tlooks_w[i].lut = -1; } }
static void cards(int n) { n_user_looks = n; for (int i = 0; i < n; i++) { sprintf(user_names[i], "Card %c", 'A' + i); user_looks[i].name = user_names[i]; user_looks[i].lut = -1; } }
static void save(void) { fs_len = cfg_serialize(sav); } static void start(void) { feat_defaults(); s9_cfg_defaults(); cfg_parse(sav); }
static void text(const char *s) { strcpy(sav, s); start(); } static int is(const char *n) { return cfg.look > 0 && !strcmp(look_get(cfg.look)->name, n); }
int main(void)
{
    for (int i = 1; i <= 140; i++) { build(103, 0); cards(12); if (i <= look_count()) ck(look_from_file(look_to_file(i)) == i, "number there and back"); }
    build(97, 0); cards(3); for (int i = 1; i <= 100; i++) ck(look_to_file(i) == i && look_from_file(i) == i, "numbers of the older builds unchanged"); ck(!look_from_file(101) && !look_from_file(0) && !look_from_file(-4) && !look_from_file(400), "outside");
    for (int from = 0; from < 2; from++) for (int i = 1; i <= 100; i++) {                    /* saved by 97 films, read by 103, and the other way round */
        build(97, 0); cards(3); feat_defaults(); cfg.look = i; char want[20]; strcpy(want, look_get(i)->name); fav_film_toggle(i); feat_recent_add(i);
        if (from) { build(103, 0); int k = i > 97 ? i + 6 : i; feat_defaults(); cfg.look = k; fav_film_toggle(k); feat_recent_add(k); }
        save(); build(from ? 97 : 103, 0); start(); ck(is(want), "same film"); ck(fav_film(cfg.look) && feat_recent_count() == 1 && feat_recent_get(0) == cfg.look, "same favourite, same recent"); int n = 0; for (int f = 1; f <= look_count(); f++) n += fav_film(f); ck(n == 1, "one favourite"); }
    build(103, 0); cards(2); feat_defaults(); cfg.look = 100; fav_film_toggle(100); feat_recent_add(100); save(); start(); ck(is("Film 100") && fav_film(100), "a new film"); ck(strstr(sav, "look=112\n") && strstr(sav, "lookname=Film 100\n"), "its number and name");
    build(97, 0); start(); ck(cfg.look == 0 && !feat_recent_count(), "an older list: no film, never another one");
    build(97, 0); cards(0); feat_defaults(); cfg.look = 60; save(); build(98, 20); start(); ck(is("Film 60") && cfg.look == 61, "list reordered: found by name");
    text("look=5\nlookname=Film 9\n"); ck(is("Film 9") || cfg.look == 0, "name before number"); text("look=5\n"); ck(cfg.look == 5, "file without a name: number"); text("look=5\nlookname=Gone\n"); ck(cfg.look == 0, "unknown name: none");
    cards(3); strcpy(user_names[2], "Card A"); text("look=100\nlookname=Card A\n"); ck(cfg.look == n_looks + 3, "two files of one name: the numbered one"); text("look=99\nlookname=Card A\n"); ck(cfg.look == 0, "two files of one name: no guess");
    char big[300]; strcpy(big, "look=3\nlookname="); memset(big + 16, 'x', 200); strcpy(big + 216, "\nrecent=99999999999,3\n"); text(big); ck(cfg.look == 0, "overlong name"); ck(feat_recent_count() == 1 && feat_recent_get(0) == 3, "huge number skipped");
    build(97, 0); tlooks_w[4].lut = 7; tlooks_w[4].lutname = "Five"; n_pack_luts = 9; strcpy(lut_name[2], "Five"); ck(feat_film_available(5), "table found by name"); strcpy(lut_name[2], "x"); ck(!feat_film_available(5) && feat_film_available(4) && feat_film_available(0), "no table: refused"); text("look=5\n"); ck(cfg.look == 0, "saved film without a table"); n_pack_luts = 0; text("look=5\n"); ck(cfg.look == 5, "no pack at all: film kept");
    printf("test_looks: %d checks, %d failed\n", checks, fails); return fails != 0;
}
