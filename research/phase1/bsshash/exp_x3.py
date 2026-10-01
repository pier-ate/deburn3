"""LTCG dynamic globals whose initialisers are independent (each reads only barrier_m)."""
import sys
from ltcgx import build
from predict import bucket

LIT = lambda k: "3.0f"
def tu(names, kind="const"):
    s = ['extern "C" int opaque_(void);', "int barrier_m = opaque_();"]
    for k, n in enumerate(names):
        q = "const float" if kind == "const" else "float"
        s.append(f"{q} {n} = barrier_m * {LIT(k)};")
    s.append('extern "C" __declspec(dllexport) float use_(int i){ return ' + "+".join(f"{n}*i" for n in names) + "; }")
    return "\n".join(s) + "\n"

def order(tag, names, kind="const"):
    dests, sec_of, _ = build("x3_" + tag, [("m", tu(names, kind))])
    dd = dests[1:]
    assert len(dd) == len(names), (len(dd), len(names))
    return [n for _, n in sorted((d[0], n) for n, d in zip(names, dd) if d)]

if __name__ == "__main__":
    N = 30
    A = [f"v{i:02d}" for i in range(N)]
    for tag, nm, kind in (("A", A, "const"), ("Arev", A[::-1], "const"), ("Ag", A, "global"), ("Agrev", A[::-1], "global")):
        o = order(tag, nm, kind)
        print(tag, " ".join(f"{n}:{bucket(n)}" for n in o))
