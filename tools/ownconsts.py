"""(q6x) What a source file of the game defines after its header constants: its own file-level constants, its own start-up
functions, the objects they fill and its own .data, each with the functions that read it. Recipe: docs/research/header-constants.md "q6x".

usage: python tools/ownconsts.py src/frontend/widgets/X.cpp | <row> [--all] [--src]
         const run: every constant that is not a header's (c0, c1 ..) with the header constant in front of it; header constants
         only where a function reads that very address. Start-up functions: number, $S number, address filled, body, readers.
         .bss order: the interval the hash of each own name must fall into. --all: header constants too;
         --src: lines of our source, headers and drivers that name one of the addresses
tools/ownwrite.py writes the constants into the source and chooses names that give the game's .bss order (fit() below).
"""
import bisect, collections, csv, glob, itertools, os, re, struct, sys
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)
import hdrconsts as H
import capstone
from predict import bucket
V4 = {"worldaxes": 4, "matrixaxes": 4, "objectaxes": 3}
SAME = {"allmaths": "mathconsts", "moremaths": "mathconsts", "randomfloat": "randomconsts"}      # headers that only add functions
OPTIONAL = {"krMetresToFeet", "krMetresToMiles", "krPi", "krRandomRange"}
MATHS_ = {"krSqrtTwo", "krTwo", "krVectorEpsilon", "krMatrixEpsilon", "krAngleEpsilon", "krNearlyOne", "krTenth"}

def text(h): return open(os.path.join(H.HDIR, SAME.get(h, h) + ".h")).read()
def header(h):
    """[(name, literal?, value or None, optional)] of a header, in order"""
    out = []
    for m in re.finditer(r"^const float (\w+)\s*=\s*(.+?);(.*)$", text(h), re.M):
        n, e, c = m.groups(); v = None
        if not re.search(r"[a-z]{2}", e): v = eval(re.sub(r"(?<=[\d.])f", "", e))
        out.append((n, v is not None, v, "optional" in c or n in OPTIONAL or h == "randomconsts" or h == "mathconsts" and n in ("krSqrtTwo", "krTwo", "krVectorEpsilon", "krMatrixEpsilon", "krAngleEpsilon", "krNearlyOne", "krTenth")))
    return out

def functions():
    """function starts: address -> name, from symbols.csv and the annotations in src/"""
    d = {}
    for q in csv.reader(open(os.path.join(ROOT, "config", "symbols.csv"), encoding="utf-8")):
        if len(q) > 2 and q[2] == "func": d[int(q[0], 16)] = q[1]
    for f in glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True):
        for m in re.finditer(r"// FUNCTION: 0x([0-9a-fA-F]+) (\S+)", open(f, encoding="utf-8", errors="replace").read()):
            n = m.group(2)
            if n[0] == "(" and int(m.group(1), 16) in d: continue
            q = re.match(r"\?\??(\w+)@(\w+)?", n); d[int(m.group(1), 16)] = f"{q.group(2)}::{q.group(1)}" if q and q.group(2) else q.group(1) if q else n
    return d

