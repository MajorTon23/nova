"""NOVA's live-view overlays on the emulated camera screen: the real HUD code over the real firmware v1.2 image (run.sh).
The OSD buffers are 1280 x 720: the monitor shows their top left 720 x 480, the viewfinder all of it."""
import os, struct, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'ready')); import emu_ready as E
from emu_ready import OSD, SYM, check
W, H = 1280, 720; ZERO = bytes(W * H * 4); ICON = 0xffffffff
class Cam(E.Cam):
    def __init__(c, guides=0, dim=0, safe=0, frame=0, batt=0, evf=0, movie=0, aspect=0x100):
        super().__init__(0); c.native = []; c.w32(SYM['test_bars'], 2); c.w16(0x40a00, 756); c.w32(SYM['batt_mode'], batt); c.w16(0x1f5d0c8 + 0x67c, aspect)
        c.w8(0x1f5d0c8 + 0x348, 0x27 if movie else 0); c.out(evf); c.call('test_cfg', guides, dim, safe, frame)
    def out(c, evf): c.w32(0x1d766c4, evf); c.w8(0x1f5d0c8 + 0x24, evf)
    def rec(c, on): c.w32(SYM['test_rec'], on)
    def draw(c):                                                     # the camera draws a whole new frame and shows it
        b = OSD[1 - c.front()]; c.mu.mem_write(b, ZERO)
        for x, y, w, h in c.native:
            for r in range(y, y + h): c.mu.mem_write(b + (r * W + x) * 4, struct.pack('<I', ICON) * w)
        c.present()
    def go(c, n=8, every=3):
        for i in range(n):
            c.t += 30; c.call('test_tick')
            if every and i % every == every - 1: c.draw()
    def px(c, b=None):
        return struct.unpack('<%dI' % (W * H), c.mu.mem_read(OSD[c.front()] if b is None else OSD[b], W * H * 4))
