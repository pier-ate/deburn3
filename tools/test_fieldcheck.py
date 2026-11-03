"""Unit tests for tools/fieldcheck.py's esc389 absolute-operand check (ABSFIELD / ABSSYM): python tools/test_fieldcheck.py"""
import bisect
import os
import sys
import unittest

import capstone

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fieldcheck  # noqa: E402

MD = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
MD.detail = True


def insns(hexcode, va=0x1000):
    return list(MD.disasm(bytes.fromhex(hexcode.replace(" ", "")), va))


class FakeImage:
    """datacheck.Image stand-in: data symbols at our addresses, no .text in the way."""

    def __init__(self, syms, ro=()):
        self.syms = sorted(syms)
        self.addrs = [a for a, _ in self.syms]
        self.text = (0x20000000, 0x20001000)
        self.names = {fieldcheck.datacheck.ident(s) for _, s in self.syms} - {None}
        self.ro, self.mem = ro, {}

    def resolve(self, va):
        i = bisect.bisect_right(self.addrs, va) - 1
        return (None, 0) if i < 0 else (self.syms[i][1], va - self.syms[i][0])

    def next_symbol(self, va):
        i = bisect.bisect_right(self.addrs, va)
        return self.syms[i] if i < len(self.syms) else None

    def before(self, va, n):
        i = bisect.bisect_right(self.addrs, va)
        return self.syms[max(0, i - n):i][::-1]

    def readonly(self, va):
        return any(s <= va < e for s, e in self.ro)

    def read(self, va, n):
        return self.mem.get(va, b"\0" * n)[:n]


# ours: g_frontEndRequest at 0x10033E78 (game 0x463C78, 0x400 bytes), g_promptButtons at 0x10031400 (game 0x3EBC98)
IMG = FakeImage([(0x10033E78, "?g_frontEndRequest@@3UCFrontEndRequest@@A"), (0x10031400, "?g_promptButtons@@3PAUCPromptButtons@@A"),
                 (0x10034300, "?g_other@@3HA")])
EXP = {"g_frontEndRequest": 0x463C78, "g_promptButtons": 0x3EBC98, "g_other": 0x463A00, "g_fe_463C98": 0x463C98}
SIZES = {"g_frontEndRequest": 0x400}


def amap(**kw):
    return fieldcheck.AbsMap(IMG, exp=dict(EXP), sizes=dict(SIZES), **kw)


class DeclAddresses(unittest.TestCase):
    def test_single(self):
        self.assertEqual(fieldcheck.decl_addresses("extern float g_fe_56EBB8;               // 0x0056EBB8 (x)"),
                         [("g_fe_56EBB8", 0x56EBB8)])

    def test_multi_one_address_each(self):
        line = "extern float g_fe_56EB58, g_fe_56EB20, g_fe_56EBB8;    // 0x0056EB58 / 0x0056EB20 / 0x0056EBB8 (the pop-up)"
        self.assertEqual(fieldcheck.decl_addresses(line),
                         [("g_fe_56EB58", 0x56EB58), ("g_fe_56EB20", 0x56EB20), ("g_fe_56EBB8", 0x56EBB8)])

    def test_multi_one_address_is_skipped(self):
        # the pre-fix parser gave g_fe_406930 the first address (0x406900): esc389's first false-positive class
        line = "extern CVec2 g_fe_406900, g_fe_406908, g_fe_406930;   // 0x00406900.. (arrow pivot)"
        self.assertEqual(fieldcheck.decl_addresses(line), [])

    def test_approximate_is_skipped(self):
        self.assertEqual(fieldcheck.decl_addresses("CRaceState g_raceState;                     // 0x0073A1D0-ish (the state block)"), [])

    def test_array_and_initialiser(self):
        self.assertEqual(fieldcheck.decl_addresses("const int      g_messageTextIds[16] = { 0x697, 0x699 };    // 0x0039E978"),
                         [("g_messageTextIds", 0x39E978)])

    def test_prototype_is_skipped(self):
        self.assertEqual(fieldcheck.decl_addresses("void Func_61E40();                  // 0x61E40"), [])