class File:
    def __init__(self, what, hidden=None):
        self.g = g = H.Game(); T = H.load(); self.hidden = hidden or {}
        i = next((i for i, r in enumerate(T) if r["row"] == what), None)
        if i is None: i = next(i for i, r in enumerate(T) if what.replace("\\", "/") in r["src"].split())
        self.r = r = T[i]; self.next = next((int(q["data_va"], 16) for q in T[i + 1:] if q["data_va"]), 0); a, b = int(r["const_va"], 16), int(r["const_end"], 16); self.a = a; self.b = b
        self.w = struct.unpack(f"<{(b - a) // 4}I", g.rd(a, b - a)); hs = [q for h in r["headers"].split() for q in header(h)]
        lit = [q for q in hs if q[1]]; f32 = lambda v: struct.unpack("<I", struct.pack("<f", v))[0]
        # best alignment of the header literals with the run; optional ones count little unless header_profiles.csv lists them
        reads_ = set(r["own_reads"].split()); lit = [q for q in lit if not ((q[3] and q[0] not in OPTIONAL and q[0] not in MATHS_) and q[0] not in reads_)]
        n, m = len(self.w), len(lit); S = [[0] * (m + 1) for _ in range(n + 1)]; opt = set(r["own_reads"].split())
        sc = lambda q: 1.0 if not q[3] or q[0] in opt else 0.9
        for i in range(n - 1, -1, -1):
            for j in range(m - 1, -1, -1):
                S[i][j] = max(S[i + 1][j], S[i][j + 1], (S[i + 1][j + 1] + sc(lit[j]) if abs(self.w[i] - f32(lit[j][2])) < 3 else -1))
        self.cn = {}; self.own = []; i = j = 0; prev = None
        while i < n:
            if j < m and abs(self.w[i] - f32(lit[j][2])) < 3 and abs(S[i][j] - S[i + 1][j + 1] - sc(lit[j])) < 1e-9: self.cn[a + 4 * i] = prev = lit[j][0]; i += 1; j += 1
            elif j < m and abs(S[i][j] - S[i][j + 1]) < 1e-9: j += 1
            else: self.own.append((a + 4 * i, prev)); self.cn[a + 4 * i] = None; i += 1
        self.inits = []
        if r["segment"] and r["segment"] != "0":
            s0, s1 = g.seg[int(r["segment"])]
            for va in g.tab[s0:s1 + 1]:
                t, st = H.body(g.rd, va, {}); self.inits.append([va, t, st, None])
            self.name_inits(hs)
    def name_inits(self, hs):
        """which start-up functions are the headers': by value, in order"""
        env = {q[0]: q[2] for q in hs if q[1]}
        for h in self.r["headers"].split():
            for m in re.finditer(r"^const (?:int|unsigned(?: int)?)\s+(\w+)\s*=\s*(\w+?)[uU]?;", text(h), re.M): env[m.group(1)] = float(int(m.group(2), 0))
            for m in re.finditer(r"^const float (\w+)\s*=\s*(.+?);", text(h), re.M):
                if m.group(1) not in env: env[m.group(1)] = eval(re.sub(r"(?<=[\d.])f\b", "", m.group(2).replace("(float)", "")), {}, env)
        val = {}
        for q in self.inits: q.append(self.value(q[0], val)); val.update({s: v for s, v in q[4]})
        i = 0
        for n in [q[0] for q in hs if not q[1]]:
            while i < len(self.inits):
                v = self.inits[i][4]; i += 1
                if len(v) == 1 and v[0][1] is not None and abs(v[0][1] - env[n]) <= abs(env[n]) * 1e-5: self.inits[i - 1][3] = n; break
            else: break
    def value(self, va, val):
        """[(address stored, value)] of a start-up function: a small interpreter of its SSE and mov code"""
        reg = {}; out = []; f = lambda a: val.get(a, H.fl(struct.unpack("<I", self.g.rd(a, 4))[0]))
        for q in H.md.disasm(self.g.rd(va, 0x400), va):
            o = q.operands; m = q.mnemonic
            def src(p):
                if p.type == capstone.x86.X86_OP_REG: return reg.get(q.reg_name(p.reg))
                if p.type == capstone.x86.X86_OP_IMM: return ("i", p.imm & 0xFFFFFFFF)
                if not p.mem.base and not p.mem.index: return f(p.mem.disp & 0xFFFFFFFF)
                return None
            if m in ("ret", "jmp"): break
            if m in ("movss", "movaps", "mov", "movups"):
                v = src(o[1])
                if o[0].type == capstone.x86.X86_OP_REG: reg[q.reg_name(o[0].reg)] = v
                elif not o[0].mem.base and not o[0].mem.index: out.append((o[0].mem.disp & 0xFFFFFFFF, v if not isinstance(v, tuple) else H.fl(v[1])))
            elif m in ("addss", "subss", "mulss", "divss"):
                n = q.reg_name(o[0].reg); x, y = reg.get(n), src(o[1])
                try: reg[n] = {"a": x + y, "s": x - y, "m": x * y, "d": x / y if y else None}[m[0]]
                except TypeError: reg[n] = None
            elif m in ("xorps", "xor"): reg[q.reg_name(o[0].reg)] = 0.0 if m == "xorps" else ("i", 0)
            elif len(o) and o[0].type == capstone.x86.X86_OP_REG: reg[q.reg_name(o[0].reg)] = None
        return out
    def refs(self, targets):
        """address -> Counter of the functions with that dword in their code"""
        g = self.g; lo, hi = 0x11000, 0x2CC200; d = g.rd(lo, hi - lo); fn = functions(); st = sorted(fn); R = collections.defaultdict(collections.Counter)
        T = set(targets); ini = sorted(g.tab)
        for m in re.finditer(b"(?s)(?=(..[" + b"".join(b"\\x%02x" % c for c in sorted({t >> 16 & 255 for t in T})) + b"]\0))", d):
            u = struct.unpack("<I", m.group(1))[0]
            if u in T:
                p = lo + m.start(); k = bisect.bisect_right(ini, p) - 1
                if k >= 0 and p - ini[k] < 0x60 and ini[k] > 0x250000: R[u]["init"] += 1; continue
                k = bisect.bisect_right(st, p) - 1; R[u][f"{fn[st[k]]}@{st[k]:X}"] += 1
        return R
    def numbers(self):
        """$S number of every start-up function: two per derived constant, two per constant vector in front of it, `hidden` ones"""
        n = k = 0; out = {}; seq = []; I = self.inits
        for h in self.r["headers"].split():
            if h in V4: seq.append(("v", V4[h]))
            seq += [("d", q[0]) for q in header(h) if not q[1]]
        def step():
            nonlocal n, k
            n += 2 + self.hidden.get(k, 0) + any("push" in t for t in I[k][1]); out[k] = n; k += 1
        for kind, x in seq:
            if kind == "v": n += 2 * x; continue
            while k < len(I) and I[k][3] != x: step()
            if k < len(I): step()
        while k < len(I): step()
        return out
    def intervals(self):
        """bucket interval of each own name from the .bss order: eff = min(bucket(name), bucket($S<n>)), not rising"""
        # q8x: a vector of which only a part is computed lies in .data or with the zero vectors (below 0x4A4390), not in this order
        num = self.numbers(); I = self.inits; ks = [k for k, q in enumerate(I) if q[2] and min(q[2]) >= 0x4A4390]; O = sorted(ks, key=lambda k: min(I[k][2])); S = {k: bucket(f"$S{num[k]}") for k in ks}
        ef = {k: min(bucket(I[k][3]), S[k]) for k in ks if I[k][3]}; ef.update(getattr(self, "fix", {})); lo = {}; hi = {}; h = 1023; l = 0
        for k in O: h = min(h, ef.get(k, S[k])); hi[k] = h
        for k in reversed(O): l = max(l, ef.get(k, 0)); lo[k] = l
        return O, S, lo, hi, num, ef

