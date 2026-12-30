"""(q37x) Order files for the two blocks of .rdata that LTCG makes itself: S (class tables and strings) and P (float literals). STEERS ONLY.

    python tools/steerdata.py plan SNAP LINKDIR [--plan TSV] [--only LETTERS] [-v]      # what would be steered, what the source has to do; no link
    python tools/steerdata.py link SNAP LINKDIR NAME [--plan TSV] [--no-score] [--only LETTERS] [--jobs 6]     # -> build/relink/NAME, about 3 minutes
    python tools/steerdata.py check DIR [--plan TSV] [-v]                     # order of S and P in a relink (or final link) folder against the game's

SNAP: a finished ltcgfull / relink folder (link.rsp). LINKDIR: the finished link (of tools/finallink.py, or a relink folder) whose order of S is to be
mended and from which the texts are read. TSV: a list of tools/dataplan.py, for the game's addresses (default build/reports/dataplan.tsv).
LETTERS (default SP), one relink for N and U, a second one of its result (as SNAP and LINKDIR) for S and P:
  N   one address per float value: a value the game reads from a named constant gets that constant's address (below);
  U   a file of ours that is part of one of the game's files is compiled together with it, so that their headers' constants stand there once.

What the linker's code generator does (docs/research/final-link.md "q37x", small programs and the whole game):
  * a class table and a text belong to the first file of the link line that has them, also when only a function has them that the linker drops;
    inside a file tables come first, then the texts, the last written first;
  * a float literal gets its place when the first function that loads it is generated. Functions that do not call each other are generated from the
    end of the link line to its front, so a function in the last file comes first; inside a function the last written literal comes first.
So a file with one function that nobody calls can say where a text, a table or a literal goes, and leaves nothing else behind: the function is
dropped, its literals are shared with the real readers. This tool writes such files into build/, compiles them and puts them on the link line:
  P   one file at the end that loads every literal of the game's pool, in the game's order;
  S   in front of a file whose part of the block has another order than the game's: the part's front end, up to the last wrong place, one file per table
      and one per run of texts;
  N   one file at the end that reads the constants by name. LTCG keeps one address per float value: the first function it generates that reads the value
      decides for the whole program, by name that constant, as a literal the pool. The constant's own file is compiled with a line
      `extern const float NAME;` in front, which makes the name visible to other files.
      DO NOT USE N FOR A LINK THAT HAS TO MATCH: that line makes the constant external, and with all 92 values set this way 21 functions of
      other files lost their match (q37n; no load-order tie). With internal linkage nothing is lost: name the constant in a function of its own
      file (tools/namedconsts.py lists the lines). N only shows what S and P would look like with every constant in its place.
They say nothing about the original, where the order comes from its own source: every place they set is one where our source differs from it in the
order or in the file of a definition (or, for the tables, in the addresses of the compiler's own records, which no source tells). `plan` lists the
places by file, so that they can be repaired in the source; a repaired one is steered no more. What they cannot do is move a text behind the first
file of ours that has it (`late`): that needs the source."""
import argparse
import bisect
import collections
import concurrent.futures
import csv
import glob
import json
import os
import re
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import repo_paths  # noqa: E402

ROOT = repo_paths.ROOT
PLAN = os.path.join(ROOT, "build", "reports", "dataplan.tsv")
END = "<end>"


# ---------------------------------------------------------------- reading
class Pe:
    def __init__(self, p):
        self.d = open(p, "rb").read()
        e, = struct.unpack_from("<I", self.d, 0x3C)
        n, = struct.unpack_from("<H", self.d, e + 6)
        o, = struct.unpack_from("<H", self.d, e + 20)
        base, = struct.unpack_from("<I", self.d, e + 24 + 28)
        self.sec = []
        for i in range(n):
            vs, va, rs, ra = struct.unpack_from("<IIII", self.d, e + 24 + o + 40 * i + 8)
            self.sec.append((va + base, max(vs, rs), ra, rs))

    def at(self, va, n):
        for a, vs, ra, rs in self.sec:
            if a <= va < a + vs:
                o = va - a
                return (self.d[ra + o:ra + min(o + n, rs)] if o < rs else b"") .ljust(n, b"\0")
        return b"\0" * n


