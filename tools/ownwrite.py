"""(q6x) Writes a file's own constants into its source from a spec: the header includes, the constants in the game's order, the literals
and g_..<address> names in the code replaced by them. Facts and names come from tools/ownconsts.py; docs/research/header-constants.md "q6x".

usage: python tools/ownwrite.py SPEC.txt .. [--apply]     dry run: prints the block and the replaced lines
       python tools/ownwrite.py SPEC.txt --from FILE [--apply]   take the source's text from FILE (an earlier text of it, to begin again; a spec with
                                                         only its `row` line writes the include lines and nothing else)
       python tools/ownwrite.py --cross CROSS.csv [--apply]   files of other folders: `extern float g_x;` of a constant this file owns -> new name

SPEC (one per source file; # starts a comment line):
  row 317
  hidden i44 2                    two compiler numbers taken in front of i44 by an object without a start-up function (a CVec2 or CVec4
                                  with literals: 2 each; ownconsts.py says where some are needed)
  words Menu List                 words that may stand behind kr where no given name fits the .bss order
  c3 krSelectedLabelHeight | comment : height = 40.0f ; + 40.0f       literal constant c3; behind ` : ` pieces of code (`` ; `` between them) in which
                                  the literal of that value becomes the name (every place with that text)
  i48 kr{Bar,Highlight}{@gap} krPad = i46 * 18.0f + kBarBorder.x | comment     derived constant, in the game's order. Several names or patterns:
                                  the tool takes a set that gives the game's .bss order (@gap ..: word lists, VOCAB in ownconsts.py);
                                  i46, c3 in an expression become the names. `i50 CVec2 kX = (c1, i48)` for a vector
  i16 mutable g_hudGridRight = ..   (q8x) without const: a name that other files declare `extern float g_..;`
  v408300 CVec2 kBarBorder(4.0f, 0.0f) < i48 | comment    object without a start-up function, defined in front of i48 (default: at the end)
  old g_fe_571950 krBarPadding    one more old name for a new one (names with the address in them or beside their declaration are found)
  with g_fe_5718E0 .. keep        old definitions that stay
  number krHudPanelGap ..         (q9x) the same for optional constants of the headers: numbers in the code, the name in UnplacedConstants
  extern i59 i61                  `extern const` (a template argument needs it; for readers in other files the tool does it itself)
  extern kPos kSize               (q15x) the same for objects of `v` lines
  literal c3 c5                   write these as numbers in the code again (a name can change the order of instructions)
  bucket i27 140              take this .bss place for a header constant whose name is to change
  c2 inline const UTF16 *SlashText() { return L"/"; }     a text literal between the constants: a header-style inline function keeps its place
  c4 id kAlarmSound < kSoundId | comment     (q13x) the CgsID made of c4 and c5; definitions with that value go (also those inside a function; `< name`: which one,
                                  where two have the same value), their names become the new one
  c60 move kRockIdE kRockIdA  (q13x) existing definitions of const tables, with the comment lines in front of them, move to c60's place in the block
  c57 move kKinds=g_kinds < src/core/gamedata.cpp   (q13x) copies a table from another file, const under the new name, with the old (non-const) name as a linker alias;
                                  take the old definition out with tools/dropdef.py
  before c57 #include "physics/corona.h"   (q13x) a line in front of c57 (a type it needs, where the constants stand between two headers')
  reads                           (q10x) a file without scalar constants of its own (only `row N`): also keep the optional header constants its row lists
  after <text>                    the block goes behind the last line that starts with this text (default: behind the first group of includes)
  late 30 <text>                  the constants from c30 on go in front of the first line that starts with this text (behind the functions
                                  whose text literals stand between them in the game's const run)
  top <line>  /  line <line>     a line of text in front of the literals / in front of the derived constants
"""
import collections, csv, glob, os, re, struct, sys
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)
import ownconsts as O
import hdrconsts as H
NUM = re.compile(r"(?<![\w.])(\d+\.\d*(?:e[-+]?\d+)?f?|\.\d+f?)(?![\w.])")
MARK = "// The file's own constants, in the game's order"
MARK2 = "// More of the file's own constants: the game's stand behind the text literals of the functions above"
f32 = lambda s: struct.pack("<f", float(s.rstrip("f")))
def spec(p):
    s = dict(words=[], oldref=[], c={}, i={}, v=[], old={}, keep=set(), after=None, late=None, ext=set(), mut=set(), lit=set(), fix={}, hid={}, top=[], line=[], reads=False)
    for l in open(p, encoding="utf-8"):
        l = l.rstrip()
        if not l or l[0] == "#": continue
        w, _, r = l.partition(" "); r = r.strip()
        if w == "row": s["row"] = r
        elif w == "words": s["words"] = r.split()
        elif w == "hidden": a, b = r.split(); s["hid"][int(a[1:])] = int(b)
        elif w == "old": a, b = r.split(); s["oldref"].append((a, b))
        elif w == "with": s["keep"] |= set(r.split())
        elif w in ("after",): s["after"] = r
        elif w == "reads": s["reads"] = True
        elif w == "literal": s["lit"] |= {int(q[1:]) for q in r.split()}
        elif w == "number": s["num"] = s.get("num", []) + r.split()
        elif w == "extern": s["ext"] |= {int(q[1:]) for q in r.split() if q[0] == "i"}; s["extn"] = s.get("extn", set()) | {q for q in r.split() if q[0] != "i"}     # q15x: names of `v` objects too
        elif w == "bucket": a, b = r.split(); s["fix"][int(a[1:])] = int(b)
        elif w == "late": a, b = r.split(" ", 1); s["late"] = (int(a), b)
        elif w in ("top", "line"): s[w].append(r)
        elif w == "before": a, b = r.split(" ", 1); s.setdefault("before", {}).setdefault(int(a[1:]), []).append(b)      # q13x
        elif re.fullmatch(r"c\d+", w):
            r, _, use = r.partition(" : "); n, _, c = r.partition("|"); s["c"][int(w[1:])] = (n.strip(), c.strip(), [q.strip() for q in use.split(" ; ") if q.strip()])
        elif re.fullmatch(r"i\d+", w):
            if r.startswith("mutable "): s["mut"].add(int(w[1:])); r = r[8:]      # q8x: no const, for a name that other files declare `extern float`
            r, _, c = r.partition("|"); n, _, e = r.partition("="); s["i"][int(w[1:])] = (n.strip(), e.strip(), c.strip())
        elif re.fullmatch(r"v[0-9A-Fa-f]+", w):
            r, _, c = r.partition("|"); r, _, b = r.partition("<"); s["v"].append((int(w[1:], 16), r.strip(), int(b.strip()[1:]) if b.strip() else 10 ** 6, c.strip()))
        else: raise SystemExit(f"{p}: {l}")
    return s
