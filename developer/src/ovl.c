/* ovl.c: NOVA's live-view overlays as HUD elements (hud.c, map/native-overlays.md). Camera only (NOVA task).
 *
 * Every overlay is a small sprite that the HUD present hook composites into the firmware's frames, in areas that hold no
 * native pixels (ownership guard), so NOVA never fights the firmware's own drawing. Content is drawn with gfx.c into the
 * sprite (g_target, 0xAARRGGBB) and converted in place to the OSD word 0xRRGGBBAA (g_to_osd).
 *
 * Sprite memory (all 4-byte aligned, 64 for the large ones):
 *   chip            176 x 24   BSS   16.5 KiB    start-up message, notes while the menu is closed, look
 *   battery tag     88 x 20    BSS   6.9 KiB
 *   recording frame 28 solid segments (10 top, 10 bottom, 4 left, 4 right; rec_layout(); no sprite memory)
 *   frame guides    20 solid segments (2 lines x 10, 2 px thick; no sprite memory)
 *   darkening       up to 48 solid tiles outside the frame guide (no sprite memory; tiles over native info yield)
 *   safe area       up to 18 solid line segments (90 % / 80 % of the picture)
 * slim (phase 1): the info bar, the scope (histogram / waveform / clipping map) and the audio meters are gone; nothing
 * borrows the menu's band buffer any more (ovl_band_claim stays as a no-op entry point). */
#include "hud.h"
#include "feat.h"
#include "menu.h"
#include "gfx.h"
u32 *nova_band(u32 *len);                  /* fw.c: the raw band buffer (138 KiB) */
#define CHIP_W 176                           /* the HUD's CHIP slot (<= 176 wide: the scope's first place starts at x 384) */
#define CHIP_H 24
#define NREC 28                              /* red frame: 10 top, 10 bottom, 4 left, 4 right */
#define NGUIDE 20
#define NDIM 48                              /* build 2: darkening tiles outside the frame guide (solid elements) */
#define NSAFE 18                             /* build 2: safe-area frame segments (solid elements) */
static u32 spr_chip[CHIP_W * CHIP_H] __attribute__((aligned(64)));
#define BATT_W 88
#define BATT_H 20
static u32 spr_batt[BATT_W * BATT_H] __attribute__((aligned(64)));
static hud_elem *e_batt; static char batt_txt[8]; static int batt_on;
static hud_elem *e_chip, *e_rec[NREC], *e_guide[NGUIDE], *e_dim[NDIM], *e_safe[NSAFE];
static int d_key = -1, s_key = -1;
static int ready, refused, n_guides;
static char chip_txt[80]; static int chip_kind;
/* b19: the start-up chip (kinds 5/6) sits at TOP CENTRE, just below the camera's top icon row (P / STD / flash / MP4 /
 * 4:3 L / RAW / AFS / metering / battery, y 8..40): x (720-176)/2 = 272, y 50..74. Notes and the look go to
 * the tags' place at the left afterwards. */
#define CHIP_BOOT_X ((SCR_W - CHIP_W) / 2)
#define CHIP_BOOT_Y 50
#define CHIP_BOOT_LOW 120                    /* below the second icon row (y 62..116) */
static int in_tags(int x, int y, int w, int h);
static int g_key = -1;
volatile u32 ovl_counts[4];               /* for the PC tools / emulator: installs, band claims, guide rebuilds, redraws */

static void draw_begin(u32 *px, int w, int h) { g_target(px, 0, 0, w, h, w); g_noclip(); }
static void draw_end(u32 *px, int w, int h) { g_to_osd(px, w, h, w); ovl_counts[3]++; }
/* the tags' pixels get the compositor's mark in the low bits (not visible) */
static void sign(u32 *p, int n) { for (int i = 0; i < n; i++) p[i] = (p[i] & 0xffu) < 4 ? 0 : (p[i] & ~HUD_SIG_MASK) | HUD_SIG; }
static void d_chip(hud_elem *e, u32 *px, int w, int h, void *u) { (void)e; (void)u; draw_begin(px, w, h); feat_draw_chip(w, h, chip_txt, chip_kind); draw_end(px, w, h); sign(px, w * h); }
static void d_batt(hud_elem *e, u32 *px, int w, int h, void *u) { (void)e; (void)u; draw_begin(px, w, h); feat_draw_batt(w, h, batt_txt, batt_on - 1); draw_end(px, w, h); sign(px, w * h); }
static u32 osd(u32 c) { u32 a = c >> 24; return a ? (c << 8) | a : 0; }