def map_symbols(p):
    """[(address, name, object)] of the public symbols of a linker map, by address"""
    out = []
    with open(p, errors="replace") as f:
        for l in f:
            m = re.match(r"\s*[0-9a-f]{4}:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8})\s+(?:[fi] )*\s*(\S+)", l)
            if m:
                out.append((int(m.group(2), 16), m.group(1), m.group(3)))
    return sorted(out)


def text_length(name):
    """bytes of a string literal, its final zero included, from the decorated name ??_C@_<kind><length>@<crc>@.."""
    m = re.match(r"\?\?_C@_[01](\d|[A-P]+@)", name)
    s = m.group(1)
    return int(s) + 1 if s[0].isdigit() else int("".join("%x" % (ord(c) - 65) for c in s[:-1]), 16)


def c_text(raw, wide):
    """a C literal with these bytes (without the final zero)"""
    if wide:
        return 'L"%s"' % "".join(chr(u) if 32 <= u < 127 and chr(u) not in '"\\?' else "\\%03o" % u if u < 512 else '\\x%x" L"' % u
                                 for u in struct.unpack("<%dH" % (len(raw) // 2), raw))
    return '"%s"' % "".join(chr(b) if 32 <= b < 127 and chr(b) not in '"\\?' else "\\%03o" % b for b in raw)


def c_float(name):
    """(C literal, 4 or 8 bytes) of a pool constant __real@<hex>"""
    h = name.split("@")[1]
    if len(h) == 8:
        return "%.9gf" % struct.unpack(">f", bytes.fromhex(h))[0], 4
    return "%.17g" % struct.unpack(">d", bytes.fromhex(h))[0], 8


def dotted(s):
    """1e+07f and 3f need a point to be a literal"""
    n, f = (s[:-1], "f") if s.endswith("f") else (s, "")
    return (n if re.search(r"[.eE]", n) else n + ".0") + f


def class_places():
    """{class: [(header or source, line, text of the definition)]}"""
    out = collections.defaultdict(list)
    for p in glob.glob(os.path.join(ROOT, "include", "**", "*.h"), recursive=True) + glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True):
        t = open(p, encoding="utf-8", errors="replace").read()
        for m in re.finditer(r"^[ \t]*(?:struct|class)\s+(\w+)\s*(?::[^{;]*)?\{", t, re.M):
            k, i = 0, m.end() - 1
            while i < len(t):
                k += (t[i] == "{") - (t[i] == "}")
                i += 1
                if not k:
                    break
            out[m.group(1)].append((os.path.relpath(p, ROOT).replace("\\", "/"), t[:m.start()].count("\n") + 1, t[m.start():i] + ";"))
    return out


# ---------------------------------------------------------------- which objects have to be steered (pure; tests: tools/test_steerdata.py)
Row = collections.namedtuple("Row", "game name file kind")          # in the game's order; file: our file that has it; kind: table, text


def rising(seq):
    """indices of one longest rising run"""
    tails, keys, prev = [], [], [None] * len(seq)
    for i, v in enumerate(seq):
        k = bisect.bisect_left(keys, v)
        prev[i] = tails[k - 1] if k else None
        tails[k:k + 1], keys[k:k + 1] = [i], [v]
    out, i = [], tails[-1] if tails else None
    while i is not None:
        out.append(i)
        i = prev[i]
    return out[::-1]


def regions(rows, rank, index):
    """[file whose part of the block the game's object belongs to] for rows in the game's order. rank: {name: place in our block}; index: {file: place on
    the link line}. Objects of the longest rising run stand right; those between two of them belong to the same file if both do, else to the front
    one as far as something of its own stands behind them, else to the one behind."""
    stay = rising([rank[r.name] for r in rows])
    out = [None] * len(rows)
    for i in stay:
        out[i] = rows[i].file
    edges = [-1, *stay, len(rows)]
    for a, b in zip(edges, edges[1:]):
        fa = rows[a].file if a >= 0 else None
        fb = rows[b].file if b < len(rows) else None
        own = max((i for i in range(a + 1, b) if rows[i].file == fa), default=a) if fa != fb else b
        for i in range(a + 1, b):
            out[i] = fa if (i <= own and fa) or not fb else fb
    # the parts must follow the link line: a part of a file that lies in front of its predecessor belongs to the predecessor
    for i in range(1, len(rows)):
        if index[out[i]] < index[out[i - 1]]:
            out[i] = out[i - 1]
    return out


def fronts(rows, rank, index):
    """{file: ([names to steer in front of it, in the game's order], [names the game has here that an earlier file of ours has: `late`])}"""
    reg = regions(rows, rank, index)
    parts = collections.OrderedDict()
    for r, f in zip(rows, reg):
        parts.setdefault(f, []).append(r)
    late = {r.name for r, f in zip(rows, reg) if index[r.file] < index[f]}
    early = {r.name for r, f in zip(rows, reg) if index[r.file] > index[f]}
    out = collections.OrderedDict()
    for f, want in parts.items():
        lost = [r.name for r in want if r.name in late]
        w = [r.name for r in want if r.name not in late]
        own = sorted((r.name for r in rows if r.file == f and r.name not in early and r.name not in late), key=rank.get)
        k = 0
        while [n for n in own if n not in set(w[:k])] != w[k:]:
            k += 1
        if k or lost:
            out[f] = (w[:k], lost)
    return out


# ---------------------------------------------------------------- the files
HEAD = "// Made by tools/steerdata.py: steers only. Nobody calls the function; it only sets the place of its %s in .rdata.\n"


def runs(names, kind):
    """tables one by one, texts in runs"""
    out = []
    for n in names:
        if kind[n] == "text" and out and kind[out[-1][-1]] == "text":
            out[-1].append(n)
        else:
            out.append([n])
    return out


class Texts:
    def __init__(self, linkdir):
        p = os.path.join(linkdir, "default.unplaced.exe")
        self.pe = Pe(p if os.path.exists(p) else os.path.join(linkdir, "game.dll"))
        m = os.path.join(linkdir, "default.map")
        self.at = {}
        self.symbols = map_symbols(m if os.path.exists(m) else os.path.join(linkdir, "game.map"))
        for v, n, _o in self.symbols:
            self.at.setdefault(n, v)

    def literal(self, name):
        wide = name.startswith("??_C@_1")
        return c_text(self.pe.at(self.at[name], text_length(name) - (2 if wide else 1)), wide)


def text_file(names, texts, tag):
    b = ["    *%s = %s;" % ("(const wchar_t *volatile *)p" if n.startswith("??_C@_1") else "p", texts.literal(n)) for n in reversed(names)]
    return HEAD % "texts" + "void SteerTexts_%s(const char *volatile *p)\n{\n%s\n}\n" % (tag, "\n".join(b))


def with_tables(classes):
    """{class: struct or class} of the classes with virtual functions, inherited ones included, that have one definition"""
    base = {}
    for c, l in classes.items():
        m = re.match(r"\s*(struct|class)\s+\w+\s*(?::([^{]*))?\{", l[0][2])
        base[c] = (m.group(1), re.findall(r"\w+", m.group(2) or ""), any(re.search(r"\bvirtual\b", re.sub(r"//.*", "", x[2])) for x in l))
    out = {c for c, (_k, _b, v) in base.items() if v}
    while True:
        more = {c for c, (_k, b, _v) in base.items() if c not in out and out & set(b)}
        if not more:
            return {c: base[c][0] for c in sorted(out)}
        out |= more


def table_file(name, classes, tag, others=()):
    """-> source, or None if the class is not found. others: the classes whose tables must not come along (bases, members): the forward declaration
    with novtable holds for the definition behind it"""
    c = re.match(r"\?\?_7(\w+)@@6B@", name)
    c = c and c.group(1)
    if c not in classes:
        return None
    p, _line, t = sorted(classes[c], key=lambda x: not x[0].startswith("include/"))[0]
    ahead = "".join("%s __declspec(novtable) %s;\n" % (k, o) for o, k in dict(others).items() if o != c)
    if p.startswith("include/"):
        inc = '#include <stddef.h>\n%s#include "%s"\n' % (ahead, p[8:])
    else:                               # a class of a source file: its text, behind the file's own include lines
        s = open(os.path.join(ROOT, p), encoding="utf-8", errors="replace").read()
        inc = ahead + "".join(l + "\n" for l in s.split("\n") if l.startswith("#include") and "core/consts" not in l) + t + "\n"
    return (HEAD % "class table" + inc + "struct SteerPlace {};\ninline void *operator new(unsigned, SteerPlace, void *p) { return p; }\n"
            "void SteerTable_%s(void *p)\n{\n    new (SteerPlace(), p) %s;\n}\n" % (tag, c))


ZERO = {"__real@00000000": "if (*f > 0.0f)\n        f[1] = f[2];", "__real@80000000": "if (*f > -1.0f * 0.0f)\n        f[1] = f[2];"}


def float_file(names):
    """names in the game's order. The last function of the file and its last literal come first; zeros and doubles stand in functions of their own (inside
    a longer one the compiler moves them)"""
    parts = []
    for n in names:
        if n in ZERO:
            parts.append((False, [ZERO[n]]))
            continue
        s, size = c_float(n)
        if size == 4 and parts and parts[-1][0]:
            parts[-1][1].append("*f = %s;" % dotted(s))
        else:
            parts.append((size == 4, ["*%s = %s;" % ("f" if size == 4 else "d", dotted(s))]))
    out = []
    for i, (_plain, b) in reversed(list(enumerate(parts))):
        out.append("void SteerFloats_%03d(volatile float *f, volatile double *d)\n{\n    %s\n}\n" % (i, "\n    ".join(reversed(b))))
    return HEAD % "literals" + "\n".join(out)


# ---------------------------------------------------------------- one address per value; two files as one
NAMES_HEAD = ("// Made by tools/steerdata.py: steers only. %s of %s for the whole-program link:%s%s\n")
CONST_LINE = re.compile(r"^(?P<ext>extern )?(?:static )?const (?:float|unsigned|int|unsigned int|DWORD|wchar_t|char \*const)\s+(?P<n>\w+)(?P<arr>(?:\[[^\]]*\])*)\s*=\s*(?P<v>[^;]+);", re.M)


def wrong_values(snap):
    """[(the game's address, text)] of the float values that the game reads from a named constant and the link in folder snap from another place
    (tools/hdrlink.py measure -v)"""
    import subprocess
    r = subprocess.run([sys.executable, "-X", "utf8", os.path.join(HERE, "hdrlink.py"), "measure", snap, "-v"], capture_output=True, text=True, encoding="utf-8", timeout=240)
    out = [(int(m.group(2), 16), m.group(1)) for m in re.finditer(r"value (\S+): the game reads constant of [^(]*\(0x([0-9a-f]+)\)", r.stdout)]
    if r.returncode or "float values the game's code reads" not in r.stdout:
        sys.exit("steerdata: tools/hdrlink.py measure %s failed\n%s" % (snap, (r.stdout + r.stderr)[-1500:]))
    return out


def number_bits(s):
    s = re.sub(r"(?<=[\d.])f\b", "", s.replace("(float)", ""))
    try:
        return struct.unpack("<I", struct.pack("<f", float(eval(s, {"__builtins__": {}}))))[0]
    except Exception:
        return None


def constant_at(a, cache={}):
    """(file, name, "header" | "own" | "extern") of the constant of ours that stands for the game's one at address a, or None"""
    import hdrconsts
    import ownconsts
    if not cache:
        cache["rows"] = hdrconsts.load()
        cache["src"] = {r["row"]: r["src"] for r in csv.DictReader(open(os.path.join(ROOT, "config", "xcu", "link_order.csv"), encoding="utf-8")) if r["row"]}
    r = next((r for r in cache["rows"] if r["const_va"] and int(r["const_va"], 16) <= a < int(r["const_end"], 16)), None)
    src = r and cache["src"].get(str(r["row"]), "")
    if not src or not os.path.exists(os.path.join(ROOT, src)):
        return None
    f = cache.setdefault(r["row"], None) or ownconsts.File(r["row"])
    cache[r["row"]] = f
    t = open(os.path.join(ROOT, src), encoding="utf-8", errors="replace").read()
    if f.cn.get(a):
        m = re.search(r"^#define %s (g_k[0-9A-F]{6})$" % re.escape(f.cn[a]), t, re.M)       # the file has a name for the others already
        return (src[4:-4], m.group(1), "extern") if m else (src[4:-4], f.cn[a], "header")
    bits = f.w[(a - f.a) // 4]
    same = [x for x, _p in f.own if f.w[(x - f.a) // 4] == bits]
    mine = [(m.group("n"), "extern" if m.group("ext") else "own") for m in CONST_LINE.finditer(t) if not m.group("arr") and number_bits(m.group("v")) == bits]
    i = same.index(a) if a in same else len(mine)
    return (src[4:-4], *mine[i]) if i < len(mine) else None


def units(lines):
    """{file with a row of the game: [our files without one whose functions all belong to that row]} of the objects on the link line"""
    import hdrlink
    rng = [(int(r["first_va"], 16), int(r["last_va"], 16), r["row"]) for r in csv.DictReader(open(os.path.join(ROOT, "config", "xcu", "row_functions.csv"), encoding="utf-8")) if r["first_va"]]
    host = {str(r["row"]): f for f, r in hdrlink.rows().items() if r}
    out = collections.OrderedDict()
    for f in link_index(lines):
        p = os.path.join(ROOT, "src", f + ".cpp")
        if hdrlink.rows().get(f) is not None or not os.path.exists(p):
            continue
        vas = [int(v, 16) for v in re.findall(r"^// FUNCTION: 0x([0-9a-fA-F]+)", open(p, encoding="utf-8", errors="replace").read(), re.M)]
        of = {next((r for a, z, r in rng if a <= v <= z), None) for v in vas}
        if len(of) == 1 and None not in of and host.get(next(iter(of))) in link_index(lines):
            out.setdefault(host[next(iter(of))], []).append(f)
    return out


def wrappers(names, joined):
    """{file: (source text, [files it holds])} and the text of the file that reads the constants. names: [(file, constant, kind)]"""
    per = collections.OrderedDict()
    seen, read = set(), []
    for f, n, kind in names:
        full = n if kind != "header" else "%s_of_%s" % (n, re.sub(r"\W", "_", f))
        if (f, n) in seen:
            continue
        seen.add((f, n))
        read.append(full)
        if kind != "extern":
            per.setdefault(f, []).append(("#define %s %s\n" % (n, full) if full != n else "") + "extern const float %s;\n" % n)
    out = collections.OrderedDict()
    for f in dict.fromkeys([*per, *joined]):
        inc = [f, *joined.get(f, [])]
        out[f] = (NAMES_HEAD % ("A copy", f, " names for other files" if f in per else "", " and the files that belong to it" if f in joined else "") + "".join(per.get(f, []))
                  + "".join('#include "%s"\n' % os.path.join(ROOT, "src", q + ".cpp").replace("\\", "/") for q in inc), inc)
    text = HEAD % "values" + "".join("extern const float %s;\n" % n for n in read) + "void SteerNames(volatile float *f)\n{\n%s\n}\n" % "\n".join("    *f = %s;" % n for n in reversed(read))
    return out, text if read else None


# ---------------------------------------------------------------- the plan of a link
def file_name(obj):
    """rep_x__core__objdata.obj -> core/objdata; the last part of a library member's path stays a name of its own"""
    b = re.sub(r"\.obj$", "", obj.replace("\\", "/").rsplit("/", 1)[-1].split(":")[-1])
    while re.match(r"rep_.*?__(?:rep|add)_", b):
        b = b.partition("__")[2]
    return re.sub(r"^rep_[^_]\w*?__(?=\w+__)", "", b).replace("__", "/") if b.startswith("rep_") else b.replace("__", "/")


def read_plan(path):
    return list(csv.DictReader(open(path, encoding="utf-8"), delimiter="\t", quoting=csv.QUOTE_NONE))


def link_index(lines):
    """{file: line number} of the objects of a link.rsp"""
    out = {}
    for i, l in enumerate(lines):
        u = l.strip().strip('"')
        if u.lower().endswith(".obj"):
            out.setdefault(file_name(u), i)
    return out


def make(plan, texts, lines, only=("S", "P")):
    """[(name, source text or None, file in front of which it goes)], {file: late names}"""
    index = link_index(lines)
    out, late = [], {}
    rank = {}
    for i, (_v, n, _o) in enumerate(texts.symbols):
        rank.setdefault(n, i)
    owner = {n: file_name(o) for _v, n, o in reversed(texts.symbols)}
    if "S" in only:
        classes = class_places()
        others = with_tables(classes)
        rows = [Row(int(r["game"], 16), r["name"], owner[r["name"]], "table" if r["name"].startswith("??_7") else "text") for r in plan
                if r["block"] == "S" and re.match(r"\?\?_[7C]", r["name"]) and r["name"] in rank]
        gone = [r for r in rows if r.file not in index]                 # only a file without /GL has the text: any place in front is an improvement
        for r in gone:
            index.setdefault(r.file, len(lines))
        kind = {r.name: r.kind for r in rows}
        rows.sort()
        for f, (front, lost) in fronts(rows, rank, index).items():
            if lost:
                late[f] = lost
            for j, run in enumerate(runs(front, kind)):
                tag = "%s_%03d" % (re.sub(r"\W", "_", f), j)
                out.append(("steer_" + tag, table_file(run[0], classes, tag, others) if kind[run[0]] == "table" else text_file(run, texts, tag), f))
    if "P" in only:
        names = [r["name"] for r in sorted((r for r in plan if r["block"] == "P" and r["name"].startswith("__real@")), key=lambda r: int(r["game"], 16))]
        out.append(("steer_floats", float_file(list(dict.fromkeys(names))), END))
    return out, late


def compile_all(items, folder, jobs, holds={}):
    """compiles the sources with the whole-program link's flags -> {name: object}; a failure ends the run. holds: {name: files of src/ in it}, whose own
    flags it gets"""
    import shlex
    import ltcgfull
    import xdk
    os.makedirs(folder, exist_ok=True)
    env = [*shlex.split(ltcgfull.FLAGS), "/D_XBOX", "/DNDEBUG", *ltcgfull.EXTRA_DEFINES, "/I" + os.path.join(ROOT, "include")]

    def one(it):
        p, text = os.path.join(folder, it[0] + ".cpp"), it[1]
        own = ["/D%s=%s%s" % (k, k, ltcgfull.OPAQUE_SUFFIX) for q in holds.get(it[0], ()) for k in ltcgfull.opaque_consts(os.path.join(ROOT, "src", q + ".cpp"))]
        for _ in range(8):
            with open(p, "w", encoding="latin-1") as f:
                f.write(text)
            r = xdk.run("cl", ["/nologo", "/c", *env, *dict.fromkeys(own), *(["-DB3_HEADER_CONSTS"] if own or it[0] in holds else []), p, "/Fo" + p[:-4] + ".obj"],
                        capture_output=True, text=True, timeout=200)
            # a name that is no class of its own (a typedef, a function's name) cannot be declared as one: without its line
            bad = set(re.findall(r"error C\d+: '(\w+)'", r.stdout)) if r.returncode and "novtable" in text else set()
            shorter = re.sub(r"^\w+ __declspec\(novtable\) (?:%s);\n" % "|".join(bad), "", text, flags=re.M) if bad else text
            if shorter == text:
                break
            text = shorter
        return it[0], p[:-4] + ".obj", "" if not r.returncode else (r.stdout + r.stderr)[-1500:]

    out, bad = {}, []
    with concurrent.futures.ThreadPoolExecutor(jobs) as ex:
        for n, o, err in ex.map(one, [i for i in items if i[1]]):
            out[n] = o
            if err:
                bad.append("%s: %s" % (n, err))
    if bad:
        sys.exit("steerdata: %d of %d files do not compile\n%s" % (len(bad), len(out), "\n".join(bad[:4])))
    return out


def insert(lines, items, objs):
    """the link line with the files in their places: in front of the file (and of a symbol pad in front of it), END: behind the last object of the game's code"""
    index = link_index(lines)
    put = collections.defaultdict(list)
    last = max(i for i, l in enumerate(lines) if l.strip().strip('"').lower().endswith(".obj") and not re.search(r"native(refs|pins)\.obj", l))
    for n, src, f in items:
        if src is None:
            continue
        i = last + 1 if f == END else index.get(f)
        if i is None:
            continue
        while f != END and i and re.search(r"linkpad\w*\.obj", lines[i - 1]):
            i -= 1
        put[i].append('"%s"' % objs[n])
    out = []
    for i, l in enumerate(lines):
        out += put.get(i, []) + [l]
    return out + put.get(len(lines), [])


# ---------------------------------------------------------------- the check
def order_of(d, plan):
    """{block: (names in the game's order that our link has, number in one rising run, [names out of place], [ours without a place in the game], [missing])}"""
    t = Texts(d)
    out = {}
    game = {b: {} for b in "SP"}
    for r in plan:
        if r["block"] in game and re.match(r"\?\?_[7C]|__real@", r["name"]):
            game[r["block"]].setdefault(r["name"], int(r["game"], 16))
    lo = min(t.at[n] for n in game["S"] if n in t.at)
    for b in "SP":
        names = sorted((n for n in game[b] if n in t.at), key=game[b].get)
        run = set(rising([t.at[n] for n in names]))
        hi = max(t.at[n] for n in game["P"] if n in t.at)
        ltcg = [n for v, n, o in t.symbols if re.match(r"\?\?_[7C]" if b == "S" else "__real@", n) and lo <= v <= hi and ":" not in o]
        out[b] = (names, len(run), [n for i, n in enumerate(names) if i not in run], [n for n in ltcg if n not in game["S"] and n not in game["P"]],
                  [n for n in game[b] if n not in t.at])
    return out, t


def print_order(d, plan, verbose):
    o, t = order_of(d, plan)
    for b, (names, right, wrong, extra, missing) in o.items():
        print("  %s: %d of %d in the game's order, %d of ours without a place in the game, %d missing" % (b, right, len(names), len(extra), len(missing)))
        if verbose:
            for what, l in (("out of place", wrong), ("no place in the game", extra), ("missing", missing)):
                for n in l:
                    print("    %-22s %s %s" % (what, n, t.literal(n)[:80] if n.startswith("??_C@") and n in t.at else ""))


# ---------------------------------------------------------------- command line
def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("cmd", choices=("plan", "link", "check"))
    ap.add_argument("snap")
    ap.add_argument("linkdir", nargs="?")
    ap.add_argument("name", nargs="?")
    ap.add_argument("--plan", default=PLAN)
    ap.add_argument("--only", default="SP")
    ap.add_argument("--skip", default="game/eventrecords,fx/effectsmanager")       # U: do not compile together with their other files (two definitions of one name)
    ap.add_argument("--jobs", type=int, default=6)
    ap.add_argument("--no-score", action="store_true")
    ap.add_argument("--timeout", type=int, default=900)
    ap.add_argument("-v", action="store_true")
    a = ap.parse_args(argv)
    plan = read_plan(a.plan)
    if a.cmd == "check":
        print_order(a.snap, plan, a.v)
        return 0
    if not a.linkdir or (a.cmd == "link" and not a.name):
        ap.error("LINKDIR (and NAME) required")
    import relink
    snap = relink.snapshot_dir(a.snap)
    os.environ["B3_LTCGFULL_OUT"] = snap
    lines = [relink.rebase_line(l, snap) for l in open(os.path.join(snap, "link.rsp")).read().splitlines()]
    lines = [l for l in lines if not re.search(r"[\\/]steer_\w+\.obj", l)]              # a steered folder is steered anew
    items, late = make(plan, Texts(a.linkdir), lines, a.only)
    held, holds, home = collections.OrderedDict(), {}, {}
    if set(a.only) & set("NU"):
        names, lost = [], []
        for va, v in wrong_values(snap) if "N" in a.only else ():
            c = constant_at(va)
            (names.append(c) if c and c[0] in link_index(lines) else lost.append("%s (0x%X)" % (v, va)))
        joined = units(lines) if "U" in a.only else {}
        for f in a.skip.split(","):
            joined.pop(f, None)
        held, text = wrappers(names, joined)
        print("steerdata: %d values get the address of a constant of %d files; no constant of ours for %d: %s" % (len(names), len({n[0] for n in names}), len(lost), " ".join(lost)))
        print("steerdata: %d files hold %d others: %s" % (len(joined), sum(map(len, joined.values())), "; ".join("%s + %s" % (k, " ".join(v)) for k, v in joined.items())))
        for f, (t, inc) in held.items():
            for q in inc:
                n = "rep_steer__" + q.replace("/", "__")
                home[q] = n
                items.append((n, t if q == f else "// Made by tools/steerdata.py: empty, %s holds this file\n" % f, None))
                holds[n] = inc if q == f else []
        if text:
            items.append(("steernames", text, END))
    per = collections.Counter((f, "table" if n and "SteerTable" in (s or "") else "text") for n, s, f in items)
    count = sum((s or "").count("\n    *") for _n, s, _f in items)
    print("steerdata: %d files (%d tables, %d texts and literals), %d objects need the source" %
          (len(items), sum(v for (f, k), v in per.items() if k == "table"), count, sum(map(len, late.values()))), flush=True)
    for n, s, f in items:
        if s is None:
            print("  no class found for", n, "in front of", f)
    if a.cmd == "plan" or a.v:
        t = Texts(a.linkdir)
        for f in dict.fromkeys(i[2] for i in items if i[2]):
            mine = [i for i in items if i[2] == f]
            print("  %-40s %3d tables %4d texts" % (f, sum("SteerTable" in (s or "") for _n, s, _f in mine), sum((s or "").count("\n    *") for _n, s, _f in mine)))
        for f, l in late.items():
            for n in l:
                print("  late: %-60s wanted in %s" % (t.literal(n)[:60] if n.startswith("??_C@") else n, f))
    if a.cmd == "plan":
        return 0
    out = os.path.join(relink.RELINK_DIR, a.name)
    os.makedirs(out, exist_ok=True)
    relink.follow_libcmt(lines)
    import hdrlink
    hdrlink.follow(snap)
    import ltcgfull
    import xdk
    objs = compile_all(items, os.path.join(out, "steer"), a.jobs, holds)
    at = link_index(lines)
    for q, n in home.items():
        lines[at[q]] = '"%s"' % objs[n]
    rsp = os.path.join(out, "link.rsp")
    with open(rsp, "w") as f:
        f.write("\n".join(insert(lines, [i for i in items if i[2]], objs)) + "\n")
    relink.follow_icf(snap)
    ok, text = relink.do_link(xdk, out, rsp, a.timeout)
    print("relink", a.name, "ok" if ok else "FAILED " + text[-1500:], "->", out, flush=True)
    if ok:
        print_order(out, plan, a.v)
        with open(os.path.join(out, "steer.json"), "w") as f:
            json.dump(dict(files=[(n, w) for n, _s, w in items], late=late), f, indent=1)
        if not a.no_score:
            relink.score(ltcgfull, snap, out, [], os.path.join(snap, "ltcgfull.json"))
    print("done")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
