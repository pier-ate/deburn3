"""How far our own .data / .bss / const objects are from the game's order, file by file (p9x).

LTCG places a /GL file's data in fixed blocks, and the FORM of a definition decides the block (docs/research/final-link.md "p9x",
experiments build/agent_p9x/exp1.py, exp2.py). Every block runs through all files in link order:

  K  0x383000-0x3AA000  const objects (`extern const T x = ..`)                                  order of definition
  A  0x3C7F70-0x3F7C9F  `T x = constant` without a constructor (float, int, pointer, struct {..})   order of definition
  B  0x3F7CA0-0x41A7AB  objects with an inline constructor and at least one constant part: CVec2 x(64, 112), locks with an id,
                        header vectors; also { constant, start-up value }                          order of definition
  C  (none in the game) an aggregate without a constructor and with a start-up part: SVec2Init x = { StartValue(1.5f), 1.0f }; it follows B
  D  0x41A7AC-0x4A1C6F  `T x;` without a constructor and without `= 0`                             hash of the name (bss-order.md 2)
  E  0x4A1C70-0x4A1F6F  `T x = 0;`                                                                 order of definition
  F  0x4A1F70-0x4A438F  a constructor whose constant parts are 0: CVec2 x(0, 0), CVec2 x(<start-up value>, 0)   order of definition
  G  0x4A4390-0x754797  written by start-up code (StartValue, sums of other globals, opaque constructors, `CVec2 x;`)   hash (3)
  H  0x754798-0x755F47  zero function-local statics                                                order of code generation
  I  0x755F48-          globals of the D3D / RenderWare side and render state; block not understood

So the game's address says how a definition must be written. This tool reads the definitions in src/ (the tree as it is now), takes
the addresses from comments, config/symbols.csv, names and (with DIR) from tools/dataaddr.py on a finished link, and compares.

usage: python tools/datalayout.py [DIR] [--tu S ..] [-v] [--out F] [--no-link]            no compile, no link; ~1.5 min (--no-link: 5 s)
           DIR = a finished whole-program link (default: as tools/addrcheck.py); it adds addresses, evidence and the objects that
           src/ does not define (stand-ins of the link)
           --tu    print the objects of these files, in the game's order: address, block needed / block now, form, name, verdict
           -v      with --tu also the objects that are right

-> build/reports/datalayout.tsv (one row per file, closest first) and datalayout_objects.tsv (one row per object)
Columns of the file table: objects with a game address | right (block, order and file) | FORM = the definition puts it in another block |
ORDER = right block, wrong place in its file (blocks K A B E F: definition order; D: hash of the name) | OWNER = the game has it among another
file's objects | HASH? = block G, whose order needs the file's header initialisers as well (not judged) | foreign = objects of this file that
lie in catch-all files (core/gamedata, zerodata, vecdata, objdata) or are defined nowhere | gap = bytes between this file's first and last object
of a block that no object of ours covers | long = objects whose size runs over the next known object
"""
import argparse
import bisect
import collections
import csv
import glob
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repo_paths  # noqa: E402
import xcuvals  # noqa: E402

ROOT = repo_paths.ROOT
OUT = os.path.join(ROOT, "build", "reports", "datalayout.tsv")
BLOCKS = [("K", 0x383000), ("-", 0x3AA000), ("A", 0x3C7F70), ("B", 0x3F7CA0), ("D", 0x41A7AC), ("E", 0x4A1C70), ("F", 0x4A1F70),
          ("G", 0x4A4390), ("H", 0x754798), ("I", 0x755F48), ("-", 0x76C000)]
CATCHALL = ("core/gamedata", "core/zerodata", "core/vecdata", "core/objdata")
WITH_CTOR = {"CVec2", "CVec4", "CMatrix", "CStateMachine", "CSaveFlow", "CStatusTable"}
SKIP = re.compile(r"\s*(?:typedef|using|struct\s+\w+\s*$|class\s+\w+\s*$|union\s+\w+\s*$|template|friend|return|enum|#|operator)\b")


