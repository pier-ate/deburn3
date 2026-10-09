"""Unit tests of tools/equiv.py's classifier on synthetic instruction lists (machine code decoded by capstone).

    python tools/test_equiv.py
"""
import os
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import equiv  # noqa: E402
from harness import md  # noqa: E402

OIMG = (0x10000, 0x800000)          # "original image"
NIMG = (0x10000000, 0x11000000)     # "our DLL image"
OVA, NVA = 0x20000, 0x10001000


def dis(hexcode, va):
    return list(md.disasm(bytes.fromhex(hexcode.replace(" ", "")), va))


def classify(orig, ours, **kw):
    kw.setdefault("ret_live", {"eax"})
    return equiv.classify(dis(orig, OVA), dis(ours, NVA), OIMG, NIMG, **kw)


# encodings used below
LD_EAX_4 = "8B442404"     # mov eax, [esp+4]
LD_ECX_8 = "8B4C2408"     # mov ecx, [esp+8]
LD_ECX_4 = "8B4C2404"     # mov ecx, [esp+4]
LD_EDX_4 = "8B542404"     # mov edx, [esp+4]
LD_EDX_8 = "8B542408"     # mov edx, [esp+8]
RET = "C3"


class Classifier(unittest.TestCase):
    def test_exact(self):
        r = classify(LD_EAX_4 + RET, LD_EAX_4 + RET)
        self.assertEqual(r["level"], "exact")

    def test_consistent_renaming_is_regalloc(self):
        # orig: ecx = a; edx = b; ecx += edx; eax = ecx      ours: the same with ECX and EDX swapped
        orig = LD_ECX_4 + LD_EDX_8 + "03CA" + "8BC1" + RET      # add ecx, edx ; mov eax, ecx
        ours = LD_EDX_4 + LD_ECX_8 + "03D1" + "8BC2" + RET      # add edx, ecx ; mov eax, edx
        r = classify(orig, ours)
        self.assertEqual(r["level"], "regalloc", r)

    def test_inconsistent_renaming_is_different(self):
        # ECX->EDX at the load, but the add then uses ECX on our side
        orig = LD_ECX_4 + LD_EDX_8 + "03CA" + "8BC1" + RET
        ours = LD_EDX_4 + LD_ECX_8 + "03CA" + "8BC2" + RET      # add ecx, edx
        r = classify(orig, ours)
        self.assertEqual(r["level"], "different", r)

    def test_operand_swap_is_different(self):
        # sub eax, ecx vs sub ecx, eax: same multiset of instructions, different program
        orig = LD_EAX_4 + LD_ECX_8 + "2BC1" + RET
        ours = LD_EAX_4 + LD_ECX_8 + "2BC8" + RET
        r = classify(orig, ours)
        self.assertEqual((r["level"], r["reason"]), ("different", "operand"), r)

    def test_wrong_branch_target_is_different(self):
        # test eax,eax ; je L ; mov eax,1 ; inc eax ; L: ret     vs je to the inc
        orig = "85C0" + "7406" + "B801000000" + "40" + RET
        ours = "85C0" + "7405" + "B801000000" + "40" + RET
        r = classify(orig, ours)
        self.assertEqual((r["level"], r["reason"]), ("different", "branch"), r)

    def test_entry_register_change_is_convention(self):
        # this in ECX vs this in ESI: a consistent renaming, but it moves an argument register (LTCG boundary)
        r = classify("8B4104" + RET, "8B4604" + RET)            # mov eax,[ecx+4] vs mov eax,[esi+4]
        self.assertEqual((r["level"], r["reason"]), ("different", "convention"), r)

    def test_return_register_change_is_convention(self):
        # the result left in ECX instead of EAX (callers read EAX)
        r = classify(LD_EAX_4 + RET, LD_ECX_4 + RET)
        self.assertEqual((r["level"], r["reason"]), ("different", "convention"), r)

    def test_scratch_rename_when_return_unused(self):
        # nobody reads EAX after the call: the scratch register may be renamed (clobber set kept: both scratch
        # registers are written on both sides)
        orig = LD_EAX_4 + LD_ECX_8 + "8901" + RET               # mov [ecx], eax
        ours = LD_ECX_4 + "8B442408" + "8908" + RET             # ecx=a; eax=b; mov [eax], ecx
        r = classify(orig, ours, ret_live=set())
        self.assertEqual(r["level"], "regalloc", r)

    def test_clobber_change_is_convention(self):
        # same body, but EDX takes the place of ECX: callers may rely on EDX surviving
        orig = LD_ECX_4 + "8B01" + RET                          # mov ecx,[esp+4]; mov eax,[ecx]
        ours = LD_EDX_4 + "8B02" + RET                          # mov edx,[esp+4]; mov eax,[edx]
        r = classify(orig, ours)
        self.assertEqual((r["level"], r["reason"]), ("different", "convention"), r)

    def test_independent_swap_is_reorder(self):
        orig = LD_EAX_4 + LD_ECX_8 + "03C1" + RET               # add eax, ecx
        ours = LD_ECX_8 + LD_EAX_4 + "03C1" + RET
        r = classify(orig, ours)
        self.assertEqual(r["level"], "reorder", r)

    def test_load_across_store_is_different(self):
        # mov dword [esp+4],0 ; mov eax,[esp+4]   vs the load first
        st = "C744240400000000"
        r = classify(st + LD_EAX_4 + RET, LD_EAX_4 + st + RET)
        self.assertEqual(r["level"], "different", r)

    def test_anti_dependence_swap_is_different(self):
        # mov eax,[esp+4]; mov ecx,eax; mov eax,[esp+8]  vs the two loads swapped (ecx gets b, not a)
        orig = LD_EAX_4 + "8BC8" + "8B442408" + "03C1" + RET
        ours = "8B442408" + "8BC8" + LD_EAX_4 + "03C1" + RET
        r = classify(orig, ours)
        self.assertEqual(r["level"], "different", r)

    def test_flags_producer_swap_is_different(self):
        # cmp eax,ecx ; add edx,1 ; je  vs  add edx,1 ; cmp ... is fine only if the jcc keeps cmp's flags
        orig = LD_EAX_4 + LD_ECX_8 + "3BC1" + "83C201" + "7401" + "40" + RET
        ours = LD_EAX_4 + LD_ECX_8 + "83C201" + "3BC1" + "7401" + "40" + RET
        r = classify(orig, ours)
        self.assertEqual(r["level"], "different", r)
        ok = LD_EAX_4 + LD_ECX_8 + "3BC1" + "8BD0" + "7401" + "40" + RET      # mov edx,eax between cmp and je
        ok2 = LD_EAX_4 + LD_ECX_8 + "8BD0" + "3BC1" + "7401" + "40" + RET
        self.assertEqual(classify(ok, ok2)["level"], "reorder")

    def test_constant_difference(self):
        r = classify("B801000000" + RET, "B802000000" + RET)
        self.assertEqual((r["level"], r["reason"]), ("different", "constant"), r)

    def test_count_difference(self):
        r = classify(LD_EAX_4 + RET, LD_EAX_4 + "40" + RET)
        self.assertEqual((r["level"], r["reason"]), ("different", "count"), r)

    def test_names_proved_and_unverified(self):
        # orig: call A; call A      ours: call X; call Y (two stand-ins for the same original function)
        orig = "E8FBFF0000" + "E8F6FF0000" + RET               # 0x30000 twice
        ours = "E8FB0F0000" + "E8F61F0000" + RET               # 0x10002000, 0x10003000
        res = {0x10002000: 0x30000, 0x10003000: 0x30000}
        r = classify(orig, ours, resolve=res.get, ret_live=set())
        self.assertEqual((r["level"], r["unverified"]), ("names", []), r)
        r = classify(orig, ours, resolve=lambda a: None, ret_live=set())
        self.assertEqual(r["level"], "names")
        self.assertEqual(len(r["unverified"]), 2, r)

    def test_wrong_callee_is_different(self):
        orig = LD_EAX_4 + "E8F7FF0000" + RET                   # call 0x30000 (at 0x20004)
        ours = LD_EAX_4 + "E8F70F0000" + RET                   # call 0x10002000
        r = classify(orig, ours, resolve={0x10002000: 0x40000}.get, harness_ok=False)
        self.assertEqual((r["level"], r["reason"]), ("different", "call"), r)

    def test_callee_argument_register_is_convention(self):
        # mov ecx,[esp+4]; call A   vs  mov edx,[esp+4]; call X: A reads ECX (its argument under LTCG)
        orig = LD_ECX_4 + "E8F7FF0000" + RET
        ours = LD_EDX_4 + "E8F70F0000" + RET
        conv = lambda t: ({"ecx"}, {"eax", "ecx", "edx"})   # noqa: E731
        r = classify(orig, ours, ret_live=set(), callee_conv=conv)
        self.assertEqual((r["level"], r["reason"]), ("different", "convention"), r)
        free = lambda t: ({"esi"}, {"eax", "ecx", "edx"})   # noqa: E731 - callee ignores ECX/EDX
        self.assertEqual(classify(orig, ours, ret_live=set(), callee_conv=free)["level"], "regalloc")

    def test_implicit_register_pins_renaming(self):
        # cdq uses EAX/EDX implicitly: renaming EAX away is not allowed even if explicit operands agree
        orig = LD_EAX_4 + "99" + "8BC2" + RET                  # cdq ; mov eax, edx
        ours = LD_ECX_4 + "99" + "8BCA" + RET                  # cdq ; mov ecx, edx
        r = classify(orig, ours, ret_live=set())
        self.assertEqual(r["level"], "different", r)


if __name__ == "__main__":
    unittest.main()