class Verdict(unittest.TestCase):
    def test_wrong_field_esc387(self):
        # 0x87DE0 / 0x87600: ours g_frontEndRequest.m_1c (+0x1C), the game reads 0x463C9C (+0x24)
        v = amap().verdict(0x463C9C, 0x10033E78 + 0x1C)
        self.assertEqual(v[0], "ABSFIELD")
        self.assertIn("g_frontEndRequest+0x1c vs game +0x24", v[1])

    def test_agrees(self):
        self.assertIsNone(amap().verdict(0x463C78 + 0xC8, 0x10033E78 + 0xC8))

    def test_wrong_symbol(self):
        v = amap().verdict(0x463A00, 0x10031400)
        self.assertEqual(v[0], "ABSSYM")
        self.assertIn("g_other", v[1])

    def test_unknown_our_symbol(self):
        img = FakeImage([(0x10040000, "?g_nobody@@3HA")])
        self.assertIsNone(fieldcheck.AbsMap(img, exp=dict(EXP), sizes={}).verdict(0x463C9C, 0x10040000))

    def test_outside_game_data(self):
        self.assertIsNone(amap().verdict(0x2000, 0x10033E78))

    def test_past_object_is_static(self):
        # an offset past a known size: an unlisted static after the object, never compared
        self.assertIsNone(amap().verdict(0x463C9C, 0x10033E78 + 0x404))

    def test_far_offset_hint_static(self):
        m = amap()
        v = m.verdict(0x54F7B0, 0x10031400 + 0x84)      # unknown size, far from the game's operand
        self.assertEqual(v[0], "ABSSYM")
        self.assertEqual(m.hints[(0x54F7B0, 0x3EBC98 + 0x84)], "static")

    def test_local_override(self):
        m = fieldcheck.AbsMap(IMG, exp=dict(EXP), sizes={}, local={"g_other": 0x463AF0})
        self.assertEqual(m.ours(0x10034300)[2], 0x463AF0)


class Operands(unittest.TestCase):
    def test_abs_memory_and_immediate(self):
        i = insns("8b0d9c3c4600 b9c41f7300 8b4104")      # mov ecx,[0x463c9c]; mov ecx,0x731fc4; mov eax,[ecx+4]
        rng = (0x10000, 0x800000)
        self.assertEqual(fieldcheck.abs_operands(i[0], rng), [("M", 0x463C9C, 0)])
        self.assertEqual(fieldcheck.abs_operands(i[1], rng), [("I", 0x731FC4, 0)])
        self.assertEqual(fieldcheck.abs_operands(i[2], rng), [])

    def test_indexed_table(self):
        i = insns("8b14b55cbc3e00")                      # mov edx,[esi*4+0x3ebc5c]
        self.assertEqual(fieldcheck.abs_operands(i[0], (0x10000, 0x800000)), [("M", 0x3EBC5C, 4)])

    def test_reg_operand(self):
        i = insns("f30f1105e8 6f4d00 03 0d 7cd14400 d80d6cf45400".replace(" ", ""))
        self.assertEqual(fieldcheck.reg_operand(i[0]), "xmm0")    # movss [abs], xmm0
        self.assertEqual(fieldcheck.reg_operand(i[1]), "ecx")     # add ecx, [abs]
        self.assertEqual(fieldcheck.reg_operand(i[2]), "st0")     # fmul [abs]


class Anchor(unittest.TestCase):
    def test_same_fields_through_other_anchor(self):
        # game: mov ecx, A; mov eax,[ecx]; mov edx,[ecx+8]   ours: mov ecx, A+4; mov eax,[ecx-4]; mov edx,[ecx+4]
        o = insns("b900104000 8b01 8b5108")
        n = insns("b904104000 8b41fc 8b5104")
        self.assertTrue(fieldcheck.anchor_same(o, 0, n, 0, 0x401000, 0x401004))

    def test_this_pointer_for_a_call_is_not_an_anchor(self):
        o = insns("b900104000 e800000000")
        n = insns("b904104000 e800000000")
        self.assertFalse(fieldcheck.anchor_same(o, 0, n, 0, 0x401000, 0x401004))

    def test_different_fields(self):
        o = insns("b900104000 8b01")
        n = insns("b904104000 8b01")
        self.assertFalse(fieldcheck.anchor_same(o, 0, n, 0, 0x401000, 0x401004))