def block(a):
    r = "-"
    for n, lo in BLOCKS:
        if a >= lo:
            r = n
    return r


def bucket(name):
    """bss-order.md 1: the front end's identifier hash, reduced to 1024 buckets."""
    m, b, h, i = 0xFFFFFFFF, name.encode("latin1"), 0xB170A1BF, 0
    while len(b) - i >= 4:
        h = ((h + int.from_bytes(b[i:i + 4], "little")) * 0x401) & m
        h ^= h >> 6
        i += 4
    for c in b[i:]:
        h = ((h + (c - 256 if c > 127 else c)) * 0x401) & m
        h ^= h >> 6
    h = (h * 0x19660D + 0x3C6EF35F) & m
    return (h ^ (h >> 16)) & 0x3FF


_ctor = None


def has_ctor(base):
    """Does a class of ours have a constructor (or a virtual function)?"""
    global _ctor
    if _ctor is None:
        _ctor = set(WITH_CTOR)
        for f in glob.glob(os.path.join(ROOT, "include", "**", "*.h"), recursive=True) + glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True):
            t = open(f, encoding="utf-8", errors="replace").read()
            for m in re.finditer(r"^(?:struct|class)\s+(?:__declspec\([^{;]*?\)\)?\s*)?(\w+)[^{;]*\{(.*?)^\};", t, re.S | re.M):
                if re.search(r"^\s+(?:explicit\s+|inline\s+|__forceinline\s+)?%s\s*\(|^\s+virtual\b" % m.group(1), m.group(2), re.M):
                    _ctor.add(m.group(1))
    return base in _ctor


Def = collections.namedtuple("Def", "tu line name type form static addr size const")


def statements(text):
    """(first line, last line, code, comment) of the file-scope statements that end with `;`."""
    lines = text.split("\n")
    out, buf, depth, start, skip = [], "", 0, 0, []
    com = ""
    for i, raw in enumerate(lines, 1):
        s = re.sub(r'"(?:\\.|[^"\\])*"', lambda m: '""', raw)
        s = re.sub(r"'(?:\\.|[^'\\])*'", "0", s)
        code, _, c = s.partition("//")
        if code.lstrip().startswith("#"):
            d = code.strip()
            if re.match(r"#\s*if", d):
                skip.append(bool(re.match(r"#\s*if\s+0|#\s*ifdef\s+(?!B3_WHOLE_PROGRAM|_M_IX86|_MSC_VER)|#\s*ifndef\s+(?:B3_WHOLE|_M_IX86)", d)))
            elif re.match(r"#\s*(else|elif)", d) and skip:
                skip[-1] = not skip[-1]
            elif re.match(r"#\s*endif", d) and skip:
                skip.pop()
            continue
        if any(skip):
            continue
        if not buf.strip():
            start, com = i, ""
        if c:
            com += " " + c
        for ch in code:
            if ch == "{":
                if depth == 0 and re.search(r'(?:extern\s*""|namespace(?:\s+\w+)?)\s*$', buf):
                    buf = ""
                    continue
                depth += 1
                buf += ch
            elif ch == "}":
                depth = max(0, depth - 1)
                buf += ch
                if depth == 0 and not re.search(r"=\s*$", buf.split("{")[0]) and not re.match(r"\s*(?:static\s+)?(?:struct|class|union|enum)\b", buf):
                    buf = ""                                      # the end of a function
            elif ch == ";" and depth == 0:
                out.append((start, i, buf.strip(), com))
                buf, start = "", i
                com = c if c else ""
            elif depth < 2 or re.search(r"=\s*$", buf.split("{")[0]):   # the text of an initialiser is kept whole
                buf += ch
        buf += " "
    return out


