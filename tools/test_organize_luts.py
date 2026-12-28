#!/usr/bin/env python3
"""python3 tools/test_organize_luts.py: organize_luts.py on made-up folders"""
import contextlib, io, os, sys, tempfile, unittest
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import organize_luts as o

def tree(d): return {os.path.relpath(os.path.join(r, f), d): open(os.path.join(r, f)).read() for r, _, fs in os.walk(d) for f in fs}
def run(*a):
    with contextlib.redirect_stdout(io.StringIO()) as s: o.main(list(a))
    return s.getvalue()

class T(unittest.TestCase):
    def setUp(self):
        self.t = tempfile.TemporaryDirectory(); self.c = self.t.name; self.l = self.c + '/LUTS'; os.makedirs(self.l + '/fuji')
        for n in ('FA.CUB', 'xb.cub', 'XDUP.CUB', 'ZZ.CUB', 'FTOOLONGX.CUB', '._FA.CUB', 'F.TXT', 'fuji/XDUP.CUB'): open(self.l + '/' + n, 'w').write('in ' + n)
        self.before = tree(self.c)
    def tearDown(self): self.t.cleanup()
    def test_dry_run_changes_nothing(self):
        self.assertIn('2 files would move', run(self.c)); self.assertEqual(tree(self.c), self.before); self.assertEqual(os.listdir(self.l + '/fuji'), ['XDUP.CUB'])
    def test_apply_and_undo(self):
        run(self.c, '--apply'); a = tree(self.l)
        self.assertEqual(a['FILMCOR/FA.CUB'], 'in FA.CUB'); self.assertEqual(a['fuji/xb.cub'], 'in xb.cub')
        self.assertEqual(a['XDUP.CUB'], 'in XDUP.CUB'); self.assertEqual(a['fuji/XDUP.CUB'], 'in fuji/XDUP.CUB'); self.assertEqual(sorted(a.values()), sorted(tree(self.l).values())); self.assertEqual(len(a), len(self.before))
        run(self.l, '--apply', '--undo'); self.assertEqual(tree(self.c), self.before)
    def test_bad_map(self):
        for bad in ('F = TOOLONGNAME', 'F FILM', 'F = A\nF = B', 'F = ../X'):
            p = self.c + '/m'; open(p, 'w').write(bad)
            with self.assertRaises(SystemExit): o.read_map(p)
    def test_link_is_not_followed(self):
        os.mkdir(self.c + '/out'); os.symlink(self.c + '/out', self.l + '/FILMCOR'); run(self.c, '--apply'); self.assertEqual(os.listdir(self.c + '/out'), [])
if __name__ == '__main__': unittest.main()