def show(F, al, src):
    r = F.r; g = F.g; print(f"row {r['row']} segment {r['segment']} {r['src']} | own constants {r['own_consts']}, own start-up functions {r['own_inits']}, reads {r['own_reads']}\n  headers {r['headers']}")
    own = [a for a, _ in F.own]; T = set(F.cn); bss = {}; d0 = int(r["data_va"], 16) if r["data_va"] else 0
    for k, q in enumerate(F.inits):
        for i, s in enumerate(q[2]): T.add(s); bss[s] = (q[3] or f"i{k}") + (f"[{i}]" if len(q[2]) > 1 else "")
    data = []
    if d0:
        d0 += 16 * sum({"worldaxes": 3, "matrixaxes": 4, "objectaxes": 3}.get(h, 0) for h in r["headers"].split()); data = list(range(d0, max(d0, min(F.next, d0 + 0x400)), 4))
    R = F.refs(T | set(data)); rd = lambda a: ", ".join([f"{n}{'*%d' % c if c > 1 else ''}" for n, c in R[a].items() if n != "init"] + (["init"] if "init" in R[a] else []))
    oi = {a: f"c{i}" for i, a in enumerate(own)}; w = lambda a: H.tok(struct.unpack("<I", g.rd(a, 4))[0])
    nm = lambda a: F.cn.get(a) or oi.get(a) or bss.get(a) or (f"{w(a)}@{a:X}" if a in data else w(a))
    print("CONST RUN")
    for i, a in enumerate(range(F.a, F.b, 4)):
        n = F.cn[a]; x = rd(a)
        if n is None: print(f"  c{own.index(a):<3} {a:06X} {H.tok(F.w[i]):>10}   {x or '-'}" + (f"   (behind {F.cn.get(a - 4)})" if F.cn.get(a - 4) else ""))
        elif al or x and x != "init": print(f"       {a:06X} {H.tok(F.w[i]):>10} {n}: {x}")
    if data:
        print("OWN DATA (behind the header vectors)")
        for a in data:
            if w(a) != "0" or rd(a): print(f"       {a:06X} {w(a):>10} {rd(a)}")
    if not F.inits: return
    O, S, lo, hi, num, ef = F.intervals(); print("START-UP FUNCTIONS")
    for k, q in enumerate(F.inits):
        x = [f"{bss[s]}={'?' if v is None else '%g' % v}: {rd(s) or '-'}" for s, v in q[4]]
        if q[3] and not al and all(z.endswith(": init") or z.endswith("-") for z in x): continue
        t = []
        for i in H.md.disasm(g.rd(q[0], 0x400), q[0]):
            z = f"{i.mnemonic} {i.op_str}".replace("dword ptr ", "").replace("xmm", "x")
            for o in i.operands:
                v = (o.mem.disp if o.type == capstone.x86.X86_OP_MEM else o.imm if o.type == capstone.x86.X86_OP_IMM and o.imm > 0x10000 else 0) & 0xFFFFFFFF
                if v > 0x10000: z = z.replace(hex(v), nm(v))
            t.append(z)
            if i.mnemonic in ("ret", "jmp"): break
        print(f"  i{k:<3}{q[3] or 'OWN'} $S{num[k]} -> {q[2][0] if q[2] else 0:06X} " + ("" if q[3] else "; ".join(t[:-1])) + " | " + " | ".join(x))
    print("BSS ORDER (own objects, interval of bucket(name); !! = the model's $S number cannot be right: hidden objects in front)")
    for k in O:
        if F.inits[k][3] is None: print(f"  i{k:<3} {min(F.inits[k][2]):06X} size {4 * len(F.inits[k][2]):<3} $S{num[k]}={S[k]:<5} {lo[k]}..{hi[k] if hi[k] < S[k] else 1023}" + ("" if S[k] >= lo[k] else "  !!"))
    shifts(F, lo, num)
    if src: sources(F, bss, oi, nm)

