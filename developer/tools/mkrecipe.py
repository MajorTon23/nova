#!/usr/bin/env python3
"""Write a NOVA recipe (NOVAREC/R1.NVR .. R8.NVR, format NOVA-RECIPE/1 of Minh9897/nova).

  python3 tools/mkrecipe.py R1.NVR name="Tokyo Sunset" film="Portrait 400" strength=85 grain=2,0 tone=-10,12,-15,0,0,0

Fields (default): name; film (- = none), a NOVA film's look name; variant (-); strength (100); lut (-), builtin:<name> or
card:<FILE.CUB>; base (camera) or vlog; lut_opacity (100); film_wb (1); wb (0,0) amber-blue,green-magenta -12..12;
grain (0,0) level 0 film default, 1 off, 2..4 low..high, type 0 Lumix 1 Rough; tone (0,0,0,0,0,0) contrast, shadows,
highlights, mid, black, white; sat and hue: eight colour bands. The camera checks every value and refuses a bad file.
"""
import sys, zlib
KEYS = [('name', ''), ('film', '-'), ('variant', '-'), ('strength', '100'), ('lut', '-'), ('base', 'camera'), ('lut_opacity', '100'),
        ('film_wb', '1'), ('wb', '0,0'), ('grain', '0,0'), ('tone', '0,0,0,0,0,0'), ('sat', '0,0,0,0,0,0,0,0'), ('hue', '0,0,0,0,0,0,0,0')]
def encode(**kw):
    bad = set(kw) - {k for k, _ in KEYS}
    if bad or not kw.get('name'): raise SystemExit('unknown field: %s' % ', '.join(sorted(bad)) if bad else 'name= is needed')
    b = ('NOVA-RECIPE/1\n' + ''.join('%s=%s\n' % (k, kw.get(k, d)) for k, d in KEYS)).encode('ascii')
    b += b'crc32=%08X\n' % (zlib.crc32(b) & 0xffffffff)
    if len(b) > 512: raise SystemExit('longer than 512 bytes')
    return b
if __name__ == '__main__':
    if len(sys.argv) < 3 or any('=' not in a for a in sys.argv[2:]): raise SystemExit(__doc__)
    open(sys.argv[1], 'wb').write(encode(**dict(a.split('=', 1) for a in sys.argv[2:])))
