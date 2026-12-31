/* pwroff.h -- majorton23.36: is the camera being switched off? (frxncyyy/nova issue #13)
 *
 * Switching off is a chain of steps in the firmware (v1.3 0x2b10cc): it waits for the card, the lens and its other tasks,
 * without a time limit in the parts read so far, and only then cuts the power. NOVA's task kept running through it and could
 * start a card write or draw meanwhile. Two signals, read only:
 *   switch  0x7f081080 bit 5: 1 = ON (firmware v1.3 0x17bfea: 0 -> goes on switching off)
 *   mode    the camera mode the firmware is changing to, 0 = off (v1.3 0x2b15da stores it, then runs 0x2b10cc for 0);
 *           covers Sleep Mode too, where the switch stays ON
 * A signal counts only after it was seen in its "on" state, so one that never reads as expected changes nothing. */
#pragma once
#define PO_SWITCH 1u
#define PO_MODE   2u
#define PO_BACK_MS 1000u              /* switched back on: NOVA goes on once both signals were good for this long */
typedef struct { unsigned int t; unsigned char seen, why, off; } po_state;
/* returns 1 while the camera is switching off; p->why = what said so (PO_*) */
static inline int po_step(po_state *p, unsigned int now, int sw_on, unsigned int mode_next)
{
    if (sw_on) p->seen |= PO_SWITCH;
    if (mode_next) p->seen |= PO_MODE;
    unsigned int w = (!sw_on ? p->seen & PO_SWITCH : 0) | (!mode_next ? p->seen & PO_MODE : 0);
    if (w) { p->why = (unsigned char)(p->off ? p->why | w : w); p->off = 1; p->t = now; }
    else if (p->off && now - p->t >= PO_BACK_MS) p->off = 0;
    return p->off;
}
