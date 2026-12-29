/* host/test_recipes.c -- the recipe picker (recipes.inc) with the real look code (feat.c), menu and film tables, a card in
 * memory and a model of the camera's Photo Style tables: a preview must change the picture, and leaving the picker in any
 * way must put back exactly the look from before. Run: sh host/test_recipes.sh <NOVALUTS.BIN> */
#include "../src/feat.c"
#include "../src/can.h"
#include "../src/filmdb.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct { char name[32]; unsigned char d[600000]; int len, used; } mfile;
static mfile *card; static const char *pack; static FILE *sf; static mfile *st; static int pos, opens;
static mfile *mf(const char *p) { for (int i = 0; i < 16; i++) if (card[i].used && !strcasecmp(card[i].name, p)) return &card[i]; return 0; }
static void put(const char *p, const void *d, int n) { mfile *f = mf(p); for (int i = 0; !f && i < 16; i++) if (!card[i].used) f = &card[i]; strcpy(f->name, p); f->used = 1; f->len = n; memcpy(f->d, d, (size_t)n); }
int p_fopen(const char *p) { opens++; if (sf) fclose(sf); sf = 0; st = 0; pos = 0; if (strstr(p, "NOVALUTS")) { sf = fopen(pack, "rb"); return sf ? 0 : -1; } st = mf(p); return st ? 0 : -1; }
void p_fclose(void) { if (sf) fclose(sf); sf = 0; st = 0; }
int p_fread(void *d, u32 n) { if (sf) return (int)fread(d, 1, n, sf); if (!st) return -1; int k = st->len - pos; if (k > (int)n) k = (int)n; if (k <= 0) return -1; memcpy(d, st->d + pos, (size_t)k); pos += k; return k; }
int p_fseek(u32 o) { if (sf) return fseek(sf, (long)o, SEEK_SET); pos = (int)o; return 0; }
int p_fsize(void) { if (sf) { long c = ftell(sf); fseek(sf, 0, SEEK_END); long n = ftell(sf); fseek(sf, c, SEEK_SET); return (int)n; } return st ? st->len : -1; }
int p_file_read(const char *p, void *d, u32 m) { mfile *f = mf(p); if (!f) return -1; int k = f->len < (int)m ? f->len : (int)m; memcpy(d, f->d, (size_t)k); return k; }
int p_file_write(const char *p, const void *s, u32 l) { return (int)l; } int p_file_remove(const char *p) { return 0; }
static int rec, hook_ok = 1, gr_ok = 1, gr_calls, gr_lv; int p_recording(void) { return rec; } static u32 tick = 1000; u32 p_ticks(void) { return tick; }
int p_ip_hook(int on) { return hook_ok; } int grain_set(int s, int z) { gr_calls++; gr_lv = s; return gr_ok ? 0 : -1; } void grain_off(void) { gr_calls++; gr_lv = 0; } u32 grain_state(void) { return gr_lv ? 0x100 : 0; }
int g9g_hook_set(int l) { return 0; } void g9g_hook_off(void) {}
/* Photo Style model: one row per style and the five colour families */
static u8 rows[7][42], rom[7]; static u8 famrom[0x13e]; static u8 *fam(int f) { static u8 m[8][0x13e]; return m[f]; }
void pstyle_restore_all_rows(void) { for (int i = 0; i < 7; i++) { rom[i] = 1; for (int j = 0; j < 42; j++) rows[i][j] = (u8)(j * 6); } }
void pstyle_restore_all_families(void) { for (int f = 0; f < 5; f++) for (int i = 0; i < FW_FAMILY_SIZE; i++) p_poke8(FW_FAMILY_TABLE + (u32)(f * FW_FAMILY_SIZE + i), (u8)(i + 1)); }
int pstyle_rows_of_style(int s, int *r, int m) { r[0] = s; return 1; } void pstyle_row_ptrs(int r, u32 o[4]) { o[0] = o[1] = o[2] = o[3] = 0x180000; for (int j = 0; j < 42; j++) p_poke8(0x180000 + (u32)j, rows[r][j]); }
int pstyle_row_is_rom(int r) { return rom[r]; } int pstyle_install_curve(int r, const u8 *c, int w) { memcpy(rows[r], c, 42); rom[r] = 0; return 0; } const u8 *pstyle_rom_family(int f) { for (int i = 0; i < 0x13e; i++) famrom[i] = (u8)(i * 3 + f); return famrom; }
/* what the camera gets */
typedef struct { u8 rows[7][42], fam[5 * 0x13e], on, tab[2187], tone[42]; short wb[3]; int tex, sat, wbon, toneon; config c; int op, fwb, ab, gm; } seen;
static u32 h32(const void *p, int n) { u32 h = 0x811c9dc5u; for (int i = 0; i < n; i++) h = (h ^ ((const u8 *)p)[i]) * 0x01000193u; return h; }
static seen snapshot(void) { seen s; memset(&s, 0, sizeof s); memcpy(s.rows, rows, sizeof rows); for (int i = 0; i < 5 * FW_FAMILY_SIZE; i++) s.fam[i] = p_peek8(FW_FAMILY_TABLE + (u32)i);
    plan *p = (plan *)cur_plan; if (p) { s.on = p->lut_on; if (p->lut_on) { u32 h = h32(p->packed, sizeof p->packed); memcpy(s.tab, &h, 4); } s.toneon = p->tone_on; if (p->tone_on) memcpy(s.tone, p->rec, 42); s.tex = p->texture; s.sat = p->sat_on ? p->sat : 0; s.wbon = p->wb_on; if (p->wb_on) { s.wb[0] = p->wb_r; s.wb[1] = p->wb_g; s.wb[2] = p->wb_b; } }
    s.c = cfg; s.op = ui_lut_strength; s.fwb = film_wb_on; s.ab = wb_shift_ab; s.gm = wb_shift_gm; return s; }
