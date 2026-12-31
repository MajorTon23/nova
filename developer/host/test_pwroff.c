/* host/test_pwroff.c -- when NOVA takes the camera for switching off (src/pwroff.h). Run: sh host/test_pwroff.sh */
#include <stdio.h>
#include "pwroff.h"
static int fails, checks; static void ck(int ok, const char *m) { checks++; if (!ok) { fails++; printf("FAIL %s\n", m); } }
int main(void)
{
    static const unsigned int T0[] = { 0u, 5000u, 0xffffff00u };                /* the clock may wrap */
    for (int k = 0; k < 3; k++) {
        unsigned int t = T0[k]; po_state p = {0};
        for (int i = 0; i < 100; i++) ck(!po_step(&p, t += 80, 0, 0), "signals never seen on: nothing changes");
        for (int i = 0; i < 100; i++) ck(!po_step(&p, t += 80, 0, 1), "a switch bit that always reads 0: nothing changes");
        for (int i = 0; i < 100; i++) ck(!po_step(&p, t += 80, 1, 1 + i % 10), "in use, any mode: nothing changes");
        ck(po_step(&p, t += 80, 0, 1) && p.why == PO_SWITCH, "switch off: at once");
        ck(po_step(&p, t += 80, 0, 0) && p.why == (PO_SWITCH | PO_MODE), "then the mode");
        for (int i = 0; i < 1000; i++) ck(po_step(&p, t += 80, 0, 0), "stays off");
        unsigned int back = t; while (po_step(&p, t += 80, 1, 1)) ck(t - back < PO_BACK_MS, "back on: resumes after a second");
        ck(t - back >= PO_BACK_MS, "and not before");
        ck(po_step(&p, t += 80, 1, 0) && p.why == PO_MODE, "Sleep Mode: switch on, mode 0");
        po_step(&p, t += 500, 1, 1); ck(po_step(&p, t += 80, 0, 1), "off again within the second");
        for (int i = 0; i < 40; i++) ck(po_step(&p, t += 300, i & 1, 1), "switch flicked back and forth: stays off");
    }
    printf("test_pwroff: %d checks, %d failed\n", checks, fails); return fails != 0;
}