def lit(u):
    if u == 0x7F7FFFFF: return "3.402823466e+38f"     # q10x: FLT_MAX
    v = H.fl(u); t = repr(round(v, 9)); q = next((f"%.{k}g" % v for k in range(1, 10) if struct.unpack("<I", struct.pack("<f", float(f"%.{k}g" % v)))[0] == u))
    return repr(float(q)) + "f"
code = lambda l: l.split("//")[0]
def decl_names(text, addr):
    """identifiers of an address in a source: the hex in the name, or the address comment on a declaration"""
    h = "%06X" % addr; n = set(re.findall(rf"\b(g_\w*?{h})(?:Data)?\b", text, re.I))
    for m in re.finditer(rf"^(?:extern |static |const )*(?:float|int|CVec2|CVec4|CVec4F|SVec2Init|SVec4Init|CFeUVRect)\s+(\w[^;\n]*);[^\n]*?//([^\n]*?0x(?:00)?{h}\b[^\n]*)", text, re.M | re.I):
        L = [re.match(r"\s*(\w+)", q).group(1) for q in re.split(r",(?![^({{]*[)}}])", m.group(1)) if re.match(r"\s*[A-Za-z_]", q)]; A = [q.upper() for q in re.findall(r"0x(?:00)?([0-9A-Fa-f]{6})\b", m.group(2))]
        n.add(re.sub(r"Data$", "", L[A.index(h)] if len(L) == len(A) else L[0]))
    return {q for q in n if not re.match(r"kr?[A-Z]", q)}
