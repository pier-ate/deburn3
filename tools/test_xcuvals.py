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
    assert not [x for x in got if x[1] in ("s_ok", "s_dyn")], got
    assert ("NOTFOUND", "s_none") in {(x[0], x[2]) for x in rows}, got
    print("test_xcuvals: ok")


if __name__ == "__main__":
    main()
