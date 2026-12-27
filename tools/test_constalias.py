"""python tools/test_constalias.py"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import constalias as c  # noqa: E402

H = "extern const float g_k3A1248;   // 0x003A1248\n#define kDegToRad g_k3A1248   // pi / 180\n#define kOneX g_k3B168C[0]\n#define krOwn g_k3A7F34\n#define kTwice (g_k3A1248 * 2)\n"
assert c.defines(H) == {"kDegToRad": "g_k3A1248", "kOneX": "g_k3B168C[0]"}
assert c.defines(H, local=True)["krOwn"] == "g_k3A7F34"
assert c.defines("#define kA g_k3A1248\r\n") == {"kA": "g_k3A1248"}

N = c.defines(H)


def rw(t):
    return c.rewrite(t, N)[0]


assert rw(H) == H                                                               # declarations and macro definitions stay
for same in ("// g_k3A1248 is pi/180\n", "/* a\n g_k3A1248 */\n", 'f("g_k3A1248");\n', "extern const float g_k3A1248 = 0.0174f;\n",
             "extern __declspec(selectany) const float g_k3A1248 = 1.0f;\n", "extern const float g_k3B168C[1] = { 1.0f };\n",
             "x = g_k3A1248__opaque;\n", "#define X \\\n  g_k3A1248\n"):
    assert rw(same) == same, same
assert rw("a *= g_k3A1248;\n") == "a *= kDegToRad;\n"
assert rw("a = -g_k3A1248*g_k3B168C[0];") == "a = -kDegToRad*kOneX;"
assert rw("p = *(float *)&g_k3B168C[0];") == "p = *(float *)&kOneX;"
assert rw("b = g_k3B168C[i];") == "b = g_k3B168C[i];"                          # only the form the alias stands for
assert rw("a = g_k3A1248;  // g_k3A1248") == "a = kDegToRad;  // g_k3A1248"
assert rw("a = g_k3B168C[0];      // one") == "a = kOneX;             // one"  # the comment keeps its column
assert rw("a = g_k3B168C[0]; // one") == "a = kOneX; // one"
assert rw("a = g_k3A1248;\r\nb;\r\n") == "a = kDegToRad;\r\nb;\r\n"
_t, done, left = c.rewrite("a = g_k3A1248 + g_k3A7F34;", N)
assert done == {"g_k3A1248": 1} and left == {"g_k3A7F34": 1}

I = '#include "core/rdataconst.h"'
assert c.tidy_includes(I + "   // g_k3A69C4 (0.1f)\n" + I + " // pi\n// g_k3A69C4\n") == I + "\n" + I + " // pi\n// g_k3A69C4\n"

t = "#define krMine g_k3A7F34\nx = krMine;\n"
assert c.expand(t) == "#define krMine g_k3A7F34\nx = g_k3A7F34;\n"
real = c.aliases()
assert len(set(real.values())) == len(real), "two aliases for one object"
for k, v in real.items():
    assert c.expand("a = %s;" % k) == "a = %s;" % v
print("test_constalias: ok")
