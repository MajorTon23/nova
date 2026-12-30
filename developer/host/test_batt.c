/* host/test_batt.c -- the battery tag (feat.c, cut out by test_batt.sh): voltage to %, smoothing, the "when low" mode, readings
 * that are not a battery. Run: sh host/test_batt.sh */
#include <stdio.h>
#include <string.h>
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32;
static u32 now = 1000; static int volt = 760, cold, bars = 2, fails, checks, other;
static u32 p_ticks(void) { return now; }
static u16 p_peek16(u32 a) { if (a == 0x40a00) return (u16)volt; if (a == 0x40a28) return (u16)cold; other++; return 0; }
static int p_battery_bars(void) { return bars; }
static int fmt_int(char *b, int v) { return sprintf(b, "%d", v); }
#include "batt.inc"
static void ck(int ok, const char *m, int v) { checks++; if (!ok && fails++ < 40) printf("FAIL %s (%d)\n", m, v); }
static char t[8];
static int run(int ms) { int r = 0; for (int k = 0; k < ms; k += 30) { now += 30; r = batt_tag(t); } return r - 1; }
static int fresh(int mode, int v) { batt_mode = 0; batt_tag(t); batt_mode = mode; volt = v; return run(30); }
int main(void)
{
    ck(batt_tag(t) == 0 && !t[0], "off by default", 0);
    static const struct { int v, p; } P[] = { {600,0}, {666,0}, {712,33}, {756,67}, {810,100}, {840,100}, {689,16}, {734,50}, {783,83} };
    for (int i = 0; i < 9; i++) ck(batt_pct(P[i].v) == P[i].p, "reference point", P[i].v);
    for (int v = 501; v <= 900; v++) ck(batt_pct(v) >= batt_pct(v - 1) && batt_pct(v) - batt_pct(v - 1) <= 1 && batt_pct(v) <= 100, "never backwards, no jump", v);
    for (int v = 500; v <= 900; v++) { int p = fresh(1, v), n; ck(p >= 0 && p <= 100 && p % 5 == 0 && p - batt_pct(v) <= 2 && batt_pct(v) - p <= 2, "steps of 5, nearest", v); ck(sscanf(t, "%d%%", &n) == 1 && n == p && strlen(t) <= 4, "text", v);
        int b = v >= 756 ? 3 : v >= 712 ? 2 : v >= 666 ? 1 : 0; ck(b == 3 ? p >= 65 : b == 2 ? p >= 35 && p <= 65 : b == 1 ? p <= 35 : p == 0, "agrees with the camera's bars", v); }
    cold = 25; ck(fresh(1, 731) == 65, "cold correction counts", 0); cold = 300; ck(fresh(1, 756) == 65, "a cold correction out of range does not", 0); cold = 0;
    /* smoothing */
    fresh(1, 783); volt = 745; int a = run(900), b = run(3000), c = run(20000); ck(a >= 75 && b < a && c == 60, "a drop is followed slowly", a * 10000 + b * 100 + c);
    fresh(1, 783); volt = 745; run(500); volt = 783; { int q = run(3000); ck(q >= 80, "a half-second sag costs one step at most", q); }
    fresh(1, 734); int s = run(5000), ch = 0; for (int i = 0; i < 400; i++) { volt = 734 + (i * 7 % 5) - 2; int q = run(500); ch += q != s; s = q; } ck(ch == 0, "no flicker with a noisy voltage", ch);
    fresh(1, 736); s = run(5000); ch = 0; for (int i = 0; i < 400; i++) { volt = i & 8 ? 738 : 735; int q = run(500); ch += q != s; s = q; } ck(ch <= 1, "no flicker between two steps", ch);
    int last = fresh(1, 830), back = 0; for (int v = 830; v >= 640; v--) { volt = v; int q = run(8000); back += q > last; last = q; } ck(!back && last == 0, "a discharge only goes down, to 0", back);
    /* when low */
    ck(fresh(2, 783) == -1, "when low: hidden at 85 %", 0); int on = -1, off = -1;
    for (int v = 783; v >= 680; v--) { volt = v; int q = run(8000); if (q >= 0 && on < 0) on = q; } ck(on == 30, "comes at 30 %", on);
    for (int v = 680; v <= 760; v++) { volt = v; int q = run(8000); if (q >= 0) off = q; } ck(off == 35, "35 % is the last one, gone at 40 %", off);
    for (int v = 760; v >= 712; v--) { volt = v; ck(run(8000) == -1, "35 % on the way down: not yet", v); }
    /* not a battery */
    static const int BAD[] = { 0, 1, 499, 901, 4095, 65535 };
    for (int m = 1; m <= 2; m++) for (int i = 0; i < 6; i++) { fresh(m, 680); ck(batt_tag(t) > 0, "shown before", BAD[i]); volt = BAD[i]; ck(run(600) == -1 && !t[0], "a reading out of range: gone at once", BAD[i]); volt = 680; ck(run(600) == 10, "back, from the new reading", run(1)); }
    fresh(1, 760); bars = -1; ck(run(600) == -1, "the camera shows no battery (mains): gone", 0); bars = 2; ck(run(600) == 70, "back", run(1));
    fresh(1, 830); now += 60000; volt = 690; ck(run(30) == 15 || run(1) == 15, "after a long pause the new value at once", run(1));
    now = 0xfffffe00u; fresh(1, 760); ck(run(5000) == 70, "the clock wraps round", run(1));
    ck(other == 0, "reads only its two addresses", other);
    printf("test_batt: %d checks, %d failed\n", checks, fails); return fails != 0;
}
