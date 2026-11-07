"""Tests for tools/convverdict.py (harness.py --show convention lines). Run: python tools/test_convverdict.py"""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(__file__))
import convverdict as cv  # noqa: E402


class I:
    def __init__(self, mnemonic, op_str=""):
        self.mnemonic, self.op_str = mnemonic, op_str


def test_call_target():
    assert cv.call_target(I("call", "0x11fe90")) == 0x11FE90
    assert cv.call_target(I("call", "dword ptr [eax + 4]")) is None
    assert cv.call_target(I("jmp", "0x11fe90")) is None


def test_paired_calls_follow_alignment():
    o = [I("push", "ebx"), I("call", "0x1000"), I("mov", "a, b"), I("call", "0x2000"), I("ret")]
    n = [I("push", "esi"), I("call", "0x9000"), I("push", "eax"), I("mov", "a, b"), I("call", "0x9100"), I("ret")]
    assert cv.paired_calls(o, n) == [(0x1000, 0x9000), (0x2000, 0x9100)]
    # one game callee called twice: one row
    o2 = o[:4] + [I("call", "0x1000"), I("ret")]
    n2 = n[:5] + [I("call", "0x9000"), I("ret")]
    assert [g for g, _ in cv.paired_calls(o2, n2)] == [0x1000, 0x2000]


def test_paired_calls_by_order_when_counts_agree():
    # esc606 (0x148080): our pushes moved, so the alignment put our first call on the game's second call row;
    # with the same number of direct calls on both sides they pair by order.
    o = [I("push", "esi"), I("mov", "esi, 1"), I("call", "0x1000"), I("mov", "a, b"), I("push", "0"),
         I("call", "0x2000"), I("ret")]
    n = [I("push", "esi"), I("push", "edi"), I("mov", "esi, 1"), I("call", "0x9000"), I("push", "0"),
         I("call", "0x9100"), I("ret")]
    assert cv.paired_calls(o, n) == [(0x1000, 0x9000), (0x2000, 0x9100)]


def test_paired_calls_anchor_by_name_when_counts_differ():
    # esc607 (FormatGoalText 0x81BB0): the game calls A, B, C; ours calls only B, C (A inlined) and an extra push
    # shifts the alignment, which paired the game's A with our B and B with our C.
    o = [I("call", "0x1000"), I("push", "0"), I("call", "0x2000"), I("push", "1"), I("call", "0x3000"), I("ret")]
    n = [I("push", "0"), I("call", "0x9200"), I("push", "1"), I("call", "0x9300"), I("ret")]
    names = {0x9200: 0x2000, 0x9300: 0x3000}
    assert dict(cv.paired_calls(o, n, names.get)) == {0x2000: 0x9200, 0x3000: 0x9300}
    # an unresolved our-side call still pairs through the order/alignment fallback
    assert dict(cv.paired_calls(o, n, {0x9300: 0x3000}.get))[0x3000] == 0x9300
    # a resolved name the game function does not call anchors nothing
    assert cv.paired_calls(o, n, {0x9200: 0x7777}.get) == cv.paired_calls(o, n)


def test_simple_name():
    assert cv.simple_name("?WStrCopy@@YAPAGPAGPBG@Z") == "WStrCopy"
    assert cv.simple_name("?ButtonAPressed@CInput@@QAE_N_ND@Z") == "CInput::ButtonAPressed"
    assert cv.simple_name("??0CFoo@@QAE@XZ") is None
    assert cv.simple_name("_memset") == "memset"
    assert cv.symbol_vas().get("FormatDistanceText") == 0x81800


def test_convprobe_pad_is_no_write():
    # esc607: `lea ebx,[ebx]` (6-byte pad in AllocTrailMemory 0x380D0) must not count as an EBX clobber
    import capstone
    import convprobe
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    md.detail = True
    pads = list(md.disasm(bytes.fromhex("8d9b00000000" "8d4900" "8bff"), 0x1000))
    assert len(pads) == 3 and all(convprobe.is_pad(i) for i in pads)
    real = list(md.disasm(bytes.fromhex("8d5b04" "8bc3" "8d0c40"), 0x1000))
    assert not any(convprobe.is_pad(i) for i in real)


def _conv(regs=(),xmm=(), ret=0, stack=()):
    return {"reg_in": list(regs), "xmm_in": list(xmm), "ret": ret, "stack": list(stack), "maybe": [], "why": {}}


def test_classify_uses_standinaudit_conv_diff():
    import convprobe
    import standinaudit
    assert cv.classify(_conv(["eax"]), _conv(["eax"]), standinaudit.conv_diff, convprobe) == "SAME"
    assert cv.classify(_conv(["ecx"]), _conv(["eax"]), standinaudit.conv_diff, convprobe) == "DIFF(regs)"
    assert cv.classify(_conv(ret=8), _conv(ret=0), standinaudit.conv_diff, convprobe) == "DIFF(ret)"
    assert cv.classify(None, _conv(), standinaudit.conv_diff, convprobe) == "NOCODE"


def test_verdict_lines():
    same = [("target", 0x1000, "f", "SAME", "g", "o"), ("callee", 0x2000, "g", "DIFF(stack?)", "g", "o")]
    assert cv.verdict(same) == "conv verdict: conventions agree: work on the code"
    assert cv.verdict(same, 3).endswith("(3 differing targets not analysed)")
    bad = same + [("callee", 0x3000, "h", "DIFF(regs)", "g", "o"), ("callee", 0x4000, "(unresolved)", "UNRES-REGS", "", "")]
    v = cv.verdict(bad)
    assert v.startswith("conv verdict: conventions differ: fix the driver/stand-in first (")
    assert "0x3000 h" in v and "0x4000 (unresolved)" in v and "0x2000" not in v
    assert cv.verdict([("callee", 0x5000, "(unresolved)", "UNRES", "", "")]).endswith("work on the code")


def test_lines_never_look_like_status_lines():
    """progress.py / tryfn.py / supervisor.py parse `  0x<va> <name>: MATCH|differs`; ours must never match."""
    status = [re.compile(r"^\s+(0x[0-9a-f]+) (\S+): (MATCH|differs|symbol not found|symbol ambiguous.*)$"),
              re.compile(r"^\s*(0x[0-9a-fA-F]+) \S+: (MATCH|differs)")]
    rows = [("target", 0x119C00, "?F@@YAXXZ", "MATCH", "-", "-"), ("callee", 0x2000, "g", "DIFF(regs)", "a", "b")]
    for line in cv.format_rows(rows, 2) + [cv.verdict(rows)]:
        assert line.startswith("conv ")
        assert not any(p.search(line) for p in status), line


if __name__ == "__main__":
    for k, v in list(globals().items()):
        if k.startswith("test_"):
            v()
            print("ok", k)
