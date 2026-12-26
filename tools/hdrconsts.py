"""(p7x) The game's header constants: which file has which headers of include/core/consts/, in which order, and does the
compiler give the game's data for them? See docs/research/header-constants.md.

usage: python tools/hdrconsts.py table                     # XBE -> config/xcu/header_profiles.csv (one row per file, link order)
       python tools/hdrconsts.py check [segment ..] [--dir D] # one scratch module per row (its headers only), one /GL + /LTCG link
                                                           # (~2.5 min for all, 1 s for a few), compared with the XBE: const run,
                                                           # initialiser bodies, .bss order and offsets, constant vectors; exit 1 on a difference
       python tools/hdrconsts.py include src/hud/hud_007.cpp   # the include lines of a source file
       python tools/hdrconsts.py file src/hud/hud_007.cpp ..   # scratch copy with its headers in front (src/ untouched): harness MATCHes
                                                           # before -> after, then the file's start-up functions, their .bss order
                                                           # and its const run against the XBE, first difference; ~15 s a file
"""
import collections, csv, os, re, struct, subprocess, sys
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE); sys.path.insert(0, os.path.join(ROOT, "research", "phase1", "bsshash"))
import capstone, repo_paths, xdk
from xbe import Xbe
LO, HI = 0x3830E8, 0x3AA000                 # const runs
XCU, XCU_N = 0x3B2390, 13958
VEC_LO, VEC_HI = 0x3F7CA0, 0x4182A0         # constant vectors in .data
TABLE = os.path.join(ROOT, "config", "xcu", "header_profiles.csv")
HDIR = os.path.join(ROOT, "include", "core", "consts")
COLS = "row,const_va,const_end,segment,data_va,headers,own_reads,own_consts,own_inits,src,note".split(",")
# piece: header, pattern of its literals (@ = up to 9 optional or own floats)
PIECES = [("layout", "320 240 30 22 0.4 @ 0.4 @ 16 1 64 32 4 2 0 0"), ("irradiance", "2 0.75 0.5 0.8 0.429043 0.511664 0.743125 0.886227 0.247708 1.73205"),
          ("screen", "30 22 @ 27 36 @ 0.125 0.875"), ("m2", "2 0.01 0.01 0.01"), ("movetime", "0.2 8 500"), ("units", "2.23694 0.44704"), ("deg", "0.0174533 57.2958"),
          ("lim", "0.999 0.1"), ("smallranges", "-3 3"), ("halves", "0.5 0.6"), ("heightrange", "-500 500"), ("fifty", "50 10"), ("ft", "3.28084"), ("mi", "0.000621371"), ("pi", "3.14159"),
          ("hpi", "1.5708"), ("tpi", "6.28319"), ("sq2", "1.41421"), ("itp", "0.159155"), ("fix", "1.52588e-05"), ("random", "4.29497e+09"), ("frametime", "0.0333667"),
          ("twentyfive", "25"), ("fadelevel", "0.35"), ("fardistance", "1000"), ("distances", "0.001"), ("one", "1")]
PIECES = [(k, p.split()) for k, p in PIECES]
MATHS = {"deg", "pi", "hpi", "tpi", "sq2", "itp", "fix", "m2", "lim"}
OPT = {"ft": "krMetresToFeet", "mi": "krMetresToMiles", "tpi": "krTwoPi", "itp": "krOneOverTwoPi"}
OPT_IN = {"screen": [["30", "1.2"],"56 40 1.5 1.5 1.5 5 47 1.25 0.1".split()], "layout": [["84"], "30 40 85 410 384".split()]}   # per @
OPT_NAME = {"screen": [["krPromptMargin", "krHudShadowOffset"],"krHudIconHeight krHudIconWidth krHudScaleA krHudScaleB krHudScaleC krHudGap krHudPanelHeight krHudTextScale krHudShade".split()],
            "layout": [["krMenuIndent"], "krMenuGapX krMenuGapY krListTop krListBottom krListWidth".split()]}
AFTER = {"screen": [("174", "krHudPanelWidth"), ("27", "krHudPanelGap")], "layout": [("80", "krPopupTop"), ("400", "krPopupHeight"), ("600", "krPopupWidth")]}
fl = lambda u: struct.unpack("<f", struct.pack("<I", u))[0]
def tok(u):
    if u == 0: return "0"
    f = fl(u); return f"{f:.6g}" if 1e-12 < abs(f) < 1e12 else f"x{u:x}"
