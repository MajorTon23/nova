/* ---------- NOVA Recipe v1: strict, read-only sparse look picker (a:\NOVAREC\R1.NVR .. R8.NVR) ----------
 * Interface shared with MINH-99 (Android exporter). Camera owns the reader, asset resolution and catalog rules.
 * Parse is independent of cfg_parse: exact field order/count, strict decimal syntax, no clamping, CRC-32/ISO-HDLC.
 * Included by feat.c. Ported from Minh9897/nova@f7f022e (NOVA 1.1.0; original author Minh9897), adapted to this base:
 *   - putting the old look back re-applies it from the saved tables (no card access), so the Photo Style curves and colour
 *     families of the previewed look go too; every table keeps a serial of its own (the camera skips a repeated one);
 *   - the list opens without converting every card LUT: a damaged .cube is reported when it is previewed.
 * A picker session snapshots the committed state first; previews and failed commits restore it without reading the
 * removed card. The rollback snapshot lives in the .cube cache storage (cache invalidated while the picker is open). */
typedef struct {
    u8 status, lut_kind;                    /* status RECIPE_ST_*; lut_kind 0 none, 1 builtin, 2 card */
    u8 base_vlog, variant, film_wb, grain, grain_type, strength, opacity;
    signed char wb_ab, wb_gm;
    signed char tone[6], sat[8], hue[8];
    short look;                             /* 1..n_looks, 0 = none */
    short lut_idx;                          /* 1-based index in the current LUT list, 0 = none */
    u16 raw_len; u32 raw_hash;
    char name[25], err[40];
} recipe_slot;

typedef struct __attribute__((may_alias)) {
    config cfg_save;
    int ui_lut_strength_save, film_wb_save, wb_ab_save, wb_gm_save;
    int film_key_save, film_ok_save, lut_loaded_save, lut_loaded_base_save;
    int look_stash_save, stash_on_save, auto_look_save, auto_lut_save, lut_before_save;
    int grain_session_save;
    int n_base_save; char base_name_save[MAXBASE][CARD_KEY_LEN]; u8 base_val_save[MAXBASE];
    u8 film_tab_save[2187], lut_tab_save[2187];
} recipe_bak;
typedef char recipe_bak_fits[(sizeof(recipe_bak) <= sizeof cube_cache) ? 1 : -1];

static recipe_slot recipe_slots[NOVA_RECIPES];
static u8 recipe_io[513];
static int recipe_applied = -1, recipe_sel, recipe_preview_state, recipe_preview_slot, recipe_pending_slot, recipe_bypass;
static u32 recipe_pending_t, recipe_card_seen;
static char recipe_msg[80];

static void recipe_msg_set(const char *s)
{
    int i = 0; if (!s) s = "";
    while (s[i] && i < 78) { recipe_msg[i] = s[i]; i++; }
    recipe_msg[i] = 0;
}
static void recipe_err(recipe_slot *r, const char *s)
{
    int i = 0; if (!s) s = "";
    while (s[i] && i < 38) { r->err[i] = s[i]; i++; }
    r->err[i] = 0;
}
static int rcp_len(const char *s) { int n = 0; while (s[n]) n++; return n; }
static int rcp_eq(const char *a, const char *b)
{
    int i = 0; while (a[i] && a[i] == b[i]) i++; return a[i] == 0 && b[i] == 0;
}
static int rcp_upc(int c) { return (c >= 'a' && c <= 'z') ? c - 32 : c; }
static int rcp_eq_ci(const char *a, const char *b)
{
    int i = 0; while (a[i] && rcp_upc((u8)a[i]) == rcp_upc((u8)b[i])) i++; return a[i] == 0 && b[i] == 0;
}
static int rcp_streq_n(const char *s, const u8 *v, int n)
{
    int i = 0; while (i < n && s[i]) { if ((u8)s[i] != v[i]) return 0; i++; } return i == n && s[i] == 0;
}
static u32 rcp_crc32(const u8 *p, int n)
{
    u32 c = 0xffffffffu;
    for (int i = 0; i < n; i++) {
        c ^= p[i];
        for (int k = 0; k < 8; k++) c = (c >> 1) ^ (0xedb88320u & (0u - (c & 1u)));
    }
    return c ^ 0xffffffffu;
}
static int rcp_uint(const u8 *v, int n, int lo, int hi, int *out)
{
    int i = 0, neg = 0, val = 0;
    if (n <= 0) return 0;
    if (v[0] == '-') { neg = 1; i = 1; }
    else if (v[0] == '+') return 0;
    if (i >= n) return 0;
    if (v[i] == '0') { if (i + 1 != n) return 0; val = 0; if (neg) return 0; }
    else {
        if (v[i] < '1' || v[i] > '9') return 0;
        for (; i < n; i++) {
            if (v[i] < '0' || v[i] > '9') return 0;
            val = val * 10 + (v[i] - '0');
            if (val > 1000000) return 0;                 /* overflow: reject, never clamp */
        }
        if (neg) val = -val;
    }
    if (val < lo || val > hi) return 0;
    *out = val; return 1;
}
static int rcp_ints(const u8 *v, int n, const signed char *lo, const signed char *hi, int count, int *out)
{
    int at = 0;
    for (int k = 0; k < count; k++) {
        int i = at; while (i < n && v[i] != ',') i++;
        if (k + 1 < count && i >= n) return 0;
        if (k + 1 == count && i < n) return 0;           /* too many fields */
        if (!rcp_uint(v + at, i - at, lo[k], hi[k], &out[k])) return 0;
        if (k + 1 < count) { if (i >= n || v[i] != ',') return 0; at = i + 1; if (at >= n) return 0; }
        else at = i;
    }
    return at == n;
}
static int rcp_line(const u8 *buf, int n, int *pos, const char *key, const u8 **val, int *vlen, int *line_start)
{
    int p = *pos, klen = rcp_len(key);
    if (p >= n) return 0;
    int e = p; while (e < n && buf[e] != '\n') e++;
    if (e >= n) return 0;
    if (e - p < klen + 1 || buf[p + klen] != '=') return 0;
    for (int i = 0; i < klen; i++) if (buf[p + i] != (u8)key[i]) return 0;
    if (line_start) *line_start = p;
    *val = buf + p + klen + 1; *vlen = e - (p + klen + 1); *pos = e + 1;
    return 1;
}
static void rcp_clear_slot(recipe_slot *r) { p_memset(r, 0, sizeof *r); }