def definitions(tu):
    """[Def] of src/<tu>.cpp in source order."""
    out = []
    text = open(os.path.join(ROOT, "src", tu + ".cpp"), encoding="utf-8", errors="replace").read()
    text = re.sub(r"/\*.*?\*/", lambda m: "\n" * m.group(0).count("\n"), text, flags=re.S)
    for lo, _hi, code, com in statements(text):
        c = re.sub(r'__declspec\([^()]*(?:\([^()]*\))?[^()]*\)|\b(?:MATCH_VOLATILE|volatile|register)\b', " ", code)
        c = re.sub(r"^\s*(?:(?:private|public)\s*:)?\s*", "", c)
        head = re.split(r"=", c, 1)[0]
        if SKIP.match(c) or "{" in head or not c:
            continue
        static, ext = bool(re.search(r"\bstatic\b", head)), bool(re.search(r"\bextern\b", head))
        init = c.split("=", 1)[1].strip() if "=" in c else None
        c2 = re.sub(r'\b(?:static|extern)\b|""', " ", head).strip()
        m = re.match(r"((?:const\s+)?(?:unsigned\s+|signed\s+)?(?:struct\s+)?[A-Za-z_][\w:]*(?:\s+(?:int|long|short|char|const))*)\s*"
                     r"((?:[*&]\s*(?:const\s*)?)*)\s*([A-Za-z_][\w:]*)\s*((?:\[[^\]]*\]\s*)*)(\(.*\))?\s*(,.*)?$", c2, re.S)
        if not m:
            fp = re.match(r"[\w\s*]+\(\s*(?:__\w+\s*)?\*\s*(?:const\s*)?(\w+)\s*((?:\[[^\]]*\])*)\s*\)\s*\(", c2)       # function pointer
            if not fp or ext and init is None:
                continue
            m = None
            typ, ptr, name, dims, args, more = "fn", "*", fp.group(1), fp.group(2), None, None
        else:
            typ, ptr, name, dims, args, more = m.groups()
        if ext and init is None:
            continue
        base = re.sub(r"\b(?:const|struct)\b", "", typ).strip()
        if args is not None and (ptr or not re.search(r"\d|\bg_|\bs_|\bk[A-Z]|StartValue|^\(\s*\)$", args) or re.search(r"\b(?:int|float|bool|char|void)\s+\w|\*", args)):
            continue                                              # a function declaration
        const = bool(re.search(r"\bconst\b", typ)) and not ptr or bool(re.search(r"const", ptr or ""))
        own = [int(x, 16) for x in re.findall(r"\b0x0*([0-9A-Fa-f]{6})\b", com)]
        own = [a for a in own if block(a) != "-" or 0x3AA000 <= a < 0x3C7F70]
        names = [(name, dims)] + [(x.group(1), x.group(2)) for x in re.finditer(r",\s*\*?\s*(\w+)\s*((?:\[[^\]]*\]\s*)*)", more or "")]
        for k, (n, dm) in enumerate(names):
            ini = init if k == len(names) - 1 else None
            ctor = not ptr and has_ctor(base.split("::")[-1])
            out.append(Def(tu, lo, n.split("::")[-1], (base + ptr).replace(" ", ""), form(ini, args, ctor, const), static,
                           own[k] if k < len(own) else None, size(base, ptr, dm, ini), const))
    return out


