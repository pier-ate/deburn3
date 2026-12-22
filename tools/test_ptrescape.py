"""Tests for ptrescape.py's source-level pin scan (h3s) and pinprune.py's text edits.

python tools/test_ptrescape.py
"""
import os
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import pinprune as PP  # noqa: E402
import ptrescape as PE  # noqa: E402

SRC = '''#include "core/conv.h"
int g_s;
#if 0
void Old(const CVec4 *p) { CONV_STACK(p); }
#endif
void __stdcall ByPointer(const CVec4 *p, int n)
{
    CONV_STACK(p);
    CONV_STACK(n);          // a value: no escape
    g_s = p->x + n;
}
float CCar::VelocityAt(const CVec4 &at) const { CONV_STACK_THIS(); CONV_STACK_ASM(at); return at.x; }
void Clean(const CVec4 *p, int n) { CONV_STACK(n); /* CONV_STACK(p); */ g_s = n; }
'''


class PinTests(unittest.TestCase):
    def setUp(self):
        fd, self.path = tempfile.mkstemp(suffix='.cpp')
        os.write(fd, SRC.encode())
        os.close(fd)

    def tearDown(self):
        os.unlink(self.path)

    def test_pointer_and_reference_pins(self):
        d = {x['name']: x for x in PE.pointer_pins(self.path)}
        self.assertEqual(d['ByPointer']['pins'], ['STACK(p)'])
        self.assertEqual(d['ByPointer']['line'], 6)
        self.assertEqual(d['CCar::VelocityAt']['pins'], ['STACK_THIS', 'STACK_ASM(at)'])

    def test_values_comments_and_disabled_code(self):
        d = {x['name']: x for x in PE.pointer_pins(self.path)}
        self.assertEqual(d['Clean']['pins'], [])
        self.assertNotIn('Old', d)

    def test_split_params(self):
        # a function pointer parameter has no plain name: skipped
        self.assertEqual([n for _, n in PE.split_params('const CVec4 *a, void (*f)(int, int), int b[4], int c = 3')],
                         ['a', 'b', 'c'])

    def test_symbol_matches(self):
        self.assertTrue(PE.symbol_matches('?VelocityAt@CCar@@QBEMABUCVec4@@@Z', 'CCar::VelocityAt'))
        self.assertFalse(PE.symbol_matches('?VelocityAt@CCar@@QBEMABUCVec4@@@Z', 'CBus::VelocityAt'))
        self.assertTrue(PE.symbol_matches('_Follow', 'Follow'))

    def test_pin_applies(self):
        self.assertEqual(PE.pin_applies(['STACK(p)', 'STACK_THIS'], ('ecx',), ()), ['STACK_THIS'])
        self.assertEqual(PE.pin_applies(['STACK(p)'], (), (0,)), ['STACK(p)'])

    def test_drop_pins(self):
        t = PP.drop_pins(SRC, 6, ['STACK(p)'])
        self.assertNotIn('CONV_STACK(p);\n    CONV_STACK(n)', t)
        self.assertIn('CONV_STACK(n);          // a value', t)
        self.assertIn('void Old(const CVec4 *p) { CONV_STACK(p); }', t)

    def test_body_span(self):
        s, o, c = PP.body_span(SRC, 12)
        self.assertEqual(SRC[s:o].strip(), 'float CCar::VelocityAt(const CVec4 &at) const')
        self.assertEqual(SRC[c], '}')

    def test_verdict(self):
        self.assertEqual(PP.verdict({1: 5, 2: 0}, {1: 0, 2: 0})[0], 'GAIN')
        self.assertEqual(PP.verdict({1: 5, 2: 0}, {1: 0, 2: 3})[0], 'LOSS')
        self.assertEqual(PP.verdict({1: 5, 2: 7}, {1: 4, 2: 9})[0], 'MIXED')


if __name__ == '__main__':
    unittest.main()
