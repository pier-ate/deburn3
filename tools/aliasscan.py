"""Game data addresses declared under more than one name (esc644/esc647: one game global, one name).

usage: python tools/aliasscan.py [--class same-type|different-type|member-of-container|harness-alias] [--va 0x..]
                                 [--out build/reports/aliasscan.tsv] [-v]

Two `extern` names for one game address are two objects in the whole-program link (ltcgfull, and a final build):
audio/trafficaudio's g_vehSnd* = g_slotStep* (0x3EC31C-24) cost two full-link matches (esc644). This lists every address
(.rdata to .bss) that src/ + include/ declare under 2+ names, with each declaration (file:line, type), the TUs that
compile two of the names together (the src .cpp, its quoted-include closure and its harness/<dir>/<tu>.*.cpp files),
and a class:
  same-type            every declaration has the same type (spec and declarator, name replaced): a plain rename;
  different-type       the types differ and neither is an aggregate holding the other (two pointer types, two
                       structs, array bounds only, const/volatile differ): decide which type is the game's;
  member-of-container  one name is an aggregate (struct/class object or array) and another a different type: the
                       second names its first member/element (legitimate; prefer `obj.member` once the layout is
                       known);
  harness-alias        one src/include name, plus harness-only names (definitions/externs under harness/) for the
                       same address: a stand-in under another name.
An address comes from the declaration's `// 0x..` comment, else config/symbols.csv, else a 6-hex-digit name suffix
(tools/datadefs.py address_of). `canonical` suggests the name to keep: the symbols.csv name if one of them, else the
most-referenced, a descriptive name (no hex suffix) winning ties. Output build/reports/aliasscan.tsv; ~3 s, no compile.
tools/gate.py warns when a batch adds an extern for an address another name already declares (new_alias_warnings).
"""
import collections
import glob
import os
import re
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import datadefs  # noqa: E402

OUT = os.path.join(ROOT, "build", "reports", "aliasscan.tsv")
RE_EXTERN = re.compile(r'\s*extern\s+(?:"C\+\+"\s+)?(?!"C")([^;{}]*\S)\s*;\s*(//.*)?$')
# harness file-scope definition: no indentation, no parentheses (functions), optional initialiser
RE_DEF = re.compile(r'^(?!extern\b|static\b|typedef\b|return\b|using\b|namespace\b|struct\b|class\b|enum\b|union\b|#|//)'
                    r'([A-Za-z_][^;(){}=]*?)\s*(=[^;]*)?;\s*(//.*)?$')
ADDR = re.compile(r"\b0x0*([0-9A-Fa-f]{6})\b")
# harness names that are not stand-ins for the global: escape arrays named after an address, padding and the
# storage behind an /alternatename redirect
HARNESS_NOISE = re.compile(r"escape|Esc[A-Z0-9_]|_pad$|Storage$|Store$", re.I)


def in_data(a):
    return a is not None and datadefs.RDATA[0] <= a < datadefs.BSS[1]


def parse_line(line, definitions=False):
    """Data declarations on one source line: [(ident, spec, declarator, addr-from-comment or None)].
    `extern` statements always; file-scope definitions too with definitions=True (harness stand-ins)."""
    m = RE_EXTERN.match(line)
    if m:
        body, comment = m.group(1), m.group(2)
    elif definitions:
        m = RE_DEF.match(line)
        if not m:
            return []
        body, comment = m.group(1), m.group(3)
    else:
        return []
    if "(" in body and not re.search(r"\(\s*\*", body):
        return []     # function prototype
    spec, decls = datadefs._declarators(body)
    if not spec or spec.split()[-1] in ("operator",) or re.match(r"(public|private|protected)\b", spec):
        return []
    addrs = [int(x, 16) for x in ADDR.findall(comment or "")]
    out = []
    for k, (ident, d) in enumerate(decls):
        if re.search(r"\b" + re.escape(ident) + r"\s*\(", d) and "(*" not in d.replace(" ", ""):
            continue
        addr = (addrs[0] if addrs else None) if len(decls) == 1 else (addrs[k] if len(addrs) == len(decls) else None)
        out.append((ident.split("::")[-1], spec, d, addr))
    return out


def _files(area):
    if area == "harness":
        fs = glob.glob(os.path.join(ROOT, "harness", "**", "*.cpp"), recursive=True) + \
            glob.glob(os.path.join(ROOT, "harness", "**", "*.h"), recursive=True)
    else:
        fs = glob.glob(os.path.join(ROOT, "include", "**", "*.h"), recursive=True) + \
            glob.glob(os.path.join(ROOT, "src", "**", "*.h"), recursive=True) + \
            glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True)
    return datadefs._real(fs)


