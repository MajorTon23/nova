/* cardlut.inc -- the .cube files of the card (a:\LUTS\*.CUB), included by feat.c.
 * The names used to share lut_name[] with the pack: 11 places, filled in directory order. They now have a list of their
 * own (16 bytes a file), read once per scan, sorted, and numbered after the pack, the built-in tables and the .GX3 files.
 * A file is known by its key: name + size + time of its last change. Converted tables are kept by key, so a file changed
 * on the PC under the same name is read again, and an unchanged one is not converted twice when the card comes back.
 * Every folder of a:\LUTS (one level, a name of up to 8 characters without a dot) is a category of the Live LUT list. Its
 * files are saved as FOLDER\NAME; a saved name without folder still finds the file after it was moved into one. */
#define MAXCARD 255
static cube_ent clut[MAXCARD]; static int n_cubes, first_cube, n_card_over;     /* n_card_over: files on the card beyond MAXCARD */
#define MAXDIRS 24
static char card_dir[MAXDIRS][9]; static int n_dirs, n_dirs_over;                 /* clut[].dir = 1 + number here, 0 = LUTS itself */
typedef char cube_ent_is_16[sizeof(cube_ent) == 16 ? 1 : -1];
#define CARD_ID_LEN 20                                                          /* as saved in NOVA.SAV: the name without .CUB, FOLDER\NAME in a folder (at most 17) */
#define CARD_KEY_LEN 22                                                         /* the same with .CUB: the per-file base */
#define ST_ERR 0x1f                                                             /* clut[].st: -CUBE_E_* of the last conversion */
#define ST_VLOG 0x20                                                            /* its TITLE mentions V-Log */
static int card_at(int idx) { return idx >= first_cube && idx - first_cube < n_cubes ? idx - first_cube : -1; }
const char *lut_nm(int idx) { int c = card_at(idx); return c >= 0 ? clut[c].stem : idx >= 0 && idx < first_cube ? lut_name[idx] : ""; }
int feat_lut_group(int idx) { return card_at(idx) >= 0 ? LUT_GROUP_CARD : lut_group[idx]; }
int feat_lut_over(void) { return n_card_over; }
int feat_lut_dirs(void) { return n_dirs; } int feat_lut_dirs_over(void) { return n_dirs_over; }
const char *feat_lut_dir_name(int d) { return d > 0 && d <= n_dirs ? card_dir[d - 1] : ""; }
int feat_lut_dir(int idx) { int c = card_at(idx); return c >= 0 ? clut[c].dir : 0; }
int feat_lut_error(int idx) { int c = card_at(idx); return c >= 0 ? clut[c].st & ST_ERR : 0; }
static char id_char(char c) { return (u8)c < 32 || c == 127 || c == '|' || c == '=' ? '_' : c; }   /* '|' and '=' separate things in NOVA.SAV */
static void lut_id(int idx, char *d)                                            /* the name a LUT is saved by */
{
    int c = card_at(idx), k = 0; const char *q = lut_nm(idx);
    if (c >= 0 && clut[c].dir) { for (const char *p = card_dir[clut[c].dir - 1]; *p; p++) d[k++] = id_char(*p); d[k++] = '\\'; }
    for (; *q && k < CARD_ID_LEN - 1; q++) d[k++] = c >= 0 ? id_char(*q) : *q; d[k] = 0;
}
static int lut_same(const char *a, const char *b);
static int lut_find_from(int i, const char *name) { char id[CARD_ID_LEN]; for (; i < n_luts; i++) { lut_id(i, id); if (lut_same(id, name)) return i + 1; } return 0; }
static int lut_find(int from, const char *name)   /* saved name -> 1-based number, 0 = not here */
{
    int f = lut_find_from(from, name), n = 0; if (f) return f;
    const char *s = name; int in_dir = 0; for (const char *q = name; *q; q++) if (*q == '\\') { s = q + 1; in_dir = 1; }
    for (int c = 0; c < n_cubes; c++) { const char *q = clut[c].stem; int k = 0; while (q[k] && id_char(q[k]) == s[k]) k++; if (!q[k] && !s[k] && !n++) f = first_cube + c + 1; }
    return in_dir && n > 1 ? 0 : f;               /* moved to another folder: only if there is no doubt which one it is */
}
static void card_path(char *d, int c) { cube_ent_path(d, clut[c].dir ? card_dir[clut[c].dir - 1] : 0, &clut[c]); }
static int ci_cmp(const char *a, const char *b) { for (;; a++, b++) { int x = (u8)*a, y = (u8)*b; if (x >= 'a' && x <= 'z') x -= 32; if (y >= 'a' && y <= 'z') y -= 32; if (x != y) return x - y; if (!x) return 0; } }
static void ent_sort(cube_ent *e, int n)
{
    for (int g = n / 2; g > 0; g /= 2) for (int i = g; i < n; i++) { cube_ent t = e[i]; int j = i; for (; j >= g && ci_cmp(e[j - g].stem, t.stem) > 0; j -= g) e[j] = e[j - g]; e[j] = t; }
}
static void ent_key(cube_ent *e, const char *dir)
{
    u32 h = e->key; for (int s = 0; s < 2; s++) for (const char *q = s ? e->stem : dir; *q; q++) h = (h ^ (u32)(*q >= 'a' && *q <= 'z' ? *q - 32 : *q)) * 0x01000193u;
    e->key = h ? h : 1;
}
#define SCAN_MAX 2048
static int scan_dir(int d, const char *name, cube_ent *l, int n, void *work, u32 wl)   /* adds one folder's files, sorted */
{
    int k = cube_scan(name, 0, l + n, SCAN_MAX - n, work, wl); if (k < 0) k = 0;
    ent_sort(l + n, k); for (int i = n; i < n + k; i++) { l[i].dir = (u8)d; ent_key(&l[i], name ? name : ""); }
    return n + k;
}
static void card_scan(void)
{
    static char names[MAXDIRS][9];
    u32 wl; cube_ent *l = (cube_ent *)p_scratch(&wl); u32 lb = SCAN_MAX * sizeof *l; void *w = (u8 *)l + lb; wl -= lb;   /* the band buffer: the list first, then the firmware's entries */
    int nd = cube_scan(0, 1, l, SCAN_MAX, w, wl); if (nd < 0) nd = 0;
    ent_sort(l, nd); n_dirs_over = nd > MAXDIRS ? nd - MAXDIRS : 0; if (nd > MAXDIRS) nd = MAXDIRS;
    for (int d = 0; d < nd; d++) p_memcpy(names[d], l[d].stem, 9);
    int n = scan_dir(0, 0, l, 0, w, wl); for (int d = 0; d < nd; d++) n = scan_dir(d + 1, names[d], l, n, w, wl);
    n_card_over = n > MAXCARD ? n - MAXCARD : 0; if (n > MAXCARD) n = MAXCARD;
    for (int i = 0; i < n; i++) for (int k = 0; k < n_cubes; k++) if (clut[k].key == l[i].key) {   /* unchanged: what is known about it stays, a read error is tried again */
        int e = clut[k].st & ST_ERR; l[i].st = (u8)(e == -CUBE_E_OPEN || e == -CUBE_E_READ ? clut[k].st & ~ST_ERR : clut[k].st); break; }
    p_memcpy(clut, l, (u32)n * sizeof *l); n_cubes = n; p_memcpy(card_dir, names, sizeof names); n_dirs = nd;
}
/* ---- converted tables, by key. Filled in the background (menu closed), in this order: the selected LUT, favourites, the
 * ones used last, the ones around the last highlighted row, then the list from the top. */
