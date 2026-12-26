"""Tests for tools/slotcmp.py (q30x): python tools/test_slotcmp.py. No link needed."""
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import capstone  # noqa: E402
import slotcmp as sc  # noqa: E402


def main():
    # pairs are counted per address, unreadable sites left out
    g, o = {0x100: 0x3B1108, 0x200: 0x3B1108, 0x300: 0x3B1120}, {0x10: 0x9000, 0x20: 0x9000, 0x30: None}
    p = sc.pair([(0x100, 0x10), (0x200, 0x20), (0x300, 0x30)], g.get, o.get)
    assert p[0x3B1108].most_common(1) == [(0x9000, 2)] and 0x3B1120 not in p

    # the verdict of a slot: undefined before stub before right before folded
    def v(ours, same=False, eq=False, undef=False, stub=False):
        return sc.verdict(0x106D00, ours, lambda a, b: same, lambda a, b: eq, lambda a: undef, lambda a: stub)
    assert v(None) == "UNDEF" and v(0x10000000, undef=True) == "UNDEF" and v(5, stub=True, same=True) == "STUB"
    assert v(5, same=True) is None and v(5, eq=True) == "EQUAL" and v(5) == "OTHER"

    # an object without one function address is no table; an undefined name (the image base) or zero counts as a slot
    code = lambda a: 0x401000 <= a < 0x500000                                                       # noqa: E731
    assert sc.is_table([0x401230, 7], code) and sc.is_table([0x10000000], code) and sc.is_table([0], code)
    assert not sc.is_table([0x3F800001, 0x42700001], code)

    # bodies: far targets and addresses masked, a branch over the first ret is followed
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    a = b"\xA1" + struct.pack("<I", 0x4D6170) + b"\xE8\x10\x20\x00\x00\xC3"        # mov eax,[g]; call f; ret
    b = b"\xA1" + struct.pack("<I", 0x5D6170) + b"\xE8\x50\x60\x00\x00\xC3"
    c = b"\x85\xC0\x74\x01\xC3\xB0\x01\xC3"                                        # test; je +1; ret; mov al,1; ret
    rd = lambda buf: lambda va, n: (buf + b"\xCC" * n)[va - 0x20000:va - 0x20000 + n]                 # noqa: E731
    assert sc.body(md, rd(a), 0x20000, None) == sc.body(md, rd(b), 0x20000, None)
    assert len(sc.body(md, rd(c), 0x20000, None)) == 5
    print("ok")


if __name__ == "__main__":
    main()
