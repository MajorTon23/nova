#!/usr/bin/env python3
"""Damaged and hostile card files against the real menu code, in the PC simulator with the address sanitizer.
Run from developer/: python3 host/test_files.py out/NOVALUTS.BIN [NOVALANG.BIN] [seconds]
 - a language pack whose translations are far longer than NOVA's text buffers, and packs with wrong counts and offsets
 - random changes in a language pack and in the LUT pack (names, groups)
 - the start-up chip, every page, the shelf, the LUT screen and the S9 menu are drawn with each of them"""
import os, random, struct, subprocess, sys, tempfile, time
from concurrent.futures import ThreadPoolExecutor
LUTS = open(sys.argv[1], 'rb').read(); REAL = open(sys.argv[2], 'rb').read() if len(sys.argv) > 2 and os.path.exists(sys.argv[2]) else None
SECS = int(sys.argv[3]) if len(sys.argv) > 3 else 40
T = tempfile.mkdtemp(); EXE = T + '/sim'
SRC = ['host/sim.c', 'host/nm_mock.c', 'host/sim_stubs.c', 'src/snap.c'] + ['src/%s.c' % f for f in
       'gfx menu pages feat looks assets lut3d cube opengate ui can filmdb lutc g9menu s9menu i18n'.split()]
subprocess.check_call([os.environ.get('CC', 'cc'), '-g', '-O1', '-w', '-DCUBE_HOST', '-fsanitize=address', '-fno-omit-frame-pointer', '-o', EXE] + SRC)

def fnv(b):
    h = 0x811c9dc5
    for c in b: h = ((h ^ c) * 0x01000193) & 0xffffffff
    return h
def pack(block): return b'NLNG' + struct.pack('<HH', 1, 1) + b'it\0\0' + struct.pack('<II', 52, len(block)) + b'x'.ljust(32, b'\0') + block
def block(tr, ns=None, np=0, sb=None, off=None, tail=b''):
    text = b''; ents = []
    for k, v in tr.items(): ents.append((fnv(k), len(text))); text += v + b'\0'
    ents.sort(); text += b'\0' * (-len(text) % 4)
    if off is not None: ents = [(h, off) for h, _ in ents]
    return b'LBLK' + struct.pack('<III', len(ents) if ns is None else ns, np, len(text) if sb is None else sb) + b''.join(struct.pack('<II', *e) for e in ents) + text + tail
import re
esc = lambda s: s.rstrip('\n').encode()
KEYS = [esc(l) for l in open('lang/en.txt', encoding='utf-8') if l.strip() and not l.startswith('#')]
def all_to(f): return {k: f(k) for k in KEYS}
cases = {'long': pack(block({k: b'A' * 90 for k in KEYS})), 'few_very_long': pack(block({k: b'W' * 400 for k in KEYS if len(k) < 14})), 'long_utf8': pack(block({k: 'é✓'.encode() * 18 for k in KEYS})),
         'cut_utf8': pack(block({k: b'abc\xe2' for k in KEYS})), 'ns': pack(block({b'x': b'y'}, ns=0x20000000)), 'sb': pack(block({b'x': b'y'}, sb=0x70000000)), 'off': pack(block({k: b'z' for k in KEYS}, off=0x7ffffff0)),
         'np': pack(block({b'x': b'y'}, np=8, tail=struct.pack('<II', 0x40000000, 0x40000000))), 'glyphs': pack(block({b'NOVA ready': 'Ж'.encode()}, np=1, tail=struct.pack('<IIHxxIbbBBHxx', 1, 4, 0x416, 0x7fffff00, 0, 0, 200, 200, 16) + b'\0' * 4)),
         'empty': b'', 'head': b'NLNG\1\0\xff\xff'}
WALK = 'i Zs3 b200 !boot ' + 'S Q ' + ' '.join('T%d Q %s' % (t, 'D ' * 14) for t in range(7)) + ' F4 Q D D S Q B Q E1 ' + ' '.join('Z%d,0,0 Q D D S Q B' % s for s in range(5)) + ' B B b40 !end'
def run(name, lang, luts, walk=WALK):
    d = tempfile.mkdtemp(dir=T); os.mkdir(d + '/out'); open(d + '/out/NOVALUTS.BIN', 'wb').write(luts); open(d + '/lang.bin', 'wb').write(lang)
    e = dict(os.environ, NOVALANG=d + '/lang.bin', ASAN_OPTIONS='detect_leaks=0:abort_on_error=0')
    try: r = subprocess.run([EXE, d, walk], cwd=d, env=e, capture_output=True, timeout=240); ok = r.returncode == 0; msg = r.stderr.decode(errors='replace')
    except subprocess.TimeoutExpired: ok, msg = False, 'no end after 240 s'
    if not ok:
        i = msg.find('ERROR'); print('FAIL', name, msg[i:i + 1400] if i >= 0 else msg[-600:]); keep = '/%s.bin' % name; open(T + keep, 'wb').write(lang)
    subprocess.call(['rm', '-rf', d]); return ok
def mutate(b, rnd, lo, hi, n):
    b = bytearray(b)
    for _ in range(rnd.randint(1, n)):
        i = rnd.randrange(lo, min(hi, len(b)))
        if rnd.random() < .5: b[i] = rnd.choice((0, 1, 0x7f, 0x80, 0xff, rnd.randrange(256)))
        else: b[i & ~3:(i & ~3) + 4] = struct.pack('<I', rnd.choice((0, 0xffffffff, 0x7fffffff, 0x80000000, len(b), rnd.getrandbits(32))))
    return bytes(b)
SHORT = 'i Zs3 b60 !boot S Q F4 Q D D S Q D S Q B B T5 Q D D D B Q b20 !end'
def rand(seed):
    r = random.Random(seed)
    lang = mutate(REAL if REAL and seed % 3 else cases['long'], r, 0, 20000 if seed % 2 else 1 << 30, 12) if seed % 4 else cases['long']
    luts = mutate(LUTS, r, 8, 1 << 30, 3); rec = struct.unpack('<H', LUTS[6:8])[0]; luts = bytearray(luts)
    for i in range((len(luts) - 8) // rec):
        if r.random() < .3: o = 8 + i * rec; luts[o:o + 21] = bytes(r.randrange(1, 256) for _ in range(21))
    return run('random%d' % seed, lang, bytes(luts), SHORT)
n = bad = 0; t0 = time.time()
with ThreadPoolExecutor(os.cpu_count()) as ex:
    first = list(ex.map(lambda k: run(k, cases[k], LUTS), cases)) + ([run('real', REAL, LUTS)] if REAL else [])
    n += len(first); bad += first.count(False); seed = 1
    while time.time() - t0 < SECS and not bad:
        res = list(ex.map(rand, range(seed, seed + 32))); seed += 32; n += 32; bad += res.count(False)
print('test_files: %d card files, %d failed' % (n, bad))
if not bad: subprocess.call(['rm', '-rf', T])
else: print('kept in', T)
sys.exit(bad != 0)