def split_runs(w, heads=None):
    """[(start, end)] of the files' const runs in a list of dwords; heads: the first header of each run, when known"""
    st = []
    for i in range(len(w) - 1):
        if w[i] == 0x3C8EFA35 and w[i + 1] == 0x42652EE1:
            s = i
            for v in ("0.000621371", "3.28084", "0.44704", "2.23694"):
                if s and tok(w[s - 1]) == v: s -= 1
            st.append(s)
    out = [[a, b] for a, b in zip(st, st[1:] + [len(w)])]
    for k, r in reversed(list(enumerate(out))):       # 2^32 or the frame time in front of a file that lacks it
        for v, hd in ((0x4F800000, "randomfloat"), (0x3D08AB86, "frametime")):
            if r[0] and w[r[0] - 1] == v and (heads[k] == hd if heads else k == 0 or v not in w[r[0]:min(r[1], r[0] + 60)]):
                r[0] -= 1
                if k: out[k - 1][1] -= 1
    return out
def match(t, i, pat):
    ex = []; one = []
    for z, p in enumerate(pat):
        if p == "@":
            nx = pat[z + 1:z + 3]
            j = next((j for j in range(i, min(i + 10, len(t))) if t[j:j + len([q for q in nx if q != "@"])] == [q for q in nx if q != "@"]), None)
            if j is None: return None
            ex.append(t[i:j]); i = j
        elif i >= len(t) or t[i] != p: return None
        else: i += 1
    return i, ex
def parse(t):
    """tokens of one run -> (pieces in order, names the file's own code reads, own constants between and behind the headers)"""
    out = []; reads = []; own = []; i = 0; used = set(); ones = 0
    while i < len(t):
        for k, p in PIECES:
            if k in used or k == "one" and (ones > 2 or "deg" not in used) or k == "fardistance" and "movetime" not in used: continue
            m = match(t, i, p)
            if m:
                i, ex = m
                if k == "one": ones += 1; out.append(f"one{ones}")
                else: used.add(k); out.append(k)
                if k in OPT: reads.append(OPT[k])
                for n, e in enumerate(ex):
                    left = list(zip(OPT_IN[k][n], OPT_NAME[k][n]))
                    for q in e:
                        while left and left[0][0] != q: left.pop(0)
                        if left: reads.append(left.pop(0)[1])
                        else: own.append(q)
                for v, nm in AFTER.get(k, []):
                    if i < len(t) and t[i] == v: reads.append(nm); i += 1
                break
        else:
            if t[i] == "0.5" and i + 1 < len(t) and t[i + 1] == "0.0333667": reads.append("krHalfFrame")
            elif t[i] == "0.25" and out[-1:] == ["one1"]: reads.append("krQuarter")
            else: own.append(t[i])
            i += 1
    return out, reads, own
class Game:
    def __init__(self):
        self.x = Xbe(repo_paths.orig("default.xbe"))
        def rd(va, n):
            try: return self.x.read_va(va, n)
            except ValueError: return bytes(n)      # .bss
        self.rd = rd
        self.tab = struct.unpack(f"<{XCU_N}I", self.rd(XCU, XCU_N * 4))
        self.seg = {int(q["segment_index"]): (int(q["first_entry_index"]), int(q["last_entry_index"])) for q in csv.DictReader(open(os.path.join(ROOT, "config", "xcu", "xcu_segments.csv"))) if int(q["first_va"], 16)}
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32); md.detail = True
def body(rd, va, own):
    """(instructions with literals by value and the file's own floats as distance back, stored addresses)"""
    tx = []; st = []
    for q in md.disasm(rd(va, 0x400), va):
        t = f"{q.mnemonic} {q.op_str}"
        for k, o in enumerate(q.operands):
            if o.type == capstone.x86.X86_OP_MEM and not o.mem.base and not o.mem.index:
                a = o.mem.disp & 0xFFFFFFFF
                if k == 0 and q.mnemonic.startswith("mov"): st.append(a); t = t.replace(hex(a), "D")
                elif a in own: t = t.replace(hex(a), f"own-{len(own) - own[a]}")
                else: t = t.replace(hex(a), rd(a, 4).hex())
        tx.append(t)
        if q.mnemonic in ("ret", "jmp"): break
    return tx, st
def inits(rd, vas):
    own = {}; out = []
    for i, v in enumerate(vas):
        t, st = body(rd, v, own); own[st[0] if st else -i - 1] = i; out.append((t, st))
    return out
V = lambda f: struct.pack("<f", f).hex()
def key(t):
    """what a header initialiser computes, without its distances"""
    return re.sub(r"own-\d+", "own", "; ".join(t))