literal_line = lambda c: not re.match(r"\s*(?:extern )?const (?:float|CVec)|SVec\dInit|#include|#define g_", c) and "StartValue" not in c and re.search(r"\S", c)
def lits(rows):
    """per constant: where its value stands as a number in the source, numbered #1, #2 .. for the spec; and the declarations of this file's addresses"""
    for row in rows:
        F = O.File(row); src = F.r["src"].split()[0]; own = [a for a, _ in F.own]; L = open(os.path.join(ROOT, src), encoding="utf-8").read().split("\n"); at = collections.defaultdict(list); fn = ""
        for z, l in enumerate(L):
            m = re.match(r"// FUNCTION: 0x([0-9a-fA-F]+)", l); fn = m.group(1).upper()[-5:] if m else fn; c = code(l)
            if literal_line(c):
                for m in NUM.finditer(c): v = f32(m.group(1)); at[v].append(f"      #{len(at[v]) + 1} {fn}:{z + 1} {c.strip()[:130]}")
        print(f"row {row} {src}"); done = set()
        for k, a in enumerate(own):
            v = F.g.rd(a, 4); print(f"  c{k} = {H.tok(struct.unpack('<I', v)[0])}" + (" as above" if v in done else ""))
            if v not in done: print("\n".join(at[v][:16]) or "      nowhere")
            done.add(v)
def place(s, raw, own, F, text):
    """q13x: the lines `cN id kName [< oldName]` and `cN move NAME ..` of a spec: into raw, their old definitions out of the text"""
    s["within"] = set(); q = text.split("\n"); ids = collections.defaultdict(list)
    for k, (n, c, u) in list(s["c"].items()):
        w, _, r = n.partition(" ")
        if w == "id":
            name, _, old = r.partition("<"); v = struct.unpack("<Q", F.g.rd(own[k], 8))[0]; ids[v].append((k, name.strip(), old.strip())); s["within"].add(k + 1)
            raw[k] = f"const CgsID {name.strip()} = 0x{v:016X}ui64;" + "  // " + (c + ", " if c else "") + f"0x{own[k]:08X}"; s["c"].pop(k)
        elif w == "move" and "<" in r:      # from another file: a const copy under a new name, the old name an alias of it
            r, _, f = (x.strip() for x in r.partition("<")); new, _, name = r.partition("="); name = name or new; T = open(os.path.join(ROOT, f), encoding="utf-8").read()
            m = re.search(rf"^(?:extern )?(?:const )?([\w ]+?) {name}(\[\w*\]) = \{{[^\n]*?\}};|^(?:extern )?(?:const )?([\w ]+?) {name}(\[\w*\]) = \{{.*?^\}};", T, re.S | re.M); t = m.group(1) or m.group(3)
            old_ = "3QB{0}B" if re.match(r"(extern )?const ", m.group(0)) else "3PA{0}A"
            code_ = {"int": "H", "float": "M", "unsigned char": "E", "char": "D", "unsigned short": "G", "short": "F"}.get(t, f"U{t}@@"); body = m.group(0)[m.group(0).index("[", m.group(0).index(name)):]
            raw[k] = f"extern const {t} {new}{body}" + f"   // 0x{own[k]:08X}" + (" " + c if c else "") + (f'\n#pragma comment(linker, "/alternatename:?{name}@@{old_.format(code_)}=?{new}@@3QB{code_}B")' if new != name else "")
            s["c"].pop(k); s["within"] |= set(range(k + 1, min([x for x in list(s["c"]) + list(raw) if x > k] or [len(own)])))
        elif w == "move":
            out = []; size = 0
            for name in r.split():
                a = next((i for i, l in enumerate(q) if re.match(rf"(?:static |extern )*const [\w \*]+?\b{name}(?:\[[^\]]*\])* *=", l) or re.match(rf"(?:static |extern )*const [\w \*]+?\b{name}(?:\[[^\]]*\])*$", l)), None)
                if a is None: raise SystemExit(f"c{k}: no definition of {name}")
                b = a
                while ";" not in code(q[b]): b += 1
                while q[a - 1].startswith("//") and "====" not in q[a - 1] and not q[a - 1].startswith("// FUNCTION"): a -= 1
                out += q[a:b + 1]; q[a:b + 1] = []
            raw[k] = "\n".join(out); s["c"].pop(k); s["within"] |= set(range(k + 1, min([x for x in list(s["c"]) + list(raw) if x > k] or [len(own)])))
    i = 0
    while i < len(q):
        m = re.match(r"(\s*)(?:static |extern )*const CgsID (\w+) *= *(0x[0-9A-Fa-f]+)(?:ui64|ULL);", q[i]); E = ids.get(int(m.group(3), 16)) if m else None
        if E:
            e = next((e for e in E if e[2] == m.group(2)), None) or next((e for e in E if not e[2]), E[-1]); q[i:i + 1] = []
            if len(E) > 1 and not e[2]: E.remove(e)
            end = next(j for j in range(i, len(q)) if q[j].startswith("}")) if m.group(1) else len(q)
            if e[1] != m.group(2):
                for j in range(i if m.group(1) else 0, end): q[j] = re.sub(rf"\b{m.group(2)}\b", e[1], q[j])
                q[:] = [l for l in q if not re.match(rf"extern const CgsID {e[1]};", l)]
        else: i += 1
    return "\n".join(q)