static struct { u32 serial, h; } ser[4096]; static int nser;
static int fails, checks; static void ck(int ok, const char *m) { checks++; if (!ok) { fails++; printf("FAIL %s\n", m); } }
static void serials(void) { plan *p = (plan *)cur_plan; if (!p || !p->lut_on) return; u32 h = h32(p->packed, sizeof p->packed); for (int i = 0; i < nser; i++) if (ser[i].serial == p->serial) { ck(ser[i].h == h, "a table serial is never used for two tables"); return; } if (nser < 4096) { ser[nser].serial = p->serial; ser[nser++].h = h; } }
static int eq(const seen *a, const seen *b) { return !memcmp(a, b, sizeof *a); }
static void run(int ms) { for (int i = 0; i < ms / 20; i++) { tick += 20; feat_recipe_tick(tick, menu_is_open()); menu_tick(tick); serials(); } }
static void recipe(int slot, const char *film, const char *lut, const char *base, int op, const char *wb, const char *grain, const char *tone, const char *sat)
{ char b[600], p[40]; int n = sprintf(b, "NOVA-RECIPE/1\nname=Slot %d\nfilm=%s\nvariant=-\nstrength=70\nlut=%s\nbase=%s\nlut_opacity=%d\nfilm_wb=1\nwb=%s\ngrain=%s\ntone=%s\nsat=%s\nhue=0,0,0,5,0,0,0,0\n", slot, film, lut, base, op, wb, grain, tone, sat);
  n += sprintf(b + n, "crc32=%08X\n", rcp_crc32((u8 *)b, n)); sprintf(p, "a:\\NOVAREC\\R%d.NVR", slot); put(p, b, n); }
