"""merge2dscratch.py [ROOT] [--apply] : ONE-OFF, applied 2026-12-23 (h9d).

g_2dCorners (0x49FAD0) and g_2dUVs (0x4A0AB0 = +0xFE0) become members of ONE object, g_2dScratch.
include/cg1/twod.h gets struct S2dScratch, the extern and two macros; the harness definitions
`CVec2 g_2dCorners[508], g_2dUVs[508];` become `S2dScratch g_2dScratch;`. A dry run lists the files. Applying it twice
changes nothing (the patterns are gone); useful again only for an old branch or scratch copy.
"""
import glob
import os
import re
import sys

args = [a for a in sys.argv[1:] if not a.startswith("--")]
R = args[0] if args else os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
AP = "--apply" in sys.argv
OLD = """// The 2D library's shared scratch arrays for rectangle corners and UVs (508 each).
extern CVec2 g_2dCorners[];             // 0x0049FAD0
extern CVec2 g_2dUVs[];                 // 0x004A0AB0
"""
NEW = """// The 2D library's shared scratch arrays for rectangle corners and UVs (508 each). They are ONE object in the game:
// a corner store and a UV load may alias, and UV addresses are derived from the corners' (+0xFE0)
// (h9d: 0x4E960 173 -> 8, 0x1C1CB0 169 -> 8, 0x1C28E0 17 -> MATCH).
struct S2dScratch
{
    CVec2 corners[508];                 // 0x0000
    CVec2 uvs[508];                     // 0x0FE0
};
extern S2dScratch g_2dScratch;          // 0x0049FAD0
#define g_2dCorners (g_2dScratch.corners)
#define g_2dUVs     (g_2dScratch.uvs)
"""
STRUCT = "struct S2dScratch { CVec2 corners[508]; CVec2 uvs[508]; };\n"
DEFINITION = "S2dScratch g_2dScratch;                 // 0x0049FAD0 corners[508], 0x004A0AB0 uvs[508]\n"
DEF = re.compile(r"^(?:CVec2|static CVec2)\s+(?:g_2dCorners|g_2dUVs)\[\w+\](?:\s*,\s*g_2dUVs\[\w+\])?;[^\n]*\n", re.M)

files = []
for pat in ("/include/**/*.h", "/harness/**/*.*", "/src/**/*.cpp"):
    files += glob.glob(R + pat, recursive=True)
for f in sorted(files):
    if not f.endswith((".h", ".cpp")):
        continue
    s = open(f, "rb").read().decode("utf-8", "surrogateescape")
    crlf = "\r\n" in s
    o = s.replace("\r\n", "\n")
    t = o.replace(OLD, NEW)
    n = 0

    def sub(m):
        global n
        n += 1
        if n > 1:
            return ""
        return (STRUCT if ".nogl." in f else "") + DEFINITION
    t = DEF.sub(sub, t)
    if f.replace("\\", "/").endswith("harness/frontend/render/flarevertices.data.nogl.cpp"):
        # keeps 0xF8B90 a MATCH: in .bss one of these floats lands at g_2dScratch - 0x20
        for v in ("g_textShadowScale", "g_textGlowShiftX", "g_textGlowShiftY"):
            t = re.sub(r"^(float\s+%s);" % v, r"\1 = 1.0f;", t, flags=re.M)
    if t != o:
        print(os.path.relpath(f, R).replace("\\", "/"), n)
        if AP:
            open(f, "wb").write((t.replace("\n", "\r\n") if crlf else t).encode("utf-8", "surrogateescape"))
