"""Tests for tools/srctaken.py's listing scan (no compile).

python tools/test_srctaken.py
"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import srctaken as S  # noqa: E402

ASM = """\
_TEXT\tSEGMENT
?F@@YAMXZ PROC NEAR\t\t\t\t\t; F, COMDAT
\tpush\tOFFSET FLAT:?g_a@@3MA\t\t\t; g_a
\tmov\teax, OFFSET FLAT:_g_c
\tfld\tDWORD PTR ?g_b@@3MA
\tmov\tecx, DWORD PTR ?g_arr@@3PAHA[eax*4]
\tpush\tOFFSET FLAT:??_C@_01@x@\t\t; `string'
?F@@YAMXZ ENDP
\tDD\tOFFSET FLAT:?g_d@@3HA
"""


class Listing(unittest.TestCase):
    def test_scan(self):
        self.assertEqual(dict(S.scan_listing(ASM.splitlines())), {("g_a", "?F@@YAMXZ"): 1, ("g_c", "?F@@YAMXZ"): 1})


if __name__ == "__main__":
    unittest.main()
