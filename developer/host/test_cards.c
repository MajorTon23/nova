/* host/test_cards.c -- the .cube files of the card (cardlut.inc) with the real menu, look code and converter, on made-up
 * cards: 0 to 300 files, changed, damaged, hidden and duplicate ones, both forms of the firmware's directory search. */
#include "../src/feat.c"
#include "../src/menu.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
typedef struct { char dir[14], name[14]; int attr, len, t; char *d; } mf;
static mf fs[2600]; static int nfs, only_array, opens, reads; static mf *cur; static int pos;
volatile u32 nova_card_events;
static int fails, checks; static void ck(int ok, const char *m) { checks++; if (!ok) { fails++; printf("FAIL %s\n", m); } }
static char *mk(int seed, int kind, int *len)      /* kind 0 good, 1 too short, 2 text, 3 V-Log title */
{
    char *b = malloc(600); int n = 0;
    if (kind == 2) n = sprintf(b, "this is not a LUT\n");
    else { if (kind == 3) n = sprintf(b, "TITLE \"Film V-Log\"\n"); n += sprintf(b + n, "LUT_3D_SIZE 2\n"); for (int i = 0; i < (kind == 1 ? 5 : 8); i++) n += sprintf(b + n, "%.3f %.3f %.3f\n", (i & 1) * .9, (i >> 1 & 1) * (.4 + seed % 50 * .01), (i >> 2) * .8); }
    *len = n; return b;
}
static char *big(int n, int *len) { char *b = malloc((size_t)n * n * n * 24 + 64); int k = sprintf(b, "LUT_3D_SIZE %d\n", n); for (int z = 0; z < n; z++) for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) k += sprintf(b + k, "%.4f %.4f %.4f\n", (double)x / n, (double)y * y / n / n, (double)z / (n + 3)); *len = k; return b; }
static mf *add(const char *dir, const char *name, int kind) { mf *f = &fs[nfs++]; strcpy(f->dir, dir); strcpy(f->name, name); f->attr = 0x20; f->t = 100; f->d = mk(nfs, kind, &f->len); return f; }
static void addir(const char *name, int attr) { mf *f = &fs[nfs++]; memset(f, 0, sizeof *f); strcpy(f->name, name); f->attr = attr; }
static void wipe(void) { for (int i = 0; i < nfs; i++) free(fs[i].d); memset(fs, 0, sizeof fs); nfs = 0; }
static void put(int n) { wipe(); for (int i = 0; i < n; i++) { char b[14]; sprintf(b, "%c%05d.CUB", "XMFLA"[i * 7 % 5], i * 37 % 1000); add("", b, 0); } }
/* the camera side */
int p_fopen(const char *p) { opens++; cur = 0; pos = 0; if (strncmp(p, "a:\\LUTS\\", 8)) return -1; p += 8; char dir[14] = ""; const char *s = strchr(p, '\\'); if (s) { memcpy(dir, p, (size_t)(s - p)); dir[s - p] = 0; p = s + 1; }
    for (int i = 0; i < nfs; i++) if (fs[i].d && !strcasecmp(fs[i].dir, dir) && !strcmp(fs[i].name, p)) { cur = &fs[i]; return 0; } return -1; }