def feat(g, s):
    """header blocks of a start-up segment from the values its bodies read"""
    a, b = g.seg[s]; B = inits(g.rd, g.tab[a:b + 1]); f = []
    want = {V(2.0 ** -32): "random", V(98.4985046): "frametime", V(22.3519993): "speeds", V(5.0): "movetime", V(0.001): "fardistance", V(1 / 16.0) + "x": "layout", V(0.35): "highlightfade", V(0.875): "screen"}
    for n, (t, st) in enumerate(B):
        m = re.match(r"movss xmm0, dword ptr \[(\w{8})\]; movss dword ptr \[D\], xmm0; ret", "; ".join(t))
        k = m and want.get(m.group(1))
        if k == "highlightfade" and not (n + 1 < len(B) and V(0.233333334) in B[n + 1][0][0]): k = None      # a file's own 0.35 (segment 212)
        if k and k not in f: f.append(k)
        if f"mulss xmm0, dword ptr [{V(0.875)}]" in "; ".join(t) and "screen" not in f: f.append("screen")
        if f"mulss xmm0, dword ptr [{V(1 / 64.0)}]" in "; ".join(t) and "layout" not in f: f.append("layout")
    return f, B
def vectors(rd, lo=VEC_LO, hi=VEC_HI):
    """(address, kind) of the constant-vector groups: A, AB or ABC"""
    d = rd(lo, hi - lo); n = len(d) // 16; q = [struct.unpack_from("<4f", d, 16 * i) for i in range(n)]
    X, Y, Z, W = (1, 0, 0, 0), (0, 1, 0, 0), (0, 0, 1, 0), (0, 0, 0, 1); t = []; i = 0
    while i < n - 2:
        if q[i:i + 3] == [X, Y, Z]:
            b = i + 3 < n and q[i + 3] == W and t and t[-1][1] == "A"; t.append((lo + 16 * i, "B" if b else "A")); i += 4 if b else 3
        else: i += 1
    out = []; i = 0
    while i < len(t):
        k = "A"; va = t[i][0]; i += 1
        if i < len(t) and t[i][1] == "B":
            k = "AB"; i += 1
            if i < len(t) and t[i][1] == "A" and not (i + 1 < len(t) and t[i + 1][1] == "B"): k = "ABC"; i += 1
        out.append((va, k))
    return out
def align(A, B, cost, ga, gb):
    n, m = len(A), len(B); D = [[0] * (m + 1) for _ in range(n + 1)]; W = [[0] * (m + 1) for _ in range(n + 1)]
    for i in range(1, n + 1): D[i][0] = D[i - 1][0] + ga(A[i - 1]); W[i][0] = 1
    for j in range(1, m + 1): D[0][j] = D[0][j - 1] + gb(B[j - 1]); W[0][j] = 2
    for i in range(1, n + 1):
        for j in range(1, m + 1): D[i][j], W[i][j] = min((D[i - 1][j - 1] + cost(A[i - 1], B[j - 1]), 0), (D[i - 1][j] + ga(A[i - 1]), 1), (D[i][j - 1] + gb(B[j - 1]), 2))
    i, j = n, m; res = {}
    while i or j:
        w = W[i][j]
        if w == 0: i -= 1; j -= 1; res[i] = j
        elif w == 1: i -= 1
        else: j -= 1
    return res, D[n][m]