/* The OSD buffers are 1280 x 720: the monitor shows their top left 720 x 480, the viewfinder all of it. */
#define ACT_OUT 0x01d766c4u                  /* active output: 0 monitor, 1 viewfinder (as g9_night.c) */
/* recording frame: as large as the active output, under the camera's icons. Ported from DylanEhv/nova@88ce333 */
static int rec_evf = -1;
static void rec_layout(int evf)
{
    if (evf == rec_evf) return;
    int W = evf ? 1280 : SCR_W, H = evf ? 720 : SCR_H, tw = W / 10, sh = (H - 8) / 4; u32 irq;
    hud_lock(&irq);
    for (int i = 0; i < NREC; i++) { hud_elem *e = e_rec[i]; if (!e) continue;
        if (i < 20) { e->w = tw; e->h = 4; e->x = i % 10 * tw; e->y = i < 10 ? 0 : H - 4; }
        else { e->w = 4; e->h = sh; e->x = i < 24 ? 0 : W - 4; e->y = 4 + i % 4 * sh; }
        e->placed = 1; }
    hud_unlock(irq); rec_evf = evf;
}
static void setup(void)
{
    if ((e_chip = hud_add(1, HUD_SLOT_FIXED, CHIP_W, CHIP_H, spr_chip, 0, d_chip, 0))) e_chip->under = 2;
    if ((e_batt = hud_add(2, HUD_SLOT_FIXED, BATT_W, BATT_H, spr_batt, 0, d_batt, 0))) e_batt->under = 2;
    for (int i = 0; i < NGUIDE; i++) e_guide[i] = hud_add_solid(20, 72, 2, 0xffu);
    for (int i = 0; i < NDIM; i++) e_dim[i] = hud_add_solid(30, 4, 4, 0xffu);
    for (int i = 0; i < NSAFE; i++) e_safe[i] = hud_add_solid(31, 4, 4, 0xffu);
    /* last: the frame goes round everything above. Alpha 254: a red no camera icon uses, so erasing it takes nothing else */
    for (int i = 0; i < NREC; i++) if ((e_rec[i] = hud_add_solid(10, 72, 4, osd(RGBA(235, 40, 40, 254))))) e_rec[i]->under = 1;
    rec_layout(p_peek32(ACT_OUT) == 1);
}
/* build 2: "Outside the frame": the area the frame guide crops away, darkened with solid tiles (one colour, no sprite
 * memory). Each tile is its own HUD element, so a tile that would cover a native element (camera info, AF frame,
 * touch icons) yields alone and leaves a gap exactly there: firmware pixels are never covered. */
