"""Unit tests for tools/shadowscan.py scan_tu(): python tools/test_shadowscan.py"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import shadowscan  # noqa: E402

# esc569's shape: the real body under a placeholder name, callers using the header name, a driver stand-in
SRC_569 = """#include "vehicle/entitycontacts.h"
// FUNCTION: 0x00111850
void RetireFinishedSlots(CSlots *s)
{
    UnlinkSlot(s, 1);
}

// FUNCTION: 0x00111bd0
void func_00111BD0(CSlots *s, int i)
{
    s->m[i] = 0;
}
"""
DRV_569 = """#include "vehicle/entitycontacts.h"
// 0x111BD0 UnlinkSlot stand-in: s=EDI, i=EDX.
void UnlinkSlot(CSlots *s, int i)
{
    g_sink = (int)s + i;
    g_opaque();
}

// 0x111BD0: the driver entry for the real body.
extern "C" __declspec(dllexport) void HarnessEntry71(CSlots *s) { func_00111BD0(s, 2); }
"""
HDR_569 = [("UnlinkSlot", 0x111BD0, "include/vehicle/entitycontacts.h:10")]

# esc571 discerror's shape: the src declares an alias of its own body and stores its address
SRC_ALIAS = """// FUNCTION: 0x000214b0
void ShowDiscError(int drive, int arg)
{
    for (;;) {}
}
void ShowDiscErrorCallback(int error, void *user);  // 0x000214B0 (ShowDiscError as the device error callback)
// FUNCTION: 0x00021790
void WaitDiscReady()
{
    g_dvd.m_cb = (FileErrorCallback)ShowDiscErrorCallback;
}
"""


class ShadowScan(unittest.TestCase):
    def test_standin(self):
        rows = shadowscan.scan_tu(SRC_569, {"entitytable.drv.cpp": DRV_569}, HDR_569)
        self.assertEqual([(r[0], r[1], r[2], r[3]) for r in rows],
                         [(0x111BD0, "func_00111BD0", "UnlinkSlot", "STANDIN")])

    def test_fixed(self):
        src = SRC_569.replace("func_00111BD0", "UnlinkSlot")
        drv = DRV_569.split("// 0x111BD0: the driver")[1].replace("func_00111BD0", "UnlinkSlot")
        self.assertEqual(shadowscan.scan_tu(src, {"entitytable.drv.cpp": drv}, HDR_569), [])

    def test_alias_defined_in_harness(self):
        m5 = "// 0x214B0 ShowDiscError as the DVD device's error callback\n" \
             "void ShowDiscErrorCallback(int error, void *user)\n{\n    g_i = error;\n}\n"
        rows = shadowscan.scan_tu(SRC_ALIAS, {"discerror.m5.cpp": m5}, [])
        self.assertEqual([(r[0], r[2], r[3]) for r in rows], [(0x214B0, "ShowDiscErrorCallback", "STANDIN")])

    def test_alias_unresolved(self):
        rows = shadowscan.scan_tu(SRC_ALIAS, {}, [])
        self.assertEqual([(r[0], r[2], r[3]) for r in rows], [(0x214B0, "ShowDiscErrorCallback", "ALIAS")])

    def test_unused_header_name_ignored(self):
        src = "// FUNCTION: 0x00111bd0\nvoid func_00111BD0(int i)\n{\n}\n"
        self.assertEqual(shadowscan.scan_tu(src, {}, HDR_569), [])

    def test_disabled_draft(self):
        src = "// FUNCTION: 0x00111bd0 (NONMATCHING not compiled in)\n#if 0\nvoid func_00111BD0(CSlots *s, int i)\n" \
              "{\n}\n#endif\n// FUNCTION: 0x00111850\nvoid R(CSlots *s)\n{\n    UnlinkSlot(s, 1);\n}\n"
        rows = shadowscan.scan_tu(src, {"entitytable.drv.cpp": DRV_569}, HDR_569)
        self.assertEqual([(r[3], r[5]) for r in rows], [("STANDIN", True)])

    def test_ifndef_else_branch_is_dead(self):
        drv = "#ifndef B3_X_STANDIN\nint g;\n#else\n// 0x111BD0 UnlinkSlot stand-in\n" \
              "void UnlinkSlot(CSlots *s, int i)\n{\n    g_opaque();\n}\n#endif\n"
        self.assertEqual(shadowscan.scan_tu(SRC_569, {"x.cpp": drv}, []), [])

    def test_inlines_comment_is_not_a_standin(self):
        drv = "// 0x111BD0 inlines Helper (the device copy)\n__forceinline void Helper(int a)\n{\n    g = a;\n}\n"
        self.assertEqual(shadowscan.scan_tu(SRC_569, {"x.cpp": drv}, []), [])

    def test_head_name(self):
        self.assertEqual(shadowscan.head_name("__declspec(noinline) bool CMusicPlayer::IsIdle()"), "CMusicPlayer::IsIdle")
        self.assertEqual(shadowscan.head_name("int __stdcall CrashBreakersLeft(int slot, CBreakerState *s)"),
                         "CrashBreakersLeft")
        self.assertIsNone(shadowscan.head_name("    x = Foo(1);"))
        self.assertEqual(shadowscan.head_name("HEADER_INLINE void SetBox(int a)"), "SetBox")


if __name__ == "__main__":
    unittest.main()