class Postpass(unittest.TestCase):
    def test_commutative_pair_is_swap(self):
        # 0x6BC40: a sum of globals loaded into ebx twice, exchanged
        o = insns("8b1de4d14400 03c3 03c2 8b1d30d24400")
        f = [(0, "ABSSYM", "d", "t", "t", "hi"), (10, "ABSSYM", "d", "t", "t", "hi")]
        out = fieldcheck.abs_postpass(f, {0: 0, 1: 3}, {0: 0x4C, 1: -0x4C}, o)
        self.assertEqual([x[5] for x in out], ["swap", "swap"])

    def test_lone_exchanged_row_stays(self):
        o = insns("8b1de4d14400 03c3")
        f = [(0, "ABSSYM", "d", "t", "t", "hi")]
        self.assertEqual(fieldcheck.abs_postpass(f, {0: 0}, {0: 0x4C}, o)[0][5], "hi")

    def test_shift_label_stays_visible_class(self):
        # g_promptButtons[0] for [7]: both fields shifted by 0x38
        o = insns("8b35d0bc3e00 8b35d4bc3e00")
        f = [(0, "ABSFIELD", "d", "t", "t", "hi"), (6, "ABSFIELD", "d", "t", "t", "hi")]
        out = fieldcheck.abs_postpass(f, {}, {0: 0x38, 1: 0x38}, o)
        self.assertEqual([x[5] for x in out], ["shift", "shift"])


ORIG_IMG = (0x10000, 0x800000)
NEW_IMG = (0x10000000, 0x11000000)


class AbsSets(unittest.TestCase):
    """(esc391) --absset: [abs] offsets per our object as sets, regardless of alignment."""

    def test_wrong_field_found_despite_nested_game_name(self):
        # game: mov eax,[0x463C9C]; ours: mov eax,[g_frontEndRequest+0x1C]. EXP's g_fe_463C98 must not split it.
        o = insns("a19c3c4600")
        n = insns("a1" + (0x10033E78 + 0x1C).to_bytes(4, "little").hex())
        self.assertEqual(fieldcheck.abs_sets(o, n, amap(), ORIG_IMG, NEW_IMG),
                         [("g_frontEndRequest", [0x24], [0x1C])])

    def test_reordered_same_fields_is_quiet(self):
        # 0xF9CE0's class: the same fields in another order (the paired ABSFIELD rows mispair)
        o = insns("a19c3c4600 8b0d943c4600")
        n = insns("8b0d" + (0x10033E78 + 0x1C).to_bytes(4, "little").hex()
                  + "a1" + (0x10033E78 + 0x24).to_bytes(4, "little").hex())
        self.assertEqual(fieldcheck.abs_sets(o, n, amap(), ORIG_IMG, NEW_IMG), [])

    def test_one_sided_needs_loose(self):
        o = insns("a19c3c4600 8b0d943c4600")
        n = insns("a1" + (0x10033E78 + 0x24).to_bytes(4, "little").hex())
        self.assertEqual(fieldcheck.abs_sets(o, n, amap(), ORIG_IMG, NEW_IMG), [])
        self.assertEqual(fieldcheck.abs_sets(o, n, amap(), ORIG_IMG, NEW_IMG, loose=True),
                         [("g_frontEndRequest", [0x1C], [])])


