#!/usr/bin/env python3
"""majorton23.36: the camera is switched off while NOVA runs (src/pwroff.h), whole NOVA payload in the emulator (v1.2 build).
  switch off / Sleep Mode / switch off with the menu open: no card write, no file opened, NOVA's task alive and out of the
  way; switched on again: one second later everything works; restart with the memory kept: NOVA.RUN says how it ended.
What the firmware itself does while switching off is not modelled. Run: sh test/boot/pwroff.sh"""
import os, sys
MOD = os.path.abspath(os.path.dirname(os.path.abspath(__file__)) + '/../..')
os.environ['NOVA_PAYLOAD'] = '1'; sys.argv = [MOD + '/emu.py', os.environ['OUTD']]; sys.path.insert(0, MOD)
import emu as E
from emu import scan, u32, w8, w16, w32, SYM, files, log, call, APP
n = [0, 0]
def ck(m, c): n[0] += 1; n[1] += not c; print(('PASS ' if c else 'FAIL ') + m, flush=True)
MODE = 0x01d78cb4; SW = 0x7f081080; REC = 0x0090a800 + 28; TAG = 0x4f460000
E.mu.mem_map(0x7f081000, 0x1000)
def sw(v): w16(SW, 0x20 if v else 0)
def secs(s): scan(0, int(s * 100))
sw(1); w32(MODE, 1); w32(0x01d78cb0, 1); w8(0x01d78682, 1); w32(APP, 1); w32(0x03c5b1f4, 0x18)
call(E.BASE, 0); E.wait_ready(); secs(11)
STR = 0x30210000; E.mu.mem_write(STR, b'a:\\T.BIN\0')
def wr(): return E.s32(call(SYM['p_file_write'], STR, 0x30220000, 16, stack=0x30060000))
def loops(): return E.state()['loops']
ck('in use: NOVA up, writes, NOVA.RUN %r' % files.get('a:\\NOVA.RUN')[-14:], E.boot_stage() == 5 and wr() == 16 and files['a:\\NOVA.RUN'].endswith(b' off=0 busy=0\n'))
def off(name, f, why, busy):
    f(); log.clear(); secs(0.6); l = loops(); secs(0.4); r = wr()
    ck('%s: write refused (%d), nothing opened, task alive, menu closed, record %#x' % (name, r, u32(REC)),
       r == -1 and not [x for x in log if 'open-w' in x] and loops() > l and E.nova_open() == 0 and u32(REC) == TAG | why | busy)
def on(name, f): f(); secs(0.4); a = wr(); secs(1.2); b = wr(); ck('%s: on again: %d, a second later %d' % (name, a, b), a == -1 and b == 16)
off('switch, just after a write', lambda: sw(0), 1, 0x10); on('switch', lambda: sw(1)); secs(0.5)
off('Sleep Mode', lambda: w32(MODE, 0), 2, 0); on('Sleep Mode', lambda: w32(MODE, 1)); secs(0.5)
E.open_menu(); ck('the menu opens again', E.nova_open() == 1)
off('switch, menu open', lambda: sw(0), 1, 0)
# power switch: tasks gone, memory kept, the loader reads the payload again
def restart():
    for t in E.tasks: w32(0x01d004b4 + (t['id'] - 1) * 0x144, 0)
    E.tasks.clear(); E.mu.mem_write(E.LOADADDR, E.BIN); E.mu.mem_write(E.data_lma('disp_release_wait_ms'), b'\0' * 4); sw(1)
    call(E.BASE, 0); E.wait_ready()
RUN = 'a:\\NOVA.RUN'; st = []
restart(); secs(6)
ck('restart with the memory kept: NOVA up, NOVA.RUN %r' % files['a:\\NOVA.RUN'][-14:], E.boot_stage() >= 4 and files['a:\\NOVA.RUN'].endswith(b' off=1 busy=0\n'))
ck('and writes', wr() == 16)
for i in range(4): sw(0); secs(0.3); restart(); secs(0.5); st.append((E.boot_stage(), files[RUN][:14]))
ck('four starts cut by the switch after half a second: NOVA up every time %r' % st, all(s == 4 and f == b'starting\n' for s, f in st))
st = []
for i in range(2): restart(); secs(0.5); st.append(E.boot_stage())          # gone without the switch: a crash
ck('two starts lost without the switch: the second is skipped %r' % st, st == [4, 8])
print('emu_pwroff: %d checks, %d failed' % tuple(n)); sys.exit(n[1] != 0)
