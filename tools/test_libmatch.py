"""Tests for tools/libmatch.py's --small neighbour pass. Run: python tools/test_libmatch.py"""
import os
import sys

sys.path.insert(0, os.path.dirname(__file__))
import libmatch  # noqa: E402

RET0 = b"\x33\xc0\xc3"                      # xor eax, eax; ret
LOADG = b"\xa1\x00\x00\x00\x00\xc3"         # mov eax, [g]; ret (the address relocated)
LOADG_MASK = b"\x00\x01\x01\x01\x01\x00"


def small_table():
    t = {}
    for body, mask, name in ((RET0, b"\x00" * 3, "_ret0"), (LOADG, LOADG_MASK, "_getg")):
        t.setdefault(len(body), []).append((body, mask, name, "x.lib", "m.obj"))
    return t


def test_needs_a_library_neighbour():
    funcs = [(0x1000, b"\x55" * 40), (0x1030, RET0), (0x1040, b"\x56" * 40)]
    found, _ = libmatch.match_small(funcs, small_table(), known=set())
    assert found == {}                       # xor eax, eax; ret between game functions: no evidence
    found, _ = libmatch.match_small(funcs, small_table(), known={0x1040})
    assert list(found) == [0x1030] and found[0x1030][0] == "_ret0"


def test_relocated_bytes_are_wildcards():
    funcs = [(0x2000, b"\xa1\x44\x33\x22\x11\xc3"), (0x2010, b"\x90" * 20)]
    found, _ = libmatch.match_small(funcs, small_table(), known={0x2010})
    assert found[0x2000][0] == "_getg"
    funcs = [(0x2000, b"\xa1\x44\x33\x22\x11\xc2"), (0x2010, b"\x90" * 20)]
    assert libmatch.match_small(funcs, small_table(), known={0x2010})[0] == {}


def test_run_is_reached_one_at_a_time():
    funcs = [(0x3000, b"\x55" * 40)] + [(0x3100 + 0x10 * k, RET0) for k in range(5)] + [(0x3200, b"\x56" * 40)]
    found, rounds = libmatch.match_small(funcs, small_table(), known={0x3200})
    assert sorted(found) == [0x3100 + 0x10 * k for k in range(5)]
    assert rounds >= 2
    found, _ = libmatch.match_small(funcs, small_table(), known={0x3200}, rounds=1)
    assert len(found) < 5                    # a single pass doesn't get the whole run
    # a length with no small body is never placed
    funcs = [(0x4000, b"\x33\xc0\x40\xc3"), (0x4010, RET0)]
    assert 0x4000 not in libmatch.match_small(funcs, small_table(), known={0x4010})[0]


def test_ambiguous_names_are_counted():
    t = small_table()
    t[3].append((RET0, b"\x00" * 3, "_zero", "y.lib", "n.obj"))
    found, _ = libmatch.match_small([(0x6000, RET0), (0x6010, b"\x90" * 20)], t, known={0x6010})
    assert found[0x6000][0] == "_ret0" and found[0x6000][4] == 1
    found, _ = libmatch.match_small([(0x6000, RET0), (0x6010, b"\x90" * 20)], small_table(), known={0x6010})
    assert found[0x6000][4] == 0


def test_function_extents_strip_padding():
    class X:
        def read_va(self, va, n):
            img = {0x5000: RET0 + b"\xcc" * 13, 0x5010: b"\x8b\xc1\xc3" + b"\x90" * 13}
            return img[va][:n]
    ext = libmatch.function_extents(X(), [0x5000, 0x5010])
    assert ext[0] == (0x5000, RET0)
    assert ext[1][1].startswith(b"\x8b\xc1\xc3")


if __name__ == "__main__":
    for k, v in list(globals().items()):
        if k.startswith("test_"):
            v()
            print("ok", k)
