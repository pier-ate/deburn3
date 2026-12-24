"""Tests of tools/layoutub.py: each bad form is reported, each good twin is not. Needs Visual Studio's clang-cl; ~2 s."""
import os
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import layoutub  # noqa: E402
import portbuild  # noqa: E402

CODE = r'''
struct Pair { int type; int index; bool Is(int t) const; };
struct V2 { float x, y; V2 operator*(float f) const; };
extern float g_one; extern float g_arr[4];
void sink(const void *); int use(const Pair *);
const V2 &pick(const V2 &a, const V2 &b);
int bad_cast(int type, int index) { const Pair *p = (const Pair *)&type; return p->index; }
int good_cast(Pair pg) { const Pair *p = (const Pair *)&pg; return p->index; }
int good_bits(float f) { return *(const int *)&f; }
int bad_index(int a, int b) { return (&a)[1]; }
float good_index() { V2 v = { 1, 2 }; return ((float *)&v)[1]; }
float bad_index2() { V2 v = { 1, 2 }; const float *f = (const float *)&v; return f[2]; }
int bad_scope(int c) { const Pair *p = 0; if (c) { Pair t = { 1, 2 }; p = &t; } return use(p); }
int good_scope(int c) { const Pair *p = 0; Pair t = { 1, 2 }; if (c) { p = &t; } return use(p); }
float bad_tmp(V2 a) { const V2 &r = pick(a * 2.0f, a); return r.x; }
float bad_global() { return (&g_one)[2]; }
float good_global(int i) { return g_arr[i]; }
int bad_return(int a) { if (a) return 1; }
int bad_unset(int a) { int v; if (a) v = 1; return v; }
int good_dead(int a, int b) { if (0) { return (&a)[1]; } return b; }
const Pair *bad_retlocal() { Pair t = { 1, 2 }; const Pair *q = &t; return q; }
'''


class Test(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        env, _, clang = portbuild.find_vs()
        cls.dir = tempfile.TemporaryDirectory()
        path = os.path.join(cls.dir.name, 't.cpp')
        with open(path, 'w') as f:
            f.write(CODE)
        cls.rows = layoutub.scan_file(path, [], env, clang, cls.dir.name)
        cls.lines = CODE.split('\n')

    @classmethod
    def tearDownClass(cls):
        cls.dir.cleanup()

    def classes(self, func):
        n = [i + 1 for i, l in enumerate(self.lines) if ' %s(' % func in l or '*%s(' % func in l][0]
        return {r[3] for r in self.rows if r[1] == n}

    def test_bad(self):
        for func, cls in (('bad_cast', 'CAST'), ('bad_index', 'INDEX'), ('bad_index2', 'INDEX'), ('bad_scope', 'SCOPE'),
                          ('bad_tmp', 'TMPPTR'), ('bad_global', 'GINDEX'), ('bad_return', 'WARN:return-type'),
                          ('bad_unset', 'WARN:sometimes-uninitialized'), ('bad_retlocal', 'RETLOCAL')):
            self.assertIn(cls, self.classes(func), func)

    def test_good(self):
        for func in ('good_cast', 'good_bits', 'good_index', 'good_scope', 'good_global', 'good_dead'):
            self.assertEqual(self.classes(func), set(), func)

    def test_no_error(self):
        self.assertEqual([r for r in self.rows if r[3] == 'ERROR'], [])


if __name__ == '__main__':
    unittest.main()