def table():
    g = Game(); n = (HI - LO) // 4; w = list(struct.unpack(f"<{n}I", g.rd(LO, HI - LO))); rows = []
    for a, b in split_runs(w):
        p, reads, own = parse([tok(u) for u in w[a:b]])
        if "distances" in p and OPT["mi"] in reads: reads = [q for q in reads if q not in (OPT["ft"], OPT["mi"])]      # distances.h reads both
        elif "distances" in p: p.remove("distances"); own.append("0.001")      # the file's own 0.001 (rows 365, 378)
        rows.append(dict(va=LO + 4 * a, end=LO + 4 * b, p=p, reads=reads, own=own))
    F = {s: feat(g, s) for s in g.seg}; segs = sorted(s for s in g.seg if s)
    rf = lambda r: {k for k in ("frametime", "screen", "movetime", "layout") if k in r["p"]} | ({"speeds"} if "units" in r["p"] else set()) | ({"fardistance"} if {"fardistance", "movetime"} <= set(r["p"]) else set())
    sf = lambda s: set(F[s][0]) - {"random", "highlightfade"}
    al, c = align(rows, segs, lambda r, s: 4 * len(rf(r) ^ sf(s)) + (3 if "random" in r["p"] and "random" not in F[s][0] else 0), lambda r: 3, lambda s: 1 if sf(s) <= {"frametime"} else 5)
    src = collections.defaultdict(list)
    for q in csv.DictReader(open(os.path.join(ROOT, "config", "tu_split.csv"))):
        if q["xcu_segment"].isdigit(): src[int(q["xcu_segment"])].append(q["provisional_path"])
    first = min(al); used = set()
    for i, r in enumerate(rows):
        s = segs[al[i]] if i in al else None; r["seg"] = s; used.add(s); f = F[s][0] if s is not None else []
        if i < 8 or i == 8: r["seg"] = s = None if i < 8 else 0; f = [k for k in ("random", "frametime", "speeds", "screen", "movetime", "fardistance", "layout") if k == "random" or k in rf(r)]
        r["dyn"] = f; p = r["p"]; h = []
        level = "allmaths" if "sq2" in p and "lim" in p else "moremaths" if "m2" in p else "mathconsts"
        if level == "mathconsts" and "pi" in p: r["reads"].append("krPi")
        for q in p:
            if q == "one1": h += [level]
            elif q == "one2": h.append("unitscale")
            elif q == "one3": h.append("speeds" if "speeds" in f else "#1")
            elif q == "random": h.append("randomfloat" if "random" in f else "#4.29497e+09")
            elif q == "fardistance" and q not in f: h.append("#1000")
            elif q in MATHS or q in OPT: pass
            else: h.append(q)
        if "random" in f and "randomfloat" not in h: h.insert(h.index(level) + 1, "randomconsts")
        if "highlightfade" in f: h.append("highlightfade")
        r["own"] += [q[1:] for q in h if q[0] == "#"]; h = [q for q in h if q[0] != "#"]
        r["h"] = h; r["level"] = level
    ty = lambda r: "ABC" if "speeds" in r["h"] else "AB" if "frametime" in r["h"] and "randomfloat" in r["h"] else "A"
    vec = vectors(g.rd); va, vc = align(rows, vec, lambda r, v: 0 if ty(r) == v[1] else 5, lambda r: 1 if not r["dyn"] else 9, lambda v: 3)
    for i, r in enumerate(rows):
        h, lv = r["h"], r["level"]; r["vva"] = vec[va[i]][0] if i in va else 0; note = []
        rd = next((q for q in h if q.startswith("random")), None); ps = lambda q: h.index(q) if q in h else -1
        if r["dyn"] or i in va: h.insert(h.index(lv) + 1, "worldaxes")
        if "frametime" in h and "randomfloat" in h:
            # B (not in segment 431): behind unitscale.h; segment 392 before the random numbers, segment 471 behind them
            at = rd if ps("frametime") < ps(rd) and ps("frametime") > ps(lv) else "worldaxes" if ps("unitscale") > ps(rd) > ps(lv) else "unitscale"
            h.insert(h.index(at) + 1, "matrixaxes")
        if "speeds" in h:
            # C: before frametime.h in segments 392 and 465, else directly before speeds.h
            at = rd if ps("unitscale") > ps(rd) > ps(lv) else "smallranges" if ps(lv) < ps("smallranges") < ps("frametime") and ps(rd) < ps(lv) else h[ps("speeds") - 1]
            h.insert(h.index(at) + 1, "objectaxes")
        r["h"] = h; r["note"] = note
    out = []
    for i, r in enumerate(rows):
        s = r["seg"]; order = [k for q in r["h"] for k in [{"randomfloat": "random", "randomconsts": "random"}.get(q, q)] if k in ("random", "frametime", "speeds", "screen", "movetime", "fardistance", "layout", "highlightfade")]
        if s and order != r["dyn"]: r["note"].append("initialiser order " + " ".join(r["dyn"]))
        ni = (g.seg[s][1] - g.seg[s][0] + 1 - sum({"random": 1, "frametime": 2, "speeds": 1, "screen": 11, "movetime": 1, "fardistance": 1, "layout": 26, "highlightfade": 2}[k] for k in r["dyn"])) if s else 0
        if i < 8: r["note"].append("before g_game's file: everything is static data")
        if s is None and i >= 8: r["note"].append("no start-up code")
        out.append([i, f"0x{r['va']:06X}", f"0x{r['end']:06X}", "" if s is None else s, f"0x{r['vva']:06X}" if r["vva"] else "", " ".join(r["h"]), " ".join(r["reads"]), len(r["own"]), ni, " ".join(src.get(s, [])), "; ".join(r["note"])])
    with open(TABLE, "w", newline="") as f: w_ = csv.writer(f, lineterminator="\n"); w_.writerow(COLS); w_.writerows(out)
    miss = [(s, F[s][0], g.seg[s][1] - g.seg[s][0] + 1) for s in segs if s not in used]
    print("rows", len(out), "with start-up code", sum(1 for q in out if q[3] != ""), "| alignment cost: segments", c, "vectors", vc, "| profiles", len({q[5] for q in out}), "->", os.path.relpath(TABLE, ROOT))
    print("segments without a const run (only the frame time, or own objects):", miss)
    print("rows whose initialiser order differs from the header order:", [(q[0], q[3], q[5], q[10]) for q in out if "initialiser order" in q[10]])
