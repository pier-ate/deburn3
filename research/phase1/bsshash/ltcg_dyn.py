"""Header-constant pattern under /GL + /LTCG (as in the game's .CRT$XCU table): internal-linkage
`const float` copies that stay dynamic because a non-/GL call precedes them. Addresses are read
through exported probe functions (`mov eax, imm32; ret`)."""
import os, random, re, struct, sys
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "..", "..", ".."))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import xdk
from predict import bss_order as predicted, bucket
OUT = os.path.join(ROOT, "build", "agent_bsshash", "ltcgdyn")
CL = ["/nologo", "/c", "/O2", "/Ob1", "/G6", "/GF", "/Gy", "/arch:SSE"]


def build(mods, support_src, tag):
    """mods: list of (stem, source). Returns {probe name: rva of target}."""
    d = os.path.join(OUT, tag); os.makedirs(d, exist_ok=True)
    objs = []
    open(os.path.join(d, "support.c"), "w").write(support_src)
    r = xdk.run("cl", CL + ["/Fo" + os.path.join(d, "support.obj"), os.path.join(d, "support.c")], capture_output=True, text=True)
    assert r.returncode == 0, r.stdout
    for stem, src in mods:
        open(os.path.join(d, stem + ".cpp"), "w").write(src)
        r = xdk.run("cl", CL + ["/GL", "/Fo" + os.path.join(d, stem + ".obj"), os.path.join(d, stem + ".cpp")], capture_output=True, text=True)
        assert r.returncode == 0, r.stdout
        objs.append(os.path.join(d, stem + ".obj"))
    dll = os.path.join(d, "t.dll"); mp = os.path.join(d, "t.map")
    r = xdk.run("link", ["/nologo", "/DLL", "/NOENTRY", "/NODEFAULTLIB", "/OPT:REF", "/LTCG", "/MAP:" + mp, "/OUT:" + dll,
                         *objs, os.path.join(d, "support.obj")], capture_output=True, text=True)
    assert r.returncode == 0, r.stdout
    pe = open(dll, "rb").read()
    peo = struct.unpack_from("<I", pe, 0x3c)[0]
    nsec = struct.unpack_from("<H", pe, peo + 6)[0]; opt = struct.unpack_from("<H", pe, peo + 20)[0]
    base = struct.unpack_from("<I", pe, peo + 24 + 28)[0]
    secs = [struct.unpack_from("<IIII", pe, peo + 24 + opt + 40 * i + 8) for i in range(nsec)]
    def rd(rva, n):
        for vs, va, rs, ro in secs:
            if va <= rva < va + vs: return pe[ro + rva - va: ro + rva - va + n]
    out = {}
    for line in open(mp):
        m = re.match(r"\s*0001:[0-9a-f]+\s+_p_(\w+)\s+([0-9a-f]{8})", line)
        if m:
            b = rd(int(m.group(2), 16) - base, 6)
            assert b[0] == 0xB8, (m.group(1), b.hex())
            out[m.group(1)] = struct.unpack_from("<I", b, 1)[0] - base
    return out


SUPPORT = "int _fltused = 1;\nint opaque_(void) { return 7; }\n"


def header(names, guard):
    s = [f"#ifndef {guard}\n#define {guard}"]
    prev = "640.0f"
    for n in names:
        s.append(f"const float {n} = {prev} * 0.5f + 1.0f;")
        prev = n
    s.append("#endif")
    return "\n".join(s) + "\n"


def tu(stem, includes, local_names, probes):
    s = ['extern "C" int opaque_(void);', f"int barrier_{stem} = opaque_();"]
    s += [f'#include "{h}"' for h in includes]
    s += [f"float {n} = barrier_{stem} * 2.0f;" for n in local_names]
    s += [f'extern "C" __declspec(dllexport) const float *p_{stem}_{n}() {{ return &{n}; }}' for n in probes]
    return "\n".join(s) + "\n"


def run(seed=3):
    rng = random.Random(seed)
    from validate import rname, KW
    pool = []
    while len(pool) < 120:
        s = rname(rng)
        if s not in pool and s not in KW and not s.startswith("_") and len(s) > 1 and s not in ("qb", "sb", "kk", "tk"):
            pool.append(s)
    hA = pool[:20] + ["qb", "kk"]     # header A
    hB = pool[20:40] + ["sb", "tk"]   # header B (qb/sb and kk/tk collide across headers)
    d = os.path.join(OUT, f"s{seed}"); os.makedirs(d, exist_ok=True)
    open(os.path.join(d, "ha.h"), "w").write(header(hA, "HA_H"))
    open(os.path.join(d, "hb.h"), "w").write(header(hB, "HB_H"))
    locs1, locs2 = pool[40:60], pool[60:80]
    mods = [("m1", tu("m1", ["ha.h", "hb.h"], locs1, hA + hB + locs1)),
            ("m2", tu("m2", ["hb.h", "ha.h"], locs2, hA + hB + locs2)),
            ("m3", 'extern "C" __declspec(dllexport) int keep_() { return 0; }\n')]
    got = build(mods, SUPPORT, f"s{seed}")
    ok = True
    for stem, ins in (("m1", hA + hB + locs1), ("m2", hB + hA + locs2)):
        order = [n for n in sorted(ins, key=lambda n: got[f"{stem}_{n}"])]
        exp = predicted(ins)
        same = order == exp
        ok &= same
        print(stem, "predicted exactly:", same, " qb/sb:", [n for n in order if n in ("qb", "sb")],
              " kk/tk:", [n for n in order if n in ("kk", "tk")])
        if not same:
            i = next(i for i, (a, b) in enumerate(zip(order, exp)) if a != b)
            print("   first diff at", i, order[i - 2:i + 4], exp[i - 2:i + 4])
    return ok


if __name__ == "__main__":
    run(int(sys.argv[1]) if len(sys.argv) > 1 else 3)