def form(init, args, ctor, const):
    """The block a definition of ours goes to, from its text."""
    t = (init if init is not None else args or "").strip()
    if init is None and args is None:
        return "G" if ctor else "D"
    dyn = bool(re.search(r"StartValue|\b[gs]_\w+(?!\w*\s*\()(?!\s*\[?\]?\s*(?:,|\}|$))|\b[A-Za-z_]\w*\s*\((?!\s*(?:int|float|void|char|unsigned|short|bool|const|C[A-Z]\w+)\b)", re.sub(r"\bCVec[24]\s*\(|\b(?:const )?sizeof\s*\(|_ULL|&\s*\w+", " ", t)))
    vals = re.findall(r"(?<![\w.])-?(?:0x[0-9A-Fa-f]+|\d+\.?\d*(?:[eE][-+]?\d+)?)", re.sub(r"\bCVec[24]\b", "", t))
    zero = not dyn and all(float(int(v, 16)) == 0 if "0x" in v.lower() else float(v) == 0 for v in vals) and \
        not re.search(r"\"|&|\btrue\b|\b(?!CVec|false|NULL|ui64|i64|f\b|u\b)[A-Za-z_]\w{2,}", re.sub(r"\bCVec[24]\b", "", t))
    if const and not ctor and args is None and not dyn:
        return "K"
    if dyn:
        # the parts that are plain numbers stay in the image; any that is not 0 decides for .data
        fixed = [p.strip(" (){}") for p in re.split(r",", re.sub(r"\w+\([^()]*\)", "@", re.sub(r"^\s*CVec[24]F?\s*\(|^\s*[({]|[)}]\s*$", "", t)))]
        fixed = [p for p in fixed if re.fullmatch(r"-?[\d.]+(?:[eE][-+]?\d+)?f?", p)]
        some = any(float(p.rstrip("f")) for p in fixed)
        return ("B" if ctor or args is not None else "C") if some else "F" if fixed and (ctor or args is not None) else "G"
    if ctor or args is not None:
        return "F" if zero else "B"
    return "E" if zero else "A"


_sizes = None


def size(base, ptr, dims, init):
    global _sizes
    if _sizes is None:
        import json
        _sizes = dict(xcuvals.SIZES, SVec2Init=8, SVec4Init=16, CMatrix=64)
        try:
            for e in json.load(open(repo_paths.build_map("sizeof_cache.json"))).values():
                for n, z in e.get("sizes", {}).items():
                    _sizes.setdefault(n, z)
        except (OSError, ValueError):
            pass
    z = 4 if ptr else _sizes.get(base)
    for d in re.findall(r"\[([^\]]*)\]", dims or ""):
        d = d.strip()
        if z and re.fullmatch(r"0x[0-9A-Fa-f]+|\d+", d):
            z *= int(d, 0)
        else:
            return None
    return z


def link_order(d):
    out = []
    for line in open(os.path.join(d, "link.rsp"), errors="replace"):
        m = re.search(r"[\\/]obj[\\/](\w+)\.obj", line)
        if m:
            out.append(m.group(1).replace("__", "/"))
    return out


def lis(seq):
    """Indices of one longest rising subsequence."""
    best, tails, prev = [], [], [None] * len(seq)
    for i, v in enumerate(seq):
        k = bisect.bisect_left([seq[t] for t in tails], v)
        prev[i] = tails[k - 1] if k else None
        tails[k:k + 1] = [i]
    i = tails[-1] if tails else None
    while i is not None:
        best.append(i)
        i = prev[i]
    return set(best)


def readers():
    """{address: {file: number of reads}} from the original's code."""
    import tuscore  # noqa: F401
    fn = {}
    for f in glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True):
        tu = os.path.relpath(f, os.path.join(ROOT, "src")).replace(os.sep, "/")[:-4]
        for m in re.finditer(r"//\s*FUNCTION:\s*0x([0-9A-Fa-f]+)", open(f, encoding="utf-8", errors="replace").read()):
            fn[int(m.group(1), 16)] = tu
    out = collections.defaultdict(collections.Counter)
    for r in csv.DictReader(open(repo_paths.build_map("datarefs.csv"))):
        t = fn.get(int(r["func_va"], 16))
        if t:
            out[int(r["target_va"], 16)][t] += 1
    return out


class Obj:
    def __init__(self, a, name, tu, line, typ, frm, size, how, static=False):
        self.a, self.name, self.tu, self.line, self.type, self.form, self.size, self.how = a, name, tu, line, typ, frm, size, how
        self.static, self.owner, self.verdict, self.block = static, None, "", block(a) if a else "-"


