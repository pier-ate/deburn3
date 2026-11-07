"""Unit tests for tools/escblame.py (no link, no XBE): python tools/test_escblame.py"""
import json
import os
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import escblame  # noqa: E402


class Owner(unittest.TestCase):
    def setUp(self):
        self.starts = [0x1000, 0x1004, 0x2000]
        self.owner = escblame.owner_index(self.starts)

    def test_scalar(self):
        self.assertEqual(self.owner(0x1000, {0x1000}), 0x1000)
        self.assertEqual(self.owner(0x1004, {0x1004}), 0x1004)

    def test_next_global_bounds(self):
        self.assertIsNone(self.owner(0x1004, {0x1000}))    # 0x1004 belongs to the next global

    def test_cap(self):
        self.assertEqual(self.owner(0x2000 + escblame.EXTENT_CAP - 1, {0x2000}), 0x2000)
        self.assertIsNone(self.owner(0x2000 + escblame.EXTENT_CAP, {0x2000}))
        self.assertIsNone(self.owner(0x1004 + 0x500, {0x1004}))

    def test_not_candidate_or_below(self):
        self.assertIsNone(self.owner(0x1001, set()))
        self.assertIsNone(self.owner(0xFFF, {0x1000}))


class Refs(unittest.TestCase):
    def test_abs_and_imm(self):
        import capstone
        md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
        md.detail = True
        owner = escblame.owner_index([0x4A1E94, 0x4A1E98, 0x3EC930])
        # mov eax,[0x4A1E94] ; movss xmm0,[0x3EC930] ; push 0x4A1E98 ; ret
        code = bytes.fromhex("a1941e4a00" "f30f100530c93e00" "68981e4a00" "c3")
        got = escblame.referenced(code, 0x10000, owner, {0x4A1E94, 0x3EC930, 0x4A1E98}, md, capstone.x86)
        self.assertEqual(got, {0x4A1E94, 0x3EC930, 0x4A1E98})
        got = escblame.referenced(code, 0x10000, owner, {0x3EC930}, md, capstone.x86)
        self.assertEqual(got, {0x3EC930})

    def test_stack_and_field_ignored(self):
        import capstone
        md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
        md.detail = True
        owner = escblame.owner_index([0x10])
        code = bytes.fromhex("8b4610" "8b442410" "c3")   # mov eax,[esi+0x10] ; mov eax,[esp+0x10]
        self.assertEqual(escblame.referenced(code, 0x10000, owner, {0x10}, md, capstone.x86), set())


class States(unittest.TestCase):
    def test_cmp(self):
        a = {1: ("t", "MATCH"), 2: ("t", "differs"), 3: ("t", "MATCH"), 4: ("t", "differs")}
        b = {1: ("t", "differs"), 2: ("t", "MATCH"), 3: ("t", "MATCH")}
        self.assertEqual(escblame.cmp_states(a, b), ([2], [1]))

    def test_load(self):
        with tempfile.TemporaryDirectory() as d:
            p = os.path.join(d, "lf.json")
            json.dump({"files": {"src/a.cpp": {"0x1000": "MATCH", "0x2000": "differs"}}, "matched": 1}, open(p, "w"))
            n, st = escblame.load_states(p)
            self.assertEqual(n, 1)
            self.assertEqual(st[0x2000], ("src/a.cpp", "differs"))

    def test_parse(self):
        self.assertEqual(escblame.parse_vas("0x10, 0x20,,0X30"), [0x10, 0x20, 0x30])
        self.assertEqual(escblame.parse_vas(""), [])


class DenyEnv(unittest.TestCase):
    def test_extra_rows(self):
        import datadefs
        rows = escblame.deny_rows()
        some = next(iter(rows))
        vas = {some, 0x7FFFFFF0}
        old = {k: os.environ.pop(k, None) for k in ("DATADEFS_ESCAPE", "DATADEFS_DENY_EXTRA", "DATADEFS_ESCAPE_EXTRA")}
        try:
            self.assertEqual(datadefs.address_taken_data(vas), {0x7FFFFFF0})
            os.environ["DATADEFS_DENY_EXTRA"] = "0x7FFFFFF0"
            self.assertEqual(datadefs.address_taken_data(vas), set())
            os.environ["DATADEFS_ESCAPE_EXTRA"] = f"{some:#x}"
            self.assertEqual(datadefs.address_taken_data(vas), {some})
        finally:
            for k, v in old.items():
                os.environ.pop(k, None)
                if v is not None:
                    os.environ[k] = v


class CppAllow(unittest.TestCase):
    def test_env_extra(self):
        import datadefs
        old = os.environ.pop("DATADEFS_CPP_ESCAPE_EXTRA", None)
        try:
            base = datadefs.cpp_escape_rows()
            self.assertNotIn(0x7FFFFFF0, base)
            os.environ["DATADEFS_CPP_ESCAPE_EXTRA"] = "0x7FFFFFF0, 0x7FFFFFF4"
            self.assertEqual(datadefs.cpp_escape_rows() - base, {0x7FFFFFF0, 0x7FFFFFF4})
        finally:
            os.environ.pop("DATADEFS_CPP_ESCAPE_EXTRA", None)
            if old is not None:
                os.environ["DATADEFS_CPP_ESCAPE_EXTRA"] = old


class Exported(unittest.TestCase):
    def test_rsp_and_pragmas(self):
        with tempfile.TemporaryDirectory() as d:
            os.makedirs(os.path.join(d, "standins"))
            open(os.path.join(d, "link.rsp"), "w").write(
                '"a.obj"\n/EXPORT:?g_a@@3HA,DATA\n/EXPORT:?Func@@YAXXZ\n')
            open(os.path.join(d, "standins", "standin_x_h.cpp"), "w").write(
                'int g_b;\n#pragma comment(linker, "/EXPORT:?g_b@@3PAUCVec4@@A,DATA")\nint g_c;\n')
            gl = {"g_a": 0x100, "g_b": 0x200, "g_c": 0x300, "Func": 0x400}
            self.assertEqual(escblame.exported_actual(d, gl), {0x100, 0x200})


if __name__ == "__main__":
    unittest.main()