class Args(unittest.TestCase):
    """(esc393) --args: constant call arguments per paired call site."""

    @staticmethod
    def site(hexcode, npush, img):
        ins = insns(hexcode)
        k = max(n for n, i in enumerate(ins) if i.mnemonic == "call")
        return [(ins[k].address, fieldcheck.call_consts(ins, k, npush, img))]

    def test_swapped_constant_args_found(self):
        # esc382's class: ours F(1, false) where the game has F(0, true) - same constants, other positions
        g = self.site("6a01 6a00 e800000000", 2, ORIG_IMG)       # push 1; push 0; call  -> F(0, 1)
        o = self.site("6a00 6a01 e800000000", 2, NEW_IMG)        # push 0; push 1; call  -> F(1, 0)
        rows = fieldcheck.arg_diffs(g, o)
        self.assertEqual(len(rows), 1)
        self.assertEqual(rows[0][2][0], "order")

    def test_wrong_constant_found(self):
        g = self.site("6a03 50 e800000000", 2, ORIG_IMG)
        o = self.site("6a04 50 e800000000", 2, NEW_IMG)
        self.assertEqual([(r[2], r[3]) for r in fieldcheck.arg_diffs(g, o)], [([3], [4])])

    def test_tail_merged_arms_are_pooled(self):
        # `push 1 / jmp L / push 2 / L: call` vs the arms in the other order: the same two constant sets
        g = self.site("6a01 eb02 6a02 e800000000", 1, ORIG_IMG)
        o = self.site("6a02 eb02 6a01 e800000000", 1, NEW_IMG)
        self.assertEqual(fieldcheck.arg_diffs(g, o), [])

    def test_register_convention_in_ours_is_quiet(self):
        # game CreateSurface2(0x40, 0x20, 1, 6) on the stack; our stand-in takes three args in registers (usage in EDX
        # from EDI): game-only {1} with nothing ours-only is not a finding
        g = self.site("6a06 6a01 6a20 6a40 e800000000", 4, ORIG_IMG)
        o = self.site("6a06 8bd7 b820000000 b940000000 e800000000", 4, NEW_IMG)
        self.assertEqual(fieldcheck.arg_diffs(g, o), [])

    def test_block_order_of_sites_is_quiet(self):
        # two sites F(x, 1) / F(x, 0) laid out in the other order (0x1839E0 switch arms)
        g = self.site("6a01 51 e800000000", 2, ORIG_IMG) + self.site("6a00 52 e800000000", 2, ORIG_IMG)
        o = self.site("6a00 e800000000", 2, NEW_IMG) + self.site("6a01 e800000000", 2, NEW_IMG)
        self.assertEqual(fieldcheck.arg_diffs(g, o), [])


