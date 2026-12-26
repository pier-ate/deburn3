"""Tests for tools/xcuvals.py. run: python tools/test_xcuvals.py   (needs orig/default.xbe, the XDK and `unicorn`; ~3 s)"""
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import xcuvals as xv  # noqa: E402

SCRATCH = os.path.join(xv.ROOT, "build", "test_xcuvals")
SOURCE = """\
struct V2 { float x, y; V2(float a, float b) { x = a; y = b; } };
static float s_ok = 0.100000024f;               // 0x00570D04
static float s_wrong = 0.4f;                    // 0x00570D04
static V2 s_pos(0.0f, 168.0f);                  // 0x00405E90
extern const int g_table[6] = { 709, 712, 714, 710, 713, 3150 };    // 0x003942A4
int g_fe_56FD58;
static float s_half = 1280.0f;
static float s_dyn = s_half * 0.5f;             // 0x0056FD58
static const float s_none[4] = { 1.25f, 7.5f, 15.0f, 7.4f };
float Use(int i) { s_half += i; return s_ok + s_wrong + s_pos.x + s_pos.y + g_table[i] + g_fe_56FD58 + s_dyn + s_none[i]; }
void Set(float f) { s_ok = s_wrong = s_dyn = f; s_pos.x = f; }
"""


def f(b):
    return struct.unpack("<f", b)[0]


def main():
    g, by, bad = xv.game()
    assert not bad, bad[:3]
    assert by[0x570D04] == 0x2AA3E0 and abs(f(g[0x570D04:0x570D08]) - 0.1) < 1e-6
    assert f(g[0x405E90:0x405E94]) == 320.0 and f(g[0x405E94:0x405E98]) == 168.0        # x dynamic, y in the image

    d = {n: a for n, _, a in xv.declarations([
        "// 0x570D04 / 0x570CD4", "static float a = 1.0f;", "static float b = 2.0f;", "",
        "// 0x570D04 / 0x570CD4 / 0x570C88", "static float c = 1.0f;", "",
        "static CVec2 e(1.0f, 2.0f);   // 0x00405E98", "    return x;   // 0x00405E98", "struct S { int a; };  // 0x00405E98"])}
    assert d == {"a": 0x570D04, "b": 0x570CD4, "c": None, "e": 0x405E98}, d
    assert xv.declared_size("static CVec2 kPos[3] = {") == 24 and xv.declared_size("static float kPos[N] = {") is None

    os.makedirs(SCRATCH, exist_ok=True)
    src = os.path.join(SCRATCH, "t.cpp")
    with open(src, "w") as fh:
        fh.write(SOURCE)
    obj = os.path.join(SCRATCH, "t.obj")
    if os.path.exists(obj):
        os.remove(obj)
    r = xv.xdk.run("cl", ["/O2"] + xv.FLAGS + [src, "/Fo" + obj], capture_output=True, text=True)
    assert os.path.exists(obj), r.stdout + r.stderr
    rows, _, notes = xv.scan_object(obj, "src/t.cpp", SOURCE.splitlines())
    assert not notes, notes
    got = {(x[0], x[2], x[6]) for x in rows}
    want = {("DIFF", "s_wrong", "+0x0"), ("DIFF", "s_pos", "+0x0"), ("DIFF", "g_table", "+0x14"), ("ZERO", "g_fe_56FD58", "+0x0")}
    assert want <= got, got
    assert not [x for x in got if x[1] in ("s_ok", "s_dyn") and x[0] != "INFILE"], got       # right values; the game computes them (b4x)
    assert ("NOTFOUND", "s_none") in {(x[0], x[2]) for x in rows}, got

    # q3x: sizes of the vector forms; undefined names; the allow list; --check's verdict
    assert xv.declared_size("SVec2Init g_a = { 1.0f, 2.0f };") == 8 and xv.declared_size("CVec2f g_a[2] = {") == 16
    assert xv.data_links(obj)[0] >= {"?g_fe_56FD58@@3HA"}
    un = xv.undefined_rows({"?g_known_4182A0@@3HA"}, {"?g_known_4182A0@@3HA": "a.cpp", "?g_x_4182A4@@3HA": "a.cpp", "?g_x_64B380@@3HA": "a.cpp"})
    assert [(x[0], x[2]) for x in un] == [("UNDEF", "g_x_4182A4"), ("UNDEF0", "g_x_64B380")], un
    allow = os.path.join(SCRATCH, "allow.txt")
    with open(allow, "w") as fh:
        fh.write("# a comment\nDIFF 0x570D04 g_other  # read\nTAIL g_table # gone\n")
    ig = xv.load_ignore(allow)
    assert set(ig) == {("DIFF", "0x570d04"), ("DIFF", "g_other"), ("TAIL", "g_table")}, ig
    new, stale = xv.check(rows, ig, True)
    assert {(x[0], x[2]) for x in new} == {("DIFF", "s_pos"), ("DIFF", "g_table"), ("ZERO", "g_fe_56FD58"), ("NOTFOUND", "s_none")}, new
    assert stale == [("DIFF", "g_other"), ("TAIL", "g_table")], stale
    assert not xv.check([("INFILE", "0x1", "a"), ("UNDEF0", "0x2", "b")], {}, False)[0]
    with open(allow, "w") as fh:
        fh.write("DIFF 0x570D04\n")
    try:
        xv.load_ignore(allow)
        raise AssertionError("a row without a reason was accepted")
    except SystemExit:
        pass

    import linkvals
    assert linkvals.load_ignore(["# x", "0x10-0x18 0x20 # why"]) == [(0x10, 0x18), (0x20, 0x21)]
    p = struct.pack
    assert linkvals.verdict(p("<f", 1.0), p("<f", 1.0), bool) is None and linkvals.verdict(p("<f", 1.0), b"\0" * 4, bool) == "ZERO"
    assert linkvals.verdict(p("<I", 0x3AAE28), p("<I", 0x10200000), lambda n: n > 0x10000000) is None        # pointers
    assert linkvals.verdict(p("<f", 1.0), p("<f", 2.0), lambda n: False) == "VALUE"
    print("test_xcuvals: ok")


if __name__ == "__main__":
    main()
