/* host/test_meta.c -- film name in the JPEG (g9_rating.c g9_meta_*) on made-up and real files, with a cut after every
 * write, plus the queue of new shots. Run: sh host/test_meta.sh [folder with GX80/GX85 JPEGs] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "g9_rating.h"
static u8 *F; static long flen, fpos, wpos; static long budget = -1; static int short_w = 700, opens, exists = 1; static char last_path[128];
int p_fopen(const char *p) { opens++; strcpy(last_path, p); fpos = 0; return exists ? 0 : -1; } void p_fclose(void) {}
static int growing, gsz = 1000; int p_fsize(void) { if (growing) gsz += 4096; return gsz; }
int p_fread(void *d, u32 n) { long k = flen - fpos; if (k > (long)n) k = n; if (k > 5000) k = 5000; if (k <= 0) return 0; memcpy(d, F + fpos, k); fpos += k; return (int)k; }
int p_file_write(const char *p, const void *s, u32 n) { return -1; }
int g9r_io_open_rw(const char *p) { return 0; } int g9r_io_seek(u32 o) { wpos = o; return 0; } void g9r_io_close(void) {}
int g9r_io_write(const void *s, u32 n) { if (n > (u32)short_w) n = short_w; u32 i; for (i = 0; i < n; i++) { if (!budget) return i ? (int)i : -1; if (budget > 0) budget--; if (wpos >= flen) return -1; F[wpos++] = ((const u8 *)s)[i]; } return (int)n; }
void *p_memset(void *d, int c, u32 n) { return memset(d, c, n); } void *p_memcpy(void *d, const void *s, u32 n) { return memcpy(d, s, n); }
static int recd, plain = 1; int p_recording(void) { return recd; } int p_plain_shooting(void) { return plain; } static u32 tick; u32 p_ticks(void) { return tick; }
u8 p_peek8(u32 a) { return a >= 0x52f28 ? 'P' : "_PANA"[a - 0x52f20]; } u32 p_peek32(u32 a) { return 0; } static u32 shot; u32 g9r_last_shot_id(void) { return shot; } int g9r_current_path(char *d, u32 c) { return -1; }
static u32 wk[0x8800]; void *p_scratch(u32 *l) { *l = 138240; return wk; } int nova_fs_ok(void) { return 1; } static int filmno = 1; int feat_meta_snapshot(g9_meta *m);
#include "g9r.inc"
int feat_meta_snapshot(g9_meta *m) { memset(m, 0, sizeof *m); sprintf(m->film, "Film %d", filmno); return filmno; }
static int fails, checks; static void ck(int ok, const char *m) { checks++; if (!ok) { fails++; if (fails < 20) printf("FAIL %s\n", m); } }
static int has(const char *s) { long m = strlen(s); for (long i = 0; i + m <= flen && i < 70000; i++) if (!memcmp(F + i, s, m)) return 1; return 0; }
static long made(u8 *b) { long n = 0; b[n++] = 255; b[n++] = 0xd8; long e = n; n += 4; memcpy(b + n, "Exif\0\0II*\0\10\0\0\0\1\0\x12\1\3\0\1\0\0\0\1\0\0\0\0\0\0\0", 32); n += 32; while (n < e + 4096) b[n++] = 255; b[e] = 255; b[e + 1] = 0xe1; b[e + 2] = (4094 >> 8); b[e + 3] = 4094 & 255; memcpy(b + n, "\xff\xda\0\10\0\0\0\0\0\0", 10); n += 10; for (int i = 0; i < 500; i++) b[n++] = i * 7 + 1; return n; }
static void one(const u8 *orig, long n, const char *name, const char *save)
{
    g9_meta m; memset(&m, 0, sizeof m); strcpy(m.film, "Portrait 400 & <Test>"); strcpy(m.lut, "Off"); strcpy(m.base, "None"); strcpy(m.grain, "Low"); m.strength = 80; m.film_on = 1; memset(m.variant, 'W', 23);
    F = malloc(n); flen = n; memcpy(F, orig, n); jinfo a, b; ck(!jpeg_scan(F, n, &a), "source parses"); budget = -1; int r = g9_meta_set("x", &m, (u8 *)wk, sizeof wk); if (r || a.xmp) printf("%s: result %d xmp %u\n", name, r, a.xmp);
    if (a.xmp) { ck(r == G9R_E_NOSLOT && !memcmp(F, orig, n), "existing XMP untouched"); free(F); return; }
    ck(r == 0, "written"); if (r) { ck(!memcmp(F, orig, n), "refused: untouched"); free(F); return; }
    ck(!jpeg_scan(F, n, &b) && b.xmp && b.sos == a.sos && b.exif == a.exif, "segments"); u32 ext; ck(!tiff_extent(F + b.exif + 10, b.exif_end - b.exif - 10, &ext), "Exif still valid");
    ck(!memcmp(F, orig, b.exif + 2) && !memcmp(F + b.exif + 4, orig + b.exif + 4, b.exif_end - b.exif - 4), "Exif, maker note, thumbnail: same bytes"); ck(!memcmp(F + a.exif_end, orig + a.exif_end, n - a.exif_end), "everything after it: same bytes");
    ck(has("<nova:Film>Portrait 400 &amp; &lt;Test&gt;</nova:Film>") && has("<nova:FilmStrength>80</nova:FilmStrength>") && has("<?xpacket end='w'?>"), "fields");
    if (save) { FILE *f = fopen(save, "wb"); fwrite(F, 1, n, f); fclose(f); }
    u8 *done = malloc(n); memcpy(done, F, n); ck(g9_meta_set("x", &m, (u8 *)wk, sizeof wk) == G9R_E_NOSLOT && !memcmp(F, done, n), "a second time: untouched");
    long total = a.exif_end - b.exif_end; long step = total > 5000 ? 331 : 1;                                   /* power cuts */
    for (long c = 0; c <= total + 2; c += (c > total - 5 ? 1 : step)) { memcpy(F, orig, n); budget = c; g9_meta_set("x", &m, (u8 *)wk, sizeof wk); budget = -1; jinfo q; u32 e2;
        ck(!jpeg_scan(F, n, &q) && q.sos == a.sos || c == total + 1, "cut: still a valid JPEG"); if (c <= total) ck(!q.xmp && !tiff_extent(F + q.exif + 10, q.exif_end - q.exif - 10, &e2), "cut: Exif as before");
        ck(!memcmp(F + a.exif_end, orig + a.exif_end, n - a.exif_end), "cut: picture untouched"); }
    free(done); free(F);
}
static void t(int ms, int on, u32 card, int keys, int menu) { for (int i = 0; i < ms; i += 20) { tick += 20; g9_meta_tick(tick, menu, on, card, keys); } }
#define W() (g9_meta_stats[0])
int main(int argc, char **argv)
{
    static u8 b[8192]; long n = made(b); one(b, n, "made-up", 0); int files = 0;
    for (int i = 1; argc > 1 && i < 500; i++) { char p[600], q[600]; sprintf(p, "%s/%d.jpg", argv[1], i); FILE *f = fopen(p, "rb"); if (!f) break; fseek(f, 0, SEEK_END); long l = ftell(f); rewind(f); u8 *o = malloc(l); fread(o, 1, l, f); fclose(f); sprintf(q, "%s/%d.out.jpg", argv[1], i); one(o, l, p, getenv("META_OUT") ? (sprintf(q, "%s/%d.jpg", getenv("META_OUT"), i), q) : 0); free(o); files++; }
    /* the queue */
    opens = 0; F = malloc(n); flen = n; memcpy(F, b, n); shot = 100 << 16 | 40; t(12000, 1, 0, 0, 0); ck(!W() && !opens, "nothing at start-up"); opens = 0;
    #define FRESH() memcpy(F, b, n)
    shot++; t(3000, 1, 0, 0, 0); ck(!W(), "waits"); t(3000, 1, 0, 1, 0); t(3900, 1, 0, 0, 0); ck(!W(), "a pressed button starts the wait again"); t(1900, 1, 0, 0, 0); ck(!W(), "the size is watched for 2 s"); t(400, 1, 0, 0, 0); ck(W() == 1 && has("Film 1<"), "then writes"); ck(!strcmp(last_path, "A:\\DCIM\\100_PANA\\P1000041.JPG"), "the right file"); t(9000, 1, 0, 0, 0); ck(W() == 1 && g9_meta_stats[1] == 0, "once");
    FRESH(); shot++; t(100, 1, 0, 0, 0); filmno = 2; t(8000, 1, 0, 0, 0); ck(W() == 2 && has("Film 1<"), "the film at the time of the shot"); 
    int o0 = opens; exists = 0; for (int i = 0; i < 60; i++) { shot++; t(100, 1, 0, 0, 0); } int s2 = g9_meta_stats[2]; t(8000, 1, 0, 0, 0); ck(g9_meta_stats[2] - s2 == 60, "a burst of 60: every file looked at"); exists = 1;
    int w = W(); opens = 0; shot++; t(100, 1, 0, 0, 0); t(9000, 1, 0, 0, 1); ck(W() == w, "not while a menu is open"); recd = 1; t(8000, 1, 0, 0, 0); ck(W() == w, "not while recording"); recd = 0; FRESH(); t(8000, 1, 0, 0, 0); ck(W() == w + 1, "afterwards");
    FRESH(); w = W(); shot = 103 << 16 | 900; t(9000, 1, 1, 0, 0); ck(W() == w, "another card: nothing"); shot = 103 << 16 | 950; t(9000, 1, 1, 0, 0); ck(W() == w, "its numbering settles: nothing"); t(5000, 1, 1, 0, 0); shot++; t(8000, 1, 1, 0, 0); ck(W() == w + 1, "a shot on it: written");
    FRESH(); w = W(); shot -= 5; t(9000, 1, 1, 0, 0); shot += 900; t(9000, 1, 1, 0, 0); ck(W() == w, "numbers going back or jumping: nothing"); shot = 104 << 16 | 1; t(9000, 1, 1, 0, 0); ck(W() == w + 1 && !strcmp(last_path, "A:\\DCIM\\104_PANA\\P1040001.JPG"), "next folder");
    FRESH(); w = W(); opens = 0; shot++; t(9000, 0, 1, 0, 0); t(9000, 1, 1, 0, 0); ck(W() == w && !opens, "switched off: no file is opened"); filmno = 0; shot++; t(9000, 1, 1, 0, 0); ck(W() == w && !opens, "no look in use: nothing");
    FRESH(); filmno = 3; w = W(); growing = 1; shot++; t(30000, 1, 1, 0, 0); ck(W() == w, "a JPEG that still grows is left alone"); growing = 0; t(5000, 1, 1, 0, 0); ck(W() == w + 1, "written once it is complete");
    FRESH(); w = W(); shot++; t(1000, 1, 1, 0, 0); shot -= 9; t(12000, 1, 1, 0, 0); ck(W() == w, "numbers go back: queued shots are dropped");
    { g9_meta m; memset(&m, 0, sizeof m); m.film_on = 1; for (int i = 0; i < 23; i++) m.film[i] = (char)(i < 12 ? 0x80 + i * 9 : i - 11); FRESH(); ck(!g9_meta_set("x", &m, (u8 *)wk, sizeof wk), "odd name written");
      jinfo q; jpeg_scan(F, n, &q); int bad = 0; for (u32 i = q.xmp + 4 + 29 + 60; i < q.xmp_end - 1; i++) bad |= F[i] >= 0x7f || (F[i] < 0x20 && F[i] != 10); ck(!bad && has("<nova:Film>???????????????????????<"), "only plain ASCII after the packet header"); }
    printf("test_meta: %d real files, %d checks, %d failed\n", files, checks, fails); return fails != 0;
}