int p_fread(void *d, u32 n) { reads++; if (!cur) return -1; int k = cur->len - pos; if (k > (int)n) k = (int)n; if (k <= 0) return -1; memcpy(d, cur->d + pos, (size_t)k); pos += k; return k; }
void p_fclose(void) { cur = 0; } int p_fseek(u32 o) { pos = (int)o; return 0; } int p_fsize(void) { return cur ? cur->len : -1; } int p_file_read(const char *p, void *d, u32 m) { return -1; }
int p_recording(void) { return 0; } static u32 tick = 100000, keys; static int step_ms; u32 p_ticks(void) { return tick += (u32)step_ms; } u32 nova_raw_keys(void) { return keys; }
static u32 band[138240 / 4]; void *p_scratch(u32 *l) { *l = sizeof band; return band; }
static u8 *lent; static int refuse, lent_n; void *p_lease(u32 n) { ck(!lent, "one lease"); if (refuse == 1 || (refuse == 2 && n > 0x6000)) return 0; lent_n = (int)n; return lent = memset(malloc(n), 0x5a, n); } void p_unlease(void *p) { ck(p == lent, "the lease goes back"); free(lent); lent = 0; }
int fs_get_volume(int d, void **v) { *v = fs; return 0; } int fs_find_close(int a, int b) { return 0; }
int fs_find(void *v, void *sp, int *h, void *arr, int *found, u32 lim, int *h2)
{
    struct { const char *path; u16 flags, max; u32 zero; int (*cb)(const u8 *, u32 *); u32 user; } *s = sp; char dir[14] = ""; int n = 0;
    if (s->cb && only_array) return 0xa508;
    const char *p = s->path; if (!strcmp(p, "\\*.*")) return 0xa508; ck(!strncmp(p, "\\LUTS\\", 6), "search path"); p += 6; const char *q = strchr(p, '\\'); if (q) { memcpy(dir, p, (size_t)(q - p)); dir[q - p] = 0; p = q + 1; } int cub = !strcmp(p, "*.CUB");
    for (int i = 0; i < nfs; i++) { if (strcasecmp(fs[i].dir, dir)) continue; size_t k = strlen(fs[i].name); if (cub && (k < 4 || strcasecmp(fs[i].name + k - 4, ".CUB"))) continue;
        u8 e[0x80]; memset(e, 0x5a, sizeof e); strcpy((char *)e, fs[i].name); memset(e + 0x50, 0, 0x30); memcpy(e + 0x50, &fs[i].len, 4); e[0x58] = (u8)fs[i].attr; e[0x59] = 0; e[0x5c] = (u8)fs[i].t; e[0x70] = (u8)rand();   /* last access moves */
        if (s->cb) s->cb(e, 0); else if (n < s->max) memcpy((u8 *)arr + n * 0x80, e, 0x80); n++; }
    *found = n; return n ? 0 : 0xa508;
}
void pages_init(void); void pages_luts_changed(void);
static void rescan(void) { luts_rescan_card(); pages_luts_changed(); }
static int find(const char *n) { return lut_find(0, n); }
static void idle(int n) { while (n--) { tick += 2000; cube_cache_step(); } }
static void mrun(int n) { while (n--) { tick += 20; menu_tick(tick); feat_tick(tick, menu_is_open()); } }
static int sorted(void) { for (int i = 1; i < n_cubes; i++) if (clut[i].dir == clut[i - 1].dir && ci_cmp(clut[i - 1].stem, clut[i].stem) > 0) return 0; return 1; }
static int cached(const char *n) { int f = find(n), c = card_at(f - 1); return c >= 0 && cc_find(c) >= 0; }
static int table_ok(int idx) { u8 a[2187], b[2187], w[0xd200]; char p[CUBE_PATH_LEN]; int c = card_at(idx); if (!feat_lut_table(idx, a)) return 0; card_path(p, c); return cube_convert(p, b, 0, w, sizeof w, 0) == 0 && !memcmp(a, b, 2187); }