static int L_sel_(void) { return feat_recipe_selected(); } static int recipe_mine_(int s) { return feat_recipe_in_use() == s + 1; }
static void cube(const char *p, int good) { static char b[600000]; int n = sprintf(b, "LUT_3D_SIZE 9\n"); int lim = good ? 9 : 4; for (int z = 0; z < lim; z++) for (int y = 0; y < 9; y++) for (int x = 0; x < 9; x++) n += sprintf(b + n, "%f %f %f\n", x / 8.0, y / 10.0, z / 9.0); put(p, b, n); }
void pages_init(void);
int main(int argc, char **argv)
{
    pack = argc > 1 ? argv[1] : "out/NOVALUTS.BIN"; card = calloc(16, sizeof *card);
    cube("a:\\LUTS\\WARM.CUB", 1); cube("a:\\LUTS\\BROKEN.CUB", 0);
    feat_init(); pages_init(); s9_enabled = 0;
    strcpy(clut[0].stem, "WARM"); strcpy(clut[1].stem, "BROKEN"); clut[0].key = 11; clut[1].key = 12; n_cubes = 2; first_gx3 = first_cube = n_luts; n_luts += 2;
    ck(n_pack_luts > 300, "film tables found");
    int fl = 0, f2 = 0, fp = 0; for (int i = 1; i <= n_looks; i++) { if (looks[i - 1].lut >= 0) { if (!fl) fl = i; else f2 = i; } else if (!fp && feat_vlog_companion(i) < 0) fp = i; }
    char bi[40]; sprintf(bi, "builtin:%s", lut_name[3]);
    recipe(1, looks[fl - 1].name, "-", "camera", 100, "3,-1", "2,0", "-10,12,-15,0,0,0", "8,0,0,-15,0,0,0,0"); recipe(2, "-", bi, "camera", 40, "0,0", "0,0", "0,0,0,0,0,0", "0,0,0,0,0,0,0,0");
    recipe(3, "-", "card:WARM.CUB", "vlog", 80, "0,0", "1,0", "0,0,0,0,0,0", "0,0,0,0,0,0,0,0"); recipe(4, "-", "card:BROKEN.CUB", "camera", 100, "0,0", "1,0", "0,0,0,0,0,0", "0,0,0,0,0,0,0,0");
    recipe(5, "No such film", "-", "camera", 100, "0,0", "0,0", "0,0,0,0,0,0", "0,0,0,0,0,0,0,0"); recipe(6, fp ? looks[fp - 1].name : "-", "card:WARM.CUB", "camera", 55, "-2,4", "3,1", "20,0,0,0,5,5", "0,0,30,0,0,0,0,0"); recipe(7, "-", "-", "camera", 100, "0,0", "0,0", "0,0,0,0,0,0", "0,0,0,0,0,0,0,0");
    mfile *r1 = mf("a:\\NOVAREC\\R1.NVR"); { char bad[600]; memcpy(bad, r1->d, (size_t)r1->len); bad[25] ^= 1; put("a:\\NOVAREC\\R8.NVR", bad, r1->len); }
    for (int base = 0; base < 5; base++) for (int way = 0; way < 6; way++) for (int slot = 0; slot < 8; slot++) {
        feat_defaults(); s9_enabled = 0; rec = 0; hook_ok = gr_ok = 1; film_key = lut_loaded = -1; n_base = 0; auto_look = auto_lut = 0; grain_session = 1;
        if (base == 1) { cfg.look = f2; cfg.look_strength = 60; cfg.t_contrast = 20; } if (base == 2) { cfg.lut = 6; ui_lut_strength = 50; cfg.cm_s2 = 40; }
        if (base == 3) { cfg.look = fp; cfg.grain = 3; } if (base == 4) { base_store("WARM.CUB", 1); cfg.lut = first_cube + 1; wb_shift_ab = 5; }
        feat_apply_look(); serials(); seen was = snapshot(); int g0 = gr_calls;
        ck(menu_recipe_open() == 0 && menu_recipe_shown(), "picker opens"); run(200);
        ck(feat_recipe_slot_status(4) == RECIPE_ST_INVALID && feat_recipe_slot_status(7) == RECIPE_ST_INVALID && feat_recipe_valid_count() == 6, "broken recipes are named, not offered");
        for (int s = 0; s <= slot; s++) { feat_recipe_select(s); run(s & 1 ? 20 : 120); } run(200);
        seen now = snapshot(); int good = slot != 3 && slot != 4 && slot != 7;
        ck((feat_recipe_preview_state() == RECIPE_PREV_APPLIED) == good, "preview state"); ck(good ? !eq(&now, &was) || slot == 6 : eq(&now, &was), good ? "preview changes the look" : "nothing usable selected: the old look is there"); ck(gr_calls == g0, "a preview leaves the grain hook alone");
        if (good) { menu_key(K_DISP, 0); menu_key(K_PLAY, 0); seen o = snapshot(); ck(eq(&o, &was), "PLAY shows the old look"); menu_key(K_PLAY, 0); run(200); seen b = snapshot(); menu_key(K_DISP, 0); ck(menu_recipe_shown(), "DISP goes back to the list"); ck(eq(&b, &now), "PLAY again shows the recipe"); }
        int io = opens;
        if (way == 0) menu_key(K_FN2, 0); if (way == 1) menu_key(K_HALF, 0); if (way == 2) { rec = 1; run(40); rec = 0; } if (way == 3) menu_close(); if (way == 4) { menu_key(K_DISP, 0); menu_key(K_HALF, 0); }
        if (way < 5) { seen e = snapshot(); ck(!feat_recipe_active() && !menu_recipe_shown(), "picker left"); ck(eq(&e, &was), "leaving puts the old look back"); ck(opens == io, "without reading the card"); ck(gr_calls == g0, "grain untouched"); }
        else { menu_key(K_MENU, 0); run(40);
            if (good) { seen e = snapshot(); ck(!feat_recipe_active() && !menu_is_open(), "SET applies and closes"); ck(recipe_matches_cfg(&recipe_slots[slot]), "all fields taken"); now.c.g9_boot = e.c.g9_boot; ck(eq(&e, &now), "the applied look is the previewed one"); }
            else ck(feat_recipe_active(), "SET on a bad recipe does nothing"); }
        menu_close(); run(40);
    }
    /* taking a recipe off: from every kind of look, with the row (SET), the AF key and the touch button's call, after a restart, over another recipe, after changes by hand */
    for (int base = 0; base < 5; base++) for (int slot = 0; slot < 7; slot++) for (int way = 0; way < 6; way++) {
        if (slot == 3 || slot == 4) continue;
        feat_defaults(); s9_enabled = 0; rec = 0; hook_ok = gr_ok = 1; film_key = lut_loaded = -1; n_base = 0; auto_look = auto_lut = 0; grain_session = 1; recipe_applied = -1; gr_lv = 0;
        if (base == 1) { cfg.look = f2; cfg.look_strength = 60; cfg.t_contrast = 20; } if (base == 2) { cfg.lut = 6; ui_lut_strength = 50; cfg.cm_s2 = 40; }
        if (base == 3) { cfg.look = fp; cfg.grain = 3; } if (base == 4) { base_store("WARM.CUB", 1); cfg.lut = first_cube + 1; wb_shift_ab = 5; }
        feat_apply_look(); grain_apply(); seen was = snapshot(); int g0 = gr_lv, fresh = 0;
        #define USE(s) menu_recipe_open(); run(200); feat_recipe_select(s); run(200); if (recipe_mine_(s)) { menu_close(); fresh = 1; } else { menu_key(K_MENU, 0); run(60); } ck(!menu_is_open(), "applied")
        USE(slot); if (fresh) continue; ck(feat_recipe_in_use() == slot + 1, "in use");
        if (way == 1) { int o = slot == 1 ? 0 : 1; USE(o); ck(feat_recipe_in_use() == o + 1, "the second one is in use"); }
        if (way == 2) { static char b[NOVA_SCRATCH]; int n = cfg_serialize(b); b[n] = 0; ck(n < SAV_BODY_MAX, "fits"); feat_defaults(); recipe_applied = -1; recipe_clear_slots(); n_base = 0; film_key = lut_loaded = -1; cfg_parse(b); feat_apply_look(); grain_session = 1; grain_apply(); }
        if (way == 3) feat_looks_toggle(0);
        if (way == 4) { cfg.look = f2; cfg.film_var = 0; cfg.lut = 9; cfg.t_contrast = 35; feat_apply_look(); }
        menu_recipe_open(); run(200); ck(L_sel_() == feat_recipe_in_use() - 1, "the row in use is highlighted"); int io = feat_recipe_in_use() - 1;
        if (way == 5) { feat_recipe_select(io == 0 ? 1 : 0); run(200); menu_key(K_AFAE, 0); } else menu_key(K_MENU, 0);
        run(60); ck(!menu_is_open() && !feat_recipe_in_use() && !feat_recipe_active(), "taken off");
        if (way == 3) { was.c.look = was.c.lut = 0; if (looks[0].name && !recipe_slots[slot].look && base != 0) was.c.look = cfg.look; }
        seen e = snapshot(); e.c.g9_boot = was.c.g9_boot;
        if (way < 3 || way == 5) { ck(eq(&e, &was), "exactly the look from before"); ck(gr_lv == g0, "and its grain"); if (base == 4) ck(feat_lut_base(first_cube) == 1, "and the LUT's base"); }
        else { ck(!memcmp(&e.c.t_shadows, &was.c.t_shadows, sizeof(int)) && e.c.t_contrast == was.c.t_contrast && e.ab == was.ab && e.gm == was.gm && e.c.cm_s0 == was.c.cm_s0 && e.c.cm_s2 == was.c.cm_s2 && e.c.grain == was.c.grain, "nothing of the recipe stays");
               if (way == 4) ck(cfg.look == f2 && cfg.lut == 9, "a film and LUT chosen by hand since stay"); }
        menu_recipe_open(); run(200); ck(!feat_recipe_in_use() || recipe_matches_cfg(&recipe_slots[recipe_applied]), "nothing left to take off"); menu_close(); run(40);
    }
    /* applied by a build that did not remember: everything a recipe sets goes back to neutral; a damaged line; the files gone */
    feat_defaults(); feat_apply_look(); grain_apply(); { seen z = snapshot(); menu_recipe_open(); run(200); feat_recipe_select(0); run(200); menu_key(K_MENU, 0); run(60); rb[RB_SLOT] = 0; menu_recipe_open(); run(200); ck(feat_recipe_in_use() == 1, "recognised by its values"); menu_key(K_MENU, 0); run(60);
      seen e = snapshot(); e.c.g9_boot = z.c.g9_boot; ck(eq(&e, &z) && !gr_lv, "neutral"); }
    { static const char *const BAD[] = { "1,2,3", "", "9999,1", "x", "1,,", "-3" }; for (int i = 0; i < 6; i++) { memset(rb, 0, sizeof rb); rb_get(BAD[i]); ck(!rb[RB_SLOT], "damaged line ignored"); } }
    { static char keep[8][600]; menu_recipe_open(); run(200); feat_recipe_select(0); run(200); menu_key(K_MENU, 0); run(60); for (int i = 0; i < 16; i++) if (strstr(card[i].name, "NOVAREC")) card[i].used = 2; for (int i = 0; i < 16; i++) if (card[i].used == 2) card[i].used = 0, card[i].name[31] = 'x';
      menu_recipe_open(); run(200); ck(!feat_recipe_has_entries() && feat_recipe_in_use() == 1, "files gone, still in use"); menu_key(K_MENU, 0); run(60); ck(!feat_recipe_in_use() && !cfg.look && !cfg.t_contrast, "taken off without the file"); for (int i = 0; i < 16; i++) if (card[i].name[31] == 'x') card[i].used = 1, card[i].name[31] = 0; }
    /* "Reset look adjustments": from every single adjustment, over a recipe an older build left behind, and with a recipe in use */
    #define RESET() { ck(feat_look_adjusted(), "seen as adjusted"); feat_look_reset(); ck(!feat_look_adjusted(), "nothing left"); }
    for (int i = 0; i < 37; i++) {
        feat_defaults(); recipe_applied = -1; cfg.look = f2; cfg.lut = 9; feat_apply_look(); grain_apply(); ck(!feat_look_adjusted(), "defaults: nothing adjusted"); seen was = snapshot(); int g0 = gr_lv;
        if (i < 27) *RB_VAR_P[i] = i == 0 ? 0 : i == 4 ? 1 : 3; else if (i < 35) cm_l[i - 27] = 10; else if (i == 35) cfg.look_strength = 70; else ui_lut_strength = 40;
        feat_apply_look(); grain_apply(); RESET(); seen e = snapshot(); e.c.g9_boot = was.c.g9_boot; ck(eq(&e, &was) && gr_lv == g0, "exactly the plain film and LUT");
    }
    for (int slot = 0; slot < 7; slot++) for (int known = 0; known < 2; known++) {
        if (slot == 3 || slot == 4) continue;
        feat_defaults(); recipe_applied = -1; memset(rb, 0, sizeof rb); n_base = 0; cfg.look = f2; cfg.t_contrast = 20; cfg.look_strength = 60; feat_apply_look(); grain_apply();
        menu_recipe_open(); run(200); feat_recipe_select(slot); run(200); menu_key(K_MENU, 0); run(60); ck(feat_recipe_in_use() == slot + 1, "in use");
        if (!known) { rb[RB_SLOT] = 0; cfg.look = f2; cfg.film_var = 0; feat_apply_look(); }
        int lk = cfg.look, lt = cfg.lut; RESET(); ck(cfg.look == lk && cfg.lut == lt, "film and LUT stay"); ck(cfg.grain == 0 && gr_lv == feat_grain_level(), "grain: the film's own");
        if (known) { ck(feat_recipe_in_use() == slot + 1, "the recipe can still be taken off"); menu_recipe_open(); run(200); menu_key(K_MENU, 0); run(60); ck(!feat_recipe_in_use() && cfg.look == f2 && !feat_look_adjusted(), "the film from before, without adjustments"); }
        else { menu_recipe_open(); run(200); int u = feat_recipe_in_use(); ck(!u || recipe_matches_cfg(&recipe_slots[u - 1]), "no recipe left"); menu_close(); run(40);
               int o = slot == 1 ? 0 : 1; cfg.look = f2; cfg.lut = 0; feat_apply_look(); menu_recipe_open(); run(200); feat_recipe_select(o); run(200); menu_key(K_MENU, 0); run(60); ck(feat_recipe_remove() == RECIPE_E_OK && cfg.look == f2 && !feat_look_adjusted(), "the next recipe comes off clean"); }
    }
    feat_defaults(); memset(rb, 0, sizeof rb); feat_apply_look(); recipe_applied = -1; feat_apply_look();
    /* Try live on the film shelf: up / down go through the categories, empty ones are stepped over, and leaving puts the look back */
    for (int fav = 0; fav < 2; fav++) for (int way = 0; way < 4; way++) for (int dir = 0; dir < 2; dir++) {
        feat_defaults(); s9_enabled = 0; recipe_applied = -1; cfg.look = f2; cfg.t_contrast = 10; feat_apply_look(); if (fav != fav_film(fl)) fav_film_toggle(fl); run(60); seen was = snapshot(); int nr = feat_recent_count(), r0 = nr ? feat_recent_get(0) : -1;
        menu_open_at(0); run(400); menu_key(K_DISP, 0); run(200); ck(menu_compact(), "try live"); int first = cfg.look, got = 0, hops = 0, favs = 0;
        do { int touch = way == 3; if (touch) { menu_touch(360, dir ? 120 : 320, 1); for (int i = 1; i <= 10; i++) { tick += 16; menu_tick(tick); menu_touch(360, (dir ? 120 : 320) + (dir ? 20 : -20) * i, 3); } menu_touch(360, dir ? 320 : 120, 2); } else menu_key(dir ? K_UP : K_DOWN, 0);
             run(200); ck(menu_compact(), "still in try live"); int f = cfg.look, sel = menu_test_sel(); hops++; got |= 1 << (f > 0 ? can_spec(f)->shelf : SH_LUMIX); favs += f == fl;
             plan *p = (plan *)cur_plan; ck(!f || (p && (!p->lut_on || looks[f - 1].lut >= 0)), "the film of the category is live");
             menu_key(K_RIGHT, 0); run(100); ck(menu_test_sel() == sel + 1 ? cfg.look != f : cfg.look == f, "left / right: a film of the same category"); menu_key(K_LEFT, 0); run(100); } while (hops < 12);
        ck((got & 0x7e) == 0x7e, "every built-in category was reached"); ck(!fav || favs, "Favorites too"); ck(feat_recent_count() == nr && (!nr || feat_recent_get(0) == r0), "trying does not enter Recent");
        int f = cfg.look;
        if (way == 1) { menu_key(K_MENU, 0); run(300); ck(cfg.look == f, "SET keeps the film"); ck(f <= 0 || feat_recent_get(0) == f, "and it enters Recent"); menu_close(); run(60); }
        else { if (way == 2) menu_key(K_HALF, 0); else menu_key(K_DISP, 0); run(300); ck(cfg.look == f2, "the film from before"); menu_close(); run(60); seen e = snapshot(); ck(eq(&e, &was), "exactly the look from before"); }
    }
    if (fav_film(fl)) fav_film_toggle(fl);
    /* refused hooks */
    feat_defaults(); s9_enabled = 0; feat_apply_look(); seen was = snapshot(); gr_ok = 0; menu_recipe_open(); run(200); feat_recipe_select(0); run(200); ck(feat_recipe_commit(0) == RECIPE_E_APPLY, "grain hook refused: not applied"); { seen e = snapshot(); e.c.grain = was.c.grain; ck(eq(&e, &was), "grain hook refused: old look"); } menu_close();
    rec = 1; ck(menu_recipe_open() < 0 && !menu_is_open(), "not while recording"); rec = 0;
    /* a card LUT by folder: exact, by its bare name after a move, two of the same name */
    feat_recipe_cancel(); { recipe_slot r; n_dirs = 2; strcpy(card_dir[0], "BW"); strcpy(card_dir[1], "FILM"); clut[0].dir = 2; strcpy(clut[1].stem, "WARM"); clut[1].dir = 1;
      static const struct { const char *n; int at; } W[] = { { "card:FILM\\WARM.CUB", 0 }, { "card:BW\\WARM.CUB", 1 }, { "card:WARM.CUB", -1 }, { "card:NONE\\WARM.CUB", -1 }, { "card:A\\B\\C.CUB", -1 }, { "card:\\WARM.CUB", -1 }, { "card:FILM\\.CUB", -1 }, { "card:LONGFOLDR\\WARM.CUB", -1 }, { "card:LONGNAMES.CUB", -1 } };
      for (int i = 0; i < 9; i++) { recipe(1, "-", W[i].n, "camera", 50, "0,0", "0,0", "0,0,0,0,0,0", "0,0,0,0,0,0,0,0"); recipe_read_slot(0, &r); ck(W[i].at < 0 ? r.status != RECIPE_ST_VALID : r.status == RECIPE_ST_VALID && r.lut_idx == first_cube + 1 + W[i].at, W[i].n); }
      strcpy(clut[1].stem, "OTHER"); recipe(1, "-", "card:WARM.CUB", "camera", 50, "0,0", "0,0", "0,0,0,0,0,0", "0,0,0,0,0,0,0,0"); recipe_read_slot(0, &r); ck(r.status == RECIPE_ST_VALID && r.lut_idx == first_cube + 1, "moved into a folder: found by its name"); }
    printf("test_recipes: %d checks, %d failed\n", checks, fails); return fails != 0;
}