def box(p, f):                                                       # bounding box and number of the pixels f accepts
    k = [i for i, v in enumerate(p) if v and f(v)]
    return (min(i % W for i in k), k[0] // W, max(i % W for i in k) + 1, k[-1] // W + 1, len(k)) if k else None
batt = lambda v: v & 0xff00ffff == 0x0100c1fe                        # flat test colours with the compositor's mark in the low bits
CHIP = 0x81828182; TAGS = ((8, 64), (16, 96)); LINE = 0xfffffffe
def tag(c, b=None): return box(c.px(b), batt)
def at(x, y): return (x, y, x + 88, y + 20, 88 * 20)
HOME, SIDE = at(624, 126), at(8, 92); BAT = ((624, 126), (1124, 126))
def tags_ok(c, evf, bufs=(0, 1), chip=1, side=0, low=0, inn=0):                           # both tags whole at their place, except exactly the camera's pixels, which are whole too
    x0, y0 = TAGS[evf]; x0 += inn * (152 if evf else 40); y0 += low * (42 if evf else 28); bx, by = (x0, y0 + 28) if side == 1 else (x0 + 180, y0 + 2) if side else (BAT[evf][0] - (0 if evf else 40 * inn), 126)
    for b in bufs:
        p = c.px(b); nat = {r * W + q for x, y, a, d in c.native for r in range(y, y + d) for q in range(x, x + a)}
        if any(p[i] != ICON for i in nat): return False
        for x, y, w, h, f in ((x0, y0, 176, 24, lambda v: v == CHIP), (bx, by, 88, 20, batt))[0 if chip else 1:]:
            if any(not f(p[r * W + q]) for r in range(y, y + h) for q in range(x, x + w) if r * W + q not in nat): return False
        if sum(v == CHIP or batt(v) for v in p) > (176 * 24 if chip else 0) + 88 * 20: return False
    return True
def native_ok(c): return all(box(c.px(b), lambda v: v == ICON) == box_of(c.native) for b in (0, 1))
def box_of(n): return (min(x for x, *_ in n), min(y for _, y, *_ in n), max(x + w for x, _, w, _ in n), max(y + h for _, y, _, h in n), sum(w * h for *_, w, h in n))
def clean(c): return all(not any(v and v != ICON for v in c.px(b)) for b in (0, 1))
def battery():
    c = Cam(); c.go(); check('battery tag off: nothing on the screen, HUD not even installed', clean(c) and not c.call('test_installed'))
    c = Cam(batt=1); c.go(); check('photo, monitor: under the battery icon, 65 %% %s' % (tag(c),), tag(c) == HOME and all(v >> 16 & 0xfc == 64 for v in c.px() if v))
    c.go(9, 0); check('no redraw by the camera: it stays', tag(c) == HOME)
    c.w8(0x1f5d0c8 + 0x348, 0x27); c.go(); check('movie mode: same place', tag(c, 0) == tag(c, 1) == HOME)
    c.w32(SYM['batt_mode'], 0); c.go(3, 0); c.go(); check('switched off: gone from both buffers', clean(c))
def mains():
    c = Cam(batt=1); c.go(); c.w16(0x40a00, 1200); c.go(30); a = clean(c); c.w16(0x40a00, 756); c.go(30); b = tag(c); c.w32(SYM['test_bars'], 0xffffffff); c.go(30)
    check('mains adapter: gone, and back with the battery', a and b == HOME and clean(c))
def viewfinder():
    c = Cam(batt=1, evf=1); c.w32(SYM['test_note'], 1); c.go(); check('viewfinder: under its battery icon too', tags_ok(c, 1))
    c.out(0); c.go(); a = tags_ok(c, 0); c.out(1); c.go(); check('monitor and back: one of each every time, nothing left behind', a and tags_ok(c, 1))
def level(evf=0):                                                    # the level gauge and its line move all the time, once right across the tags
    c = Cam(batt=1, evf=evf); c.w32(SYM['test_note'], 1); c.go(); bad = 0; k = 3 if evf else 2
    for i in range(40):
        y = (40 + 3 * i) * k // 2; c.native = [(0, y, 700, 3), (60, y + 20, 30, 12), (240 * k // 2, 0, 2, 480 * k // 2), (100, 0, 2, 480 * k // 2)]; c.t += 30; c.draw(); f = c.front(); bad += not tags_ok(c, evf, (f,)); c.call('test_tick'); bad += not tags_ok(c, evf, (f,))
    check('%s, level gauge moving across, 40 frames: the tags never move or vanish, the gauge is whole (%d bad)' % ('viewfinder' if evf else 'monitor', bad), bad == 0)
    c.native = []; c.go(); a = tags_ok(c, evf); c.w32(SYM['test_note'], 0); c.w32(SYM['batt_mode'], 0); c.go(3, 0); c.go(); check('gauge gone: whole again; switched off: nothing left', a and clean(c))
def level_evf(): level(1)
def hidden():
    c = Cam(batt=1); c.go(); c.w32(0x1d6dbd4, 2); c.go(6); a = clean(c); c.w32(0x1d6dbd4, 1); c.go(12); check('camera menu or playback: hidden, then back', a and tag(c) == HOME)
def dark(g, asp):                                                    # darkening, guide and safe-area lines of NOVA under the tags; tags come, change and go without a hole
    c = Cam(guides=g, dim=2, safe=1, frame=1, aspect=asp); c.rec(1); c.go(12); a = c.px(0), c.px(1); f0 = c.front(); c.w32(SYM['test_note'], 1); c.w32(SYM['batt_mode'], 1); c.go(3, 0); b = tags_ok(c, 0, (c.front(),)); c.go(9); b2 = tags_ok(c, 0)
    p = c.px(0); same = all(q == v or q == CHIP or batt(q) for v, q in zip(a[0], p)); c.w32(SYM['test_note'], 0); c.go(3, 0); c.w32(SYM['batt_mode'], 0); c.go(3, 0); e = c.px() == a[0]; c.go(9)
    check('guide %d, picture %x, darkening, safe area: tags whole over them, nothing else changed; gone without a hole' % (g, asp >> 8), a[0] == a[1] and b and b2 and same and e and (c.px(0), c.px(1)) == a)
def dark_1(): dark(6, 0x200); dark(8, 0x300)
def dark_2(): dark(1, 0x200); dark(7, 0x100)
RED = 0xeb2828fe; TABS = [(640, 100, 80, 60), (640, 200, 80, 60), (0, 440, 60, 40), (300, 0, 40, 30)]      # touch tabs and icons that reach the edge of the monitor
def edge(i, w, h): x, y = i % W, i // W; return x < w and y < h and (x < 4 or y < 4 or x >= w - 4 or y >= h - 4)
def frame_ok(c, w, h, on=1, bufs=(0, 1), others=0):                 # red on every edge pixel the camera left free, nowhere else
    for b in bufs:
        p = c.px(b); nat = {r * W + q for x, y, a, d in c.native for r in range(y, y + d) for q in range(x, x + a)}
        for i, v in enumerate(p):
            want = ICON if i in nat else RED if on and edge(i, w, h) else 0
            if v != want and not (others and want == 0): return False
    return True
def frame(evf=0):
    w, h = (1280, 720) if evf else (720, 480); name = 'viewfinder' if evf else 'monitor'
    c = Cam(frame=1, evf=evf); c.native = [(x * w // 720, y * h // 480, a * w // 720, d * h // 480) for x, y, a, d in TABS]; c.go(); check(name + ', not recording: no frame, icons whole', frame_ok(c, w, h, 0))
    c.rec(1); c.go(2, 0); f = c.front(); check(name + ', recording starts, the camera draws nothing: the frame is there', frame_ok(c, w, h, 1, (f,)))
    c.go(9); check(name + ', recording: the whole edge is red, except under the icons', frame_ok(c, w, h))
    c.native = c.native[2:]; c.go(9); check(name + ', icons gone: red there too', frame_ok(c, w, h)); c.native = [(100, 0, 90, 20)]; c.go(9); check(name + ', a new icon on the edge: on top', frame_ok(c, w, h))
    c.rec(0); c.go(2, 0); f = c.front(); a = frame_ok(c, w, h, 0, (f,)); c.go(9); check(name + ', recording ends: gone from both buffers, icons whole', a and frame_ok(c, w, h, 0))
def frame_evf(): frame(1)
def frame_switch():
    c = Cam(frame=1); c.rec(1); c.native = TABS; c.go(); a = frame_ok(c, 720, 480); c.out(1); c.go(2, 0); f = c.front(); q = frame_ok(c, 1280, 720, 1, (f,)); c.go(9); b = frame_ok(c, 1280, 720)
    c.out(0); c.go(9); check('monitor, viewfinder, monitor while recording: the right size each time, nothing left of the other', a and q and b and frame_ok(c, 720, 480))
    c.w32(SYM['test_rec'], 1); c.call('test_cfg', 0, 0, 0, 0); c.go(9); check('option switched off while recording: gone', frame_ok(c, 720, 480, 0))
def frame_hidden():
    c = Cam(frame=1); c.rec(1); c.go(); c.w32(0x1d6dbd4, 2); c.go(6); a = clean(c); c.w32(0x1d6dbd4, 1); c.go(9); check('camera menu while recording: hidden, then back', a and frame_ok(c, 720, 480))
def with_all(g, asp):                                               # guides, darkening, safe area, film chip and battery tag: not one pixel different with the frame
    def shot(fr):
        c = Cam(guides=g, dim=2, safe=2, frame=fr, batt=1, aspect=asp); c.native = TABS; c.w32(SYM['test_note'], 1); c.rec(1); c.go(12); a = c.px(0), c.px(1); c.rec(0); c.go(3, 0); return a, c.px(c.front()), c
    (a, _, _), (b, e, c) = shot(0), shot(1); same = all(q == (p or (RED if edge(i, 720, 480) else 0)) for x, y in zip(a, b) for i, (p, q) in enumerate(zip(x, y)))
    check('guide %d, picture %x, darkening, safe area, chip and battery: the frame changes none of them, and leaves nothing' % (g, asp >> 8), same and e == a[c.front()])
def all_1(): with_all(1, 0x200); with_all(3, 0x100)
def all_2(): with_all(6, 0x200); with_all(7, 0x100)
def all_3(): with_all(8, 0x300); with_all(5, 0x200)
# the camera's own Guide Line (thirds, 4 x 4 with diagonals, a cross), with touch tabs and icon rows: both tags stay visible, no pixel of the camera changed
def lines(kind, w, h, x0, x1, y0, y1):
    a, b = x1 - x0, y1 - y0; out = []; v = lambda x: out.append((x, y0, 2, b)); z = lambda y: out.append((x0, y, a, 2))
    if kind == 'thirds': [(v(x0 + a * i // 3), z(y0 + b * i // 3)) for i in (1, 2)]
    if kind == 'diagonals':
        [(v(x0 + a * i // 4), z(y0 + b * i // 4)) for i in (1, 2, 3)]
        for i in range(0, a - 2, 2): y = y0 + b * i // a; out += [(x0 + i, y, 2, 2), (x0 + i, y1 - 2 - (y - y0), 2, 2)]
    if kind == 'cross': v(x0 + a * 2 // 5); z(y0 + b * 11 // 40)
    return out
def grid(kind):
    for evf in (0, 1):
        for asp, r in ((0x100, (40, 680, 0, 480)), (0x200, (0, 720, 0, 480)), (0x300, (0, 720, 38, 442))):
            w, h = (1280, 720) if evf else (720, 480); x0, x1, y0, y1 = r[0] * w // 720, r[1] * w // 720, r[2] * h // 480, r[3] * h // 480
            for movie in (0, 1):
                c = Cam(guides=1, safe=1, frame=1, batt=1, evf=evf, movie=movie, aspect=asp); c.w32(SYM['test_note'], 1); s = lambda x, y, a, b: (x * w // 720, y * h // 480, a * w // 720, b * h // 480)
                c.native = lines(kind, w, h, x0, x1, y0, y1) + [s(8, 8, 706, 40), s(100, 66, 300, 40), s(8, 116, 64, 108), s(640, 170, 80, 60), s(640, 240, 80, 60), s(0, 328, 112, 92), s(8, 440, 704, 30)]
                c.go(12); a = tags_ok(c, evf); c.go(9, 0); check('%s, %s, %s, picture %x: both tags at their place, lines and icons whole' % (kind, 'viewfinder' if evf else 'monitor', 'video' if movie else 'photo', asp >> 8), a and tags_ok(c, evf))
def grid_1(): grid('thirds')
def grid_2(): grid('diagonals')
def grid_3(): grid('cross')
# the camera's touch panel over the battery icon: the tag goes under the film chip, and back when the panel closes
def touch(c, i, code, *b):                                           # touch area record i: boxes in screen pixels; none = free
    a = 0x3e035f0 + i * 0x254; c.w16(a, 1 if b else 0xffff); c.w16(a + 2, code); c.w8(a + 4, len(b))
    for k, (x, y, w, h) in enumerate(b): c.mu.mem_write(a + 6 + 8 * k, struct.pack('<4H', x // 2, y // 2, (x + w) // 2 - 1, (y + h) // 2 - 1))
def panel():
    c = Cam(batt=1, guides=1, safe=1, frame=1, aspect=0x200); c.w32(SYM['test_note'], 1); icons = [(652, 8, 62, 50), (660, 66, 36, 58), (580, 66, 56, 40)]; tabs = [(660, 162, 62, 112), (660, 274, 62, 84), (660, 358, 62, 112)]
    c.native = icons + tabs; touch(c, 0, 0x1001, (0, 0, 720, 480)); touch(c, 1, 0x1037, (0, 360, 60, 60)); touch(c, 2, 0x1040, *tabs); c.go(20); check('battery, focus, Wi-Fi, stabiliser icons and closed touch tabs: under the battery icon', tags_ok(c, 0))
    op = [(650, 4 + 94 * i, 70, 88) for i in range(5)]; bad = 0
    for i in range(5):
        c.native = icons[2:] + op; touch(c, 2, 0x1040, *op); c.go(2); c.draw(); c.draw(); a = tags_ok(c, 0, side=1); c.go(40); a = a and tags_ok(c, 0, side=1)
        touch(c, 2, 0); c.go(3); touch(c, 2, 0x1040, *op); c.go(3); a = a and tags_ok(c, 0, side=1)                        # the camera rebuilds its list
        c.native = icons + tabs; touch(c, 2, 0x1040, *tabs); c.go(21); bad += not (a and tags_ok(c, 0))
    check('touch panel opened and closed 5 times: under the film chip while open, back afterwards, nothing left behind (%d bad)' % bad, bad == 0)
    touch(c, 2, 0x1040, (650, 4, 70, 88)); c.go(6); a = tags_ok(c, 0, side=1); touch(c, 2, 0x1040, *tabs); c.go(21); check('panel known only by its touch area: same', a and tags_ok(c, 0))
    c.native = icons + tabs + [(640, 120, 72, 40)]; c.go(6); a = tags_ok(c, 0, side=1); c.native = icons + tabs; c.go(21); check('an icon right on its place, no touch area: same', a and tags_ok(c, 0))
    c.w32(SYM['batt_mode'], 0); c.w32(SYM['test_note'], 0); c.call('test_cfg', 0, 0, 0, 0); c.go(3, 0); c.go(); check('switched off: nothing left', all(not any(v and v != ICON for v in c.px(b)) for b in (0, 1)))
def panel_evf():
    c = Cam(batt=1, evf=1); c.w32(SYM['test_note'], 1); c.native = [(1126, 8, 84, 50), (1226, 66, 36, 58), (1140, 66, 56, 40)]; touch(c, 2, 0x1040, (650, 4, 70, 88)); c.go(20); a = tags_ok(c, 1); c.out(0); c.go(); b = tags_ok(c, 0, side=1); c.out(1); c.go(21); check('viewfinder: under its battery icon, a touch panel of the monitor does not matter there', a and b and tags_ok(c, 1))
# the camera's large mode button (Creative Video, before recording) and the edges of a 4:3 picture (open gate)
def button(k): s = lambda *b: tuple(v * k // 2 for v in b); return [s(8, 8, 86, 2), s(8, 87, 86, 2), s(8, 8, 2, 80), s(92, 8, 2, 80), s(17, 25, 68, 50)]
def edges(k): return [(39 * k // 2 if k == 2 else 159, 0, 2, 240 * k), (680 if k == 2 else 1120, 0, 2, 240 * k)]
def mode(evf=0):
    k = 3 if evf else 2; n = 'viewfinder' if evf else 'monitor'; col = [(8 * k // 2, 116 * k // 2, 64 * k // 2, 108 * k // 2)]
    for clear in (0, 1):                                             # the button with a clear and with a filled background
        b = button(k) + ([(8 * k // 2, 8 * k // 2, 86 * k // 2, 81 * k // 2)] if clear else [])
        c = Cam(batt=1, evf=evf, movie=1); c.w32(SYM['test_note'], 1); c.go(); a = tags_ok(c, evf); c.native = b; c.go(20); q = tags_ok(c, evf, low=1)
        c.native = b + edges(k); c.go(20); r = tags_ok(c, evf, low=1, inn=1); c.native = edges(k); c.go(20); s = tags_ok(c, evf, inn=1); c.native = []; c.go(20)
        check('%s, mode button %s: chip below it; 4:3 edges: both tags inside; gone: back %s' % (n, 'filled' if clear else 'clear', (a, q, r, s)), a and q and r and s and tags_ok(c, evf))
    c.native = button(k) + edges(k); c.go(20); c.rec(1); c.go(3); c.native = edges(k); c.go(30); a = tags_ok(c, evf, low=1, inn=1); c.rec(0); c.go(20); check(n + ', recording starts, the button goes: the tags stay until it ends', a and tags_ok(c, evf, inn=1))
    c.w32(SYM['batt_mode'], 0); c.w32(SYM['test_note'], 0); c.go(3, 0); c.go(); check(n + ', switched off: nothing left', box(c.px(), lambda v: v != ICON) is None)
def mode_evf(): mode(1)
def mode_side():
    c = Cam(batt=1, movie=1); c.w32(SYM['test_note'], 1); b = button(2); touch(c, 2, 0x1040, (650, 4, 70, 88)); c.native = b; c.go(20); a = tags_ok(c, 0, side=1, low=1); c.native = b + edges(2); c.go(20); q = tags_ok(c, 0, side=1, low=1, inn=1)
    c.native = b + [(8, 120, 64, 100)]; c.go(20); r = tags_ok(c, 0, side=2, low=1); c.native = b; c.go(20); check('touch panel open: battery below the chip, beside it when the left icon column is there %s' % ((a, q, r),), a and q and r and tags_ok(c, 0, side=1, low=1))
def mode_dark():
    r = []
    for g in (0, 5, 7, 8):                                           # NOVA's own darkening reaches the edge of the picture: not a line of the camera
        for e in (0, 1):
            c = Cam(guides=g, dim=2, safe=1, batt=1, movie=1); c.w32(SYM['test_note'], 1); c.native = button(2) + (edges(2) if e else []); c.go(24); r.append(tags_ok(c, 0, low=1, inn=e))
    check('4:3 picture with guides and darkening, without and with edges: %s' % r, all(r))
def mode_own():                                                      # every guide and safe area of NOVA in every picture format: none of them is taken for the camera's
    bad = []
    for asp in (0x100, 0x200, 0x300, 0x400):
        for g, s in ((0, 1), (0, 2), (1, 1), (4, 2), (8, 1)):
            for evf in (0, 1):
                c = Cam(guides=g, dim=3, safe=s, frame=1, batt=1, evf=evf, aspect=asp); c.w32(SYM['test_note'], 1); c.go(16)
                if not tags_ok(c, evf): bad.append((hex(asp), g, s, evf))
    check('guides, darkening and safe area in all picture formats: the tags stay at their usual place %s' % bad, not bad)
def mode_switch():
    c = Cam(batt=1, movie=1); c.w32(SYM['test_note'], 1); c.native = button(2) + edges(2); c.go(20); c.native = []; c.out(1); c.go(20); a = tags_ok(c, 1); c.out(0); c.native = button(2); c.go(20); check('monitor, viewfinder, monitor: right places, nothing left behind', a and tags_ok(c, 0, low=1))
CASES = 'mode mode_evf mode_side mode_dark mode_switch mode_own panel panel_evf grid_1 grid_2 grid_3 battery mains viewfinder level level_evf hidden dark_1 dark_2 frame frame_evf frame_switch frame_hidden all_1 all_2 all_3'
if __name__ == '__main__':                     # one process per case
    if len(sys.argv) > 2: globals()[sys.argv[2]](); sys.exit(E.fails != 0)
    from concurrent.futures import ThreadPoolExecutor
    import subprocess
    with ThreadPoolExecutor(4) as p: rs = list(p.map(lambda k: subprocess.run([sys.executable, __file__, sys.argv[1], k], capture_output=True, text=True), CASES.split()))
    for k, r in zip(CASES.split(), rs): print((r.stdout or '') + ('FAIL %s: %s\n' % (k, r.stderr[-300:]) if r.stderr else ''), end='')
    bad = sum(r.returncode != 0 for r in rs); print('emu_overlay: %d cases, %d failed' % (len(rs), bad)); sys.exit(bad != 0)