def declarations(area="src"):
    """{ident: [dict(file, line, spec, decl, addr, kind)]}; area src = src/ + include/ externs, harness = harness/
    externs and file-scope definitions."""
    out = collections.defaultdict(list)
    for f in _files(area):
        rel = os.path.relpath(f, ROOT).replace(os.sep, "/")
        for i, line in enumerate(datadefs._lines(f), 1):
            for ident, spec, d, addr in parse_line(line, definitions=(area == "harness")):
                out[ident].append(dict(file=rel, line=i, spec=spec, decl=d, addr=addr,
                                       kind="extern" if line.lstrip().startswith("extern") else "def"))
    return out


def addr_names(syms):
    out = collections.defaultdict(set)
    for n, a in syms.items():
        out[a].add(n)
    return out


def shape(name, d):
    """Type of one declaration with the name replaced: (spec, declarator), whitespace normalised."""
    spec = " ".join(d["spec"].replace("struct ", "").replace("class ", "").split())
    decl = re.sub(r"\b" + re.escape(name) + r"\b", "X", d["decl"]).replace(" ", "")
    decl = re.sub(r"=.*$", "", decl)
    return spec, decl


def _aggregate(spec, decl):
    base = re.sub(r"\b(const|volatile|unsigned|signed)\b", "", spec).split()
    is_ptr = "*" in decl.split("[")[0] or "&" in decl
    if "[" in decl and not decl.startswith("(*"):
        return True
    return bool(base) and base[-1] not in datadefs.BUILTIN and not is_ptr and base[-1] not in (
        "u8", "s8", "u16", "s16", "u32", "s32", "BYTE", "WORD", "DWORD", "BOOL", "UINT", "INT", "FLOAT", "LONG")


def classify(shapes):
    """shapes: {name: set((spec, decl))} -> (class, note)."""
    allshapes = set().union(*shapes.values())
    if len(allshapes) == 1:
        return "same-type", ""
    unb = {(s, re.sub(r"\[[^\]]*\]", "[]", d)) for s, d in allshapes}
    if len(unb) == 1:
        return "different-type", "array bounds only"
    strip = {(" ".join(re.sub(r"\b(const|volatile)\b", "", s).split()), d) for s, d in allshapes}
    if len(strip) == 1:
        return "different-type", "const/volatile only"
    kinds = {_aggregate(s, d) for s, d in allshapes}
    if kinds == {True, False}:
        return "member-of-container", ""
    if any(s.split()[-1] in ("char", "u8") and d.endswith("[]") for s, d in allshapes):
        return "different-type", "char[] stand-in for a typed object"
    return "different-type", ""


def code_tokens(text):
    """Identifiers a file uses outside `extern` declaration lines and comments (a header declaring both names makes
    no object; a use does)."""
    keep = [l.split("//")[0] for l in text.split("\n") if not RE_EXTERN.match(l)]
    return set(re.findall(r"[A-Za-z_][A-Za-z0-9_]*", "\n".join(keep)))


def tu_files(rel):
    """The files one src TU's harness build compiles: the .cpp and its harness/<dir>/<tu>.*.cpp files."""
    hdir = os.path.join(ROOT, "harness", os.path.dirname(rel[len("src/"):]))
    base = os.path.splitext(os.path.basename(rel))[0]
    return [rel] + sorted(os.path.relpath(h, ROOT).replace(os.sep, "/")
                          for h in datadefs._real(glob.glob(os.path.join(hdir, base + ".*.cpp"))))


def tu_tokens():
    """{src tu: identifiers the TU's own files (tu_files) use outside extern lines}. Shared headers are left out:
    `together` means two names are used by one TU's code, as audio/trafficaudio's were."""
    out = {}
    for f in datadefs._real(glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True)):
        rel = os.path.relpath(f, ROOT).replace(os.sep, "/")
        s = set()
        for x in tu_files(rel):
            s |= code_tokens("\n".join(datadefs._lines(os.path.join(ROOT, x))))
        out[rel] = s
    return out


def name_counts(names):
    counts = collections.Counter()
    want = set(names)
    for f in _files("src") + _files("harness"):
        for w in re.findall(r"[A-Za-z_][A-Za-z0-9_]*", "\n".join(datadefs._lines(f))):
            if w in want:
                counts[w] += 1
    return counts


def canonical(names, syms_by_addr, a, counts):
    pref = [n for n in names if n in syms_by_addr.get(a, ())]
    pool = pref or list(names)
    return max(sorted(pool), key=lambda n: (not re.search(r"[0-9A-Fa-f]{6}", n), counts.get(n, 0)))