def load():
    """the profile table; the file of a row comes from link_order.csv where it exists (q15x: the table's own column is older than the splits and moves)"""
    T = list(csv.DictReader(open(TABLE))); p = os.path.join(ROOT, "config", "xcu", "link_order.csv")
    new = {q["row"]: q["src"] for q in csv.DictReader(open(p)) if q["row"] and os.path.exists(os.path.join(ROOT, q["src"]))} if os.path.exists(p) else {}
    taken = set(new.values())       # a row without a file of its own must not answer for a file that has another row
    for r in T: r["src"] = new.get(r["row"]) or " ".join(s for s in r["src"].split() if s not in taken)
    return T
def includes(r): return "".join(f'#include "core/consts/{h}.h"\n' for h in r["headers"].split())
NATIVE = "struct Dyn { float v; Dyn(); ~Dyn(); }; Dyn::Dyn() { v = 1.5f; } Dyn::~Dyn() { v = 0; }\nextern \"C\" int __cdecl atexit(void (__cdecl *)(void)) { return 0; }\nextern \"C\" int _fltused = 1;\n"
FIRST = "struct Dyn { float v; Dyn(); ~Dyn(); }; Dyn g_first; extern \"C\" __declspec(dllexport) int Entry0(int a) { return a + 1; }\n"
CL = "/nologo /c /O2 /Ob1 /G6 /GF /Gy /arch:SSE".split()
def build(d, mods):
    """mods [(name, text)] behind an object with an opaque constructor -> (read function, sections, start-up functions)"""
    os.makedirs(d, exist_ok=True); objs = []
    def put(n, t):
        p = os.path.join(d, n + ".cpp")
        if not os.path.exists(p) or open(p).read() != t: open(p, "w").write(t)
        return p
    def cc(paths, fl):
        r = xdk.run("cl", CL + fl + ["/I" + os.path.join(ROOT, "include"), *paths, "/Fo" + d + "\\"], capture_output=True, text=True)
        o = [q[:-4] + ".obj" for q in paths]
        if r.returncode: raise SystemExit(r.stdout[-2000:])
        return o
    ps = [put("first", FIRST)] + [put(n, t) for n, t in mods]
    for k in range(0, len(ps), 40): objs += cc(ps[k:k + 40], ["/GL"])
    objs += cc([put("native", NATIVE)], []); rsp = os.path.join(d, "link.rsp"); open(rsp, "w").write("\n".join(f'"{o}"' for o in objs))
    dll, mp = os.path.join(d, "t.dll"), os.path.join(d, "t.map")
    if os.path.exists(dll): os.remove(dll)
    r = xdk.run("link", ["/nologo", "/DLL", "/NOENTRY", "/NODEFAULTLIB", "/OPT:REF", "/LTCG", "/MAP:" + mp, "/OUT:" + dll, "@" + rsp], capture_output=True, text=True)
    if not os.path.exists(dll): raise SystemExit(r.stdout[-2000:])
    return image(dll, mp)
def image(dll, mp):
    """a linked DLL -> (read function, sections, start-up functions)"""
    b = open(dll, "rb").read(); o =struct.unpack_from("<I", b, 0x3C)[0]; opt = struct.unpack_from("<H", b, o + 20)[0]; base = struct.unpack_from("<I", b, o + 52)[0]; secs = {}
    for i in range(struct.unpack_from("<H", b, o + 6)[0]):
        q = o + 24 + opt + 40 * i; vs, a, rs, ro = struct.unpack_from("<IIII", b, q + 8); secs[b[q:q + 8].rstrip(b"\0").decode()] = (base + a, max(vs, rs), b[ro:ro + rs])
    def rd(va, n):
        for a, vs, c in secs.values():
            if a <= va < a + vs: q = c[va - a:va - a + n]; return q + bytes(n - len(q))
        return bytes(n)
    xc = []
    for m in re.finditer(r"^\s*(\d{4}):([0-9a-f]{8}) ([0-9a-f]{8})H \.CRT\$XCU", open(mp, errors="replace").read(), re.M):
        a = list(secs.values())[int(m.group(1)) - 1][0] + int(m.group(2), 16); n = int(m.group(3), 16); xc += [v for v in struct.unpack(f"<{n // 4}I", rd(a, n)) if v]
    return rd, secs, xc