int main(void)
{
    static const int N[] = { 0, 12, 13, 97, 128, 255, 256, 300, 2300 };
    feat_init(); pages_init(); s9_enabled = 0; int base = n_luts;
    for (only_array = 0; only_array < 2; only_array++) for (int k = 0; k < 9; k++) {
        put(N[k] > 1000 ? 0 : N[k]); if (N[k] > 1000) for (int i = 0; i < N[k]; i++) { char b[14]; sprintf(b, "A%04d.CUB", 9999 - i); add("", b, 0); }
        cfg.lut = 0; rescan(); int lim = only_array ? 824 : 2048, seen = N[k] > lim ? lim : N[k], want = seen > 255 ? 255 : seen; char m[80]; sprintf(m, "%d files, form %d", N[k], only_array);
        ck(n_cubes == want && n_luts == base + want && n_card_over >= seen - want - 2 && n_card_over <= seen - want, m); ck(sorted(), "alphabetical order"); ck(lut_nm(n_luts)[0] == 0, "past the end");
        for (int i = 0; i < want; i += 31) ck(table_ok(first_cube + i), "table of the right file");
    }
    only_array = 0;
    /* choices survive new files, by name, and nothing is read again for an unchanged file */
    put(97); rescan(); strcpy(fs[40].name, "MYFILM.CUB"); rescan(); feat_lut_select(find("MYFILM")); ck(cfg.lut > 0 && lut_loaded == cfg.lut - 1, "selected"); fav_lut_toggle(find("MYFILM") - 1); ck(fav_lut(cfg.lut - 1), "favourite");
    int was = cfg.lut; add("", "AAA.CUB", 0); add("", "AAB.CUB", 0); reads = 0; rescan(); ck(cfg.lut == was + 2 && !strcmp(lut_nm(cfg.lut - 1), "MYFILM") && lut_loaded == cfg.lut - 1 && reads == 0, "new files: same LUT, not read again"); ck(fav_lut(cfg.lut - 1) && !fav_lut(was - 1), "favourite moves along");
    u8 old[2187]; memcpy(old, lut_tab, 2187); free(fs[40].d); fs[40].d = mk(7, 0, &fs[40].len); fs[40].t++; rescan(); ck(memcmp(old, lut_tab, 2187) && lut_loaded == cfg.lut - 1, "changed file, same name: the active LUT is read again"); ck(table_ok(cfg.lut - 1), "and its table is the new one");
    strcpy(fs[40].name, "OTHER.CUB"); rescan(); ck(cfg.lut == 0, "file gone: LUT off");
    /* saved and loaded again */
    feat_lut_select(find("AAB")); feat_lut_set_base(cfg.lut - 1, 1); static char sv[16384]; cfg_serialize(sv); ck(strstr(sv, "lutname=AAB\n") != 0 && strstr(sv, "lutbase.AAB.CUB=1") != 0, "saved as before"); feat_defaults(); n_base = 0; add("", "AAAA.CUB", 0); rescan(); cfg_parse(sv); ck(!strcmp(lut_nm(cfg.lut - 1), "AAB") && feat_lut_base(cfg.lut - 1) == 1, "found again");
    /* order of the background conversions, and an end to them */
    feat_defaults(); n_base = 0; put(97); add("", "ZSEL.CUB", 0); add("", "ZFAV.CUB", 0); rescan(); cube_cache_reset(); cfg.lut = find("ZSEL"); n_lut_fav = 0; fav_lut_toggle(find("ZFAV") - 1);
    idle(1); ck(cached("ZSEL"), "selected first"); idle(1); ck(cached("ZFAV"), "then favourites"); feat_lut_ready(first_cube + 60); idle(1); ck(cc_find(60) >= 0, "then the highlighted row"); idle(6); ck(cc_find(59) >= 0 && cc_find(61) >= 0 && cc_find(63) >= 0, "and its neighbours");
    idle(40); reads = 0; idle(50); ck(reads == 0 && !feat_needs_fast_poll(), "then it stops"); int full = 0; for (int i = 0; i < CUBE_CACHE; i++) full += cc_key[i] != 0; ck(full == CUBE_CACHE, "cache full"); reads = 0; rescan(); idle(30); ck(reads == 0, "the card comes back unchanged: nothing converted again");
    for (int i = 0; i < 60; i++) { feat_lut_table(first_cube + i, old); } ck(cached("ZFAV"), "favourites are not pushed out"); ck(table_ok(first_cube + 59), "last used is right"); idle(60); reads = 0; idle(20); ck(reads == 0 && cached("ZSEL"), "settles again");
    for (int i = 0; i < 48; i++) if (!fav_lut(first_cube + i)) fav_lut_toggle(first_cube + i); idle(60); reads = 0; idle(20); ck(reads == 0, "48 favourites, 16 places: settles"); n_lut_fav = 0;
    /* a key stops a conversion, it is done later */
    cube_cache_reset(); keys = 1; reads = 0; idle(1); ck(reads == 0 && cube_cache_pending(), "key held: no reading"); keys = 0; tick += 100; cube_cache_step(); ck(reads == 0, "just after a key: waits"); idle(1); ck(reads > 0, "later: goes on"); ck(!feat_lut_error(cfg.lut - 1), "a stopped file is not marked"); keys = 0x1000; reads = 0; cube_cache_reset(); idle(1); ck(!reads, "a new key counts"); idle(4); ck(reads > 0, "a steady switch does not"); keys = 0;
    /* damaged, hidden, foreign files */
    wipe(); add("", "GOOD.CUB", 0); add("", "SHORT.CUB", 1); add("", "TEXT.CUB", 2); add("", "VL.cub", 3); add("", "._GOOD.CUB", 2); add("", "_HID~1.CUB", 2)->attr = 0x22; add("", "README.TXT", 2); add("", ".CUB", 2); addir("FAKE.CUB", 0x10); add("", "LABEL.CUB", 2)->attr = 8; add("", "A|=B.CUB", 0); cfg.lut = 0; rescan(); idle(30);
    ck(n_cubes == 5, "only the .CUB files"); ck(feat_lut_error(find("SHORT") - 1) == 6 && feat_lut_error(find("TEXT") - 1) == 3 && !feat_lut_error(find("GOOD") - 1), "bad ones marked"); ck(cached("GOOD") && cached("VL"), "good ones converted"); ck(feat_lut_base(find("VL") - 1) == 1 && !feat_lut_base(find("GOOD") - 1), "V-Log title"); ck(find("A__B") > 0, "separators in names");
    feat_lut_select(find("SHORT")); ck(cfg.lut == 0, "a bad file is refused"); reads = 0; idle(9); ck(reads == 0, "and not tried for ever"); mf *f = &fs[1]; free(f->d); f->d = mk(3, 0, &f->len); f->t++; rescan(); idle(5); ck(!feat_lut_error(find("SHORT") - 1) && cached("SHORT"), "repaired file: usable again");
    { static const struct { const char *t; int e; } D[] = { { "DOMAIN_MAX 1 1 1\n", 0 }, { "DOMAIN_MAX 256 256 256\n", 0 }, { "DOMAIN_MAX 257 1 1\n", 8 }, { "DOMAIN_MIN -200 0 0\nDOMAIN_MAX 200 1 1\n", 8 }, { "DOMAIN_MIN 1 1 1\n", 8 }, { "DOMAIN_MIN -30000 0 0\nDOMAIN_MAX 30000 1 1\n", 8 } };   /* domain */
      for (int i = 0; i < 6; i++) { wipe(); mf *f2 = add("", "D.CUB", 0); f2->t = 200 + i; char *n2 = malloc(900); f2->len = sprintf(n2, "%s%s", D[i].t, f2->d); free(f2->d); f2->d = n2; rescan(); u8 t2[2187]; ck(feat_lut_table(first_cube, t2) == !D[i].e && feat_lut_error(first_cube) == D[i].e, "domain span"); } }
    { u8 t3[2187]; memset(t3, 0xff, sizeof t3); ck(lut6(t3, 1) && t3[0] == 63 && t3[2186] == 63, "six bits"); }
    u8 pv[2187]; put(97); rescan(); cube_cache_reset(); reads = 0; ck(feat_lut_preview(first_cube + 5, pv) < 0 && reads == 0, "a preview never reads"); 
    /* folders: categories, sorted, one level, names saved with the folder */
    wipe(); cfg.lut = 0; feat_defaults(); n_base = 0; add("", "WARM.CUB", 0); add("", "COLD.CUB", 0); rescan(); feat_lut_select(find("WARM")); fav_lut_toggle(find("COLD") - 1); feat_lut_set_base(find("COLD") - 1, 1); static char old_sv[16384]; cfg_serialize(old_sv);
    strcpy(fs[0].dir, "FILM"); strcpy(fs[1].dir, "BW"); addir("FILM", 0x10); addir("BW", 0x10); addir("EMPTY", 0x10); addir("HID", 0x12); addir("A.B", 0x10); add("BW", "WARM.CUB", 0); add("BW", "ZED.CUB", 0); add("A.B", "NO.CUB", 0); add("HID", "NO.CUB", 0); add("", "ROOT.CUB", 0);
    rescan(); ck(n_dirs == 3 && !strcmp(card_dir[0], "BW") && !strcmp(card_dir[2], "FILM"), "folders, sorted"); ck(n_cubes == 5 && !clut[0].dir && clut[1].dir == 1 && clut[4].dir == 3 && sorted(), "loose files first, then folder by folder");
    for (int i = 0; i < n_cubes; i++) ck(table_ok(first_cube + i), "table of the file in its folder"); ck(find("FILM\\WARM") && find("BW\\WARM") && find("FILM\\WARM") != find("BW\\WARM"), "the same name in two folders");
    feat_defaults(); n_base = 0; cfg_parse(old_sv); { char id[CARD_ID_LEN]; lut_id(cfg.lut - 1, id); ck(cfg.lut > 0 && !strcmp(lut_nm(cfg.lut - 1), "WARM"), "a name saved before the move is found"); } ck(fav_lut(find("BW\\COLD") - 1) && feat_lut_base(find("BW\\COLD") - 1) == 1, "favourite and base too"); ck(fav_lut_count() == 1, "one favourite");
    fav_lut_toggle(find("BW\\COLD") - 1); ck(!fav_lut_count(), "and can be removed"); feat_lut_select(find("FILM\\WARM")); fav_lut_toggle(find("BW\\WARM") - 1); ck(fav_lut(find("BW\\WARM") - 1) && !fav_lut(find("FILM\\WARM") - 1), "a favourite is one file"); feat_lut_set_base(find("BW\\ZED") - 1, 1);
    static char sv2[16384]; cfg_serialize(sv2); ck(strstr(sv2, "lutname=FILM\\WARM\n") && strstr(sv2, "favlut=BW\\WARM\n") && strstr(sv2, "lutbase.BW\\ZED.CUB=1\n"), "saved with the folder"); feat_defaults(); n_base = 0; cfg_parse(sv2); ck(cfg.lut == find("FILM\\WARM") && fav_lut(find("BW\\WARM") - 1) && feat_lut_base(find("BW\\ZED") - 1) == 1, "and read back");
    add("", "ZED.CUB", 0); rescan(); n_base = 0; base_store("ZED.CUB", 1); ck(feat_lut_base(find("ZED") - 1) == 1 && feat_lut_base(find("BW\\ZED") - 1) == 0, "the loose file keeps its own base");
    add("BW", "SOLO.CUB", 0); rescan(); feat_lut_select(find("BW\\SOLO")); strcpy(fs[nfs - 1].dir, "FILM"); rescan(); ck(cfg.lut == find("FILM\\SOLO") && cfg.lut, "moved to another folder: follows"); feat_lut_select(find("FILM\\WARM")); strcpy(fs[0].dir, "NONE"); add("EMPTY", "WARM.CUB", 0); rescan(); ck(cfg.lut == 0, "two candidates: off, not a guess");
    wipe(); for (int i = 0; i < 30; i++) { char b[14]; sprintf(b, "D%02d", 29 - i); addir(b, 0x10); for (int k = 0; k < 10; k++) { char f[14]; sprintf(f, "L%02d%d.CUB", i, k); add(b, f, 0); } } rescan(); ck(n_dirs == 24 && feat_lut_dirs_over() == 6 && n_cubes == 240 && !feat_lut_over(), "30 folders"); only_array = 1; rescan(); ck(n_dirs == 24 && n_cubes == 240, "30 folders, array form"); only_array = 0;
    wipe(); addir("AAAAAAAA", 0x10); add("AAAAAAAA", "BBBBBBBB.CUB", 0); rescan(); feat_lut_select(first_cube + 1); feat_lut_set_base(first_cube, 1); cfg_serialize(sv2); feat_defaults(); n_base = 0; cfg_parse(sv2); ck(cfg.lut == first_cube + 1 && feat_lut_base(first_cube) == 1 && table_ok(first_cube), "longest names");
    wipe(); srand(5); for (int i = 0; i < 300; i++) { char d[14], b[14]; sprintf(d, "G%d", i % 9); sprintf(b, "%c%d.CUB", 'A' + i % 26, i); add(d, b, i % 17 == 3 ? 1 : 0); } for (int i = 0; i < 9; i++) { char d[14]; sprintf(d, "g%d", i); addir(d, 0x10); } rescan(); ck(n_cubes == 255 && feat_lut_over() == 45 && sorted(), "300 files in 9 folders"); idle(60); ck(!cube_cache_pending(), "settles");
    /* converted in steps with the menu open: the same table, whatever happens in between */
    step_ms = 9; put(20); { int l; free(fs[3].d); fs[3].d = big(33, &l); fs[3].len = l; free(fs[4].d); fs[4].d = big(65, &l); fs[4].len = l; }
    for (refuse = 0; refuse < 4; refuse++) for (int k = 0; k < 6; k++) { feat_defaults(); cfg.lut_prep = 1; prep_no = 0; rescan(); cube_cache_reset(); char nm[14]; strcpy(nm, fs[k].name); *strchr(nm, '.') = 0; int i = find(nm) - 1, p = 0, last = 0, n = 0, more = refuse == 3;
        if (more) refuse = 0; while ((p = feat_lut_prepare(i)) >= 0 && p < 100 && n++ < 9000) { ck(p >= last && !cur, "goes forward, no file left open"); last = p; memset(band, rand(), sizeof band); p_fopen("a:\\LUTS\\NONE"); if (more && n % 3 == 0) { keys = 1; int r0 = reads; ck(feat_lut_prepare(i) == p && reads == r0, "waits while a key is down"); keys = 0; } }
        int want = refuse == 1 ? -1 : refuse == 2 && k == 4 ? -1 : 100; if (more) refuse = 3; ck(p == want, "prepared, or refused"); ck(!feat_lut_error(i), "not marked"); if (p == 100) { ck(cc_find(card_at(i)) >= 0 && table_ok(i), "same table as in one go"); if (k == 3) ck(n > 5, "in many steps"); } feat_lut_prepare_end(); ck(!lent, "memory given back"); }
    refuse = 0; cfg.lut_prep = 0; cube_cache_reset(); reads = 0; ck(feat_lut_prepare(first_cube) == -1 && !reads && !lent, "off: nothing is read"); cfg.lut_prep = 1; add("", "BAD.CUB", 1); rescan(); { int i = find("BAD") - 1, n = 0; while (feat_lut_prepare(i) >= 0 && n++ < 99); ck(feat_lut_error(i) == 6, "damaged file marked"); reads = 0; ck(feat_lut_prepare(i) == -1 && !reads, "once"); }
    /* the real menu: rest on a row, it gets its preview; leave, the memory goes back */
    put(97); { int l; free(fs[0].d); fs[0].d = big(33, &l); fs[0].len = l; strcpy(fs[0].name, "A.CUB"); } feat_defaults(); cfg.lut_prep = 1; s9_enabled = 0; rescan(); cube_cache_reset(); menu_open(); menu_key(K_RIGHT, 0); menu_key(K_MENU, 0); mrun(5); menu_key(K_DOWN, 0); mrun(3); menu_key(K_MENU, 0); mrun(10); ck(cc_find(0) < 0, "not at once"); int saw = 0; for (int i = 0; i < 400 && cc_find(0) < 0; i++) { mrun(1); saw |= lent != 0; } ck(cc_find(0) >= 0 && saw, "the row under the cursor is prepared");
    reads = 0; for (int i = 0; i < 30; i++) { menu_key(K_DOWN, 0); mrun(4); } ck(reads == 0, "nothing is read while scrolling"); menu_key(K_FN2, 0); mrun(20); menu_key(K_FN2, 0); mrun(20); ck(!lent, "left the list: memory back"); menu_close(); step_ms = 0;
    printf("test_cards: %d checks, %d failed\n", checks, fails); return fails != 0;
}