def shifts(F, lo, num):
    """where hidden objects must stand: compiler numbers in front of each own start-up function, never fewer than before"""
    ks = [k for k, q in enumerate(F.inits) if k in lo]; st = {0: (0, [])}; al = {}
    for k in ks:
        need = lo[k] if F.inits[k][3] is None else None; ok = [d for d in range(0, 41, 2) if need is None or bucket(f"$S{num[k] + d}") >= need]; new = {}; al[k] = ok
        if F.inits[k][3] and not any(F.inits[j][3] is None for j in ks if j < k): ok = [0]
        for d in ok:
            c = min(((v[0] + (e != d), v[1] + ([(k, d - e)] if d != e else [])) for e, v in st.items() if e <= d), default=None)
            if c: new[d] = c
        if not new: print(f"HIDDEN no solution at i{k}"); return
        st = new
    v = sorted(st.items(), key=lambda q: (q[1][0], q[0]))[:3]; print("HIDDEN OBJECTS needed (compiler numbers in front of a function; three simplest): " + "  or  ".join(" ".join(f"i{k}+{d}" for k, d in q[1][1]) or "none" for q in v))
    own = [k for k in ks if F.inits[k][3] is None]; print("  possible totals: " + " ".join(f"i{k}:{'/'.join(str(d) for d in al[k] if d <= 16)}" for k in own))

def sources(F, bss, oi, nm):
    ad = {a: nm(a) for a in list(F.cn) + list(bss)}; pat = re.compile(r"(?:0x00|_|0x)([0-9A-Fa-f]{6})(?![0-9A-Fa-f])"); print("OUR SOURCE"); seen = collections.Counter()
    for p in ["include/**/*.h", "src/**/*.cpp", "harness/" + F.r["src"].split()[0][4:-4] + ".*"]:
        for f in glob.glob(os.path.join(ROOT, p), recursive=True):
            for n, l in enumerate(open(f, encoding="utf-8", errors="replace"), 1):
                for a in {int(m.group(1), 16) for m in pat.finditer(l)} & set(ad):
                    seen[(f, a)] += 1
                    if seen[(f, a)] < 3: print(f"  {ad[a]:24} {os.path.relpath(f, ROOT)}:{n}: {l.strip()[:100]}")

