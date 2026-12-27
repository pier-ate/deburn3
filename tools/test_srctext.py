"""python tools/test_srctext.py"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import matchnotes  # noqa: E402
import qualitymap  # noqa: E402
import srctext as s  # noqa: E402

T = 'int a; // one\nchar *u = "http://x"; /* two\n three */ int b;\n#define M(x) x // goes on \\\n still a comment\nint c = \'"\'; // esc12: 5 -> 3\n'
assert [c.text.split("\n")[0] for c in s.comments(T)] == ["// one", "/* two", "// goes on \\", "// esc12: 5 -> 3"]
assert s.code_lines(T) == ["int a;", 'char *u = "http://x";', "int b;", "#define M(x) x", "int c = '\"';"]
assert s.code_lines("a/**/b") == ["a b"]                       # a comment separates
assert s.code_lines("  int a;\n\n// x\nint b;") == s.code_lines("int a; // y\n    int b;")
assert s.code_lines('p( "a  b",  1 )') == ['p( "a  b", 1 )']    # white space in a string is code

for note in ("f19a 74 -> 33 by a local", "(esc337) the result", "q31x: moved", "dp1: here", "2 -> MATCH", "w49am: the same"):
    assert s.WORK_NOTE.search("// " + note), note
for text in ("the x2 case", "0x12a", "xmm3 holds it", "4x4 matrix", "m_1c is the time", "u32 value", "uv0, uv1", "player 2 -> the other", "a 3d vector", "g_x.f19a"):
    assert not s.WORK_NOTE.search("// " + text), text

F = "// f1a: file note\n\nint x;\n// FUNCTION: 0x00012340\n// esc99 5 -> 0: why\n// what it does\nvoid CFoo::Bar(int a)\n{\n    y();   // q2x: kept\n}\n"
assert matchnotes.notes(F) == [("", "f1a: file note"), ("0x00012340 CFoo::Bar", "FUNCTION: 0x00012340\nesc99 5 -> 0: why\nwhat it does"),
                               ("0x00012340 CFoo::Bar", "`y();`\nq2x: kept")]
assert s.annotations(F) == ["// FUNCTION: 0x00012340"]
assert s.annotations("// FUNCTION: 0x00012340 ?Bar@CFoo@@QAEXXZ (MATCH q1x)\n// FUNCTION: 0x00012350 (MATCH l1a 9 -> 0)\n") == [
    "// FUNCTION: 0x00012340 ?Bar@CFoo@@QAEXXZ", "// FUNCTION: 0x00012350"]       # harness.py reads the symbol
assert len(s.blocks("// a\n// b\n\n// c\nint d; // e\n// f\n")) == 4

q = qualitymap.flags("src/hud/hud_005.cpp", "int m_1c;\nvoid Func_12345();\nx = *(int *)((char *)p + 0x10);\n// esc12: 3 -> 1\nint m_time;\n")
assert {k: len(v) for k, v in q.items() if v} == {"file name": 1, "names": 1, "members": 1, "raw offsets": 1, "work notes": 1}, q
assert not any(qualitymap.flags("src/hud/speedometer.cpp", "// The needle.\nfloat m_angle;\nfloat m_fade, m_fadeA;\nCarDef *m_def;\nbool m_dead;\n").values())
K = ("extern const float g_k3A1248;   // 0x003A1248\nextern const float g_k3B168C[1] = { 1.0f };\n#define kDegToRad g_k3A1248   // pi / 180\n#define kUnity g_k3B168C[0]\n"
     "extern __declspec(selectany) const float g_k3A69B4 = 0.2f;\n#define krMine g_k3A1248\nx = kDegToRad;\n")
assert not any(qualitymap.flags("src/hud/speedometer.cpp", K).values())
for use in ("x *= g_k3A1248;", "f(g_k3B168C[0]);", "extern const float g_k3A1248 = g_k3B1684;", "#define TWICE (g_k3A1248 * 2)", "extern int g_4A1D10;"):
    assert qualitymap.flags("src/hud/speedometer.cpp", K + use + "\n")["names"] == [8], use
print("test_srctext: ok")
