"""Tests for tools/twins.py. Run: python tools/test_twins.py"""
import os
import sys

sys.path.insert(0, os.path.dirname(__file__))
import twins  # noqa: E402

A = ["push r", "mov r,m", "call", "add r,i", "pop r", "ret", "nop", "mov m,r"]
B = ["push r", "mov r,r", "call", "sub r,i", "pop r", "ret", "nop", "mov m,i"]


def test_pairs_need_a_match_and_report_level():
    ops = {0x100: A, 0x200: A, 0x300: B, 0x400: B, 0x500: A[:4]}
    st = {0x100: "MATCH", 0x200: "NONMATCHING", 0x300: "NONMATCHING", 0x400: "NONMATCHING", 0x500: "MATCH"}
    keys = {0x100: ("k1",), 0x200: ("k1",), 0x300: ("k3",), 0x400: ("k4",), 0x500: ("k5",)}
    p = twins.find_pairs(ops, st, 8, False, keys.get)
    assert (0x200, 0x100, "exact") in p
    assert not any(t == 0x500 or m == 0x500 for t, m, _ in p)          # too short
    assert not any(l == "nm-shape" for _, _, l in p)                   # shape-only needs --shape
    keys[0x200] = ("other",)
    p = twins.find_pairs(ops, st, 8, True, keys.get)
    assert (0x200, 0x100, "shape") in p and (0x400, 0x300, "nm-shape") in p
    keys[0x400] = ("k3",)
    assert (0x400, 0x300, "nm-exact") in twins.find_pairs(ops, st, 8, False, keys.get)


def test_not_attempted_twins_count():
    ops = {0x100: A, 0x200: A}
    p = twins.find_pairs(ops, {0x100: "MATCH"}, 8, False, lambda v: ("same",))
    assert p == [(0x200, 0x100, "exact")]


def test_rename_params_by_position():
    body = "{\n    return a->x + b * a->y;\n}"
    out = twins.rename_params(body, [("S *", "a"), ("int", "b")], [("S *", "b"), ("int", "a")])
    assert out == "{\n    return b->x + a * b->y;\n}"
    # member names after -> / . are not parameters
    out = twins.rename_params("{ p->a = a; }", [("int", "a")], [("int", "n")])
    assert out == "{ p->a = n; }"


class Ins:
    def __init__(self, address, mnemonic, op_str, size=5):
        self.address, self.mnemonic, self.op_str, self.size = address, mnemonic, op_str, size
        self.operands = []


def test_masked_keeps_offsets_masks_addresses():
    img = (0x10000, 0x800000)
    f1 = [Ins(0x1000, "mov", "eax, dword ptr [0x4d6170]"), Ins(0x1005, "mov", "ecx, dword ptr [eax + 0x10]")]
    f2 = [Ins(0x2000, "mov", "eax, dword ptr [0x4d6200]"), Ins(0x2005, "mov", "ecx, dword ptr [eax + 0x10]")]
    f3 = [Ins(0x3000, "mov", "eax, dword ptr [0x4d6200]"), Ins(0x3005, "mov", "ecx, dword ptr [eax + 0x14]")]
    assert twins.masked(f1, img) == twins.masked(f2, img)
    assert twins.masked(f2, img) != twins.masked(f3, img)


def test_tu_of_falls_back_to_split():
    split = [(0x1000, 0x2000, "src/core/foo.cpp")]
    assert twins.tu_of(0x1500, {}, split) == "core/foo"
    assert twins.tu_of(0x1500, {0x1500: "core/bar"}, split) == "core/bar"
    assert twins.tu_of(0x9000, {}, split) == "?"


if __name__ == "__main__":
    for k, v in list(globals().items()):
        if k.startswith("test_"):
            v()
            print("ok", k)