static int tiles(hud_elem **pool, int *n, int max, int xs, int ys, int xe, int ye, int tw, int th, u32 col)
{
    xs = (xs + 3) & ~3; xe &= ~3; if (xe <= xs || ye <= ys) return 0;
    int w = xe - xs, h = ye - ys, nc = (w + tw - 1) / tw, nr = (h + th - 1) / th, k = 0;
    for (int r = 0; r < nr; r++) for (int c = 0; c < nc; c++) {
        if (*n >= max) return k;
        hud_elem *e = pool[(*n)++]; if (!e) continue;
        int x0 = (xs + w * c / nc) & ~3, x1 = c == nc - 1 ? xe : (xs + w * (c + 1) / nc) & ~3, y0 = ys + h * r / nr, y1 = ys + h * (r + 1) / nr;
        e->w = x1 - x0; e->h = y1 - y0; e->solid = col; hud_place(e, x0, y0); e->under = (u16)in_tags(x0, y0, e->w, e->h); e->seq++; e->want = e->w > 0 && e->h > 0; k++;
    }
    return k;
}
static void dim_update(void)
{
    static const u8 A[6] = { 0, 51, 102, 153, 204, 254 };
    int x0, y0, x1, y1, a = 0, b = 0; hud_image_rect(&x0, &y0, &x1, &y1);
    int kind = cfg.guide_dim > 0 && cfg.guide_dim <= 5 ? feat_guide_lines(x0, y0, x1, y1, &a, &b) : 0;
    if (x0 < 8) x0 = 8; if (y0 < 8) y0 = 8; if (x1 > SCR_W - 8) x1 = SCR_W - 8; if (y1 > SCR_H - 8) y1 = SCR_H - 8;   /* the 0..7 px margin is the recording frame's */
    int key = kind | cfg.guides << 2 | cfg.guide_dim << 6 | x0 << 9 | y0 << 19;
    if (key == d_key) return;
    d_key = key;
    u32 irq; hud_lock(&irq); int n = 0; u32 col = A[cfg.guide_dim > 5 ? 5 : cfg.guide_dim < 0 ? 0 : cfg.guide_dim];
    for (int i = 0; i < NDIM; i++) if (e_dim[i]) e_dim[i]->want = 0;
    if (kind == 1) { tiles(e_dim, &n, NDIM, x0, y0, x1, a, 160, 64, col); tiles(e_dim, &n, NDIM, x0, b + 2, x1, y1, 160, 64, col); }
    else if (kind == 2) { tiles(e_dim, &n, NDIM, x0, y0, a, y1, 120, 64, col); tiles(e_dim, &n, NDIM, b + 2, y0, x1, y1, 120, 64, col); }
    hud_unlock(irq);
}
/* build 2: safe area (90 % action / 80 % title) of the picture rect, as solid line segments that yield individually */
static void safe_update(void)
{
    int x0, y0, x1, y1; hud_image_rect(&x0, &y0, &x1, &y1);
    int key = cfg.safe | cfg.guide_color << 3 | x0 << 9 | y0 << 19;
    if (key == s_key) return;
    s_key = key;
    u32 irq; hud_lock(&irq); int n = 0; u32 c = osd(feat_guide_colour()) & ~1u;
    for (int i = 0; i < NSAFE; i++) if (e_safe[i]) e_safe[i]->want = 0;
    if (cfg.safe == 1 || cfg.safe == 2) {
        int pc = cfg.safe == 1 ? 5 : 10, w = x1 - x0, h = y1 - y0, l = x0 + w * pc / 100, r = x1 - w * pc / 100, t = y0 + h * pc / 100, bo = y1 - h * pc / 100;
        tiles(e_safe, &n, NSAFE, l, t, r, t + 3, 160, 3, c); tiles(e_safe, &n, NSAFE, l, bo - 3, r, bo, 160, 3, c);
        tiles(e_safe, &n, NSAFE, l, t + 3, l + 4, bo - 3, 4, 120, c); tiles(e_safe, &n, NSAFE, r - 4, t + 3, r, bo - 3, 4, 120, c);
    }
    hud_unlock(irq);
}
/* film chip: at the far left, between the camera's top icon row (to y 62) and its left icon column (from 116); one step
 * lower while the camera shows its large mode button there (Creative Video before recording: x 8..94, y 8..89). While the
 * camera draws the edges of a 4:3 picture (open gate: x 40 and 680, top to bottom) both tags stay inside them. The
 * battery tag has two fixed places: under the camera's battery icon, below the row (y 62..124) of the focus / recording dot,
 * Wi-Fi and stabiliser icons and above the touch tabs (from 162); and, while the camera's touch panel or its icons fill
 * that place, under the film chip (beside it when the left icon column is there). Both lie under the camera's icons and lines, so neither the Guide Line nor the level gauge
 * hides or moves them. Viewfinder: same spots of its 1280 x 720 (battery icon x 1126..1210). The start-up chip keeps its
 * place at the top, or one below the second icon row when icons are there (electronic shutter). */
#define TAG_X(evf)  ((evf) ? 16 : 8)
#define TAG_Y(evf)  ((evf) ? 96 : 64)
#define TAG_LOW(evf) ((evf) ? 42 : 28)       /* below the large mode button */
#define TAG_IN(evf) ((evf) ? 152 : 40)       /* inside the left edge of a 4:3 picture */
#define BAT_X(evf)  ((evf) ? 1124 : 624)
#define BAT_IN 40                            /* monitor only: the viewfinder's battery icon is outside the picture */
#define BAT_Y 126
static int in_tags(int x, int y, int w, int h)               /* a solid that crosses a tag's place must lie under it */
{
    static const short Z[6][4] = { { 8, 64, 308, 76 }, { 16, 96, 420, 94 }, { CHIP_BOOT_X, CHIP_BOOT_Y, CHIP_W, CHIP_H }, { CHIP_BOOT_X, CHIP_BOOT_LOW, CHIP_W, CHIP_H },
                                   { BAT_X(0) - BAT_IN, BAT_Y, BATT_W + BAT_IN, BATT_H }, { BAT_X(1), BAT_Y, BATT_W, BATT_H } };
    for (int i = 0; i < 6; i++) if (x < Z[i][0] + Z[i][2] && Z[i][0] < x + w && y < Z[i][1] + Z[i][3] && Z[i][1] < y + h) return 1;
    return 0;
}
static void put(hud_elem *e, int x, int y)
{
    if (!e || (e->placed && e->x == x && e->y == y)) return;
    u32 irq; hud_lock(&irq); e->x = x; e->y = y; e->placed = 1; hud_unlock(irq);   /* the viewfinder is wider than hud_place allows */
}
/* 1 = the battery tag's place under the battery icon is taken: a touch panel over the icon or the tag, or more pixels than
 * lines make (two crossing grid lines: 260). Leaves at once, comes back when it was free for 0.4 s: no jumping to and fro */