/* Resolve a strict recipe into r. Returns 0 ok, else r->err has the reason. */
static int rcp_parse(const u8 *buf, int n, recipe_slot *r)
{
    p_memset(r, 0, sizeof *r);
    if (n <= 0) { recipe_err(r, "Empty file"); return -1; }
    if (n > 512) { recipe_err(r, "Too large (>512 bytes)"); return -1; }
    if (buf[n - 1] != '\n') { recipe_err(r, "Missing final LF"); return -1; }
    for (int i = 0; i < n; i++) {
        if (buf[i] == '\n') continue;
        if (buf[i] < 0x20 || buf[i] > 0x7e) { recipe_err(r, "Non-ASCII or CR/BOM"); return -1; }
    }
    if (n < 14 || buf[0] != 'N' || buf[1] != 'O' || buf[2] != 'V' || buf[3] != 'A' || buf[4] != '-' ||
        buf[5] != 'R' || buf[6] != 'E' || buf[7] != 'C' || buf[8] != 'I' || buf[9] != 'P' || buf[10] != 'E' ||
        buf[11] != '/' || buf[12] != '1' || buf[13] != '\n') { recipe_err(r, "Bad header or version"); return -1; }
    int pos = 14; const u8 *v; int vl;
    /* name */
    if (!rcp_line(buf, n, &pos, "name", &v, &vl, 0)) { recipe_err(r, "Bad name line"); return -1; }
    if (vl < 1 || vl > 24 || v[0] == ' ' || v[vl - 1] == ' ') { recipe_err(r, "Bad name"); return -1; }
    for (int i = 0; i < vl; i++) {
        int c = v[i];
        if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == ' ' || c == '-' || c == '_')) { recipe_err(r, "Bad name character"); return -1; }
        r->name[i] = (char)c;
    }
    r->name[vl] = 0;
    /* film */
    if (!rcp_line(buf, n, &pos, "film", &v, &vl, 0)) { recipe_err(r, "Bad film line"); return -1; }
    if (vl == 1 && v[0] == '-') r->look = 0;
    else {
        if (vl < 1 || vl > 63) { recipe_err(r, "Bad film name length"); return -1; }
        int found = -1, count = 0;
        for (int i = 0; i < n_looks; i++) if (rcp_streq_n(looks[i].name, v, vl)) { found = i + 1; count++; }
        if (count == 0) { recipe_err(r, "Unknown film"); return -1; }
        if (count > 1) { recipe_err(r, "Ambiguous film name"); return -1; }
        r->look = (short)found;
    }
    /* variant */
    if (!rcp_line(buf, n, &pos, "variant", &v, &vl, 0)) { recipe_err(r, "Bad variant line"); return -1; }
    if (r->look == 0) {
        if (!(vl == 1 && v[0] == '-')) { recipe_err(r, "Variant requires a film"); return -1; }
        r->variant = 0;
    } else if (vl == 1 && v[0] == '-') r->variant = 0;
    else {
        int found = 0, count = 0, nv = feat_film_nvar(r->look);
        for (int k = 1; k <= nv; k++) {
            const char *vn = feat_film_var_name(r->look, k);
            if (rcp_eq(vn, "-")) continue;
            if (rcp_streq_n(vn, v, vl)) { found = k; count++; }
        }
        if (count == 0) { recipe_err(r, n_pack_luts == 0 ? "Missing film LUT pack" : "Unknown variant"); return -1; }
        if (count > 1) { recipe_err(r, "Ambiguous variant name"); return -1; }
        r->variant = (u8)found;
    }
    /* strength */
    { int sv = 0; if (!rcp_line(buf, n, &pos, "strength", &v, &vl, 0) || !rcp_uint(v, vl, 0, 100, &sv)) { recipe_err(r, "Bad strength"); return -1; } r->strength = (u8)sv; }
    /* lut */
    if (!rcp_line(buf, n, &pos, "lut", &v, &vl, 0)) { recipe_err(r, "Bad lut line"); return -1; }
    r->lut_kind = 0; r->lut_idx = 0;
    if (vl == 1 && v[0] == '-') { /* none */ }
    else if (vl > 8 && v[0] == 'b' && v[1] == 'u' && v[2] == 'i' && v[3] == 'l' && v[4] == 't' && v[5] == 'i' && v[6] == 'n' && v[7] == ':') {
        int nl = vl - 8;
        if (nl < 1 || nl > 19 || v[8] == ' ' || v[vl - 1] == ' ') { recipe_err(r, "Bad built-in LUT name"); return -1; }
        for (int i = 0; i < nl; i++) if (v[8 + i] < 0x20 || v[8 + i] > 0x7e) { recipe_err(r, "Bad built-in LUT name"); return -1; }
        int lim = n_pack_luts + N_VLOG_LUTS; if (lim > n_luts) lim = n_luts;
        int found = -1, count = 0;
        for (int i = 0; i < lim; i++) if (rcp_streq_n(lut_name[i], v + 8, nl)) { found = i + 1; count++; }
        if (count == 0) { recipe_err(r, n_pack_luts == 0 ? "Missing LUT pack" : "Unknown built-in LUT"); return -1; }
        if (count > 1) { recipe_err(r, "Ambiguous built-in LUT"); return -1; }
        r->lut_kind = 1; r->lut_idx = (short)found;
    }
    else if (vl > 5 && v[0] == 'c' && v[1] == 'a' && v[2] == 'r' && v[3] == 'd' && v[4] == ':') {
        int nl = vl - 5;
        if (nl < 5 || nl > 21 || v[vl - 1] != 'B' || v[vl - 2] != 'U' || v[vl - 3] != 'C' || v[vl - 4] != '.') { recipe_err(r, "Bad card LUT name"); return -1; }
        int stem = nl - 4, sl = -1;                                       /* NAME.CUB, or FOLDER\NAME.CUB for one file among equal names */
        for (int i = 0; i < stem; i++) {
            int c = v[5 + i];
            if (c == '\\' && sl < 0 && i > 0) { sl = i; continue; }
            if (!((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_')) { recipe_err(r, "Bad card LUT stem"); return -1; }
        }
        if (stem - sl - 1 > 8 || stem - sl - 1 < 1 || sl > 8) { recipe_err(r, "Bad card LUT name"); return -1; }
        char want[CARD_ID_LEN]; for (int i = 0; i < stem; i++) want[i] = (char)v[5 + i]; want[stem] = 0;
        int found = -1, count = 0;
        for (int c = 0; c < n_cubes; c++) { char id[CARD_ID_LEN]; lut_id(first_cube + c, id); if (rcp_eq_ci(id, want)) { found = c; count++; } }
        if (!count && sl < 0) for (int c = 0; c < n_cubes; c++) if (rcp_eq_ci(clut[c].stem, want)) { found = c; count++; }   /* the file was moved into a folder */
        if (count == 0) { recipe_err(r, "Missing LUT asset"); return -1; }
        if (count > 1) { recipe_err(r, "Ambiguous LUT asset"); return -1; }
        int idx = first_cube + found + 1;
        if (idx > n_luts) { recipe_err(r, "LUT capacity full (MAXLUT)"); return -1; }
        r->lut_kind = 2; r->lut_idx = (short)idx;
    }
    else { recipe_err(r, "Bad lut value"); return -1; }
    /* base */
    if (!rcp_line(buf, n, &pos, "base", &v, &vl, 0)) { recipe_err(r, "Bad base line"); return -1; }
    if (vl == 6 && v[0] == 'c' && v[1] == 'a' && v[2] == 'm' && v[3] == 'e' && v[4] == 'r' && v[5] == 'a') r->base_vlog = 0;
    else if (vl == 4 && v[0] == 'v' && v[1] == 'l' && v[2] == 'o' && v[3] == 'g') r->base_vlog = 1;
    else { recipe_err(r, "Bad base"); return -1; }
    /* lut opacity */
    int oph = 255; if (!rcp_line(buf, n, &pos, "lut_opacity", &v, &vl, 0) || !rcp_uint(v, vl, 0, 100, &oph)) { recipe_err(r, "Bad lut_opacity"); return -1; }
    r->opacity = (u8)oph;
    /* film WB */
    int fw = 0; if (!rcp_line(buf, n, &pos, "film_wb", &v, &vl, 0) || !rcp_uint(v, vl, 0, 1, &fw)) { recipe_err(r, "Bad film_wb"); return -1; }
    r->film_wb = (u8)fw;
    /* WB shifts */
    int wb[2]; static const signed char WB_LO[2] = { -12, -12 }, WB_HI[2] = { 12, 12 };
    if (!rcp_line(buf, n, &pos, "wb", &v, &vl, 0) || !rcp_ints(v, vl, WB_LO, WB_HI, 2, wb)) { recipe_err(r, "Bad wb"); return -1; }
    r->wb_ab = (signed char)wb[0]; r->wb_gm = (signed char)wb[1];
    /* grain level,type */
    int gr[2]; static const signed char GR_LO[2] = { 0, 0 }, GR_HI[2] = { 4, 1 };
    if (!rcp_line(buf, n, &pos, "grain", &v, &vl, 0) || !rcp_ints(v, vl, GR_LO, GR_HI, 2, gr)) { recipe_err(r, "Bad grain"); return -1; }
    r->grain = (u8)gr[0]; r->grain_type = (u8)gr[1];
    /* tone */
    int tn[6]; static const signed char T_LO[6] = { -50, -50, -50, -50, 0, 0 }, T_HI[6] = { 50, 50, 50, 50, 30, 30 };
    if (!rcp_line(buf, n, &pos, "tone", &v, &vl, 0) || !rcp_ints(v, vl, T_LO, T_HI, 6, tn)) { recipe_err(r, "Bad tone"); return -1; }
    for (int i = 0; i < 6; i++) r->tone[i] = (signed char)tn[i];
    /* sat */
    int st[8]; signed char S_LO[8], S_HI[8];
    for (int i = 0; i < 8; i++) { S_LO[i] = -100; S_HI[i] = 100; }
    if (!rcp_line(buf, n, &pos, "sat", &v, &vl, 0) || !rcp_ints(v, vl, S_LO, S_HI, 8, st)) { recipe_err(r, "Bad sat"); return -1; }
    for (int i = 0; i < 8; i++) r->sat[i] = (signed char)st[i];
    /* hue */
    int hu[8]; signed char H_LO[8], H_HI[8];
    for (int i = 0; i < 8; i++) { H_LO[i] = -24; H_HI[i] = 24; }
    if (!rcp_line(buf, n, &pos, "hue", &v, &vl, 0) || !rcp_ints(v, vl, H_LO, H_HI, 8, hu)) { recipe_err(r, "Bad hue"); return -1; }
    for (int i = 0; i < 8; i++) r->hue[i] = (signed char)hu[i];
    /* CRC: crc32= plus eight uppercase hex digits and LF; covers every preceding byte */
    int crc_start = pos;
    if (!rcp_line(buf, n, &pos, "crc32", &v, &vl, 0) || vl != 8) { recipe_err(r, "Bad CRC line"); return -1; }
    if (pos != n) { recipe_err(r, "Trailing bytes"); return -1; }
    u32 want = 0;
    for (int i = 0; i < 8; i++) {
        int c = v[i], d;
        if (c >= '0' && c <= '9') d = c - '0';
        else if (c >= 'A' && c <= 'F') d = c - 'A' + 10;
        else { recipe_err(r, "Bad CRC hex"); return -1; }
        want = (want << 4) | (u32)d;
    }
    if (rcp_crc32(buf, crc_start) != want) { recipe_err(r, "Bad CRC (content changed or incomplete)"); return -1; }
    /* field rules and asset resolution */
    if (r->lut_kind == 0) {
        if (r->base_vlog || r->opacity != 100) { recipe_err(r, "No LUT requires base camera and opacity 100"); return -1; }
    } else if (r->lut_kind == 1) {
        if (r->base_vlog) { recipe_err(r, "Only a card LUT may use vlog base"); return -1; }
    } else if (r->base_vlog) {
        if (r->look != 0 || r->variant != 0) { recipe_err(r, "V-Log base replaces the film"); return -1; }
    }
    if (r->look > 0) {
        int comp = feat_vlog_companion(r->look);
        if (comp >= 0) {
            if (r->lut_kind != 1 || r->base_vlog || r->lut_idx != (short)(n_pack_luts + comp + 1)) { recipe_err(r, "V-Log film needs its companion LUT explicitly"); return -1; }
        }
    }
    /* asset availability: film table, built-in LUT table, card .cube conversion */
    u32 wl = 0; u8 *scr = (u8 *)p_scratch(&wl);
    if (r->look > 0 && feat_film_is_lut(r->look)) {
        int fi = feat_film_lut_index(r->look, r->variant);
        if (fi < 0) { recipe_err(r, n_pack_luts == 0 ? "Missing film LUT pack (NOVALUTS.BIN)" : "Missing film table"); return -1; }
        if (wl < 2187u) { recipe_err(r, "Work buffer too small"); return -1; }
        if (!feat_film_table(r->look, r->variant, scr)) { recipe_err(r, n_pack_luts == 0 ? "Missing film LUT pack (NOVALUTS.BIN)" : "Missing film table"); return -1; }
    }
    if (r->lut_kind == 1) {
        int i = r->lut_idx - 1;
        if (i < 0 || i >= n_luts) { recipe_err(r, "Built-in LUT index invalid"); return -1; }
        if (wl < 2187u) { recipe_err(r, "Work buffer too small"); return -1; }
        if (!feat_lut_table(i, scr)) { recipe_err(r, (i < n_pack_luts && n_pack_luts == 0) ? "Missing LUT pack (NOVALUTS.BIN)" : "Missing built-in LUT asset"); return -1; }
    } else if (r->lut_kind == 2) {
        int c = r->lut_idx - 1 - first_cube;
        if (c < 0 || c >= n_cubes) { recipe_err(r, "Missing LUT asset"); return -1; }
        /* converted when it is previewed: eight conversions in a row would hold the menu for seconds */
    }
    return 0;
}

static void recipe_path(int slot, char *b)
{
    b[0] = 0; s_cat_raw(b, "a:\\NOVAREC\\R"); fmt_int(b + rcp_len(b), slot + 1); s_cat_raw(b, ".NVR");
}
static void recipe_read_slot(int slot, recipe_slot *out)
{
    p_memset(out, 0, sizeof *out);
    extern int nova_fs_ok(void);
    if (!nova_fs_ok()) { out->status = RECIPE_ST_BUSY; recipe_err(out, "Card busy"); return; }
    char path[24]; recipe_path(slot, path);
    if (p_fopen(path) != 0) { out->status = RECIPE_ST_EMPTY; return; }
    int sz = p_fsize();
    if (sz < 0) sz = 512;
    if (sz > 512) { p_fclose(); out->status = RECIPE_ST_INVALID; recipe_err(out, "Too large (>512 bytes)"); return; }
    if (sz == 0) { p_fclose(); out->status = RECIPE_ST_INVALID; recipe_err(out, "Empty file"); return; }
    int n = p_fread(recipe_io, (u32)sz);
    p_fclose();
    if (n < 0 || n != sz) { out->status = RECIPE_ST_UNREADABLE; recipe_err(out, n < 0 ? "Unreadable file" : "Short read"); return; }
    int prc = rcp_parse(recipe_io, n, out);
    out->raw_len = (u16)n;
    { u32 h = 0x811c9dc5u; for (int i = 0; i < n; i++) h = (h ^ recipe_io[i]) * 0x01000193u; out->raw_hash = h; }
    if (prc != 0) { out->status = RECIPE_ST_INVALID; return; }
    out->status = RECIPE_ST_VALID;
}
static int recipe_matches_cfg(const recipe_slot *r)
{
    if (!r || r->status != RECIPE_ST_VALID) return 0;
    if (cfg.look != r->look) return 0;
    if (r->look > 0 && cfg.film_var != r->variant) return 0;
    if (cfg.look_strength != (int)r->strength) return 0;
    int lidx = r->lut_kind ? (int)r->lut_idx : 0;
    if (cfg.lut != lidx) return 0;
    if (r->lut_kind == 2) { if (!feat_lut_is_card(lidx - 1) || feat_lut_base(lidx - 1) != (int)r->base_vlog) return 0; }
    else if (r->base_vlog) return 0;
    if (ui_lut_strength != (int)r->opacity) return 0;
    if (film_wb_on != (int)r->film_wb) return 0;
    if (wb_shift_ab != (int)r->wb_ab || wb_shift_gm != (int)r->wb_gm) return 0;
    if (cfg.grain != (int)r->grain || cfg.grain_type != (int)r->grain_type) return 0;
    if (cfg.t_contrast != r->tone[0] || cfg.t_shadows != r->tone[1] || cfg.t_highlights != r->tone[2] ||
        cfg.t_mid != r->tone[3] || cfg.t_black != r->tone[4] || cfg.t_white != r->tone[5]) return 0;
    if (cfg.cm_s0 != r->sat[0] || cfg.cm_s1 != r->sat[1] || cfg.cm_s2 != r->sat[2] || cfg.cm_s3 != r->sat[3] ||
        cfg.cm_s4 != r->sat[4] || cfg.cm_s5 != r->sat[5] || cfg.cm_s6 != r->sat[6] || cfg.cm_s7 != r->sat[7]) return 0;
    if (cfg.cm_h0 != r->hue[0] || cfg.cm_h1 != r->hue[1] || cfg.cm_h2 != r->hue[2] || cfg.cm_h3 != r->hue[3] ||
        cfg.cm_h4 != r->hue[4] || cfg.cm_h5 != r->hue[5] || cfg.cm_h6 != r->hue[6] || cfg.cm_h7 != r->hue[7]) return 0;
    return 1;
}
static void recipe_update_applied(void)
{
    recipe_applied = -1;
    for (int i = 0; i < NOVA_RECIPES; i++) if (recipe_matches_cfg(&recipe_slots[i])) { recipe_applied = i; break; }
}
static void recipe_scan_all(void)
{
    for (int i = 0; i < NOVA_RECIPES; i++) recipe_read_slot(i, &recipe_slots[i]);
    recipe_update_applied();
}
static void recipe_clear_slots(void) { for (int i = 0; i < NOVA_RECIPES; i++) rcp_clear_slot(&recipe_slots[i]); recipe_applied = -1; }
static recipe_bak *recipe_bak_ptr(void) { return (recipe_bak *)(void *)cube_cache; }
static void recipe_capture_bak(void)
{
    recipe_bak *B = recipe_bak_ptr();
    p_memcpy(&B->cfg_save, &cfg, sizeof cfg);
    B->ui_lut_strength_save = ui_lut_strength; B->film_wb_save = film_wb_on; B->wb_ab_save = wb_shift_ab; B->wb_gm_save = wb_shift_gm;
    B->film_key_save = film_key; B->film_ok_save = film_ok; B->lut_loaded_save = lut_loaded; B->lut_loaded_base_save = lut_loaded_base;
    B->look_stash_save = look_stash; B->stash_on_save = stash_on; B->auto_look_save = auto_look; B->auto_lut_save = auto_lut; B->lut_before_save = lut_before;
    B->grain_session_save = grain_session;
    B->n_base_save = n_base; p_memcpy(B->base_name_save, base_name, sizeof base_name); p_memcpy(B->base_val_save, base_val, sizeof base_val);
    p_memcpy(B->film_tab_save, film_tab, sizeof film_tab); p_memcpy(B->lut_tab_save, lut_tab, sizeof lut_tab);
}
static void recipe_restore_vars(void)            /* the settings and tables of the look before the picker, not applied yet */
{
    recipe_bak *B = recipe_bak_ptr();
    p_memcpy(&cfg, &B->cfg_save, sizeof cfg);
    ui_lut_strength = B->ui_lut_strength_save; film_wb_on = B->film_wb_save; wb_shift_ab = B->wb_ab_save; wb_shift_gm = B->wb_gm_save;
    film_key = B->film_key_save; film_ok = B->film_ok_save; lut_loaded = B->lut_loaded_save; lut_loaded_base = B->lut_loaded_base_save;
    look_stash = B->look_stash_save; stash_on = B->stash_on_save; auto_look = B->auto_look_save; auto_lut = B->auto_lut_save; lut_before = B->lut_before_save;
    grain_session = B->grain_session_save;
    n_base = B->n_base_save; p_memcpy(base_name, B->base_name_save, sizeof base_name); p_memcpy(base_val, B->base_val_save, sizeof base_val);
    p_memcpy(film_tab, B->film_tab_save, sizeof film_tab); p_memcpy(lut_tab, B->lut_tab_save, sizeof lut_tab);
    recipe_apply_failed = 0;
}
static int recipe_dirty;                         /* 1 = the camera has a previewed look, not the one before the picker */
static void recipe_restore_bak(void)
{
    recipe_restore_vars(); if (!recipe_dirty) return;
    recipe_skip_grain = 1; feat_apply_look(); recipe_skip_grain = 0;        /* same keys as the saved tables: nothing is read from the card */
    recipe_restore_vars(); recipe_dirty = 0;
}
/* baseline is already restored: write the candidate into cfg and apply through the standard look pipeline (grain deferred). */
static int recipe_apply_candidate(const recipe_slot *r)
{
    if (r->lut_kind == 2) {
        char nm[CARD_KEY_LEN]; card_name(r->lut_idx - 1, nm); base_store(nm, r->base_vlog);
    }
    cfg.look = r->look; cfg.film_var = (r->look > 0) ? r->variant : 0;
    cfg.look_strength = r->strength;
    cfg.lut = r->lut_kind ? r->lut_idx : 0;
    cfg.t_contrast = r->tone[0]; cfg.t_shadows = r->tone[1]; cfg.t_highlights = r->tone[2];
    cfg.t_mid = r->tone[3]; cfg.t_black = r->tone[4]; cfg.t_white = r->tone[5];
    cfg.cm_s0 = r->sat[0]; cfg.cm_s1 = r->sat[1]; cfg.cm_s2 = r->sat[2]; cfg.cm_s3 = r->sat[3];
    cfg.cm_s4 = r->sat[4]; cfg.cm_s5 = r->sat[5]; cfg.cm_s6 = r->sat[6]; cfg.cm_s7 = r->sat[7];
    cfg.cm_h0 = r->hue[0]; cfg.cm_h1 = r->hue[1]; cfg.cm_h2 = r->hue[2]; cfg.cm_h3 = r->hue[3];
    cfg.cm_h4 = r->hue[4]; cfg.cm_h5 = r->hue[5]; cfg.cm_h6 = r->hue[6]; cfg.cm_h7 = r->hue[7];
    cfg.grain = r->grain; cfg.grain_type = r->grain_type;
    film_wb_on = r->film_wb; wb_shift_ab = r->wb_ab; wb_shift_gm = r->wb_gm; ui_lut_strength = r->opacity;
    look_stash = 0; stash_on = 0; auto_look = 0; auto_lut = 0; lut_before = 0;
    recipe_skip_grain = 1; recipe_apply_failed = 0; recipe_dirty = 1;
    feat_apply_look();
    recipe_skip_grain = 0;
    int fail = recipe_apply_failed;
    if (cfg.look != r->look) fail = 1;
    if (r->look > 0 && cfg.film_var != r->variant) fail = 1;
    if (cfg.look_strength != (int)r->strength) fail = 1;
    int lidx = r->lut_kind ? (int)r->lut_idx : 0;
    if (cfg.lut != lidx) fail = 1;
    if (r->look > 0 && feat_film_is_lut(r->look)) { if (!film_ok || film_key != r->look * 8 + r->variant) fail = 1; }
    if (r->lut_kind) {
        int idx = r->lut_idx - 1;
        if (lut_loaded != idx || lut_loaded_base != feat_lut_base(idx)) fail = 1;
    }
    if (r->lut_kind == 2 && feat_lut_base(r->lut_idx - 1) != (int)r->base_vlog) fail = 1;
    if (ui_lut_strength != (int)r->opacity) fail = 1;
    int need_plan = (r->lut_kind != 0) || (r->look > 0 && feat_film_is_lut(r->look)) ||
                    (cfg.live && (cfg.look > 0 || tone_active())) || (cfg.live && cfg.look_sat) ||
                    (cfg.texture > 0 && cfg.texture <= 3) || (wb_shift_ab != 0 || wb_shift_gm != 0);
    if (need_plan && !cur_plan) fail = 1;
    if (fail) { recipe_restore_bak(); return 0; }
    return 1;
}
static int recipe_valid_count_scan(void)
{
    int n = 0; for (int i = 0; i < NOVA_RECIPES; i++) if (recipe_slots[i].status == RECIPE_ST_VALID) n++; return n;
}
static int recipe_has_entries_scan(void)
{
    for (int i = 0; i < NOVA_RECIPES; i++) if (recipe_slots[i].status != RECIPE_ST_EMPTY) return 1; return 0;
}
static void recipe_choose_after_scan(void)
{
    int sel = recipe_sel; if (sel < 0 && recipe_applied < 0 && rb[RB_SLOT]) sel = rb[RB_SLOT] - 1;
    if (sel < 0 || sel >= NOVA_RECIPES || recipe_slots[sel].status != RECIPE_ST_VALID) {
        sel = recipe_applied;
        if (sel < 0 || sel >= NOVA_RECIPES || recipe_slots[sel].status != RECIPE_ST_VALID) {
            sel = -1; for (int i = 0; i < NOVA_RECIPES && sel < 0; i++) if (recipe_slots[i].status == RECIPE_ST_VALID) sel = i;
        }
        if (sel < 0) {                                   /* no valid entry: keep a diagnostic row visible */
            if (sel < 0 && (recipe_sel < 0 || recipe_sel >= NOVA_RECIPES || recipe_slots[recipe_sel].status == RECIPE_ST_EMPTY)) {
                sel = -1; for (int i = 0; i < NOVA_RECIPES && sel < 0; i++) if (recipe_slots[i].status != RECIPE_ST_EMPTY) sel = i;
            }
            if (sel < 0) sel = (recipe_sel >= 0 && recipe_sel < NOVA_RECIPES) ? recipe_sel : 0;
        }
    }
    recipe_sel = sel;
    recipe_pending_slot = -1; recipe_preview_slot = -1; recipe_preview_state = RECIPE_PREV_NONE;
    if (!recipe_bypass && recipe_slots[sel].status == RECIPE_ST_VALID) { recipe_pending_slot = sel; recipe_pending_t = p_ticks(); recipe_preview_state = RECIPE_PREV_PENDING; }
}
int feat_recipe_open(void)
{
    if (recipe_active) feat_recipe_cancel();
    if (p_recording()) { recipe_msg_set("Recipes: not while recording"); return RECIPE_E_REC; }
    if (!nova_running() || !p_plain_shooting() || !p_arena_free() || s9_native_active()) { recipe_msg_set("Recipes unavailable in this camera mode"); return RECIPE_E_STATE; }
    { extern int nova_fs_ok(void); if (!nova_fs_ok()) { recipe_msg_set("Recipes: card busy or unavailable"); return RECIPE_E_FS; } }
    if (look_pending) { look_pending = 0; feat_apply_look(); }   /* a film chosen just before is not applied yet */
    cube_cache_reset();                                  /* cache invalidated; its storage holds the rollback snapshot */
    recipe_capture_bak(); recipe_dirty = 0;
    recipe_active = 1; recipe_sel = -1; recipe_preview_state = RECIPE_PREV_NONE; recipe_preview_slot = -1; recipe_pending_slot = -1; recipe_bypass = 0;
    recipe_scan_all();
    { extern volatile u32 nova_card_events; recipe_card_seen = nova_card_events; }
    recipe_choose_after_scan();
    recipe_msg_set(recipe_has_entries_scan() ? "" : "No recipes: copy R1.NVR .. R8.NVR to NOVAREC on the card");
    return RECIPE_E_OK;
}
void feat_recipe_cancel(void)
{
    if (!recipe_active) return;
    recipe_restore_bak();
    recipe_active = 0; recipe_pending_slot = -1; recipe_preview_slot = -1; recipe_preview_state = RECIPE_PREV_NONE; recipe_bypass = 0;
    cube_cache_reset();
}
void feat_recipe_set_bypass(int on)
{
    if (!recipe_active) return;
    on = on ? 1 : 0;
    if (on == recipe_bypass) return;
    recipe_bypass = on;
    recipe_pending_slot = -1; recipe_preview_slot = -1; recipe_preview_state = RECIPE_PREV_NONE;
    recipe_restore_bak();
    if (!on && recipe_sel >= 0 && recipe_sel < NOVA_RECIPES && recipe_slots[recipe_sel].status == RECIPE_ST_VALID) {
        recipe_pending_slot = recipe_sel; recipe_pending_t = p_ticks(); recipe_preview_state = RECIPE_PREV_PENDING;
    }
}
int feat_recipe_active(void) { return recipe_active; } int feat_recipe_bypass(void) { return recipe_bypass; }
int feat_recipe_selected(void) { return recipe_sel; }
int feat_recipe_preview_state(void) { return recipe_preview_state; }
int feat_recipe_applied_slot(void) { return recipe_applied; }
int feat_recipe_select(int slot)
{
    if (!recipe_active || slot < 0 || slot >= NOVA_RECIPES) return RECIPE_E_ARG;
    recipe_sel = slot;
    if (recipe_bypass) { recipe_pending_slot = -1; recipe_preview_slot = -1; recipe_preview_state = RECIPE_PREV_NONE; return RECIPE_E_OK; }
    if (recipe_slots[slot].status == RECIPE_ST_VALID) {
        recipe_pending_slot = slot; recipe_pending_t = p_ticks(); recipe_preview_state = RECIPE_PREV_PENDING;
        return RECIPE_E_OK;
    }
    recipe_pending_slot = -1; recipe_preview_slot = -1; recipe_preview_state = RECIPE_PREV_NONE;
    recipe_restore_bak();
    return RECIPE_E_OK;
}
void feat_recipe_tick(u32 now, int menu_open)
{
    (void)now;
    if (!recipe_active) return;
    { extern int menu_recipe_shown(void); if (!menu_open || !menu_recipe_shown()) { feat_recipe_cancel(); return; } }
    { extern int nova_fs_ok(void);
      if (p_recording()) {
          recipe_restore_bak(); recipe_active = 0; recipe_pending_slot = -1; recipe_preview_state = RECIPE_PREV_NONE; recipe_bypass = 0; cube_cache_reset();
          recipe_msg_set("Recipe preview cancelled: recording");
          if (menu_is_open()) menu_close();
          feat_note("Recipe cancelled: recording", 1800);
          return;
      }
      if (!nova_running() || !p_plain_shooting() || !p_arena_free() || s9_native_active()) {
          recipe_restore_bak(); recipe_active = 0; recipe_pending_slot = -1; recipe_preview_state = RECIPE_PREV_NONE; recipe_bypass = 0; cube_cache_reset();
          recipe_msg_set("Recipe preview cancelled: camera mode changed");
          if (menu_is_open()) menu_close();
          feat_note("Recipe preview cancelled", 1800);
          return;
      }
      if (!nova_fs_ok()) {
          recipe_clear_slots(); recipe_restore_bak(); recipe_active = 0; recipe_pending_slot = -1; recipe_preview_state = RECIPE_PREV_NONE; recipe_bypass = 0; cube_cache_reset();
          recipe_msg_set("Recipe preview cancelled: card removed or busy");
          if (menu_is_open()) menu_close();
          feat_note("Recipe cancelled: card unavailable", 2000);
          return;
      }
      extern volatile u32 nova_card_events;
      if (nova_card_events != recipe_card_seen) {
          recipe_card_seen = nova_card_events;
          recipe_restore_bak();
          recipe_scan_all();
          recipe_choose_after_scan();
          recipe_msg_set(recipe_has_entries_scan() ? "Card changed: recipes rescanned" : "No recipes: copy R1.NVR .. R8.NVR to NOVAREC on the card");
          return;
      }
    }
    if (!recipe_bypass && recipe_pending_slot >= 0 && (u32)(p_ticks() - recipe_pending_t) >= 60u) {
        int slot = recipe_pending_slot; recipe_pending_slot = -1;
        if (slot != recipe_sel || recipe_slots[slot].status != RECIPE_ST_VALID) return;
        recipe_restore_vars();
        if (recipe_apply_candidate(&recipe_slots[slot])) {
            recipe_preview_state = RECIPE_PREV_APPLIED; recipe_preview_slot = slot; recipe_msg_set("");
        } else {
            recipe_preview_state = RECIPE_PREV_FAILED; recipe_preview_slot = -1; recipe_msg_set("Could not load this recipe: its film or LUT file is missing or damaged");
        }
    }
}
/* ---- taking a recipe off again: the look from before it, also after a restart (rb[], feat.c) ---- */
static int *const RB_VAR_P[27] = { &film_wb_on, &wb_shift_ab, &wb_shift_gm, &cfg.grain, &cfg.grain_type, &cfg.t_contrast, &cfg.t_shadows, &cfg.t_highlights, &cfg.t_mid, &cfg.t_black, &cfg.t_white,
    &cfg.cm_s0, &cfg.cm_s1, &cfg.cm_s2, &cfg.cm_s3, &cfg.cm_s4, &cfg.cm_s5, &cfg.cm_s6, &cfg.cm_s7, &cfg.cm_h0, &cfg.cm_h1, &cfg.cm_h2, &cfg.cm_h3, &cfg.cm_h4, &cfg.cm_h5, &cfg.cm_h6, &cfg.cm_h7 };
#define RB_S_MAX 100
#define RB_H_MAX 24
static int rb_lim(int i, int hi) { static const signed char L[11] = { 0, -12, -12, 0, 0, -50, -50, -50, -50, 0, 0 }, H[11] = { 1, 12, 12, 4, 1, 50, 50, 50, 50, 30, 30 }; return i < 11 ? (hi ? H[i] : L[i]) : i < 19 ? (hi ? RB_S_MAX : -RB_S_MAX) : hi ? RB_H_MAX : -RB_H_MAX; }
static int rb_clamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
static void rb_id(int lut, char *d) { d[0] = 0; if (lut > 0 && lut <= n_luts) lut_id(lut - 1, d); }
static int rb_film_same(void) { return cfg.look == look_from_file(rb[RB_RLOOK]) && (!cfg.look || cfg.film_var == rb[RB_RVAR]); }   /* the recipe's film / LUT is still the one in use */
static int rb_lut_same(void) { char id[CARD_ID_LEN]; rb_id(cfg.lut, id); return same_name(id, rb_rlut); }
static void rb_before(void)                              /* cfg = the look a recipe is about to replace */
{
    int on = rb[RB_SLOT];                                /* a recipe over another one: the look before the first stays, except what was chosen by hand since */
    if (!on || !rb_film_same()) { rb[RB_LOOK] = (short)look_to_file(cfg.look); rb[RB_VAR] = (short)cfg.film_var; rb[RB_STR] = (short)cfg.look_strength; rb_text(rb_film, sizeof rb_film, cfg.look > 0 && cfg.look <= look_count() ? look_get(cfg.look)->name : ""); }
    if (!on || !rb_lut_same()) { rb_id(cfg.lut, rb_lut); rb[RB_OP] = (short)ui_lut_strength; }
    if (!on) for (int i = 0; i < 27; i++) rb[RB_ADJ + i] = (short)*RB_VAR_P[i];
}
static void rb_neutral(void)                             /* in use, but what was there before is not known (applied by an older build): no film, no LUT, nothing adjusted */
{
    p_memset(rb, 0, sizeof rb); rb_film[0] = rb_lut[0] = 0; rb[RB_STR] = rb[RB_OP] = 100; rb[RB_ADJ] = 1; rb[RB_RBASE] = -1;
}
static void rb_base_back(void)                           /* V-Log / camera base of the recipe's card LUT, as it was */
{
    int l = rb[RB_RBASE] >= 0 && rb_rlut[0] ? lut_find(first_cube, rb_rlut) : 0; char n[CARD_KEY_LEN];
    if (l && feat_lut_is_card(l - 1) && feat_lut_base(l - 1) != rb[RB_RBASE]) { card_name(l - 1, n); base_store(n, rb[RB_RBASE]); if (lut_loaded == l - 1) lut_loaded = -1; }
}
static void rb_used(const recipe_slot *r, int slot, int base)
{
    rb[RB_SLOT] = (short)(slot + 1); rb[RB_RLOOK] = (short)look_to_file(r->look); rb[RB_RVAR] = r->variant; rb[RB_RBASE] = (short)base; rb_id(r->lut_kind ? r->lut_idx : 0, rb_rlut);
}
int feat_recipe_in_use(void)                             /* 1..8, 0 = none */
{
    return rb[RB_SLOT] ? rb[RB_SLOT] : recipe_applied >= 0 && (recipe_active || recipe_matches_cfg(&recipe_slots[recipe_applied])) ? recipe_applied + 1 : 0;
}
int feat_recipe_remove(void)
{
    extern int nova_fs_ok(void);
    if (!feat_recipe_in_use()) return RECIPE_E_ARG;
    if (p_recording()) { recipe_msg_set("Recipe: not while recording"); return RECIPE_E_REC; }
    if (!nova_running() || !p_plain_shooting() || !p_arena_free() || s9_native_active()) { recipe_msg_set("Recipes unavailable in this camera mode"); return RECIPE_E_STATE; }
    if (!nova_fs_ok()) { recipe_msg_set("Recipe: card busy or unavailable"); return RECIPE_E_FS; }
    int known = rb[RB_SLOT], ra = recipe_applied; feat_recipe_cancel();                     /* the preview goes first */
    if (!known) { rb_neutral(); rb_used(&recipe_slots[ra], ra, -1); }
    int lost = 0; rb_base_back();
    if (rb_lut_same()) {
        cfg.lut = rb_lut[0] ? lut_find(0, rb_lut) : 0; lost |= rb_lut[0] && !cfg.lut; ui_lut_strength = rb_clamp(rb[RB_OP], 0, 100);
    }
    if (rb_film_same()) {
        cfg.look = rb[RB_LOOK] > 0 ? look_by_name(look_from_file(rb[RB_LOOK]), rb_film) : 0; if (!feat_film_available(cfg.look)) cfg.look = 0;
        lost |= rb[RB_LOOK] > 0 && !cfg.look; cfg.film_var = cfg.look ? rb_clamp(rb[RB_VAR], 0, 4) : 0; cfg.look_strength = rb_clamp(rb[RB_STR], 0, 100);
    }
    for (int i = 0; i < 27; i++) *RB_VAR_P[i] = rb_clamp(rb[RB_ADJ + i], rb_lim(i, 0), rb_lim(i, 1));
    look_stash = 0; stash_on = 0; lut_before = 0; byp_look = byp_lut = 0;
    { int comp = feat_vlog_companion(cfg.look); auto_look = comp >= 0 ? cfg.look : 0; auto_lut = comp >= 0 ? cfg.lut == n_pack_luts + comp + 1 ? cfg.lut : -1 : 0; }
    rb[RB_SLOT] = 0; rb_film[0] = rb_lut[0] = rb_rlut[0] = 0; recipe_applied = -1;
    look_pending = 0; recipe_skip_grain = 1; feat_apply_look(); recipe_skip_grain = 0; grain_session = 1; grain_apply();
    recipe_msg_set(lost ? "Recipe removed. The film or LUT from before is not on this card" : "Recipe removed");
    return RECIPE_E_OK;
}
/* everything a look can be tuned with, back to neutral: strength, LUT opacity, white balance, grain, tone, colour mixer. The
 * film, its variant and the LUT stay. A recipe in use keeps its way back to the film from before, now without adjustments. */
static int look_is_neutral(void)
{
    if (cfg.look_strength != 100 || ui_lut_strength != 100) return 0;
    for (int i = 0; i < 27; i++) if (*RB_VAR_P[i] != (i == 0)) return 0;
    for (int i = 0; i < 8; i++) if (cm_l[i]) return 0;
    return 1;
}
int feat_look_adjusted(void) { return !look_is_neutral(); }
void feat_look_reset(void)
{
    cfg.look_strength = ui_lut_strength = 100; for (int i = 0; i < 27; i++) *RB_VAR_P[i] = i == 0;
    for (int i = 0; i < 8; i++) cm_l[i] = 0;
    if (rb[RB_SLOT]) { rb[RB_STR] = rb[RB_OP] = 100; for (int i = 0; i < 27; i++) rb[RB_ADJ + i] = i == 0; }
    recipe_update_applied(); recipe_skip_grain = 1; feat_apply_look(); recipe_skip_grain = 0; grain_session = 1; grain_apply();
}
int feat_recipe_commit(int slot)
{
    if (!recipe_active || slot < 0 || slot >= NOVA_RECIPES || slot != recipe_sel) return RECIPE_E_ARG;
    if (p_recording()) { recipe_restore_bak(); recipe_preview_state = RECIPE_PREV_NONE; recipe_pending_slot = -1; recipe_msg_set("Recipe: not while recording"); return RECIPE_E_REC; }
    if (!nova_running() || !p_plain_shooting() || !p_arena_free() || s9_native_active()) {
        recipe_restore_bak(); recipe_preview_state = RECIPE_PREV_NONE; recipe_pending_slot = -1;
        recipe_msg_set("Recipes unavailable in this camera mode"); return RECIPE_E_STATE;
    }
    { extern int nova_fs_ok(void); if (!nova_fs_ok()) { recipe_restore_bak(); recipe_preview_state = RECIPE_PREV_NONE; recipe_pending_slot = -1; recipe_msg_set("Recipe: card busy or unavailable"); return RECIPE_E_FS; } }
    if (recipe_pending_slot >= 0 || recipe_preview_state == RECIPE_PREV_PENDING) { recipe_msg_set("Recipe still loading"); return RECIPE_E_PENDING; }
    if (recipe_preview_state != RECIPE_PREV_APPLIED || recipe_preview_slot != slot || recipe_slots[slot].status != RECIPE_ST_VALID) {
        recipe_msg_set("Select a valid recipe first"); return RECIPE_E_APPLY;
    }
    int was_applied = recipe_applied;
    recipe_slot now; recipe_read_slot(slot, &now);
    if (now.status != RECIPE_ST_VALID) {
        extern volatile u32 nova_card_events; recipe_card_seen = nova_card_events;
        recipe_restore_bak(); p_memcpy(&recipe_slots[slot], &now, sizeof now); recipe_update_applied();
        recipe_preview_state = RECIPE_PREV_NONE; recipe_preview_slot = -1; recipe_pending_slot = -1;
        recipe_msg_set(now.err[0] ? now.err : "Recipe file missing");
        return RECIPE_E_CHANGED;
    }
    if (now.raw_len != recipe_slots[slot].raw_len || now.raw_hash != recipe_slots[slot].raw_hash) {
        extern volatile u32 nova_card_events; recipe_card_seen = nova_card_events;
        recipe_restore_bak(); p_memcpy(&recipe_slots[slot], &now, sizeof now); recipe_update_applied();
        recipe_preview_state = RECIPE_PREV_NONE; recipe_preview_slot = -1; recipe_pending_slot = -1;
        recipe_msg_set("Recipe changed; select it again"); return RECIPE_E_CHANGED;
    }
    recipe_restore_vars();
    config was = cfg; int was_op = ui_lut_strength, was_adj[3] = { film_wb_on, wb_shift_ab, wb_shift_gm }, base = now.lut_kind == 2 ? feat_lut_base(now.lut_idx - 1) : -1;
    if (!recipe_apply_candidate(&now)) {
        recipe_preview_state = RECIPE_PREV_FAILED; recipe_preview_slot = -1; recipe_msg_set("Could not load this recipe: its film or LUT file is missing or damaged"); return RECIPE_E_APPLY;
    }
    grain_session = 1; recipe_skip_grain = 0;
    if (!grain_apply()) {
        recipe_restore_bak();
        if (grain_session && feat_grain_level() > 0) grain_apply();      /* restore the previous session's stills grain if possible */
        recipe_preview_state = RECIPE_PREV_FAILED; recipe_preview_slot = -1; recipe_msg_set("Recipe grain hook failed; original look restored"); return RECIPE_E_APPLY;
    }
    if (!recipe_matches_cfg(&now)) {
        recipe_restore_bak(); recipe_preview_state = RECIPE_PREV_FAILED; recipe_preview_slot = -1; recipe_msg_set("Recipe application did not match; original look restored"); return RECIPE_E_APPLY;
    }
    p_memcpy(&recipe_slots[slot], &now, sizeof now);
    { config c = cfg; int op = ui_lut_strength, a[3] = { film_wb_on, wb_shift_ab, wb_shift_gm };   /* it is in use now: remember the look from before */
      cfg = was; ui_lut_strength = was_op; film_wb_on = was_adj[0]; wb_shift_ab = was_adj[1]; wb_shift_gm = was_adj[2];
      if (rb[RB_SLOT] && rb_rlut[0] && now.lut_kind == 2 && rb[RB_RBASE] >= 0) { char id[CARD_ID_LEN]; rb_id(now.lut_idx, id); if (same_name(id, rb_rlut)) base = rb[RB_RBASE]; else rb_base_back(); } else if (rb[RB_SLOT]) rb_base_back();
      if (!rb[RB_SLOT] && was_applied >= 0) { rb_neutral(); rb_used(&recipe_slots[was_applied], was_applied, -1); }
      rb_before(); rb_used(&now, slot, base);
      cfg = c; ui_lut_strength = op; film_wb_on = a[0]; wb_shift_ab = a[1]; wb_shift_gm = a[2]; }
    recipe_applied = slot;
    recipe_active = 0; recipe_pending_slot = -1; recipe_preview_slot = -1; recipe_preview_state = RECIPE_PREV_NONE; recipe_bypass = 0;
    cube_cache_reset();
    recipe_msg_set("Recipe applied");
    return RECIPE_E_OK;
}
/* diagnostics / UI accessors */
int feat_recipe_slot_status(int slot) { return slot >= 0 && slot < NOVA_RECIPES ? recipe_slots[slot].status : RECIPE_ST_EMPTY; }
const char *feat_recipe_slot_name(int slot) { return slot >= 0 && slot < NOVA_RECIPES ? recipe_slots[slot].name : ""; }
const char *feat_recipe_slot_error(int slot) { return slot >= 0 && slot < NOVA_RECIPES ? recipe_slots[slot].err : ""; }
const char *feat_recipe_slot_film(int slot) { if (slot < 0 || slot >= NOVA_RECIPES) return "-"; short lk = recipe_slots[slot].look; return lk > 0 && lk <= n_looks ? looks[lk - 1].name : "-"; }
const char *feat_recipe_slot_variant_name(int slot) { if (slot < 0 || slot >= NOVA_RECIPES) return "-"; short lk = recipe_slots[slot].look; return lk > 0 && recipe_slots[slot].variant > 0 ? feat_film_var_name(lk, recipe_slots[slot].variant) : "-"; }
const char *feat_recipe_slot_lut(int slot)
{
    if (slot < 0 || slot >= NOVA_RECIPES || recipe_slots[slot].lut_kind == 0) return "-";
    int i = recipe_slots[slot].lut_idx - 1;
    if (recipe_slots[slot].lut_kind == 1) return i >= 0 && i < n_luts ? lut_name[i] : "-";
    if (card_at(i) >= 0) { static char nm[CARD_KEY_LEN]; card_name(i, nm); return nm; }
    return "-";
}
int feat_recipe_slot_look(int slot) { return slot >= 0 && slot < NOVA_RECIPES ? recipe_slots[slot].look : 0; }
int feat_recipe_slot_variant(int slot) { return slot >= 0 && slot < NOVA_RECIPES ? recipe_slots[slot].variant : 0; }
int feat_recipe_slot_strength(int slot) { return slot >= 0 && slot < NOVA_RECIPES ? recipe_slots[slot].strength : 0; }
int feat_recipe_slot_lut_kind(int slot) { return slot >= 0 && slot < NOVA_RECIPES ? recipe_slots[slot].lut_kind : 0; }
int feat_recipe_slot_opacity(int slot) { return slot >= 0 && slot < NOVA_RECIPES ? recipe_slots[slot].opacity : 0; }
int feat_recipe_slot_base(int slot) { return slot >= 0 && slot < NOVA_RECIPES ? recipe_slots[slot].base_vlog : 0; }
int feat_recipe_valid_count(void) { return recipe_valid_count_scan(); }
int feat_recipe_has_entries(void) { return recipe_has_entries_scan(); }
const char *feat_recipe_message(void) { return recipe_msg; }
