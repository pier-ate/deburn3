"""Tests of tools/symbucket.py's pure parts, with the constants of 0x2AEA0 as traced (harness, 0 and 30 pad symbols): python tools/test_symbucket.py"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import symbucket as S  # noqa: E402

G = 4294966701                          # g_snapshot's program-wide number in the harness without a pad
C = [dict(kind="int", chain=3, num=3, drop=True), dict(kind="int", chain=24, num=1, drop=True),
     dict(kind="addr", chain=G & 63, num=4, drop=True), dict(kind="addr", chain=G & 63, num=2, drop=True)]


def main():
    assert S.pops(C) == [3, 1, 4, 2]                            # by chain, the newest constant of a chain first
    assert S.assign(C, 3, 5) == [2, 4, 1]                       # _end, #27, #29 as traced
    bad = S.shifted(C, -32)                                     # 30 pad symbols count as 32
    assert [c["chain"] for c in bad] == [3, 24, 13, 13]
    assert S.assign(bad, 3, 5) == [1, 2, 4]                     # as traced at pad 30
    assert S.assign(C, 6, 5) == [2, 4, 1, 3, 5, 6]              # list empty: fresh numbers, rising
    kept = [dict(c, drop=False) if c["num"] == 1 else c for c in C]
    assert S.pops(kept) == [3, 4, 2]
    f = S.flips(C, 3, 5, 2, 1)                                  # number of #29 < number of #27 at every shift
    assert f[0] and not f[32] and len(f) == 64
    print("test_symbucket: ok")


if __name__ == "__main__":
    main()
