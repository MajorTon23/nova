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
batt = lambda v: v & 0xff00ffff == 0x0000c0ff
def tag(c, b=None): return box(c.px(b), batt)
def at(x, y): return (x, y, x + 88, y + 20, 88 * 20)
def native_ok(c): return all(box(c.px(b), lambda v: v == ICON) == box_of(c.native) for b in (0, 1))
def box_of(n): return (min(x for x, *_ in n), min(y for _, y, *_ in n), max(x + w for x, _, w, _ in n), max(y + h for _, y, _, h in n), sum(w * h for *_, w, h in n))
def clean(c): return all(not any(v and v != ICON for v in c.px(b)) for b in (0, 1))
def battery():
    c = Cam(); c.go(); check('battery tag off: nothing on the screen, HUD not even installed', clean(c) and not c.call('test_installed'))
    c = Cam(batt=1); c.go(); check('photo, monitor: at the right, 65 %% %s' % (tag(c),), tag(c) == at(608, 224) and all(v >> 16 == 65 for v in c.px() if v))
    c.go(9, 0); check('no redraw by the camera: it stays', tag(c) == at(608, 224))
    c.w8(0x1f5d0c8 + 0x348, 0x27); c.go(); check('movie mode: below, nothing left in the old place', tag(c, 0) == tag(c, 1) == at(208, 404))
    c.w32(SYM['batt_mode'], 0); c.go(3, 0); c.go(); check('switched off: gone from both buffers', clean(c))
def mains():
    c = Cam(batt=1); c.go(); c.w16(0x40a00, 1200); c.go(30); a = clean(c); c.w16(0x40a00, 756); c.go(30); b = tag(c); c.w32(SYM['test_bars'], 0xffffffff); c.go(30)
    check('mains adapter: gone, and back with the battery', a and b == at(608, 224) and clean(c))
def viewfinder():
    c = Cam(batt=1, evf=1); c.go(); check('viewfinder: at its right edge %s' % (tag(c),), tag(c) == at(1152, 336))
    c.out(0); c.go(); a = tag(c, 0), tag(c, 1); c.out(1); c.go(); check('monitor and back: one tag each time, nothing left behind', a == (at(608, 224),) * 2 and tag(c, 0) == tag(c, 1) == at(1152, 336))
def under_icons():
    c = Cam(batt=1, evf=1); c.native = [(1160, 340, 40, 30)]; c.go(50); check('viewfinder, camera icons in its place: next place %s, icons whole' % (tag(c),), tag(c) == at(1152, 280) and native_ok(c))
    c = Cam(batt=1); c.native = [(620, 230, 40, 30)]; c.go(20); check('monitor, a camera icon in its place: the icon wins', tag(c) is None and native_ok(c)); c.native = []; c.go(20); check('and it comes back', tag(c) == at(608, 224))
def hidden():
    c = Cam(batt=1); c.go(); c.w32(0x1d6dbd4, 2); c.go(6); a = clean(c); c.w32(0x1d6dbd4, 1); c.go(12); check('camera menu or playback: hidden, then back', a and tag(c) == at(608, 224))
def together():
    c = Cam(guides=6, dim=2, safe=2, batt=1, aspect=0x200); c.w32(SYM['test_note'], 1); c.go(12); n = box(c.px(), lambda v: v == 0x80808080); g = box(c.px(), lambda v: v == 0xffffffff)
    check('with film chip, 1:1 guide, darkening and safe area: tag %s, chip %s' % (tag(c), n), tag(c) == at(608, 224) and n and n[4] == 176 * 24 and g)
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
CASES = 'battery mains viewfinder under_icons hidden together frame frame_evf frame_switch frame_hidden all_1 all_2 all_3'
if __name__ == '__main__':                     # one process per case
    if len(sys.argv) > 2: globals()[sys.argv[2]](); sys.exit(E.fails != 0)
    from concurrent.futures import ThreadPoolExecutor
    import subprocess
    with ThreadPoolExecutor(4) as p: rs = list(p.map(lambda k: subprocess.run([sys.executable, __file__, sys.argv[1], k], capture_output=True, text=True), CASES.split()))
    for k, r in zip(CASES.split(), rs): print((r.stdout or '') + ('FAIL %s: %s\n' % (k, r.stderr[-300:]) if r.stderr else ''), end='')
    bad = sum(r.returncode != 0 for r in rs); print('emu_overlay: %d cases, %d failed' % (len(rs), bad)); sys.exit(bad != 0)