CNT = {"randomfloat": 1, "randomconsts": 1, "frametime": 2, "speeds": 1, "screen": 11, "movetime": 1, "fardistance": 1, "layout": 26, "highlightfade": 2}      # derived constants
BARRIER = "// the first start-up function LTCG cannot run at link time, as g_game's in the game: derived constants behind it stay dynamic\n" \
          "struct SBarrier { int v; SBarrier(); ~SBarrier(); };\nSBarrier::SBarrier() { v = 1; }\nSBarrier::~SBarrier() { v = 0; }\nSBarrier g_barrier;\n"
def file(f):
    """one source file with its headers in front, in the harness and against the XBE"""
    f = f.replace("\\", "/"); r = next((r for r in load() if f in r["src"].split()), None)
    if r is None: print(f"{f}: no row in config/xcu/header_profiles.csv"); return 1
    import glob, shutil
    g = Game(); d = "build/hdrconsts/" + f[4:-4].replace("/", "__"); b = os.path.basename(f); os.makedirs(os.path.join(ROOT, d, "plain"), exist_ok=True); os.chdir(ROOT); n = []
    os.makedirs("build/hdrconsts/core", exist_ok=True)          # q18x: the scratch copy must find the tables' .inc files
    for q in glob.glob(os.path.dirname(f) + "/*.inc"): shutil.copy(q, d); shutil.copy(q, d + "/plain")
    for q in glob.glob("src/core/*.inc"): shutil.copy(q, "build/hdrconsts/core")
    dr = sorted(q.replace("\\", "/") for q in glob.glob("harness/" + f[4:-4] + ".*.cpp")); text = open(f, encoding="utf-8", errors="replace").read(); open(d + "/barrier.cpp", "w").write(BARRIER)
    # q6x: a source that has its include lines itself is taken as it is (its own constants may stand between them)
    own = '#include "core/consts/allmaths.h"' in text or '#include "core/consts/mathconsts.h"' in text or '#include "core/consts/moremaths.h"' in text
    for sub, head in (("/", ""),) if own else (("/plain/", ""), ("/", includes(r) + '#include "core/consts/oldnames.h"\n#line 1\n')):
        open(d + sub + b, "w", encoding="utf-8").write(head + text)
        q = subprocess.run([sys.executable, "tools/harness.py", d + "/barrier.cpp", d + sub + b, *dr, "--flags", "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL /DB3_HEADER_CONSTS", "--no-conv"], capture_output=True, text=True, timeout=230)
        o = q.stdout + q.stderr; n.append(len(re.findall(r"\bMATCH\b", o))); e = re.search(r".*\berror\b.*", o)
        if e: print("  ", e.group(0)[:200])
    h = "build/harness/" + d.replace("/", "__") + "__barrier/case"; rd, secs, xc = image(h + ".dll", h + ".map"); M = inits(rd, xc); B = []
    if r["segment"]: s0, s1 = g.seg[int(r["segment"])]; B = inits(g.rd, g.tab[s0:s1 + 1])
    lo, hi = min(a for a, _, _ in secs.values()), max(a + n for a, n, _ in secs.values())          # q18x: calls and pushed objects compared without their addresses
    bare = lambda Q, a, b: [([re.sub(r"\b0x[0-9a-f]+\b", lambda m: "ADDR" if a <= int(m.group(0), 16) < b else m.group(0), x) for x in t], st) for t, st in Q]
    B, M = bare(B, 0x11000, 0x770000), bare(M, lo, hi)
    M = M[next((i for i, (t, _) in enumerate(M) if B and key(t) == key(B[0][0])), len(M)):]; k = 0
    while k < min(len(M), len(B)) and key(M[k][0]) == key(B[k][0]): k += 1
    od = lambda Q: sorted(range(k), key=lambda i: (Q[i][1] or [0])[0])
    print(f"{f}: row {r['row']}, segment {r['segment'] or '-'} | harness MATCH {n[0]} -> {n[-1]}"); print(f"  start-up functions: first {k} of the game's {len(B)} equal, their .bss order {'the same' if od(M) == od(B) else 'DIFFERENT'}")
    if k < len(B): print("    next: game", B[k][0][:150]); print("          ours", M[k][0][:150] if k < len(M) else "-")
    ro = secs[".rdata"][2]; w = list(struct.unpack(f"<{len(ro) // 4}I", ro[:len(ro) // 4 * 4])); x0, x1 = int(r["const_va"], 16), int(r["const_end"], 16); xw = list(struct.unpack(f"<{(x1 - x0) // 4}I", g.rd(x0, x1 - x0))); best = (0, [])
    for a, e in split_runs(w):
        q = w[a:e]; j = 0
        while j < len(q) and j < len(xw) and q[j] == xw[j]: j += 1
        best = max(best, (j, [tok(v) for v in q[j:j + 12]]))
    print(f"  const run {r['const_va']}: first {best[0]} of the game's {len(xw)} dwords equal")
    if best[0] < len(xw):
        print("    next: game", " ".join(tok(v) for v in xw[best[0]:best[0] + 12])); print("          ours", " ".join(best[1])); gaps(g.rd, x0, xw, rd, secs, w)
    return int(n[-1] < n[0])
def target(rd, v):
    """what an address stands for, comparable between two images: the text it points to, else the first 16 bytes; None for code and zero data"""
    b = rd(v, 256); m = re.match(rb"(?:[\x20-\x7e\t\r\n]\0)*\0\0", b); q = re.match(rb"[\x20-\x7e\t\r\n]*\0", b)
    return "L" + m.group(0)[:-2:2].decode() if m and (len(m.group(0)) > 2 or b[:4] == bytes(4)) else "T" + q.group(0)[:-1].decode() if q and len(q.group(0)) > 1 else None
def gaps(grd, x0, xw, rd, secs, w):
    """(q18x) the const run past the first difference: equal dwords in order, addresses compared by the text they point to, zero dwords that only align"""
    import difflib
    lo, hi = min(a for a, _, _ in secs.values()), max(a + n for a, n, _ in secs.values())
    def norm(v, r, a, b):
        if not a <= v < b: return v
        return target(r, v) or "address"
    have = set(w); A = [v if v in have else norm(v, grd, 0x11000, 0x770000) for v in xw]; best = (-1, [])     # bytes of a table can look like an address (row 496)
    for s, e in split_runs(w):         # the run with most of the game's dwords: another source of the harness can have a longer equal beginning (row 359)
        q = [norm(v, rd, lo, hi) for v in w[s:min(e, s + len(xw) + 40)]]; best = max(best, (sum(b.size for b in difflib.SequenceMatcher(None, A, q, autojunk=False).get_matching_blocks()), [norm(v, rd, lo, hi) for v in w[s:s + len(xw) + 40]]), key=lambda t: t[0])
    q = best[1]; m = difflib.SequenceMatcher(None, A, q, autojunk=False).get_matching_blocks(); out = []; more = []; p = o = pad = 0; last = max((b.a + b.size for b in m if b.size), default=0)
    for b in m:
        if not b.size: break
        ga, gb = A[p:b.a], q[o:b.b]
        if ga == [0] and not gb or gb == [0] and not ga: pad += 1
        else:
            if ga: out.append(f"{x0 + 4 * p:06X}+{b.a - p}")
            if gb: more.append(f"{x0 + 4 * b.a:06X}+{b.b - o}")
        p, o = b.a + b.size, b.b + b.size
    if last < len(A): out.append(f"{x0 + 4 * last:06X}+{len(A) - last}")
    print(f"  in order, with gaps: {sum(b.size for b in m)} of {len(xw)} dwords (texts compared); alignment zeros: {pad}; not there: {' '.join(out)[:300] or '-'}; ours only: {' '.join(more)[:200] or '-'}")
def subseq(a, b):
    it = iter(b); return all(any(x == y for y in it) for x in a)
def check(want, d):
    g = Game(); T = [r for r in load() if r["segment"] != "0" and (not want or r["segment"].isdigit() and int(r["segment"]) in want)]
    T = [r for r in T if int(r["row"]) >= 9]
    mods = [(f"r{int(r['row']):03}", includes(r) + "".join(f"float Use{r['row']}_{n}() {{ return {a}; }}\n" for n, a in enumerate(r["own_reads"].split()))) for r in T]
    rd, secs, xc = build(d, mods); ours = xc[1:]; c = collections.Counter(); bad = []; k = 0
    a0, _, ro = secs[".rdata"]; w = list(struct.unpack(f"<{len(ro) // 4}I", ro[:len(ro) // 4 * 4])); runs = split_runs(w, [r["headers"].split()[0] for r in T])
    vo = vectors(rd, secs[".data"][0], secs[".data"][0] + secs[".data"][1]); vg = {f"0x{a:06X}": k for a, k in vectors(g.rd)}
    vt = ["ABC" if "objectaxes" in r["headers"] else "AB" if "matrixaxes" in r["headers"] else "A" for r in T if "worldaxes" in r["headers"]]
    fl_ = lambda q: "".join({"A": "A", "AB": "AB", "ABC": "ABA"}[k] for k in q); c["groups of constant vectors"] = len(vt); vsame = fl_(vt) == fl_(k for _, k in vo)
    c["  same kind of group at the row's data_va in the game"] = sum(vg.get(r["data_va"]) == a for r, a in zip([r for r in T if "worldaxes" in r["headers"]], vt))
    if len(runs) != len(T): print("const runs in our image:", len(runs), "modules:", len(T))
    for r, (a, b) in zip(T, runs):
        n = sum(CNT.get(h, 0) for h in r["headers"].split()); mine = inits(rd, ours[k:k + n]); k += n; c["files"] += 1; why = []
        if r["segment"]:
            s0, s1 = g.seg[int(r["segment"])]; B = inits(g.rd, g.tab[s0:s1 + 1]); it = 0; hit = []
            for t, st in mine:         # the header's bodies in the game's segment, in order, own objects skipped
                while it < len(B) and key(B[it][0]) != key(t): it += 1
                if it == len(B): break
                hit.append(B[it]); it += 1
            c["initialisers"] += n; c["initialiser code same, same order"] += len(hit); same = len(hit) == n
            if not same: why.append(f"initialiser {len(hit)}")
            else:
                oa, ob = sorted(range(n), key=lambda i: mine[i][1][0]), sorted(range(n), key=lambda i: hit[i][1][0]); c["files with the .bss order of the header constants"] += oa == ob
                if oa != ob: why.append(".bss order")
                if len(B) == n:
                    la, lb = min(q[1][0] for q in mine), min(q[1][0] for q in hit); z = all(x[1][0] - la == y[1][0] - lb and x[0] == y[0] for x, y in zip(mine, hit))
                    c["files without own initialisers"] += 1; c["  of them with every .bss offset the same"] += z
                    if not z and oa == ob: c["  (own objects without start-up code between the constants)"] += 1
        x0, x1 = int(r["const_va"], 16), int(r["const_end"], 16); xw = list(struct.unpack(f"<{(x1 - x0) // 4}I", g.rd(x0, x1 - x0))); m = w[a:b]
        if r is T[-1]:                 # behind the last run stands the literal pool
            while m and not subseq(m, xw): m.pop()
        own = int(r["own_consts"]); ok = subseq(m, xw) and len(xw) - len(m) == own; c["const runs: header constants in the game's order, rest = own"] += ok
        if not own: c["const runs without own constants"] += 1; c["  of them the same dwords"] += m == xw
        c["dwords of the const block from headers"] += len(m)
        if not ok: why.append(f"const run ours {len(m)} game {len(xw)} own {own}")
        if why: bad.append((r["row"], r["segment"], why))
    print("  modules %d, start-up functions %d; our .data holds the expected vector groups in module order: %s" % (len(T), len(ours), vsame))
    for q, v in c.items(): print(f"  {v:7} {q}")
    print("  differ:", bad[:25], len(bad))
    return bool(bad)
def main():
    a = sys.argv[1:]
    if a[:1] == ["table"]: table()
    elif a[:1] == ["check"]:
        d = a[a.index("--dir") + 1] if "--dir" in a else os.path.join(ROOT, "build", "hdrconsts"); raise SystemExit(check([int(q) for q in a[1:] if q.isdigit()], os.path.abspath(d)))
    elif a[:1] == ["file"] and a[1:]: raise SystemExit(max(file(f) for f in a[1:]))
    elif a[:1] == ["include"]:
        p = a[1].replace("\\", "/")
        for r in load():
            if p in r["src"].split(): print(f"// row {r['row']}, segment {r['segment']}, const run {r['const_va']}" + (f", reads {r['own_reads']}" if r["own_reads"] else "")); print(includes(r), end="")
    else: raise SystemExit(__doc__)
if __name__ == "__main__": main()
