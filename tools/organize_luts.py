#!/usr/bin/env python3
"""Sort the .CUB files of the card's LUTS folder into subfolders, one per category of NOVA's Live LUT list.

  python3 tools/organize_luts.py /Volumes/LUMIX            shows what would be done, changes nothing
  python3 tools/organize_luts.py /Volumes/LUMIX --apply    moves the files
  python3 tools/organize_luts.py /Volumes/LUMIX --undo [--apply]   moves them back to LUTS itself

Which file goes where: tools/lut-folders.txt (or --map FILE). Files are only renamed inside LUTS: nothing is copied over,
overwritten or deleted. If a file of that name is already in the folder, the file stays where it is and is reported."""
import argparse, os, re, sys

NAME = re.compile(r'[A-Z0-9_]{1,8}\Z')

def read_map(path):
    m = {}
    for no, line in enumerate(open(path, encoding='utf-8'), 1):
        line = line.split('#')[0].strip()
        if not line: continue
        k, eq, v = (x.strip().upper() for x in line.partition('='))
        if not eq or not NAME.match(k) or not NAME.match(v): raise SystemExit(f'{path}:{no}: expected PREFIX = FOLDER, both up to 8 of A-Z 0-9 _')
        if k in m: raise SystemExit(f'{path}:{no}: {k} is there twice')
        m[k] = v
    if len(set(m.values())) > 24: raise SystemExit(f'{path}: NOVA shows 24 folders at most')
    return m

def cubes(d): return sorted(n for n in os.listdir(d) if n.upper().endswith('.CUB') and not n.startswith('.') and os.path.isfile(os.path.join(d, n)) and not os.path.islink(os.path.join(d, n)))

def plan(luts, folders, undo=False):
    """-> [(from, to)] relative to luts, [(file, reason)]"""
    moves, left = [], []
    if undo:
        have = {n.upper() for n in cubes(luts)}
        for d in sorted(set(folders.values())):
            p = next((x for x in os.listdir(luts) if x.upper() == d and os.path.isdir(os.path.join(luts, x)) and not os.path.islink(os.path.join(luts, x))), None)
            for n in cubes(os.path.join(luts, p)) if p else []:
                if n.upper() in have: left.append((f'{p}/{n}', 'a file of that name is in LUTS'))
                else: moves.append((f'{p}/{n}', n)); have.add(n.upper())
        return moves, left
    there = {x.upper(): x for x in os.listdir(luts)}
    for n in cubes(luts):
        k = next((k for k in sorted(folders, key=len, reverse=True) if n.upper().startswith(k)), None)
        if len(os.path.splitext(n)[0]) > 8: left.append((n, 'name longer than 8 characters: the camera does not list it')); continue
        if not k: left.append((n, 'no prefix in the map')); continue
        d = there.get(folders[k], folders[k]); full = os.path.join(luts, d)
        if os.path.lexists(full) and (os.path.islink(full) or not os.path.isdir(full)): left.append((n, f'{d} is not a folder')); continue
        if os.path.isdir(full) and n.upper() in {x.upper() for x in os.listdir(full)}: left.append((n, f'already in {d}')); continue
        moves.append((n, f'{d}/{n}'))
    return moves, left

def main(argv=None):
    a = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    a.add_argument('card', help='the card, or its LUTS folder'); a.add_argument('--map', default=os.path.join(os.path.dirname(os.path.abspath(__file__)), 'lut-folders.txt'))
    a.add_argument('--apply', action='store_true', help='move the files (without it nothing is changed)'); a.add_argument('--dry-run', action='store_true', help='the default'); a.add_argument('--undo', action='store_true', help='back to LUTS itself')
    o = a.parse_args(argv)
    if o.apply and o.dry_run: a.error('--apply and --dry-run exclude each other')
    luts = o.card if os.path.basename(os.path.normpath(o.card)).upper() == 'LUTS' else os.path.join(o.card, 'LUTS')
    if not os.path.isdir(luts): raise SystemExit(f'{luts}: no such folder')
    moves, left = plan(luts, read_map(o.map), o.undo)
    for s, d in moves: print(f'{s} -> {d}')
    for n, why in left: print(f'stays: {n} ({why})')
    if o.apply:
        for s, d in moves:
            t = os.path.join(luts, d); os.makedirs(os.path.dirname(t), exist_ok=True)
            if os.path.lexists(t): raise SystemExit(f'{t} appeared meanwhile: stopped')
            os.rename(os.path.join(luts, s), t)
    print(f'{len(moves)} files {"moved" if o.apply else "would move (nothing changed, add --apply)"}, {len(left)} stay')
    return 0

if __name__ == '__main__': sys.exit(main())