#define CUBE_CACHE 16
#define CC_RECENT 4
static u8 cube_cache[CUBE_CACHE][1641] __attribute__((aligned(4)));   /* 2187 values of 6 bits; holds the old look while the recipe picker is open (recipes.inc) */
static u32 cc_key[CUBE_CACHE], cc_use[CUBE_CACHE], cc_clock; static int cc_dirty, cc_lut, cc_want = -1;
static int cube_preview_only;
static void pk6(u8 *d, const u8 *t) { u32 acc = 0; int nb = 0, o = 0; for (int i = 0; i < 2187; i++) { acc |= (u32)(t[i] & 63) << nb; nb += 6; while (nb >= 8) { d[o++] = (u8)acc; acc >>= 8; nb -= 8; } } if (nb) d[o] = (u8)acc; }
static void up6(u8 *t, const u8 *d) { u32 acc = 0; int nb = 0, o = 0; for (int i = 0; i < 2187; i++) { while (nb < 6) { acc |= (u32)d[o++] << nb; nb += 8; } t[i] = (u8)(acc & 63); acc >>= 6; nb -= 6; } }
static void cube_cache_reset(void) { for (int i = 0; i < CUBE_CACHE; i++) cc_key[i] = cc_use[i] = 0; cc_dirty = 1; }
static int cc_find(int c) { for (int i = 0; i < CUBE_CACHE; i++) if (cc_key[i] == clut[c].key) return i; return -1; }
static int card_fav(int c);
static int cc_plan(int *slot)                     /* the next file to convert (-1 = nothing to do) and the slot for it */
{
    short t[CUBE_CACHE]; int n = 0; u32 done = 0;
#define ADD(c_) do { int c__ = (c_), d__ = 0; if (c__ >= 0 && c__ < n_cubes && n < CUBE_CACHE && !(clut[c__].st & ST_ERR)) { for (int q = 0; q < n; q++) d__ |= t[q] == c__; if (!d__) t[n++] = (short)c__; } } while (0)
    ADD(card_at(cfg.lut - 1));
    for (int c = 0; c < n_cubes && n < CUBE_CACHE; c++) if (card_fav(c)) ADD(c);
    for (int r = 0; r < CC_RECENT; r++) { int b = -1; for (int i = 0; i < CUBE_CACHE; i++) if (cc_key[i] && cc_use[i] && !(done & (1u << i)) && (b < 0 || cc_use[i] > cc_use[b])) b = i;
        if (b < 0) break; done |= 1u << b; for (int c = 0; c < n_cubes; c++) if (clut[c].key == cc_key[b]) { ADD(c); break; } }
    if (cc_want >= 0) for (int k = 0; k < 7; k++) ADD(cc_want + (k & 1 ? (k + 1) / 2 : -k / 2));
    int asked = n; for (int c = 0; c < n_cubes && n < CUBE_CACHE; c++) ADD(c);
#undef ADD
    int next = -1, q = 0; for (; q < n; q++) if (cc_find(t[q]) < 0) { next = t[q]; break; }
    if (next < 0) return -1;
    if (q >= asked) { for (int i = 0; i < CUBE_CACHE; i++) if (!cc_key[i]) { *slot = i; return next; } return -1; }   /* the top of the list only fills free places */
    for (int i = 0; i < CUBE_CACHE; i++) { int keep = 0; for (int q = 0; q < n; q++) keep |= cc_key[i] == clut[t[q]].key; if (!keep) { *slot = i; return next; } }
    return -1;
}
static int recipe_active;
static void cc_store(int c, const u8 *tab)        /* a table converted because it was used */
{
    if (recipe_active) return;                    /* the storage holds the look from before the picker */
    int s = cc_find(c); u32 best = 0xffffffffu;
    if (s < 0) for (int i = 0; i < CUBE_CACHE; i++) {                           /* a free slot, else the one used longest ago; favourites last */
        u32 v = cc_key[i] ? cc_use[i] + 1 : 0;
        for (int k = 0; v && k < n_cubes; k++) if (clut[k].key == cc_key[i] && card_fav(k)) v |= 0x80000000u;
        if (v < best) { best = v; s = i; } }
    pk6(cube_cache[s], tab); cc_key[s] = clut[c].key; cc_use[s] = ++cc_clock; cc_dirty = 1;
}
static int has_vlog(const char *t);
static void card_mark(int c, int rc, const char *title)
{
    if (rc != CUBE_E_ABORT) clut[c].st = (u8)((rc < 0 ? -rc : 0) | (rc == CUBE_OK ? (has_vlog(title) ? ST_VLOG : 0) : clut[c].st & ST_VLOG));
}
static int card_convert(int c, u8 *dst, int lift, u32 tail)   /* tail: bytes at the end of the band buffer that hold dst */
{
    char path[CUBE_PATH_LEN], title[64]; u32 wl; void *w = p_scratch(&wl); card_path(path, c); title[0] = 0;
    int rc = cube_convert(path, dst, lift ? CUBE_VLOG_LIFT : 0, w, wl - tail, title); title[63] = 0;
    card_mark(c, rc, title); return rc;
}
static int card_table(int c, u8 *dst)
{
    int s = recipe_active ? -1 : cc_find(c);
    if (s >= 0) { up6(dst, cube_cache[s]); if (!cube_preview_only) { cc_use[s] = ++cc_clock; } return 1; }
    if (cube_preview_only) return 0;                                    /* the menu preview never parses (lag on the camera) */
    if (card_convert(c, dst, 0, 0) != CUBE_OK) return 0;
    cc_store(c, dst); return 1;
}
/* the menu asks: is the table there? The row is remembered, its neighbourhood is converted next */
int feat_lut_ready(int idx) { int c = card_at(idx); if (c < 0) return 1; if (cc_want != c) { cc_want = c; cc_dirty = 1; } return !recipe_active && cc_find(c) >= 0; }
static u32 cc_key_t;                              /* last key: a conversion takes seconds on the camera, keys come first */
static int keys_busy(void)                        /* a key is down. A state that stays the same for 3 s is a switch or a stuck key, not a press; the shutter button always counts */
{
    static u32 last, t; u32 k = nova_raw_keys(), now = p_ticks(); if (k != last) { last = k; t = now; }
    return (k & 0x03) || (k && now - t < 3000u);
}
static int cc_stop(void) { if (!keys_busy()) return 0; cc_key_t = p_ticks(); return 1; }
static int cube_cache_pending(void) { if (cc_lut != cfg.lut) { cc_lut = cfg.lut; cc_dirty = 1; } return cc_dirty && n_cubes > 0; }
static void cube_cache_step(void)                 /* converts at most one file */
{
    extern int nova_fs_ok(void); int s = 0, c;
    if (!cube_cache_pending() || recipe_active || !nova_fs_ok() || (cc_key_t && p_ticks() - cc_key_t < 1500u)) return;
    if ((c = cc_plan(&s)) < 0) { cc_dirty = 0; return; }
    u32 wl; u8 *tab = (u8 *)p_scratch(&wl) + (wl - 2560u);              /* the table in the band buffer's tail (no BSS) */
    cube_poll = cc_stop; int rc = card_convert(c, tab, 0, 2560u); cube_poll = 0;
    if (rc == CUBE_OK) { pk6(cube_cache[s], tab); cc_key[s] = clut[c].key; cc_use[s] = 0; }
}
/* ---- the highlighted LUT, converted while the menu is open ("LUT previews in the menu", off by default): a step of
 * PREP_MS per menu tick, only while no key is down. Its memory is leased from the camera (p_lease) while the list is shown:
 * the band buffer belongs to the menu's own drawing. Refused (recording, camera short of memory): the preview waits for the
 * closed menu, as without this option. */
