"""Which operations on an existing variable move it to the front of its bucket?
qb and sb share a bucket; qb is defined first, so the default order is [sb, qb].
Each case does something to qb after sb is defined; [qb, sb] means it counted as a re-insertion."""
from objbss import bss_order
from predict import bucket
assert bucket("qb") == bucket("sb")
def plain(x): return x[1:].split("@")[0] if x.startswith("?") else x.lstrip("_")
F = "float qb; float sb;\n"
CASES = {
    "baseline":                      F,
    "extern redecl after":           F + "extern float qb;",
    "use in function":               F + "float f(){return qb;}",
    "assign in function":            F + "void f(){qb = 1.0f;}",
    "dyn init of other global":      F + "float zz = qb * 2.0f;",
    "dyn init  (qb itself) later":   "extern float qb; float sb; float qb = sb*2.0f;",
    "define with dyn init":          "float qb = f0(); float sb;".replace("f0()", "(float)rand_()") ,
    "address in global ptr":         F + "float *pp = &qb;",
    "sizeof":                        F + "int ss[sizeof(qb)];",
    "decltype-ish typedef":          F + "struct T { float m; }; float g(){ T t; t.m = qb; return t.m; }",
}
PRE = "int rand_();\n"
for k, src in CASES.items():
    o = [plain(x) for x in bss_order([PRE + src], all_classes=True) if plain(x) in ("qb", "sb")]
    print(f"{k:32s} {o}")