def run(p, apply, frm=None):
    s = spec(p); F = O.File(s["row"], s["hid"]); F.fix = s["fix"]
    if any("CVec4F" in q[1] for q in s["v"]) and '#include "core/vec4init.h"' not in s["top"]: s["top"].insert(0, '#include "core/vec4init.h"')
    r = F.r; src = r["src"].split()[0]; path = os.path.join(ROOT, src); text = open(frm or path, encoding="utf-8", newline="").read(); crlf = "\r\n" in text; text = text.replace("\r\n", "\n"); out = []
    # choose the names, then put them in for i43 / c5 in the expressions
    ty = {}; cand = {}
    for k, (n, e, c) in s["i"].items(): q = n.split(); ty[k] = q.pop(0) if re.match(r"C[A-Z]|int$|float\[", q[0]) else "float"; cand[k] = [x for y in q for x in O.expand(y)]
    nm = O.fit(F, cand, s["words"]) if cand else {}
    if nm is None: raise SystemExit(f"{p}: no names")
    ref = lambda e: re.sub(r"\b([ci])(\d+)\b", lambda m: s["c"][int(m.group(2))][0] if m.group(1) == "c" else nm[int(m.group(2))], e)
    s["old"] = {a: ref(b) for a, b in s["oldref"]}; s["i"] = {k: (nm[k], ref(e), c) for k, (n, e, c) in s["i"].items()}; s["v"] = [(a, ref(d), b, c) for a, d, b, c in s["v"]]
    clash = sorted({q[0] for q in s["c"].values()} & {q[0] for h in F.r["headers"].split() for q in O.header(h)})
    if clash: raise SystemExit(f"{p}: names of header constants: {' '.join(clash)}")
    own = [a for a, _ in F.own]; new = {}; raw = {k: q[0] + (" // " + q[1] if q[1] else "") for k, q in s["c"].items() if re.match("(?:inline|const|extern const) ", q[0])}; [s["c"].pop(k) for k in raw]
    text = place(s, raw, own, F, text)      # q13x: `cN id`, `cN move`
    miss = [f"c{k}" for k in range(len(own)) if k not in s["c"] and k not in raw and k not in s["within"]] + [f"i{k}" for k, q in enumerate(F.inits) if q[3] is None and k not in s["i"]]
    if miss: print("not in the spec:", " ".join(miss))
    for k, (n, c, u) in s["c"].items(): new[own[k]] = n
    for k, (n, e, c) in s["i"].items(): new[F.inits[k][2][0]] = n
    for a, d, b, c in s["v"]: new[a] = re.search(r"(\w+)\s*[(\[]", d).group(1)
    for q in F.inits:
        if q[3]: new[q[2][0]] = q[3]
    # a second run replaces what the first one wrote
    text = re.sub(re.escape(MARK2) + r"\n(?:const float .*\n)+\n?", "", text)
    if MARK in text:
        q = text.split("\n"); a = next(i for i, l in enumerate(q) if l.startswith(MARK)); b = a + 1; made = re.compile(r"(?:extern )?(?:const )?(?:float|CVec2|CVec4F?|\w+) k\w+(?:\[\d*\])? *[=(]|inline float UnplacedConstants|// Constants the game's file also has|// \(q8x\) Those with a comment" +"".join(rf"|float {nm[k]} *=" for k in s["mut"]))
        while made.match(q[b]) or q[b] in s["top"] + s["line"] + list(raw.values()) or not q[b] and (made.match(q[b + 1]) or q[b + 1] in s["line"]): b += 1
        for l in q[a:b]:
            m = re.search(r"\b(k\w+)\s*[(=].*?// 0x([0-9A-F]{8})", l)
            if m and new.get(int(m.group(2), 16), m.group(1)) != m.group(1): s["old"][m.group(1)] = new[int(m.group(2), 16)]
        a -= not q[a - 1].strip(); q[a:b] = []; i = [k for k, l in enumerate(q) if l.startswith('#include "core/consts/')]
        if i: q[i[0]:i[-1] + 1] = ['#include "core/hconst.h"']
        text = "\n".join(q)
    # who else reads the derived ones
    others = collections.defaultdict(list); olds = {}
    for a, n in new.items():
        for o in decl_names(text, a): olds[o] = n
    olds.update(s["old"]); pats = {o: re.compile(rf"\b{o}\b") for o in olds}
    for f in glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True) + glob.glob(os.path.join(ROOT, "include", "**", "*.h"), recursive=True):
        if os.path.abspath(f) == os.path.abspath(path) or "_variant_" in f: continue
        try: t = open(f, encoding="utf-8", errors="replace").read()
        except OSError: continue        # moved by another agent in the meantime
        for a, n in new.items():
            for o in ({x for x, y in olds.items() if y == n and x.startswith("g_")} | (decl_names(t, a) if "%06X" % a in t.upper() else set())):
                if re.search(rf"\b{o}(?:Data)?\b", t): others[n].append((os.path.relpath(f, ROOT).replace("\\", "/"), o))
    ext = {n for n in others if n in {q[0] for q in s["i"].values()} | {new[v[0]] for v in s["v"]}} | {nm[k] for k in s["ext"]} | s.get("extn", set())
    # the block
    w = lambda n, rest, c: f"{n}{rest};" + ("" if not c else " " * max(1, 72 - len(n + rest) - 1) + "// " + c)
    def lits(ks):
        m = max([len(s["c"][k][0]) for k in ks if k in s["c"]] or [0]); L = []
        for k in ks:
            L += s.get("before", {}).get(k, [])
            if k in raw: L.append(raw[k])
            if k in s["c"]: n, c, u = s["c"][k]; L.append(w("const float ", f"{n:<{m}} = {lit(struct.unpack('<I', F.g.rd(own[k], 4))[0])}", c))
        return L
    between = collections.OrderedDict(); hs = r["headers"].split(); names = [{q[0] for q in O.header(h)} for h in hs]
    last = max([i for i, N in enumerate(names) if N & set(filter(None, F.cn.values()))] or [0])
    for k, (a, prev) in enumerate(F.own):
        z = next((i for i in range(len(hs) - 1, -1, -1) if prev in names[i]), 0)
        between.setdefault(z if z < last else 99, []).append(k)
    late = [k for k in between.get(99, []) if s["late"] and k >= s["late"][0]]; late_ = [MARK2] + lits(late) + [""] if late else []
    L = s["top"] + lits([k for k in between.get(99, []) if k not in late])
    if s["i"] or s["v"] or s["line"]:
        if L: L.append("")
        L += s["line"]; vs = sorted(s["v"], key=lambda q: q[2]); m = 0
        for k in sorted(s["i"]) + [10 ** 6]:
            while vs and vs[0][2] <= k: a, d, b, c = vs.pop(0); L.append(w(("extern " if new[a] in ext else "") + ("" if d.startswith("mutable ") else "const "), d.replace("mutable ", ""), f"0x{a:08X}" + (" " + c if c else "")))
            if k in s["i"]:
                n, e, c = s["i"][k]; v = " ".join("?" if q[1] is None else f"{q[1]:g}" for q in F.inits[k][4])
                b_, _, dim = ty[k].partition("["); v = str(F.inits[k][4][0][1] and struct.unpack("<i", struct.pack("<f", F.inits[k][4][0][1]))[0]) if b_ == "int" else v
                L.append(w(f"{b_} " if k in s["mut"] else ("extern " if n in ext else "") + f"const {b_} ", f"{n}{_ + dim} = {e}" if b_ in ("float", "int") else n + _ + dim + " " * (e[0] == "=") + e, f"0x{min(F.inits[k][2]) & (~15 if b_.startswith('CVec4') else ~7 if b_ == 'CVec2' else ~3):08X} {v}" + (" " + c if c else "")))
    # code: names and literals
    byname = {}; pick = {}; seen = collections.Counter(); hdr = r["own_reads"].split(); hv = {q: struct.pack("<f", q_[2]) for h in r["headers"].split() for q_ in O.header(h) if (q := q_[0]) in hdr}
    lines_ = "\n".join(code(l) for l in text.split("\n") if literal_line(code(l))); hdr = [q for q in hdr if not re.search(rf"\b{q}\b", lines_ + " ".join(e for n, e, c in s["i"].values()))]
    for k, (n, c, u) in s["c"].items():
        byname[n] = k
        if k in s["lit"]: s["c"][k] = (n, c, []); continue      # q8x: `literal` wins over the places given behind ` : `
        for q in u:
            for z in re.findall(r"#(\d+|\*)", q) if q[0] == "#" else []: pick[(F.g.rd(own[k], 4), 0 if z == "*" else int(z))] = k
    num = s.get("num", []); hdr += [q for q in num if q not in hdr]; hnum = {q: lit(struct.unpack("<I", hv[q])[0]) for q in num}      # q9x
    lines = text.split("\n"); res = []; count = collections.Counter(); drop = 0
    for z, l in enumerate(lines):
        c = code(l); cm = l[len(c):]; o0 = c
        d = re.match(r"\s*extern (float|int) ((?:\w+, *)+\w+);", c)
        if d:       # several names in one declaration: only the new ones go
            L_ = re.split(r", *", d.group(2)); K = [q for q in L_ if q not in olds or q in s["keep"]]
            if len(K) < len(L_):
                drop += len(L_) - len(K)
                if K: res.append(f"extern {d.group(1)} {', '.join(K)};" + cm)
                continue
        d = re.match(r"\s*(?:extern |static )?(?:const )?(?:float|int|CVec2|CVec4|CVec4F|SVec2Init|SVec4Init|CFeUVRect)\s+(\w+?)(?:Data)?(?:\[\d*\])?\s*(?:=|;|\()", c)
        if d and d.group(1) in olds and d.group(1) not in s["keep"] and not l.startswith(" "):
            n = olds[d.group(1)]
            if n in {nm[k] for k in s["mut"]}: drop += 1; continue
            if c.startswith("extern const") and "=" in c and n in others: res.append(l) if "q6x" in l else res.append(l + "   // q6x: until " + ", ".join(sorted({os.path.basename(f) for f, o in others[n]})) + " read " + n); continue
            if "extern" in c: drop += 1; continue
            if n in others and n not in ext or n in others and "extern" not in c and n in ext: res.append(l) if "q6x" in l else res.append(l + "   // q6x: until " + ", ".join(sorted({os.path.basename(f) for f, o in others[n]})) + " read " + (n if n in ext else "their inlined copy of the code that reads this file's " + n)); continue
            drop += 1; continue
        if re.match(r"#define (\w+) \(\(CVec[24] &\)", c) and re.match(r"#define (\w+)", c).group(1) in olds and olds[re.match(r"#define (\w+)", c).group(1)] in ext | {new[v[0]] for v in s["v"]}: drop += 1; continue
        for o, n in olds.items():
            if o in s["keep"]: continue
            if o in c: c = pats[o].sub(n, c)
        for k in s["lit"]:
            if k in s["c"]: c = re.sub(rf"\b{s['c'][k][0]}\b", lit(struct.unpack("<I", F.g.rd(own[k], 4))[0]), c)
        for q in num: c = re.sub(rf"\b{q}\b", hnum[q], c)
        if literal_line(c):
            def number(m):
                v = f32(m.group(1)) if m.group(1)[0] in ".0123456789" else F.g.rd(own[byname[m.group(1)]], 4); seen[v] += 1; k = pick.get((v, seen[v]), pick.get((v, 0)))
                if k is None:       # an optional constant of a header that this file reads (header_profiles.csv own_reads): its first number
                    h = next((q for q in hdr if hv[q] == v and q not in num), None)
                    if h: hdr.remove(h); return h
                    return m.group(0)
                count[(k, "#")] += 1; return s["c"][k][0]
            c = re.compile(r"(?<![\w.])(" + "|".join([NUM.pattern[len(r"(?<![\w.])("):-len(r")(?![\w.])")]] + sorted(byname, key=len, reverse=True)) + r")(?![\w.])").sub(number, c)
            for k, (n, cc, u) in s["c"].items():
                x = F.g.rd(own[k], 4)
                for q in u:
                    if q[0] != "#" and q in c:
                        i = c.index(q)
                        while i >= 0:
                            seg = c[i:i + len(q)]; m = next((m for m in NUM.finditer(c) if i <= m.start() < i + len(q) and f32(m.group(1)) == x), None)
                            if not m: break
                            c = c[:m.start()] + n + c[m.end():]; count[(k, q)] += 1; i = c.find(q, i)
        if c != o0: out.append((z + 1, o0.strip(), c.strip()))
        res.append(c + cm)
    # constants nobody reads any more would leave no trace: an unused inline function keeps them, as those of the headers do
    body_ = "\n".join(code(l) for l in res + L if not re.match(r"const float", l)) + "\n".join(code(l).split("=", 1)[1] for l in L if re.match(r"(?:extern )?const float \w+ *=", l)); lost = [n for k, (n, cc, u) in sorted(s["c"].items()) if not re.search(rf"\b{n}\b", body_)] + hdr
    if lost: L += ["", "// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.", *(["// (q8x) Those with a comment or a place in the code above stand there as numbers: the name would change the order of its instructions."] if any(k in s["lit"] and s["c"][k][0] in lost for k in s["c"]) else []), f"inline float UnplacedConstants{r['row']}(float r) {{ return " + " + ".join(f"r * {n}" for n in lost) + "; }"]; print("  unplaced:", " ".join(lost))
    for k, (n, cc, u) in s["c"].items():
        for q in u:
            if not count[(k, "#" if q[0] == "#" else q)] and not re.search(rf"\b{n}\b(?! *=)", "\n".join(code(l) for l in lines)): print(f"  c{k} {n}: `{q}` not found with that value")
    # insert includes and block
    if not any("core/consts/units.h" in l or "core/consts/allmaths.h" in l for l in res):
        inc = ['#include "core/consts/barrier.h"']
        for i, h in enumerate(hs):
            inc.append(f'#include "core/consts/{h}.h"')
            if i in between: inc += [""] + lits(between[i]) + [""]
        inc.append('#include "core/consts/oldnames.h"')
        at = next(i for i, l in enumerate(res) if l.startswith("#include")); res = [l for l in res if not re.match(r'#include "core/hconst', l)]; res[at:at] = inc
    else: inc = []
    if not s["i"] and not s["c"] and not s["v"] and not raw:
        if s["reads"] and L: at = max(i for i, l in enumerate(res) if l.startswith(s["after"] or '#include "core/consts/')) + 1; res[at:at] = ["", MARK + f": the tables and texts further down, or none (row {r['row']} of config/xcu/header_profiles.csv)."] + L     # q10x
        L = []     # only the include lines
    if L and not any(re.match(rf"(?:extern )?const float {re.escape(next(iter(s['i'].values()))[0] if s['i'] else next((s['c'][k][0] for k in reversed(between.get(99, [])) if k in s['c']), 'none'))}\b", l) for l in res):   # q11x: a file whose constants all stand between the includes
        if s["after"]: at = max(i for i, l in enumerate(res) if l.startswith(s["after"])) + 1
        else:
            at = next(i for i, l in enumerate(res) if l.startswith("#include")); i = at
            while i < len(res) and (not res[i].strip() or res[i].startswith(("#include", "//", "const float", "    "))): at = i + 1 if res[i].startswith("#include") else at; i += 1
        res[at:at] = ["", MARK + f" (row {r['row']} of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit)."] + L
    if late_: at = next(i for i, l in enumerate(res) if l.startswith(s["late"][1])); res[at:at] = late_
    # empty "extern" leftovers: two blank lines in a row
    t = re.sub(r"\n{4,}", "\n\n\n", "\n".join(res))
    print(f"{src}: {len(L)} lines in the block, {len(out)} code lines changed, {drop} old declarations dropped"); print("\n".join(L))
    for z, a, b in out: print(f"  {z}: {a}\n     -> {b}")
    # driver files: a declaration of an old name goes; where the driver writes to it, the first file keeps an object of its own
    hf = sorted(glob.glob(os.path.join(ROOT, "harness", src[4:-4] + ".*"))); ht = {f: open(f, encoding="utf-8", newline="").read() for f in hf}; h0 = dict(ht)
    t = re.sub(r"\n{4,}", "\n\n\n", "\n".join(res)); gone = [o for o in sorted(set(olds) | {o for a in new for x in ht.values() for o in decl_names(x, a)}) if o not in s["keep"] and not re.search(rf"^(?:float|SVec\dInit|CVec\d) {o}(?:Data)?\b", t, re.M)]
    for o in gone:
        decl = re.compile(rf"\bextern (?:float|CVec\d|SVec\dInit) {o}(?:Data)?;[ \t]*|^(?:float|CVec\d) {o};[ \t]*", re.M); rest = {f: decl.sub("", x) for f, x in ht.items()}
        use = [f for f in hf if re.search(rf"\b{o}\b", "\n".join(code(l) for l in rest[f].split("\n")))]; df = any(re.search(rf"^(?:float|CVec\d) [^;(]*\b{o}\b", x, re.M) for x in ht.values())
        for f in hf:
            if f not in use: ht[f] = rest[f]
        if use and not df and any(decl.search(ht[f]) for f in use): f = next(f for f in use if decl.search(ht[f])); ht[f] = decl.sub(f"float {o}; ", ht[f], count=1); print("  driver", os.path.basename(f), "keeps", o, "as an object of its own")
        elif use and not df: print("  driver", " ".join(map(os.path.basename, use)), "uses", o, "without a declaration here")
    inc_ = [os.path.relpath(f, ROOT).replace("\\", "/") for f in glob.glob(os.path.join(ROOT, "harness", "**", "*"), recursive=True) if os.path.isfile(f) and os.path.normpath(f) not in map(os.path.normpath, hf) and"/" + src.split("/", 1)[1] in open(f, encoding="utf-8", errors="replace").read()]
    if inc_: print("  also in the harnesses", " ".join(inc_))
    if apply:
        for f in hf:
            if ht[f] != h0[f]: open(f, "w", encoding="utf-8", newline="").write(re.sub(r"^(?:// 0x[0-9A-Fa-f]+)?[ \t]*(?://.*)?\r?\n", lambda m: m.group(0), ht[f]))
    cross = [(f, o, n, "extern" if n in ext else "header constant") for n in others for f, o in sorted(set(others[n]))]
    for q in cross: print("  cross", *q)
    if apply:
        open(path, "w", encoding="utf-8", newline="").write(t.replace("\n", "\r\n") if crlf else t); cp = os.path.join(ROOT, "build", "agent_q6x", "cross.csv"); old = [q for q in csv.reader(open(cp))] if os.path.exists(cp) else []; old = [q for q in old if q[0] != src]
        with open(cp, "w", newline="") as f: csv.writer(f, lineterminator="\n").writerows(old + [(src, *q) for q in cross])
