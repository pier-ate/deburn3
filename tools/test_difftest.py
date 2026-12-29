"""Tests for tools/difftest.py on the last harness builds: a MATCH function is SAME, and the same build with one
instruction changed (a copy of the DLL under build/difftest_test/) is DIFF.

usage: python tools/test_difftest.py        (needs orig/default.xbe and the harness builds of progress.py; ~1 min)
"""
import json
import os
import shutil
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import difftest as d  # noqa: E402
import tuscore  # noqa: E402

WORK = os.path.join(d.ROOT, "build", "difftest_test")


def matches(limit):
    """A few MATCH functions of middle size with a plain store to a member, one per TU."""
    led = json.load(open(os.path.join(d.ROOT, "build", "progress.json")))
    out = []
    for rel, e in sorted((led.get("files") or led).items()):
        if not isinstance(e, dict) or not rel.replace("\\", "/").startswith(("vehicle/", "physics/", "camera/", "ai/")):
            continue
        for va, r in sorted((e.get("results") or {}).items()):
            if "MATCH" == str(r.get("status") if isinstance(r, dict) else r).upper():
                out.append((rel.replace("\\", "/"), int(va, 16)))
    return out[:: max(1, len(out) // limit)]


def store(ins):
    """The first `mov/movss [reg+disp8], ..` (reg not esp/ebp) every call reaches: (address, displacement offset)."""
    for i in ins:
        if i.mnemonic.startswith(("j", "ret")):
            return None
        o = i.operands
        if i.mnemonic in ("mov", "movss") and o and o[0].type == d.x86.X86_OP_MEM and i.disp_size == 1 and o[0].mem.base \
                and i.reg_name(o[0].mem.base) not in ("esp", "ebp"):
            return i.address, i.disp_offset
    return None


class Difftest(unittest.TestCase):
    def test_injected(self):
        same = caught = 0
        missed = []         # a zero stored at the wrong offset of a zeroed global leaves no trace (0x1049A0): a known blind spot
        for tu, va in matches(150):     # few of them begin with a store that fits; it ends at the fifth error caught
            if caught >= 5:
                break
            try:
                t = d.Tester(tu)
                f = d.Func(t, va)
            except Exception:  # noqa: BLE001  (convention the tool does not support)
                continue
            at = store(f.oi)
            if not at:
                continue
            r = f.test(60, 8, 1)
            # b3x: WEAK is a failure again (0x1834E0 was WEAK because a callee was stubbed for our side only)
            if r["verdict"] in ("UNSUPPORTED", "UNMAPPED"):
                continue
            self.assertIn(r["verdict"], ("SAME", "FP"), "%#x %s: %s" % (va, tu, r.get("first")))
            same += 1
            dst = os.path.join(WORK, "case")
            shutil.rmtree(dst, ignore_errors=True)
            os.makedirs(dst)
            src = tuscore.default_dir(tu)
            for n in ("case.dll", "case.map"):
                shutil.copy(os.path.join(src, n), dst)
            code = bytes(t.m.base_dll[at[0] - t.m.img.base:at[0] - t.m.img.base + 15])
            data = bytearray(open(os.path.join(dst, "case.dll"), "rb").read())
            k = data.find(code)
            if k < 0 or data.find(code, k + 1) >= 0:
                continue
            data[k + at[1]] ^= 4
            open(os.path.join(dst, "case.dll"), "wb").write(data)
            r = d.Func(d.Tester(tu, dst), va).test(60, 8, 1)
            if r["verdict"] == "DIFF":
                caught += 1
            else:
                missed.append("%#x %s" % (va, tu))
        print("SAME on %d MATCH functions, %d injected errors caught, not seen: %s" % (same, caught, missed or "none"))
        self.assertGreaterEqual(caught, 4)
        self.assertLessEqual(len(missed), 1)

    @classmethod
    def tearDownClass(cls):
        shutil.rmtree(WORK, ignore_errors=True)


if __name__ == "__main__":
    unittest.main()