VOCAB = dict(l.split(":") for l in """x:X,PosX,PositionX,Left,LeftX,LeftEdge,StartX,OriginX,AnchorX,BaseX,HomeX,ColumnX,EdgeX,OffsetX,InsetX,MarginX,IndentX
y:Y,PosY,PositionY,Top,TopY,TopEdge,StartY,OriginY,AnchorY,BaseY,LineY,RowY,EdgeY,OffsetY,InsetY,MarginY,LevelY
r:Right,RightX,RightEdge,EndX,LimitX,MaxX,RightSide,RightMargin,FarX,LastX
b:Bottom,BottomY,BottomEdge,EndY,LimitY,MaxY,LowerEdge,BottomMargin,LastY
cx:CentreX,MiddleX,MidX,AxisX,PivotX,X,PosX,PositionX,AnchorX,Centre,Middle,CentreLineX,CentrePosX
cy:CentreY,MiddleY,MidY,AxisY,PivotY,Y,PosY,PositionY,AnchorY,LineY,RowY,CentreLineY,CentrePosY,CentreRowY
w:Width,SizeX,Span,SpanX,Extent,ExtentX,FullWidth,TotalWidth,BoxWidth,Breadth,PixelWidth,WidthInPixels
h:Height,SizeY,SpanY,ExtentY,FullHeight,TotalHeight,BoxHeight,PixelHeight,HeightInPixels,Rise
gap:Gap,Spacing,Margin,Padding,Space,Separation,Clearance,Distance,Border,Inset,Indent,Offset,Pitch,Step,Overhang
time:Time,Duration,Length,Seconds,Period,Interval,Window,Span,TimeInSeconds,TotalTime,PlayTime
scale:Scale,Size,Factor,Ratio,Zoom,Share,Fraction,Proportion,Multiplier,Portion,ScaleFactor
font:FontSize,FontHeight,TextSize,TextHeight,TextScale,FontScale,CharHeight,LetterHeight,CharSize,Height,Size,LineHeight,GlyphHeight
alpha:Alpha,Opacity,Fade,Shade,Strength,Brightness,Dim,Level,Intensity
inv:Inv,OneOver,Reciprocal,Inverse,OnePer""".split("\n"))
def expand(s):
    s = re.sub(r"@(\w+)", lambda m: VOCAB[m.group(1)] if m.group(1) in VOCAB else m.group(0), s); p = re.split(r"\{([^}]*)\}", s); return ["".join(q) for q in itertools.product(*[x.split(",") if i % 2 else [x] for i, x in enumerate(p)])]
TAIL = "InPixels Pixels OnScreen Value Default A B C".split()
def fit(F, cand, pre):
    """{k: name} that gives the game's .bss order, or None; cand {k: [names, best first]}, pre: words that may stand behind kr"""
    O, S, lo, hi, num, ef = F.intervals(); cat = lambda n, p: re.sub(r"^kr?(?=[A-Z])", lambda m: m.group(0) + p, n)
    # along the .bss order: keep, for every reachable (last eff, its k), the cheapest choice
    st = {(1024, -1): (0, [])}
    for k in O:
        c = [(ef[k], 0, F.inits[k][3])] if k in ef else [(min(bucket(n), S[k]), len(n) + i * 0.02, n) for i, n in enumerate(cand.get(k, []))]
        if k in cand and k not in ef:       # with one of the words behind kr: only where nothing shorter fits
            c += [(min(bucket(n), S[k]), 30 + len(n), n) for p in pre for n in (cat(m, p) for m in cand[k])]
            c += [(min(bucket(n), S[k]), 80 + 9 * z + len(n), n) for z, p in enumerate(TAIL) for n in (m + p for m in cand[k])]
            c += [(min(bucket(n), S[k]), 160 + 9 * z + len(n), n) for z, p in enumerate(TAIL) for y in pre for n in (cat(m, y) + p for m in cand[k])]; c = [q for q in c if q[0] >= lo[k] and not re.search(r"([A-Z][a-z]+)\1", q[2])]
            if not c: print(f"  i{k}: no candidate reaches {lo[k]} ({' '.join(f'{n}={bucket(n)}' for n in cand[k][:12])} ..; $S{num[k]}={S[k]})"); return
        if k not in ef and k not in cand: print(f"  i{k}: no candidates, interval {lo[k]}..{hi[k] if hi[k] < S[k] else 1023}"); c = [(e, 0, "?") for e in range(lo[k], min(hi[k], S[k]) + 1)]
        new = {}
        for (e0, k0), (cost, ch) in st.items():
            for e, i, n in c:
                if (e < e0 or e == e0 and k > k0) and n not in ch and ((e, k) not in new or new[(e, k)][0] > cost + i): new[(e, k)] = (cost + i, ch + [n])
        if not new: print(f"no fit at i{k}: candidates " + " ".join(f"{n}={bucket(n)}" for n in cand.get(k, [])[:40]) + f"; needed {lo[k]}..{hi[k] if hi[k] < S[k] else 1023}, $S{num[k]}={S[k]}; reached so far {sorted({e for e, _ in st})[-8:]}"); return
        st = new
    ch = min(st.values(), key=lambda v: v[0])[1]
    return {**{k: c[0] for k, c in cand.items() if k not in O or k in ef},**{k: n for k, n in zip(O, ch) if k not in ef}}

def main():
    a = [q for q in sys.argv[1:] if not q.startswith("--")]
    if not a: raise SystemExit(__doc__)
    show(File(a[0]), "--all" in sys.argv, "--src" in sys.argv)
if __name__ == "__main__": main()