static int batt_aside(int evf, int x, u32 now)
{
    static int side; static u32 t0;
    if (hud_hidden_reason()) { t0 = now; return side; }
    int hit = (!evf && hud_touch_at(640, 8, 80, BAT_Y + BATT_H - 8)) || hud_native_px(x, BAT_Y, BATT_W, BATT_H) > 500;
    if (hit == side) t0 = now; else if (hit || now - t0 >= 400) { side = hit; t0 = now; }
    return side;
}
/* what the camera shows at the tags' places. A change counts after 0.2 s (a level gauge or a focus frame passing by does
 * not move them); while recording they stay where they are. */
static int at_low, at_in, at_col;
static void settle(int *s, u32 *t0, int hit, u32 now) { if (hit == *s) *t0 = now; else if (now - *t0 >= 200) { *s = hit; *t0 = now; } }
static void places(int evf, u32 now)
{
    static u32 t_low, t_in, t_col, t_last; static int was = -1;
    if (evf != was) { was = evf; at_low = at_in = at_col = 0; t_low = t_in = t_col = now; }
    if (hud_hidden_reason() || p_recording()) { t_low = t_in = t_col = now; return; }
    if (now - t_last < 60) return;
    t_last = now;
    int k = evf ? 3 : 2, y = 118 * k, h = 40 * k, need = 36 * k;
    settle(&at_low, &t_low, hud_native_px(TAG_X(evf), TAG_Y(evf), 43 * k, 12 * k) > 175 * k * k, now);
    settle(&at_in, &t_in, hud_native_rows(evf ? 156 : 36, y, h) >= need && hud_native_rows(evf ? 1116 : 676, y, h) >= need, now);
    settle(&at_col, &t_col, at_low && hud_native_px(TAG_X(evf), TAG_Y(evf) + TAG_LOW(evf) + CHIP_H + 4, BATT_W, BATT_H) > 250, now);
}
static void batt_update(void)
{
    char t[8]; int on = batt_tag(t);
    if (on && on != batt_on) { for (int i = 0; i < 8; i++) { batt_txt[i] = t[i]; if (!t[i]) break; } batt_on = on; hud_invalidate(e_batt); }
    if ((e_batt->want != 0) != (on != 0)) hud_show(e_batt, on != 0);
}
int ovl_ready(void) { return ready; }
/* install the present hook (once) and register the elements; 0 = HUD not available (overlays stay off) */
int ovl_init(void)
{
    if (refused) return 0;
    if (!hud_installed()) { int r = hud_install(); if (r < 0) { if (r != HUD_E_LATER) refused = r; return 0; } ovl_counts[0]++; }
    if (!ready) { setup(); ready = 1; }
    return 1;
}
int ovl_refused(void) { return refused; }
void ovl_band_claim(void) {}                /* slim: no element borrows the band buffer any more */
/* frame guide segments for the current picture rect and setting (rebuilt only when something changed) */
static void guides_update(void)
{
    int x0, y0, x1, y1, a = 0, b = 0; hud_image_rect(&x0, &y0, &x1, &y1);
    int kind = feat_guide_lines(x0, y0, x1, y1, &a, &b);
    int key = kind | cfg.guides << 2 | cfg.guide_color << 6 | x0 << 9 | y0 << 19;
    if (key == g_key) return;
    g_key = key; ovl_counts[2]++;
    u32 irq; hud_lock(&irq);                                             /* re-shape the pool while the hook is out */
    for (int i = 0; i < NGUIDE; i++) if (e_guide[i]) e_guide[i]->want = 0;
    u32 c = osd(feat_guide_colour()) & ~1u; n_guides = 0;
    if (kind == 1) {                                                    /* letterbox: two horizontal lines, 10 segments each */
        int lw = x1 - x0, seg = (lw / 10) & ~3; if (seg > 72) seg = 72;
        for (int l = 0; l < 2; l++) for (int k = 0; k < 10 && n_guides < NGUIDE; k++) { hud_elem *e = e_guide[n_guides++]; if (!e) continue;
            e->w = seg; e->h = 2; e->solid = c; hud_place(e, x0 + (lw - 10 * seg) / 2 + k * seg, l ? b : a); e->under = (u16)in_tags(e->x, e->y, e->w, e->h); e->seq++; e->want = 1; }
    } else if (kind == 2) {                                             /* pillarbox: two vertical lines, 8 segments each */
        int lh = y1 - y0, seg = lh / 8; if (seg > 60) seg = 60;
        for (int l = 0; l < 2; l++) { int x = (l ? b : a) & ~1;
            for (int k = 0; k < 8 && n_guides < NGUIDE; k++) { hud_elem *e = e_guide[n_guides++]; if (!e) continue;
                e->w = 2; e->h = seg; e->solid = c; hud_place(e, x, y0 + (lh - 8 * seg) / 2 + k * seg); e->x = x; e->under = (u16)in_tags(x, e->y, 2, seg); e->seq++; e->want = 1; } }
    }
    hud_unlock(irq);
}
/* NOVA task, menu closed, every loop (~30 ms): decide what is visible, redraw what changed, let the HUD write it */
void ovl_tick(u32 now)
{
    char t[FEAT_CHIP_TEXT]; int k = feat_chip_text(t);
    int feat_boot_chip_pending(void);
    int want_any = k || feat_boot_chip_pending() || cfg.guides || cfg.rec_frame2 || cfg.safe || batt_mode;
    if (!ready || !hud_installed()) { if (!want_any || !ovl_init()) return; }
    /* chip */
    int same = k == chip_kind; for (int i = 0; same && (t[i] || chip_txt[i]); i++) if (t[i] != chip_txt[i]) same = 0;
    if (!same) { for (int i = 0; i < 80; i++) { chip_txt[i] = t[i]; if (!t[i]) break; } chip_kind = k; hud_invalidate(e_chip); }
    { int evf = p_peek32(ACT_OUT) == 1, boot = (k & 0xff) == 5 || (k & 0xff) == 6; static int low;
      if (!boot) low = 0; else if (!low && !hud_hidden_reason() && hud_native_px(CHIP_BOOT_X, CHIP_BOOT_Y, CHIP_W, CHIP_H) > 120) low = 1;   /* an icon, not a grid line */
      if (boot) put(e_chip, CHIP_BOOT_X, low ? CHIP_BOOT_LOW : CHIP_BOOT_Y); else if (k || batt_mode) places(evf, now);
      int x = TAG_X(evf) + (at_in ? TAG_IN(evf) : 0), y = TAG_Y(evf) + (at_low ? TAG_LOW(evf) : 0), bx = BAT_X(evf) - (at_in && !evf ? BAT_IN : 0);
      if (!boot) put(e_chip, x, y);
      if (batt_mode) { if (!batt_aside(evf, bx, now)) put(e_batt, bx, BAT_Y); else if (at_col) put(e_batt, x + CHIP_W + 4, y + 2); else put(e_batt, x, y + CHIP_H + 4); } }
    if ((e_chip->want != 0) != (k != 0)) hud_show(e_chip, k != 0);
    if (e_batt) batt_update();
    /* recording frame */
    int rf = cfg.rec_frame2 && p_recording(); rec_layout(p_peek32(ACT_OUT) == 1);
    for (int i = 0; i < NREC; i++) if (e_rec[i] && (e_rec[i]->want != 0) != rf) e_rec[i]->want = rf;
    /* frame guides, darkening outside them, safe area */
    guides_update(); dim_update(); safe_update();
    hud_tick(now);
    { extern void feat_boot_chip_seen(u32, int); feat_boot_chip_seen(now, (k & 0xff) == 6 && hud_showing(e_chip)); }
}
/* menu opens / closes (fw.c): elements hidden by the HUD's menu-frame mode; the band goes back to the menu */
void ovl_menu(int open)
{
    if (open) { ovl_band_claim(); if (!ready) ovl_init(); }
}