def collect(d, use_link, log):
    """(objects with a game address, definitions without one, link order)."""
    import addrcheck
    d = d or addrcheck.default_dir()
    d = d if os.path.isabs(d) else os.path.join(ROOT, d)
    order = link_order(d)
    sym = {n: a for n, a in xcuvals.symbols_csv().items()} if not use_link else {}
    link = {}
    A = None
    if use_link:
        import dataaddr
        A = dataaddr.Addresses(d, log)
        sym = dict(A.names.exp)
        for s, (a, how, _n) in A.by.items():
            if s.ident:
                link.setdefault(s.ident, (a, how, s))
    objs, none, seen = [], [], set()
    for f in sorted(glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True)):
        tu = os.path.relpath(f, os.path.join(ROOT, "src")).replace(os.sep, "/")[:-4]
        if tu.startswith("eaonline/") or "_variant_" in tu:
            continue
        for x in definitions(tu):
            a, how = x.addr, "comment"
            if not a:
                a, how = (sym.get(x.name) if not x.static else None), "symbols.csv"
            if not a and x.name in link and not x.static:
                a, how = link[x.name][:2]
            if not a:
                a, how = xcuvals.name_address(x.name), "name"
            seen.add(x.name)
            if a and 0x383000 <= a < 0x76C000 and not 0x3AA000 <= a < 0x3C7F70:
                objs.append(Obj(a, x.name, tu, x.line, x.type, x.form, x.size, how, x.static))
            else:
                none.append(x)
    if A:
        for s, (a, how, _n) in A.by.items():
            if s.ident and s.ident not in seen and "/i386/" not in s.obj.replace("__", "/") and block(a) != "-" and "standin_end" not in s.name \
                    and not s.name.startswith(("??", "__real")):
                objs.append(Obj(a, s.ident, "(not defined)", 0, "", "-", A.names.sizes.get(s.ident), how))
    return objs, none, order