#define PREP_MS 25u
#define PREP_WORK 0x4000u                         /* enough for 33 points a side (16,104 bytes); 65 need CUBE_WORK_SIZE */
typedef struct { cube_job j; u32 key; char path[CUBE_PATH_LEN], title[64]; u8 tab[2188]; u32 work_len; u32 work[]; } prep_t;
static prep_t *prep; static u32 prep_no;          /* prep_no: when the memory was refused */
void feat_lut_prepare_end(void) { if (prep) p_unlease(prep); prep = 0; }
void feat_lut_prepare_forget(void) { prep = 0; }  /* warm restart: the camera's pools were made again */
int feat_lut_prepare(int idx)                     /* 0..99 % done, 100 = the table is there, -1 = not now */
{
    extern int nova_fs_ok(void); int c = card_at(idx);
    if (c < 0 || feat_lut_ready(idx)) return 100;
    if (!cfg.lut_prep || recipe_active || (clut[c].st & ST_ERR) || !nova_fs_ok()) return -1;
    if (!prep) {
        if (prep_no && p_ticks() - prep_no < 3000u) return -1;
        u32 n = CUBE_WORK_SIZE; prep = (prep_t *)p_lease(sizeof *prep + n); if (!prep) { n = PREP_WORK; prep = (prep_t *)p_lease(sizeof *prep + n); }
        if (!prep) { prep_no = p_ticks(); return -1; }
        prep_no = 0; prep->key = 0; prep->work_len = n;
    }
    int rc = CUBE_MORE;
    if (prep->key != clut[c].key) { prep->key = clut[c].key; card_path(prep->path, c); rc = cube_begin(&prep->j, prep->path, prep->tab, 0, prep->work, prep->work_len, prep->title); if (!rc) rc = CUBE_MORE; }
    if (rc == CUBE_MORE && !keys_busy()) rc = cube_step(&prep->j, PREP_MS);
    if (rc == CUBE_MORE) { u32 z = (u32)(prep->j.fsz > 0 ? prep->j.fsz : 1) / 100u + 1u, p = prep->j.pos / z; if (prep->j.open) { p_fclose(); prep->j.open = 0; } return p > 99 ? 99 : (int)p; }
    prep->key = 0; if (rc == CUBE_E_WORK && prep->work_len < CUBE_WORK_SIZE) return -1;      /* a big one: closed menu */
    prep->title[63] = 0; card_mark(c, rc, prep->title); if (rc != CUBE_OK) return -1;
    cc_store(c, prep->tab); return 100;
}
int feat_lut_preparing(void) { return prep && prep->key; }
