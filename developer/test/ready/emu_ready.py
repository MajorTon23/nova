"""The start-up message on the emulated camera screen: NOVA's real HUD code over the real firmware v1.2 image (run.sh)."""
import os, struct, sys
from unicorn import *
from unicorn.arm_const import *
T = sys.argv[1]; G = os.environ['GX80_ROOT']; SYM = {l.split()[2]: int(l.split()[0], 16) for l in open(T + '/t.sym') if len(l.split()) == 3}
PROG = open(G + '/decrypted_v12loader/program.plaintext.bin', 'rb').read() if os.path.exists(G + '/decrypted_v12loader/program.plaintext.bin') else open(G + '/decrypted_v12/program.plaintext.bin', 'rb').read()
PB1 = open(G + '/decrypted_v12/postboot1.plaintext.bin', 'rb').read()[:0x3d0324]; BIN = open(T + '/t.bin', 'rb').read()
OSD = [0x0564cd00, 0x059d0d00]; SURF = 0x3dc2fa8; RET = 0x7ff0000; X, Y = 272, 48; fails = n = 0
def check(what, ok):
    global fails, n; n += 1; fails += not ok; print(('PASS ' if ok else 'FAIL ') + what)
class Cam:
    def __init__(c, splash=2, surface=True):
        c.mu = mu = Uc(UC_ARCH_ARM, UC_MODE_THUMB); mu.ctl_set_cpu_model(UC_CPU_ARM_CORTEX_A15); mu.mem_map(0, 0x8000000); mu.mem_map(0x30000000, 0x100000)
        c.at = set(); c.image(); mu.mem_write(0x880000, BIN); c.t = 5000
        for a in (0x98b31e, 0x2e53c, 0x31ccc, 0x31d60, 0x43413c, 0x434028, 0x1b83a2, 0x2b57ba, 0x2b5780, 0x2b5b20):
            mu.hook_add(UC_HOOK_CODE, lambda uc, *_: (uc.reg_write(UC_ARM_REG_R0, 0), uc.reg_write(UC_ARM_REG_PC, uc.reg_read(UC_ARM_REG_LR))), begin=a, end=a)
        c.call('test_entry'); c.w32(0x3dc3058 + 0x2c, SURF if surface else 0); c.w32(SURF + 0x10, 0x159d0d00); c.w32(SURF + 0x14, 0x1564cd00)
        c.w32(0x3c0543c, 0xffffffff); c.w32(0x1d6dbd4, 1); c.w16(0x1d6dba0, 0x1001); c.w16(0x3dfce96, 0x1001); c.w8(0x1f600c8 + 0x197, 1); c.scan(); c.call('test_init', splash)
    def image(c): c.mu.mem_write(0x20000, PROG[:0x7b0000]); c.mu.mem_write(0x920000, PB1)
    def w32(c, a, v): c.mu.mem_write(a, struct.pack('<I', v))
    def w16(c, a, v): c.mu.mem_write(a, struct.pack('<H', v))
    def w8(c, a, v): c.mu.mem_write(a, bytes([v]))
    def u32(c, a): return struct.unpack('<I', c.mu.mem_read(a, 4))[0]
    def call(c, f, *a):
        for i, v in enumerate(a): c.mu.reg_write(UC_ARM_REG_R0 + i, v)
        c.w32(SYM['test_now'], c.t); c.mu.reg_write(UC_ARM_REG_SP, 0x30080000); c.mu.reg_write(UC_ARM_REG_LR, RET | 1); c.mu.reg_write(UC_ARM_REG_CPSR, 0x33)
        c.mu.emu_start(SYM[f] | 1, RET, count=3_000_000)
        if c.mu.reg_read(UC_ARM_REG_PC) & ~1 != RET: raise SystemExit('FAIL %s never returned (stuck)' % f)
        return c.mu.reg_read(UC_ARM_REG_R0)
    def front(c): return 0 if struct.unpack('<H', c.mu.mem_read(SURF + 0xe, 2))[0] != 1 else 1
    def scan(c): c.w32(0x1d93640, c.u32(SURF + 0x10) if c.front() else c.u32(SURF + 0x14))
    def present(c): c.call('hud_present_hook'); c.w16(SURF + 0xe, 1 - c.front()); c.scan()        # the camera shows a new frame
    def start(c, warm=False):
        c.call('test_led', 3)
        if warm: c.call('test_recheck')
        c.call('test_progress', 1); c.t += 10; c.call('test_tick'); c.call('test_recheck'); c.t += 90; c.call('test_progress', 3); c.call('test_led', 4)
    def green(c):                                                                                    # the message on the visible screen, anywhere
        fb = OSD[c.front()]
        for y in range(8, 472, 2):
            r = struct.unpack('<720I', c.mu.mem_read(fb + y * 5120, 2880))
            if any(v & 0xffffff00 == 0x01fe0100 and v & 0xff for v in r): c.at.add(y); return True
        return False
    def run(c, ms, each=0):                                                                          # -> ms the message was visible
        seen = 0
        for i in range(ms // 30):
            c.t += 30; c.call('test_tick')
            if each and i % (each // 30) == 0: c.present()
            seen += 30 * c.green()
        return seen
ok = lambda ms: 1650 <= ms <= 2100
def quiet(): c = Cam(); c.start(); s = c.run(9000); check('the camera redraws nothing after the start (power switch): message shown %d ms, then gone' % s, ok(s) and not c.call('test_pending'))
def busy(): c = Cam(); c.start(); s = c.run(9000, 90); check('the camera redraws all the time: %d ms' % s, ok(s))
def covered(what, a, on, off): c = Cam(); c.w32(a, on); c.start(); h = c.run(6000); c.w32(a, off); s = c.run(6000); check('%s covers the first 6 s: nothing over it (%d ms), then %d ms' % (what, h, s), h == 0 and ok(s))
def message(): covered('a camera message', 0x1d6dba8, 5 << 16, 0)
def playback(): covered('playback or a camera menu', 0x1d6dbd4, 2, 1)
def late(): c = Cam(); c.w32(0x1d6dbd4, 2); c.start(); c.run(21000); c.w32(0x1d6dbd4, 1); s = c.run(3000); check('covered for more than 20 s: too late, not shown', s == 0 and not c.call('test_pending'))
def icons():
    c = Cam(); w = b'\xff' * 80
    for b in OSD:
        for y in range(50, 60): c.mu.mem_write(b + y * 5120 + 300 * 4, w)
    c.start(); s = c.run(9000); check('camera icons in its place: shown elsewhere %d ms, icons untouched' % s, ok(s) and all(c.mu.mem_read(b + y * 5120 + 300 * 4, 80) == w for b in OSD for y in range(50, 60)))
def shutter():                                 # the electronic-shutter icon comes up 300 ms after the message, over its place: the message goes below it at once and stays, on every frame
    c = Cam(); w = b'\xff' * 200; c.start(); c.run(300)
    for b in OSD:
        for y in range(44, 84): c.mu.mem_write(b + y * 5120 + 330 * 4, w)
    s = 300 + c.run(9000, 60); at = c.at; check('electronic-shutter icon over its place: message for %d ms, at y %s, icon untouched' % (s, sorted(at)), ok(s) and at <= {50, 120} and 120 in at and all(c.mu.mem_read(b + y * 5120 + 330 * 4, 200) == w for b in OSD for y in range(44, 84)))
def menu(): c = Cam(); c.start(); c.run(900); c.call('test_menu'); c.run(300); s = c.run(3000); check("NOVA's menu opened: the message does not come back afterwards", s == 0 and not c.call('test_pending'))
def off(sp=0): c = Cam(sp); c.start(); s = c.run(5000); check('start-up indicator %s: nothing on the screen' % ('Off', 'LED')[sp], s == 0 and not c.call('test_installed'))
def led(): off(1)
def surface(): c = Cam(surface=False); c.start(); c.run(900); c.w32(0x3dc3058 + 0x2c, SURF); s = c.run(9000); check('the screen surface comes up 1 s later: %d ms' % s, ok(s))
def warm():                                    # power switch with NOVA still in memory: the firmware image is original again, the clock starts over
    c = Cam(); c.start(); c.run(9000); c.t = 900000; c.w32(SYM['test_note'], 1)
    for b in OSD: c.mu.mem_write(b, b'\xff' * 5120 * 480)
    c.run(600); c.w32(SYM['test_note'], 0); c.run(60)
    for b in OSD: c.mu.mem_write(b, b'\0' * 5120 * 480)
    c.w32(SYM['hook_busy'], 1); c.w32(SYM['hlock'], 1); c.image(); c.t = 4000; c.start(True); s = c.run(9000); check('second start in the same memory, switched off in the middle of a frame: %d ms' % s, ok(s))
def slow():                                    # NOVA's task is busy for seconds between two ticks (card LUTs): the message goes at the first chance
    r = []
    for gap in (600, 2500):
        c = Cam(); c.start(); c.run(60); k = 0
        while c.green() and k < 20: c.t += gap; c.call('test_tick'); k += 1
        r.append((gap, k * gap, c.call('test_pending')))
    check('steps of 0.6 and 2.5 s: gone after %s' % r, all(ms <= max(2400, g) and not p for g, ms, p in r))
def again(): c = Cam(); c.start(); c.run(9000); c.call('test_led', 4); s = c.run(9000); check('card mounted again while NOVA runs: %d ms' % s, ok(s))
if __name__ == '__main__':                     # one process per case
    if len(sys.argv) > 2: globals()[sys.argv[2]](); sys.exit(fails != 0)
    from concurrent.futures import ThreadPoolExecutor
    import subprocess
    names = 'shutter quiet busy message playback late icons menu off led surface warm again slow'.split()
    with ThreadPoolExecutor(4) as p: rs = list(p.map(lambda k: subprocess.run([sys.executable, __file__, T, k], capture_output=True, text=True), names))
    for k, r in zip(names, rs): print((r.stdout or 'FAIL %s: %s\n' % (k, r.stderr[-200:])), end='')
    bad = sum(r.returncode != 0 for r in rs); print('emu_ready: %d cases, %d failed' % (len(rs), bad)); sys.exit(bad != 0)