def cross(p, apply):
    """old name -> new name in the readers; the owner's old definition goes"""
    R = [q for q in csv.reader(open(p)) if q[4] == "extern"]; by = collections.defaultdict(list)
    for own, f, o, n, k in R: by[f].append((o, n)); by[own].append((o, None))
    for f, L in by.items():
        t0 = t = open(os.path.join(ROOT, f), encoding="utf-8", newline="").read()
        for o, n in L:
            if n is None: t = re.sub(rf"^(?:float|SVec[24]Init|CVec[24]F?) {o}(?:Data)?\b[^\n]*// q6x: until[^\n]*\n", "", t, flags=re.M); continue
            t = re.sub(rf"^extern float {o};", f"extern const float {n};", t, flags=re.M); t = re.sub(rf"^extern (?:SVec|CVec)([24])(?:Init|F)? {o}(?:Data)?;", lambda m: f"extern const CVec{m.group(1)}{'F' if m.group(1) == '4' else ''} {n};", t, flags=re.M)
            t = re.sub(rf"^#define {o} \(\(CVec[24] &\)[^\n]*\n", "", t, flags=re.M); t = "\n".join(re.sub(rf"\b{o}\b", n, c := l.split("//")[0]) + l[len(c):] for l in t.split("\n"))
        print(f, "changed" if t != t0 else "same")
        if apply and t != t0: open(os.path.join(ROOT, f), "w", encoding="utf-8", newline="").write(t)
def main():
    a = [q for q in sys.argv[1:] if q != "--apply"]; ap = "--apply" in sys.argv
    if not a: raise SystemExit(__doc__)
    if a[0] == "--lits": lits(a[1:])
    elif a[0] == "--cross": cross(a[1], ap)
    elif "--from" in a: i = a.index("--from"); run(a[0], ap, a[i + 1])
    else: [run(p, ap) for p in a]
if __name__ == "__main__": main()
