/* host/test_playback.c -- src/playback.c on made-up and real files. Run: sh host/test_playback.sh [folder] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include "plat.h"
static const u8 *BASE; static int rec; int p_recording(void) { return rec; } static u8 code[8]; static int patches;
u8 p_peek8(u32 a) { return code[a & 7]; } void p_code_patch(u32 a, const u8 *b, u32 n) { memcpy(code + (a & 7), b, n); patches++; }
static int fw_read(const u32 *st, u32 n, u8 *out, u32 *got) { u32 *s = (u32 *)st; if (s[2] + n > s[1]) { *got = 0; return 1; } memcpy(out, BASE + s[0] + s[2], n); s[2] += n; *got = n; return 0; }
#include "pb.inc"
static int fails, checks; static void ck(int ok, const char *m) { checks++; if (!ok) { fails++; printf("FAIL %s\n", m); } }
static u8 marker(u8 *b, u32 n, u32 at) { BASE = b; u32 st[3] = {0, n, at + 1}, got = 0; u8 o = 0; pb_read(st, 1, &o, &got); return o; }
static long find(const u8 *b, long n) { long p = 2; while (p + 4 < n && b[p] == 0xff && b[p + 1] != 0xda) { if (b[p + 1] == 0xe2) return p; p += 2 + (b[p + 2] << 8 | b[p + 3]); } return 0; }
int main(int argc, char **argv)
{
    int files = 0; DIR *d = argc > 1 ? opendir(argv[1]) : 0; struct dirent *e; static u8 seg[98]; int have = 0;
    static const u8 H[98] = {0xff,0xe2,0,96,'M','P','F',0,'I','I',42,0,8,0,0,0,3,0, 0,0xb0,7,0,4,0,0,0,'0','1','0','0', 1,0xb0,4,0,1,0,0,0,2,0,0,0, 2,0xb0,7,0,32,0,0,0,50,0,0,0,0,0,0,0, 0,0,3,0x80, 0,0,16,0, 0,0,0,0, 2,0,0,0, 2,0,1,0x40, 0,0,2,0, 0,0,8,0, 0,0,0,0, 0xff,0xd8,0,0};
    memcpy(seg, H, 98);
    /* the layout in the source: entry 1 size at 62, offset 66, entry 2 flags at 74.. ; the made-up segment below follows the check itself */
    memset(seg + 58, 0, 40); memcpy(seg + 58, "\0\0\3\x80", 4); seg[64] = 16; seg[70] = 2; seg[74] = 2; seg[76] = 1; seg[77] = 0x40; seg[80] = 2; seg[84] = 8; seg[96] = 0xff; seg[97] = 0xd8;
    if (d) while ((e = readdir(d))) { char p[900]; if (!strstr(e->d_name, ".JPG") && !strstr(e->d_name, ".jpg")) continue; sprintf(p, "%s/%s", argv[1], e->d_name); FILE *f = fopen(p, "rb"); if (!f) continue; fseek(f, 0, SEEK_END); long n = ftell(f); rewind(f); u8 *b = malloc(n); fread(b, 1, n, f); fclose(f); long at = find(b, n);
        if (at) { ck(marker(b, n, at) == 0xef, "real file: preview index recognised"); rec = 1; ck(marker(b, n, at) == 0xe2, "while recording: as the camera"); rec = 0; } else printf("%s: no MPF\n", e->d_name); free(b); files++; }
    for (int off = 0; off < 4; off++) for (int n = 1; n <= 98; n++) { u8 *b = malloc(off + n); memcpy(b + off, seg, n); u8 *x = b; BASE = x; if (n >= 2) { u8 m = marker(b, off + n, off); if (n < 98) ck(m == 0xe2, "cut short: left alone, nothing read outside"); else have = m == 0xef; } free(b); }
    ck(have, "made-up index recognised");
    for (int i = 0; i < 62; i++) { u8 b[98]; memcpy(b, seg, 98); b[i] ^= 0x41; if (i != 1) ck(marker(b, 98, 0) != 0xef, "any other index: left alone"); }
    u32 seed = 7; for (int r = 0; r < 200000; r++) { u8 b[98]; memcpy(b, seg, 98); for (int k = 0; k < 4; k++) { seed = seed * 1103515245 + 12345; b[62 + (seed >> 16) % 36] = (u8)(seed >> 8); } marker(b, 98, 0); } checks++;
    printf("test_playback: %d real files, %d checks, %d failed\n", files, checks, fails); return fails != 0;
}
