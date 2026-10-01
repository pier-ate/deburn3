"""What counts as 'insertion' for the within-bucket order? qb and sb share bucket (predict.bucket).
Each case is a source; we print the .bss order of qb/sb."""
from objbss import bss_order
from predict import bucket
assert bucket("qb") == bucket("sb")
def plain(x): return x[1:].split("@")[0] if x.startswith("?") else x.lstrip("_")
CASES = {
    "def qb,sb":              "int qb; int sb;",
    "def sb,qb":              "int sb; int qb;",
    "extern sb first":        "extern int sb; extern int qb; int qb; int sb;",
    "use sb in fn first":     "extern int sb; int f1(){return sb;} int qb; int sb;",
    "member named sb first":  "struct S { int sb; }; int qb; int sb;",
    "param named sb first":   "int g(int sb); int qb; int sb;",
    "local named sb first":   "int g2(){int sb=3; return sb;} int qb; int sb;",
    "macro sb first":         "#define sb sb\nint qb; int sb;",
    "ident in #if 0 first":   "#if 0\nsb\n#endif\nint qb; int sb;",
    "string 'sb' first":      "const char *s_ = \"sb\"; int qb; int sb;",
    "static qb,sb":           "static int qb; static int sb; int *p1(){return &qb;} int *p2(){return &sb;}",
    "static qb, global sb":   "static int qb; int sb; int *p1(){return &qb;}",
    "ns: ns::sb then qb":     "namespace N { int sb; } int qb;",
    "class static C::sb,qb":  "struct C { static int sb; }; int C::sb; int qb;",
    "class static C::qb,sb":  "struct C { static int qb; }; int C::qb; int sb;",
    "ref order f(sb) then":   "int qb; int sb; int f3(){return sb+qb;}",
    "fn named sb first":      "void sb_(); int qb; int sb;",
}
for k, src in CASES.items():
    o = [plain(x) for x in bss_order([src], tag=None)]
    print(f"{k:28s} {o}")
