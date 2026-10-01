"""Check predict.py against a real /GL + /LTCG link: two modules, many globals (with bucket
collisions, mixed definition order and extern declarations), order read from the /MAP file."""
import os, random, re, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "..", "..", "tools"))
import xdk
from predict import bss_order, bucket
from validate import rname, KW
OUT = os.path.join(HERE, "..", "..", "..", "build", "agent_bsshash", "ltcg")
os.makedirs(OUT, exist_ok=True)
CL = ["/nologo", "/c", "/O2", "/Ob1", "/G6", "/GF", "/Gy", "/arch:SSE", "/GL"]

USED = set()
def names_for(rng, n):
    out = []
    while len(out) < n:
        s = rname(rng)
        if s not in USED and s not in KW and not s.startswith("_"):
            out.append(s); USED.add(s)
    return out

def main(seed=1):
    rng = random.Random(seed)
    mods = {}
    for m in ("ma", "mb"):
        names = names_for(rng, 700) + [m + "_" + x for x in ("qb", "sb")]
        rng.shuffle(names)
        decl_order = names[:]
        # some names are declared extern early in a different order (counts as insertion)
        ext = rng.sample(names, 100)
        src = "".join(f"extern int {n};\n" for n in ext)
        src += "".join(f"int {n};\n" for n in names)
        src += f"extern \"C\" __declspec(dllexport) int use_{m}(int i){{ return " + "+".join(f"{n}" for n in names) + "+i; }\n"
        open(os.path.join(OUT, m + ".cpp"), "w").write(src)
        ins = ext + [n for n in names if n not in ext]
        mods[m] = ins
        r = xdk.run("cl", CL + ["/Fo" + os.path.join(OUT, m + ".obj"), os.path.join(OUT, m + ".cpp")], capture_output=True, text=True)
        assert r.returncode == 0, r.stdout
    r = xdk.run("link", ["/nologo", "/DLL", "/NOENTRY", "/NODEFAULTLIB", "/LTCG", "/MAP:" + os.path.join(OUT, "t.map"),
                         "/OUT:" + os.path.join(OUT, "t.dll"), os.path.join(OUT, "ma.obj"), os.path.join(OUT, "mb.obj")],
                capture_output=True, text=True)
    assert r.returncode == 0, r.stdout
    got = []
    for line in open(os.path.join(OUT, "t.map")):
        m = re.match(r"\s*0003:([0-9a-f]+)\s+\?(\w+)@@3HA", line)
        if m:
            got.append((int(m.group(1), 16), m.group(2)))
    got = [n for _, n in sorted(got)]
    exp = bss_order(mods["ma"]) + bss_order(mods["mb"])
    print("LTCG link order predicted exactly:", got == exp, len(got))
    if got != exp:
        i = next(i for i, (a, b) in enumerate(zip(got, exp)) if a != b)
        print(i, got[i - 3:i + 3], exp[i - 3:i + 3])

if __name__ == "__main__":
    main(int(sys.argv[1]) if len(sys.argv) > 1 else 1)
