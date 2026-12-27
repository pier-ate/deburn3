"""Tests of tools/rwbatch.py (rwaH). Run: python tools/test_rwbatch.py  (the last class needs the XDK and orig/default.xbe, about 1 s)"""
import contextlib
import io
import os
import re
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repo_paths  # noqa: E402
import rwbatch as B  # noqa: E402

# two functions of audio/core/rwalistener.c that share one macro; the first product with a pair of brackets less is the wrong spelling
TWO = """// RWMATCH-FLAGS: /O2 /Ob1 /G6
#include "renderware/audio/rwalistener.h"
//@ 0x001F73C0 ListenerSetUp
#undef CROSS
#define CROSS(o, a, b)  do { (o)->x = {{1:(<|>}}((a)->y * (b)->z){{1:)<|>}}; (o)->x = ((o)->x - (((a)->z * (b)->y))); \\
    (o)->y = {{1:(<|>}}((a)->z * (b)->x){{1:)<|>}}; (o)->y = ((o)->y - (((a)->x * (b)->z))); \\
    (o)->z = {{1:(<|>}}((a)->x * (b)->y){{1:)<|>}}; (o)->z = ((o)->z - (((a)->y * (b)->x))); } while (0)
%s
//@ 0x001F7440 ListenerSetAt
%s
"""


def texts(template):
    seq = B.parse(template)[0]
    out = []
    for c in B.everything(seq, 100):
        it = iter(c)
        out.append(B.expand(seq, lambda n: next(it, 0), [], {}))
    return out


class Text(unittest.TestCase):
    def test_parse(self):
        self.assertEqual(texts("a{{1<|>2}}b"), ["a1b", "a2b"])
        self.assertEqual(texts("{{1:x<|>y}}={{1:p<|>q}}"), ["x=p", "y=q"])                  # one number, one choice
        self.assertEqual(texts("{{a<|>{{b<|>c}}}}"), ["a", "b", "c"])                       # two groups closed at once
        self.assertEqual(texts("{{if (n) { m(); }<|>}}x"), ["if (n) { m(); }x", "x"])
        self.assertEqual(texts("{{if (n) { m(); }}}x"), ["if (n) { m(); }x"])               # an odd run: the first brace is the text's

    def test_unclosed(self):
        self.assertRaises(SystemExit, B.parse, "{{a<|>b}")


@unittest.skipUnless(os.path.exists(repo_paths.orig("default.xbe")), "no XBE")
class Compiler(unittest.TestCase):
    def test_two_functions(self):
        """the score is the sum over both functions, every match is listed, and the flags come from the template"""
        src = open(os.path.join(B.R.SRC, "audio/core/rwalistener.c"), encoding="utf-8").read()
        body = [re.search(r"(?ms)^// FUNCTION: %s\nstatic (.*?^\}\n)" % va, src).group(1).replace("RwaV3dCrossProduct(", "CROSS(") for va in ("0x001F73C0", "0x001F7440")]
        os.makedirs(B.R.OUT, exist_ok=True)
        with tempfile.TemporaryDirectory(dir=B.R.OUT) as d:
            p = os.path.join(d, "two.c")
            with open(p, "w", encoding="utf-8") as h:
                h.write(TWO % tuple(body))
            out = io.StringIO()
            with contextlib.redirect_stdout(out):
                rc = B.main([p, "--all"])
        out = out.getvalue()
        self.assertEqual(rc, 0, out)
        self.assertTrue(out.startswith("matches: 0\n"), out)
        self.assertRegex(out, r"(?m)^MATCH  0  \d+ 0 0$")                                   # both functions without a wrong row
        self.assertIn("2 variants of 2, 2 different codes, 0 not compiled", out)


if __name__ == "__main__":
    unittest.main(warnings="ignore")