class CodeArgs(unittest.TestCase):
    """(esc406) --codeargs: code addresses used as data (callbacks pushed / stored, const table entries)."""
    GAME_FUNCS = {0x1C51A0: "Draw2DTextB", 0x1C2110: "Draw2DTextShadowA", 0x48430: "HudDrawBar"}
    GAME_TABLE = {0x3A7AE0: 0x1C2110}           # g_2dTextDraw[1]
    OUR_FUNCS = {0x10001000: 0x1C51A0, 0x10001100: 0x1C2110, 0x10001200: "?StubDraw"}
    OUR_TABLE = {0x10030004: (0x1C2110, "g_2dTextDraw+0x4")}

    def refs(self, hexcode, game):
        ins = insns(hexcode, 0x2000)
        if game:
            return fieldcheck.code_refs(ins, lambda v: v if v in self.GAME_FUNCS else None,
                                        lambda b: (self.GAME_TABLE[b], "[%#x]" % b) if b in self.GAME_TABLE else None,
                                        self.ONE_CALLEE)
        return fieldcheck.code_refs(ins, lambda v: self.OUR_FUNCS.get(v), lambda b: self.OUR_TABLE.get(b),
                                    self.ONE_CALLEE)

    ONE_CALLEE = staticmethod(lambda t: "F")    # every test call is to the same callee F

    @staticmethod
    def kinds(rows):
        return [r[0] for r in rows]

    def test_esc404_table_entry_for_direct_callback(self):
        # game: push 0x1C51A0 (Draw2DTextB); call. ours: push dword [g_2dTextDraw+4] (= Draw2DTextShadowA); call
        g = self.refs("68a0511c00 e800000000", True)
        o = self.refs("ff3504000310 e800000000", False)
        self.assertEqual(self.kinds(fieldcheck.code_diffs(g, o)), ["DIFF/T"])

    def test_same_function_through_table_is_table(self):
        g = self.refs("6810211c00 e800000000", True)             # push 0x1C2110
        o = self.refs("ff3504000310 e800000000", False)           # push [g_2dTextDraw+4] = 0x1C2110
        self.assertEqual(self.kinds(fieldcheck.code_diffs(g, o)), ["TABLE"])

    def test_constant_folded_zero_is_missing_with_slot_operand(self):
        # esc404 as it scored: our harness table was `{0, 0}`, so ours pushed the constant 0
        g = self.refs("68a0511c00 e800000000", True)
        oi = insns("6a00 e800000000", 0x2000)
        o = fieldcheck.code_refs(oi, lambda v: self.OUR_FUNCS.get(v), lambda b: None, self.ONE_CALLEE)
        rows = fieldcheck.code_diffs(g, o, fieldcheck.slot_operands(oi, self.ONE_CALLEE))
        self.assertEqual(self.kinds(rows), ["NULL"])
        self.assertEqual(rows[0][3], "ours: 0")

    def test_struct_field_callback_store(self):
        # sprite->draw = F: game mov dword [eax+0x3c], 0x48430; ours stores Draw2DTextShadowA there
        g = self.refs("c7403c30840400", True)
        o = self.refs("c7403c00110010", False)
        rows = fieldcheck.code_diffs(g, o)
        self.assertEqual(self.kinds(rows), ["DIFF"])
        self.assertEqual(rows[0][1]["slot"], ("store", 0x3C))

    def test_reordered_callbacks_pair_and_stub_is_unnamed(self):
        # Draw2DTextB pushed on both sides in another order (quiet); the field store is a driver stub on ours
        g = self.refs("c7403c30840400 68a0511c00", True)
        o = self.refs("6800100010 c7403c00120010", False)
        rows = fieldcheck.code_diffs(g, o)
        self.assertEqual(self.kinds(rows), ["UNNAMED"])           # the stub has no game address

    def test_register_callback_matches_push(self):
        # the game passes the callback in a register, ours pushes it: same function, quiet
        g = self.refs("b8a0511c00 e800000000", True)
        o = self.refs("6800100010 e800000000", False)
        self.assertEqual(fieldcheck.code_diffs(g, o), [])

    def test_count_difference_is_quiet(self):
        # the game keeps the callback in a register and stores it twice; ours stores the immediate twice
        g = self.refs("b9a0511c00 89483c 894a3c", True)
        o = self.refs("c7403c00100010 c7423c00100010", False)
        self.assertEqual(fieldcheck.code_diffs(g, o), [])

    def test_integer_offset_is_not_a_code_reference(self):
        # 0x1A4710: `add edi, 0x363C0` is a struct offset that equals CTrailPool::Clear's VA
        ins = insns("81c7c0630300", 0x2000)
        self.assertEqual(fieldcheck.code_refs(ins, lambda v: v, lambda b: None), [])

    def test_same_integer_in_slot_is_quiet(self):
        # 0x22F60: both sides store the size 0x20800, which is also CGameOptions::Apply's VA
        g = fieldcheck.code_refs(insns("c7460400080200", 0x2000), lambda v: v if v == 0x20800 else None,
                                 lambda b: None)
        oi = insns("c7460400080200", 0x2000)
        self.assertEqual(fieldcheck.code_diffs(g, [], fieldcheck.slot_operands(oi)), [])

    def test_hidden_inline_vs_call(self):
        g = self.refs("c7403c30840400", True)
        self.assertEqual(fieldcheck.code_diffs(g, [], hidden=lambda r, side: side == "g"), [])

    def test_undecorate(self):
        self.assertEqual(fieldcheck.undecorate("?Draw@CFoo@@QAEXXZ"), "CFoo::Draw")
        self.assertEqual(fieldcheck.undecorate("??0CFoo@@QAE@XZ"), "CFoo::CFoo")
        self.assertEqual(fieldcheck.undecorate("??1CFoo@@QAE@XZ"), "CFoo::~CFoo")
        self.assertEqual(fieldcheck.undecorate("_HudDrawBar@8"), "HudDrawBar")
        self.assertEqual(fieldcheck.undecorate("?HudDrawBar@@YAXPAUCHudSprite@@PAX@Z"), "HudDrawBar")


if __name__ == "__main__":
    unittest.main()