def groups(src=None, harn=None, syms=None, tokens=None, counts=None):
    """[dict(addr, cls, note, names, harness_names, canonical, together, decls)] for every address with 2+ names."""
    src = datadefs.declarations() if src is None else src
    syms = datadefs.symbols_csv() if syms is None else syms
    by = collections.defaultdict(set)
    conflicts = collections.defaultdict(set)
    for ident, ds in src.items():
        a, _ = datadefs.address_of(ident, ds, syms)
        if in_data(a):
            by[a].add(ident)
            for d in ds:
                if d["addr"] and d["addr"] != a:
                    conflicts[a].add(f"{ident} also at {d['addr']:#x} ({d['file']}:{d['line']})")
    hby = collections.defaultdict(set)
    if harn:
        for ident, ds in harn.items():
            if ident in src or HARNESS_NOISE.search(ident):
                continue
            a, _ = datadefs.address_of(ident, ds, syms)
            if in_data(a) and a in by:
                hby[a].add(ident)
    cand = [a for a in sorted(by) if len(by[a]) > 1 or hby.get(a)]
    if counts is None:
        counts = name_counts({n for a in cand for n in by[a] | hby.get(a, set())})
    sba = addr_names(syms)
    out = []
    for a in cand:
        names = sorted(by[a])
        if len(names) > 1:
            shapes = {n: {shape(n, d) for d in src[n]} for n in names}
            cls, note = classify(shapes)
        else:
            cls, note = "harness-alias", ""
        if conflicts.get(a):
            note = (note + "; " if note else "") + "; ".join(sorted(conflicts[a]))
        allnames = names + sorted(hby.get(a, ()))
        together = []
        if tokens is not None:
            together = sorted(t for t, s in tokens.items() if sum(n in s for n in allnames) > 1)
        decls = [(n, d) for n in names for d in src[n]] + [(n, d) for n in sorted(hby.get(a, ())) for d in harn[n]]
        out.append(dict(addr=a, cls=cls, note=note, names=names, harness_names=sorted(hby.get(a, ())),
                        canonical=canonical(names, sba, a, counts), together=together, decls=decls))
    return out


def new_alias_warnings(added, src, syms):
    """gate.py: `added` = [(file, lineno, line)] of added source lines; `src` = declarations() of the tree (which
    includes the added lines); -> ["file:line: msg"] for each added extern whose address another name declares."""
    out = []
    for f, n, line in added:
        for ident, spec, d, addr in parse_line(line):
            a = addr
            if a is None:
                a, _ = datadefs.address_of(ident, src.get(ident, []), syms)
            if not in_data(a):
                continue
            others = []
            for other, ds in src.items():
                if other == ident:
                    continue
                oa, _ = datadefs.address_of(other, ds, syms)
                if oa == a:
                    others.append(f"{other} ({ds[0]['file']}:{ds[0]['line']})")
            if others:
                out.append(f"{f}:{n}: [alias] extern {ident} at {a:#x} is already declared as {', '.join(sorted(others)[:3])}"
                           " (one game global, one name: use the existing name; tools/aliasscan.py)")
    return out


def main():
    args = sys.argv[1:]
    want_cls = args[args.index("--class") + 1] if "--class" in args else None
    want_va = int(args[args.index("--va") + 1], 16) if "--va" in args else None
    out = args[args.index("--out") + 1] if "--out" in args else OUT
    gs = groups(harn=declarations("harness"), tokens=tu_tokens())
    os.makedirs(os.path.dirname(out), exist_ok=True)
    with open(out, "w", encoding="utf-8") as fh:
        fh.write("addr\tclass\tnames\tcanonical\tharness_names\tn_together\ttogether_tus\tnote\tdeclarations\n")
        for g in gs:
            decl = "; ".join(f"{n} @{d['file']}:{d['line']} `{d['spec']} {d['decl']}`" for n, d in g["decls"])
            fh.write(f"{g['addr']:#010x}\t{g['cls']}\t{' '.join(g['names'])}\t{g['canonical']}\t"
                     f"{' '.join(g['harness_names'])}\t{len(g['together'])}\t{' '.join(g['together'])}\t{g['note']}\t{decl}\n")
    cnt = collections.Counter(g["cls"] for g in gs)
    for g in gs:
        if (want_cls and g["cls"] != want_cls) or (want_va is not None and g["addr"] != want_va):
            continue
        if want_cls or want_va is not None or "-v" in args:
            print(f"{g['addr']:#010x} {g['cls']:<20} keep {g['canonical']:<28} names {' '.join(g['names'])}"
                  + (f" +harness {' '.join(g['harness_names'])}" if g['harness_names'] else "")
                  + f"  together {len(g['together'])}" + (f"  ({g['note']})" if g['note'] else ""))
            if want_va is not None or "-v" in args:
                for n, d in g["decls"]:
                    print(f"    {n:<28} {d['file']}:{d['line']}  {d['spec']} {d['decl']}")
                for t in g["together"]:
                    print(f"    together: {t}")
    print(f"aliasscan: {len(gs)} addresses: " + ", ".join(f"{k} {v}" for k, v in sorted(cnt.items()))
          + f"; {sum(1 for g in gs if g['together'])} compiled together in some TU -> {os.path.relpath(out, ROOT)}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