def judge(objs, order, rd):
    idx = {t: i for i, t in enumerate(order)}
    objs.sort(key=lambda o: (o.a, o.tu))
    addrs = sorted({o.a for o in objs})
    by_block = collections.defaultdict(list)
    for o in objs:
        by_block[o.block].append(o)
    for b, l in by_block.items():
        # the owner: files appear in link order in every block, so the fixed points are the longest rising run of the objects whose file is sure
        sure = []
        for o in l:
            r = rd.get(o.a, {})
            if o.tu in idx and not o.tu.startswith(CATCHALL) and (not r or o.tu in r):
                sure.append(o)
        # objects of one file count together: equal indices may follow each other
        seq = [idx[o.tu] * 100000 + k for k, o in enumerate(sure)]
        good = lis(seq)
        fix = [(o.a, idx[o.tu]) for k, o in enumerate(sure) if k in good]
        for o in l:
            k = bisect.bisect_left(fix, (o.a, -1))
            lo = fix[k - 1][1] if k else -1
            hi = next((t for a, t in fix[k:] if a >= o.a), len(order))
            here = {t for a, t in fix[k:k + 4] if a == o.a}
            if o.tu in idx and not o.tu.startswith(CATCHALL) and (lo <= idx[o.tu] <= hi or idx[o.tu] in here):
                o.owner = o.tu
                continue
            c = [t for t in rd.get(o.a, {}) if t in idx and lo <= idx[t] <= hi]
            o.owner = c[0] if len(c) == 1 else order[lo] if lo == hi and lo >= 0 else "?" + (order[lo] if lo >= 0 else "") + ".." + (order[hi] if hi < len(order) else "")
    groups = collections.defaultdict(list)
    for o in objs:
        groups[o.tu, o.block].append(o)
    for (tu, b), l in groups.items():
        for o in l:
            if tu.startswith(CATCHALL) or tu == "(not defined)" or o.owner != tu:
                o.verdict = "OWNER"
            elif b in "HI":
                o.verdict = "?"
            elif o.form != b:
                o.verdict = "FORM"
        r = [o for o in l if not o.verdict]
        if b == "G":
            for o in r:
                o.verdict = "HASH?"
        elif b == "D":
            ours = sorted(r, key=lambda o: (bucket(o.name), -o.line))
            at = {id(o): k for k, o in enumerate(ours)}
            good = lis([at[id(o)] for o in r])
            for k, o in enumerate(r):
                o.verdict = "ok" if k in good else "ORDER"
        else:
            good = lis([o.line * 1000 + k for k, o in enumerate(r)])
            for k, o in enumerate(r):
                o.verdict = "ok" if k in good else "ORDER"
    for o in objs:
        k = bisect.bisect_right(addrs, o.a)
        nx = addrs[k] if k < len(addrs) else o.a + 4
        o.next = nx
        o.long = bool(o.size and o.a + o.size > nx)
    return idx


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("dir", nargs="?")
    ap.add_argument("--tu", nargs="*", default=[])
    ap.add_argument("-v", action="store_true")
    ap.add_argument("--no-link", action="store_true")
    ap.add_argument("--out", default=OUT)
    a = ap.parse_args(argv)
    objs, none, order = collect(a.dir, not a.no_link, lambda t: print("  " + t, file=sys.stderr))
    rd = readers()
    idx = judge(objs, order, rd)
    tot = collections.Counter(o.verdict for o in objs)
    blk = collections.defaultdict(collections.Counter)
    for o in objs:
        blk[o.block][o.verdict] += 1
    table = collections.defaultdict(lambda: collections.Counter())
    for o in objs:
        t = table[o.tu]
        t["n"] += 1
        t[o.verdict] += 1
        t["long"] += o.long
        if o.verdict == "OWNER" and o.owner in idx:
            table[o.owner]["foreign"] += 1
    for b in "KABDEFG":
        mine = collections.defaultdict(list)
        for o in objs:
            if o.block == b:
                mine[o.owner].append(o)
        for t, l in mine.items():
            if t in idx:
                e = l[0].a
                for o in l:
                    if o.a > e:
                        table[t]["gap"] += o.a - e
                    e = max(e, o.a + (o.size or 4))
    for x in none:
        table[x.tu]["noaddr"] += 1
    cols = ["n", "ok", "FORM", "ORDER", "OWNER", "HASH?", "?", "foreign", "gap", "long", "noaddr"]
    rows = []
    for t, c in table.items():
        bad = c["FORM"] + c["ORDER"] + c["OWNER"] + c["foreign"]
        rows.append((bad, -c["ok"], t, c))
    rows.sort(key=lambda r: r[:3])
    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    with open(a.out, "w", encoding="utf-8", newline="\n") as fh:
        fh.write("file\tlink\topen\t" + "\t".join(cols) + "\n")
        for bad, _k, t, c in rows:
            fh.write("%s\t%s\t%d\t%s\n" % (t, idx.get(t, ""), bad, "\t".join(str(c[k]) for k in cols)))
    with open(a.out.replace(".tsv", "_objects.tsv"), "w", encoding="utf-8", newline="\n") as fh:
        fh.write("address\tblock\tform\tverdict\tname\ttype\tsize\tfile\tline\towner\thow\n")
        for o in objs:
            fh.write("0x%08X\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s%s\n" % (o.a, o.block, o.form, o.verdict, o.name, o.type, o.size or "", o.tu, o.line or "", o.owner,
                                                                      o.how, " LONG" if o.long else ""))
    for t in a.tu:
        for o in objs:
            if t in o.tu or o.owner and t in o.owner:
                if a.v or o.verdict not in ("ok", "HASH?") or o.long:
                    print("%#x %s/%s %-6s %-36s %-14s %s:%s owner %s%s" % (o.a, o.block, o.form, o.verdict, o.name, o.type, o.tu, o.line, o.owner, " LONG" if o.long else ""))
    print("objects %d: %s; without an address %d" % (len(objs), " ".join("%s %d" % x for x in tot.most_common()), len(none)))
    for b, _lo in BLOCKS:
        if b in blk:
            print("  %s %5d  %s" % (b, sum(blk[b].values()), " ".join("%s %d" % x for x in blk[b].most_common())))
    print("files with data %d, nothing open in %d -> %s" % (len(rows), sum(1 for r in rows if r[0] == 0 and r[3]["n"]), os.path.relpath(a.out, ROOT)))


if __name__ == "__main__":
    main()
