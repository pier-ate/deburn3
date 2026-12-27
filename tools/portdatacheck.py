"""PC port: game globals the port build gives its OWN storage, checked against the XBE (docs/research/pc-port.md
"Port data").

usage: python tools/portdatacheck.py [--map build/port/b3port16.map] [--exe ..] [--jobs 8] [--refresh-refs]
                                     [--out build/reports/portdatacheck.tsv] [--summary]

The port runs the game's code on the XBE's own data: every game global the build knows the address of is an
absolute symbol at its Xbox address (tools/portdata.py, tools/portbuild.py's addressed-globals transform), and the
user's default.xbe plus the replayed .CRT$XCU initialisers fill that range at start-up. A game global the build does
NOT place there gets port-side storage, which holds only what the port gives it: zero (a data stand-in, a data trap,
a src definition without an initialiser), the src initialiser, or the XBE's bytes when portdata wrote a fill entry.
If the game's object is initialised (non-zero .rdata / .data bytes, or .CRT$XCU writes into it), a zero port copy is
a behaviour bug: agent 15's title bars (the 12 `g_fe_5707xx` layout floats) and selection bars (`g_feBarUV`).

1. Candidates: every data symbol of the final link's map (publics and statics) defined by a src object
   (`dir__file.obj`), a generated stand-in (`data__standin_*`, `data__native_*`), a data trap (porttraps.cpp) or a
   port object (`port__*`, only when its name has a game address: a port definition splitting a game name).
2. Its Xbox address, from (in order of trust): config/symbols.csv; an address comment on a declaration or definition
   line in src/ include/ port/ (same line, or a comment-only line just above: `g_feBarUV`); port/ address externs;
   the game code's references, i.e. every harness build's (original operand, our operand) pairs over its MATCH
   functions and the high-confidence aligned rows of its NONMATCHING ones (tools/datacheck.py's machinery: our
   operand resolved to `symbol + offset` through the harness map, the vote is `game operand - offset`); a name that
   spells the address (`g_fe_570730`, `g_ps3E8288`); harness driver comments (lowest).
3. Class:
     BUG       the game's bytes (XBE image + .CRT$XCU writes) are non-zero, the port copy is all zero, no fill entry
               and no dynamic initialiser: the port reads 0 where the game reads a value
     DIFFERS   both non-zero but different (pointer slots masked): a wrong src initialiser or a port-only value
     DYNINIT   the port runs a dynamic initialiser for it (`??__E<name>`): checked only at run time
     FILLED    a portdata fill entry copies the XBE's bytes at start-up
     SAME      the port's initial bytes equal the game's
     BSS       the game's object is zero at start-up (the port's zero is right)
     PORTVAL   the game's is zero, the port's is not (a src / stand-in initialiser the game does not have)
     BUG? / DIFFERS?  the same, but the address comes only from a comment line above the declaration (often another
               object's: s_boxPos under a "0x4057B0 .. derived 0x56EE18" note) or a harness file: check by hand
     UNKNOWN   no address found (external linkage)
     LOCAL     a src / header static without an address (its value is the src's; header consts repeat per TU and
               are listed once with `count`)
   Column `shared` lists other names of the same Xbox object, absolute ones or (`port:`) other port-side copies:
   the port copy then splits the object (writes through one name are not seen through the other), whatever its
   class. References (`static T &x = *(T *)0x..`, portbuild's redirect of addressed file-scope statics) are not
   port storage; the summary counts them.
-> build/reports/portdatacheck.tsv. The harness references are cached per harness build in
build/port/portdatacheck_refs.json (first run ~1-2 min with --jobs 8; then seconds). `--summary` prints one line
(tools/portbuild.py --data runs it after the final link).
"""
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

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
IDENT = (0x2CC000, 0x76C000)
MAPLINE = re.compile(r"\s*([0-9a-f]{4}):([0-9a-f]{8})\s+(\S+)\s+([0-9a-f]{8})\s+(?:f\s+)?(?:i\s+)?(\S.*?)\s*$")
HEX6 = re.compile(r"\b0x0*([0-9A-Fa-f]{6})\b")
REFS_CACHE = os.path.join(ROOT, "build", "port", "portdatacheck_refs.json")
SCALAR = {"M": 4, "N": 8, "H": 4, "I": 4, "J": 4, "K": 4, "D": 1, "C": 1, "E": 1, "F": 2, "G": 2, "_N": 1,
          "_J": 8, "_K": 8}
SKIP_PREFIX = ("??_", "__real@", "__xmm@", "__ymm@", "__imp_", "$", "??__", "?$TSS", "__TI", "__CT", "__CTA",
               "___", "__@@", "_pd_", "?pd_")
MAX_OFF = 0x400


# ---------------------------------------------------------------- map / images

def parse_map(path):
    """[(section, port_va, symbol, obj, static)] of every symbol line of a link map."""
    out, static = [], False
    for line in open(path, errors="replace"):
        if line.startswith(" Static symbols"):
            static = True
            continue
        m = MAPLINE.match(line)
        if m:
            out.append((int(m.group(1), 16), int(m.group(4), 16), m.group(3), m.group(5).strip(), static))
    return out


def ident_of(sym):
    """(identifier, qualified name) of a data symbol, or (None, None)."""
    if sym.startswith(SKIP_PREFIX):
        return None, None
    if sym.startswith("?"):
        # ?name@Scope@@3.. (global or class static); ?name@?1??Func@@..@4.. (function-local static)
        m = re.match(r"\?([A-Za-z_]\w*)@((?:[A-Za-z_]\w*@)*)@?([234])", sym)
        if not m:
            m2 = re.match(r"\?([A-Za-z_]\w*)@\?", sym)
            return (m2.group(1), m2.group(1)) if m2 else (None, None)
        scopes = [s for s in m.group(2).split("@") if s]
        return m.group(1), "::".join(list(reversed(scopes)) + [m.group(1)])
    if sym.startswith("_") and re.match(r"_[A-Za-z_]\w*$", sym) and not sym.startswith("__"):
        return sym[1:], sym[1:]
    return None, None


def scalar_size(sym):
    m = re.search(r"@@[234](_[NJK]|[A-Z])[AB]$", sym)
    return SCALAR.get(m.group(1)) if m else None


class Pe:
    def __init__(self, path):
        d = open(path, "rb").read()
        pe = struct.unpack_from("<I", d, 0x3C)[0]
        nsec, opt = struct.unpack_from("<H", d, pe + 6)[0], struct.unpack_from("<H", d, pe + 20)[0]
        base = struct.unpack_from("<I", d, pe + 24 + 28)[0]
        sh = pe + 24 + opt
        self.secs = []
        for i in range(nsec):
            vsz, va, rsz, raw = struct.unpack_from("<4I", d, sh + i * 40 + 8)
            self.secs.append((base + va, max(vsz, rsz), d[raw:raw + min(rsz, vsz or rsz)]))

    def read(self, va, n):
        for s, size, data in self.secs:
            if s <= va < s + size:
                o = va - s
                return (data[o:o + n] + b"\0" * n)[:n]
        return None


# ---------------------------------------------------------------- address sources

def symbols_csv():
    out = {}
    for r in csv.DictReader(open(os.path.join(ROOT, "config", "symbols.csv"), encoding="utf-8")):
        if r["kind"] != "data":
            continue
        try:
            a = int(r["address"], 16)
        except ValueError:
            continue
        out.setdefault(r["name"], a)
    return out


DECL_BEFORE = re.compile(r'^\s*(?:extern\s+(?:"C\+?\+?"\s+)?)?(?:static\s+)?(?:__declspec\([^()]*\)\s*)*'
                         r'[A-Za-z_][\w:<>,\s\*&]*[\s\*&]$')
DECL_AFTER = re.compile(r"^\s*(?:\[[^\]]*\]\s*)*(?:=|;|\{|,)")
NOT_DECL = re.compile(r"\b(?:return|case|goto|delete|new|sizeof|else|typedef|using)\b")


def comment_addresses(idents):
    """{identifier: [(addr, how, file:line)]} from declaration / definition lines in src/ include/ port/ harness/:
    `how` = comment (an address on the line) / above (on a comment-only line right above) / harness (a harness
    file's comment)."""
    files = []
    for top, pats in (("src", ("**/*.cpp", "**/*.h", "**/*.inc")), ("include", ("**/*.h",)),
                      ("port", ("**/*.cpp", "**/*.h")), ("harness", ("**/*.cpp", "**/*.h"))):
        for p in pats:
            files += glob.glob(os.path.join(ROOT, top, p), recursive=True)
    out = collections.defaultdict(list)
    tok = re.compile(r"[A-Za-z_]\w*")
    for f in sorted(set(files)):
        if os.path.basename(f).startswith("_variant_"):
            continue
        rel = os.path.relpath(f, ROOT).replace(os.sep, "/")
        try:
            lines = open(f, encoding="utf-8", errors="replace").read().splitlines()
        except OSError:
            continue
        harness = rel.startswith("harness/")
        for i, line in enumerate(lines):
            code, _, comment = line.partition("//")
            hit = [t for t in set(tok.findall(code)) if t in idents]
            if not hit:
                continue
            for ident in hit:
                for m in re.finditer(r"\b" + re.escape(ident) + r"\b", code):
                    before, after = code[:m.start()], code[m.end():]
                    if not DECL_BEFORE.match(before) or NOT_DECL.search(before) or not DECL_AFTER.match(after):
                        continue
                    if "(" in before:
                        continue
                    addrs = [int(x, 16) for x in HEX6.findall(comment)]
                    how = None
                    if addrs and len(re.findall(r"[;,]", code)) <= 2:
                        how, addr = "comment", addrs[0]
                    elif i > 0 and lines[i - 1].lstrip().startswith("//"):
                        up = [int(x, 16) for x in HEX6.findall(lines[i - 1])]
                        up = [a for a in up if IDENT[0] <= a < IDENT[1]]
                        if up:
                            how, addr = "above", up[0]
                    if how:
                        if harness:
                            how = "harness"
                        out[ident].append((addr, how, f"{rel}:{i + 1}"))
                    break
    return out


def port_externs():
    """{identifier: addr} of port/ address externs (tools/portdata.py port_declarations, port/ part only)."""
    import portdata
    out = {}
    for ident, ds in portdata.port_declarations().items():
        for d in ds:
            out.setdefault(ident, d["addr"])
    return out


NAME_RES = [re.compile(r"(?:_|(?<=[g-zG-Z]))0*([0-9A-Fa-f]{6})$"),          # portbuild NAME_ADDR_RE
            re.compile(r"^g_[A-Za-z]*[A-Za-z]([2-7][0-9A-Fa-f]{5})$")]        # portdata hex suffix


def name_address(ident):
    for rx in NAME_RES:
        m = rx.search(ident)
        if m:
            a = int(m.group(1), 16)
            if IDENT[0] <= a < IDENT[1]:
                return a
    return None


# ---------------------------------------------------------------- harness references

_W = {}


def _tu_refs(job):
    """{our symbol: {game addr: [exact, total]}} of one TU's last harness build."""
    rel, outdir, matched, differs = job
    import harness
    import datacheck
    from xbe import Xbe
    import repo_paths
    if "orig" not in _W:
        _W["orig"] = Xbe(repo_paths.orig("default.xbe"))
        _W["starts"] = harness.original_function_starts()
    orig, starts = _W["orig"], _W["starts"]
    orig_img = (orig.base, orig.base + orig.hdr["size_image"])
    dll, mapf = os.path.join(outdir, "case.dll"), os.path.join(outdir, "case.map")
    refs = collections.defaultdict(lambda: collections.defaultdict(lambda: [0, 0]))
    try:
        img = datacheck.Image(dll, mapf)
        _, targets = datacheck.tu_targets(rel)
    except (SystemExit, Exception):  # noqa: BLE001
        return rel, {}
    syms = harness.map_symbols(mapf)
    new_starts = sorted(set(syms.values()))
    _, tva, text = harness.pe_text(dll)
    new_img = (img.base, img.base + 0x1000000)
    for va_s, name in targets:
        va = int(va_s, 16)
        if va not in matched and va not in differs:
            continue
        cand = [s for s in syms if name in s]
        if len(cand) > 1 and name in syms:
            cand = [name]
        if len(cand) != 1:
            continue
        sva = syms[cand[0]]
        try:
            o_end = next((f for f in starts if f > va), None)
            o = harness.func_insns(harness.orig_code(orig, va, o_end), va, o_end)
            n = harness.func_insns(text[sva - tva:], sva, next((v for v in new_starts if v > sva), None))
        except Exception:  # noqa: BLE001
            continue
        if not o or not n:
            continue
        pairs = []
        if va in matched:
            for x, y in zip(o, n):
                harness.same(harness.text(x, o[0].address, o[-1].address + o[-1].size),
                             harness.text(y, n[0].address, n[-1].address + n[-1].size), orig_img, new_img, pairs)
        else:
            pairs = [(a, b) for a, b, conf, *_ in datacheck.aligned_pairs(o, n, orig_img, new_img) if conf == "hi"]
        for a, b in set(pairs):
            if not IDENT[0] <= a < IDENT[1] or img.text[0] <= b < img.text[1]:
                continue
            sym, off = img.resolve(b)
            if sym is None or off > MAX_OFF or sym.startswith(SKIP_PREFIX):
                continue
            r = refs[sym][a - off]
            r[0] += off == 0
            r[1] += 1
    return rel, {s: dict(v) for s, v in refs.items()}


def harness_refs(jobs=8, refresh=False, quiet=False):
    """{our symbol: {game addr: [exact, total]}} over every TU's last harness build (cached per build)."""
    try:
        ledger = json.load(open(os.path.join(ROOT, "build", "progress.json")))
    except OSError:
        # a worktree without harness builds: no code-reference addresses, the other sources still apply
        if not quiet:
            print("portdatacheck: no build/progress.json (no harness builds here): skipping code references")
        return {}
    tus = ledger.get("files") or ledger
    try:
        cache = {} if refresh else json.load(open(REFS_CACHE))
    except (OSError, ValueError):
        cache = {}
    todo, keep = [], {}
    for rel, entry in sorted(tus.items()):
        if not isinstance(entry, dict) or "results" not in entry:
            continue
        outdir = os.path.join(ROOT, "build", "harness",
                              "src__" + os.path.splitext(rel)[0].replace("\\", "__").replace("/", "__"))
        dll = os.path.join(outdir, "case.dll")
        if not os.path.exists(dll) or not os.path.exists(os.path.join(outdir, "case.map")):
            continue
        key = f"{os.path.getmtime(dll):.0f}"
        c = cache.get(rel)
        if c and c.get("key") == key:
            keep[rel] = c
            continue
        matched = {int(k, 16) for k, v in entry["results"].items() if v == "MATCH"}
        differs = {int(k, 16) for k, v in entry["results"].items() if v == "differs"}
        todo.append(((rel, outdir, matched, differs), key))
    if todo:
        if not quiet:
            print(f"portdatacheck: reading {len(todo)} harness builds ({len(keep)} cached) ..", flush=True)
        keys = {j[0]: k for j, k in todo}
        with concurrent.futures.ProcessPoolExecutor(jobs) as ex:
            for rel, refs in ex.map(_tu_refs, [j for j, _ in todo], chunksize=4):
                keep[rel] = dict(key=keys[rel], refs={s: {f"{a:#x}": v for a, v in d.items()} for s, d in refs.items()})
        os.makedirs(os.path.dirname(REFS_CACHE), exist_ok=True)
        json.dump(keep, open(REFS_CACHE, "w"))
    out = collections.defaultdict(lambda: collections.defaultdict(lambda: [0, 0]))
    for rel, c in keep.items():
        for s, d in c["refs"].items():
            for a, (e, t) in d.items():
                r = out[s][int(a, 16)]
                r[0] += e
                r[1] += t
    return out


def ref_vote(votes):
    """(addr, support text, conflict) of a symbol's reference votes: exact (offset 0) votes first."""
    if not votes:
        return None, "", False
    ranked = sorted(votes.items(), key=lambda kv: (-kv[1][0], -kv[1][1]))
    a, (e, t) = ranked[0]
    conflict = len(ranked) > 1 and ranked[1][1][1] * 3 >= t
    alts = ",".join(f"{x:#x}:{v[1]}" for x, v in ranked[1:3])
    return a, f"{e}/{t}" + (f" alt {alts}" if alts else ""), conflict


# ---------------------------------------------------------------- game bytes

def xcu_writes():
    """{addr: (value, size)} of the evaluated .CRT$XCU writes (build/xcu_ref/portdata_xcu.cpp: tools/portxcu.py's
    reference table, a check input only; the port itself evaluates the initialisers at start-up, xcu1)."""
    path = os.path.join(ROOT, "build", "xcu_ref", "portdata_xcu.cpp")
    if not os.path.exists(path):
        import subprocess
        subprocess.run([sys.executable, os.path.join(ROOT, "tools", "portxcu.py")], capture_output=True, timeout=600)
    out = {}
    if os.path.exists(path):
        for m in re.finditer(r"\{(0x[0-9a-f]+)u, (0x[0-9a-f]+)u, (\d)\}", open(path).read()):
            if int(m.group(3)):
                out[int(m.group(1), 16)] = (int(m.group(2), 16), int(m.group(3)))
    return out


def reloc_sites():
    import repo_paths
    s = set()
    with open(repo_paths.build_map("relocs.csv"), newline="") as fh:
        for r in csv.DictReader(fh):
            if r["type"] == "DIR32" and r["kind"] == "data":
                s.add(int(r["site_va"], 16))
    return s


class Game:
    def __init__(self):
        from xbe import Xbe
        import repo_paths
        self.x = Xbe(repo_paths.orig("default.xbe"))
        self.xcu = xcu_writes()
        self.xcu_addrs = sorted(self.xcu)
        self.relocs = reloc_sites()

    def read(self, va, n):
        """(bytes, xcu writes, reloc dword offsets) of the game's object at start-up."""
        b = bytearray(n)
        try:
            raw = self.x.read_va(va, n)
            b[:len(raw)] = raw
        except ValueError:
            pass
        i = bisect.bisect_left(self.xcu_addrs, va - 3)
        nx = 0
        while i < len(self.xcu_addrs) and self.xcu_addrs[i] < va + n:
            a = self.xcu_addrs[i]
            v, sz = self.xcu[a]
            for k in range(sz):
                if 0 <= a - va + k < n:
                    b[a - va + k] = (v >> (8 * k)) & 0xFF
            nx += 1
            i += 1
        rel = {o for o in range(0, n - 3, 4) if va + o in self.relocs}
        return bytes(b), nx, rel


# ---------------------------------------------------------------- main

def origin_of(obj):
    if obj.startswith("data__porttraps"):
        return "trap"
    if obj.startswith(("data__standin_", "data__native_")):
        return "standin"
    if obj.startswith("data__"):
        return None
    if obj.startswith("port__"):
        return "port"
    if ":" in obj or not obj.endswith(".obj") or "__" not in obj:
        return None
    return "src"


_SRC_INDEX = {}


def source_of(obj):
    """The repo path a map object comes from (stand-ins: the src .cpp / header they were generated for)."""
    if not _SRC_INDEX:
        for top in ("src", "include"):
            for f in glob.glob(os.path.join(ROOT, top, "**", "*.*"), recursive=True):
                rel = os.path.relpath(f, ROOT).replace(os.sep, "/")
                _SRC_INDEX[re.sub(r"\W", "_", rel.split("/", 1)[1])] = rel
    if obj.startswith("data__standin_cpp_"):
        k = obj[len("data__standin_cpp_"):-4]
        return _SRC_INDEX.get(k, "standin:" + obj[:-4])
    if obj.startswith(("data__standin_", "data__native_")):
        k = re.sub(r"^data__(?:standin|native)_", "", obj[:-4])
        return _SRC_INDEX.get(k, "standin:" + obj[:-4])
    if obj.startswith("port__"):
        return obj[:-4].replace("__", "/")
    return "src/" + obj[:-4].replace("__", "/") + ".cpp"


def default_map():
    exe = os.environ.get("B3_PORT_EXE", "deburn3.exe")
    return os.path.join(ROOT, "build", "port", os.path.splitext(exe)[0] + ".map")


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--map", default=default_map())
    ap.add_argument("--exe")
    ap.add_argument("--jobs", type=int, default=8)
    ap.add_argument("--refresh-refs", action="store_true")
    ap.add_argument("--no-refs", action="store_true", help="skip the harness references (faster, fewer addresses)")
    ap.add_argument("--out", default=os.path.join(ROOT, "build", "reports", "portdatacheck.tsv"))
    ap.add_argument("--summary", action="store_true", help="print only the one-line summary")
    a = ap.parse_args()
    exe = a.exe or os.path.splitext(a.map)[0] + ".exe"
    rows = parse_map(a.map)
    pe = Pe(exe)

    # every symbol address per section (for sizes) and the absolute names (shared objects)
    by_sec = collections.defaultdict(list)
    absolute = collections.defaultdict(list)
    dyninit = set()
    for sec, va, sym, obj, static in rows:
        if obj == "<absolute>":
            i, q = ident_of(sym)
            if i and IDENT[0] <= va < IDENT[1]:
                absolute[va].append(q)
            continue
        if sec >= 2 and va >= 0x10000:
            by_sec[sec].append(va)
        m = re.match(r"\?\?__E\??([A-Za-z_]\w*)@", sym)
        if m:
            dyninit.add((m.group(1), obj))
    for s in by_sec:
        by_sec[s] = sorted(set(by_sec[s]))
    abs_addrs = sorted(absolute)

    # data traps: /alternatename sym = port_trap_N
    trap_syms = {}
    tp = os.path.join(ROOT, "build", "port", "data", "porttraps.cpp")
    if os.path.exists(tp):
        for m in re.finditer(r"/alternatename:(\S+?)=_(port_trap_\d+)\"", open(tp, encoding="utf-8").read()):
            trap_syms[m.group(2)] = m.group(1)

    cands = []
    seen = set()
    refs_n = 0
    for sec, va, sym, obj, static in rows:
        if sec < 3 or obj == "<absolute>":
            continue                           # .text / .xbox / absolute
        org = origin_of(obj)
        if not org:
            continue
        if org == "trap":
            m = re.match(r"_(port_trap_\d+)$", sym)
            if not m or m.group(1) not in trap_syms:
                continue
            gsym = trap_syms[m.group(1)]
        else:
            gsym = sym
        ident, qual = ident_of(gsym)
        if not ident or (sym, obj) in seen or re.match(r"_[A-Z_]", ident):
            continue                           # CRT / header-reserved names (_OptionsStorage)
        if re.search(r"@@[234]A[ABCD]", gsym):
            refs_n += 1                        # a reference (portbuild's static redirect): the storage is the XBE's
            continue
        seen.add((sym, obj))
        cands.append(dict(sec=sec, va=va, sym=gsym, obj=obj, static=static, origin=org, ident=ident, qual=qual))

    syms = symbols_csv()
    comments = comment_addresses({c["ident"] for c in cands})
    pext = port_externs()
    refs = {} if a.no_refs else harness_refs(a.jobs, a.refresh_refs, quiet=a.summary)
    fills = {}
    for f in glob.glob(os.path.join(ROOT, "build", "port", "data", "*.cpp")):
        for m in re.finditer(r"\{\(void \*\)&([\w:]+), (0x[0-9a-f]+)u, sizeof", open(f, encoding="utf-8",
                                                                                       errors="replace").read()):
            fills[(m.group(1).split("::")[-1], f)] = int(m.group(2), 16)
    fill_idents = {k[0]: v for k, v in fills.items()}
    game = Game()

    out = []
    statics_seen = {}
    for c in cands:
        ident, qual = c["ident"], c["qual"]
        note = ""
        src = []           # (addr, how, where)
        own = source_of(c["obj"])
        cm = comments.get(ident, [])
        # the owning file's declaration first, then other files' (statics: the owning file only; symbols.csv names
        # are not unique across TUs' statics: kPanelX is 0x570E28 in onscreenkeyboard.cpp, 0x57119C in C_vt_003AB5C8)
        for addr, how, where in sorted(cm, key=lambda t: (not t[2].startswith(own), t[1] == "harness", t[1] == "above")):
            if c["static"] and not where.startswith(own):
                continue
            src.append((addr, "own-" + how if where.startswith(own) and how != "harness" else how, where))
        if qual in syms and not (c["static"] and any(s[1] == "own-comment" for s in src)):
            src.append((syms[qual], "symbols.csv", qual))
        elif ident in syms and not c["static"]:
            src.append((syms[ident], "symbols.csv", ident))
        if ident in pext and not c["static"]:
            src.append((pext[ident], "port-extern", ""))
        votes = refs.get(c["sym"]) if not c["static"] else None
        ra, rsup, rconf = ref_vote(votes or {})
        if ra is not None:
            src.append((ra, "refs", rsup))
        na = name_address(ident)
        if na:
            src.append((na, "name", ""))
        src = [s for s in src if IDENT[0] <= s[0] < IDENT[1]]
        order = ["own-comment", "symbols.csv", "comment", "port-extern", "refs", "own-above", "above", "name",
                 "harness"]
        src.sort(key=lambda s: order.index(s[1]))
        addr = src[0][0] if src else None
        how = src[0][1] if src else ""
        distinct = sorted({s[0] for s in src if s[1] != "harness"})
        conflict = len(distinct) > 1 or rconf
        # size: scalar type, else the gap to the next symbol of its section, clipped at the next known game object
        secl = by_sec[c["sec"]]
        k = bisect.bisect_right(secl, c["va"])
        gap = (secl[k] - c["va"]) if k < len(secl) else 0x100
        size = scalar_size(c["sym"]) or min(gap, 0x4000)
        if addr is not None:
            j = bisect.bisect_right(abs_addrs, addr)
            if j < len(abs_addrs):
                size = min(size, abs_addrs[j] - addr)
            size = max(size, 1)
        port = pe.read(c["va"], size) or b""
        shared = ""
        cls, note = "UNKNOWN", ""
        if addr is not None:
            gb, nx, relocs = game.read(addr, size)
            gz = not any(gb)
            pz = not any(port)
            names = [n for n in absolute.get(addr, []) if n.split("::")[-1] != ident]
            shared = ",".join(sorted(set(names))[:4])

            def same():
                for o in range(0, size, 4):
                    g4, p4 = gb[o:o + 4], port[o:o + 4]
                    if o in relocs:
                        if any(g4) != any(p4):
                            return False
                    elif g4 != p4:
                        return False
                return True
            if ident in fill_idents and c["origin"] == "standin":
                cls = "FILLED"
                if fill_idents[ident] != addr:
                    conflict = True
                    note = f"filled from {fill_idents[ident]:#x}; "
            elif gz:
                cls = "BSS" if pz else "PORTVAL"
            elif same():
                cls = "SAME"
            elif (ident, c["obj"]) in dyninit:
                cls = "DYNINIT"
            elif pz:
                cls = "BUG"
            else:
                cls = "DIFFERS"
            if cls in ("BUG", "DIFFERS") and how in ("above", "own-above", "harness"):
                cls += "?"                     # only a comment line above (often another object's) / a harness file
            nz = sum(1 for x in gb if x)
            note += f"game {nz}/{size} non-zero bytes" + (f", {nx} xcu writes" if nx else "") + \
                (f", game {gb[:16].hex()}" if not gz else "") + \
                (f", port {port[:16].hex()}" if cls in ("DIFFERS", "PORTVAL") else "")
        elif c["origin"] == "port":
            continue                           # the port's own globals
        elif c["static"]:
            cls = "LOCAL"                      # a src / header static without an address: its value is the src's
        key = (c["sym"], cls, addr) if c["static"] else None
        if key and key in statics_seen:
            statics_seen[key]["count"] += 1
            continue
        row = dict(cls=cls, ident=qual, addr=f"{addr:#x}" if addr is not None else "", how=how,
                   conflict="yes" if conflict else "", size=size, origin=c["origin"],
                   static="static" if c["static"] else "", source=own, shared=shared,
                   sources="; ".join(f"{s[1]} {s[0]:#x}" + (f" ({s[2]})" if s[2] else "") for s in src[:5]),
                   symbol=c["sym"], note=note, count=1)
        if key:
            statics_seen[key] = row
        out.append(row)

    # two port-side copies of one Xbox object (a src static and a stand-in: s_signStyle / g_bfSignStyle 0x54F510)
    placed = sorted(((int(r["addr"], 16), r) for r in out if r["addr"]), key=lambda t: t[0])
    for i, (a0, r0) in enumerate(placed):
        for a1, r1 in placed[i + 1:]:
            if a1 >= a0 + int(r0["size"]):
                break
            if (r1["ident"], r1["source"]) == (r0["ident"], r0["source"]):
                continue
            for x, y in ((r0, r1), (r1, r0)):
                tag = f"port:{y['ident']}"
                if tag not in x["shared"]:
                    x["shared"] = ",".join(t for t in (x["shared"], tag) if t)
    rank = ["BUG", "DIFFERS", "BUG?", "DIFFERS?", "UNKNOWN", "DYNINIT", "PORTVAL", "FILLED", "SAME", "BSS", "LOCAL"]
    out.sort(key=lambda r: (rank.index(r["cls"]), r["origin"], r["source"], r["ident"]))
    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    cols = ["cls", "ident", "addr", "how", "conflict", "size", "origin", "static", "count", "source", "shared",
            "sources", "note", "symbol"]
    with open(a.out, "w", newline="", encoding="utf-8") as fh:
        w = csv.writer(fh, delimiter="\t", lineterminator="\n")
        w.writerow(cols)
        for r in out:
            w.writerow([r[k] for k in cols])
    counts = collections.Counter(r["cls"] for r in out)
    split = sum(1 for r in out if r["shared"])
    line = (f"portdatacheck: {len(out)} port-side game globals: " +
            ", ".join(f"{k} {counts[k]}" for k in rank if counts[k]) +
            f"; {split} split (another name of the object is absolute or port-side); {refs_n} statics redirected "
            f"to the XBE -> {os.path.relpath(a.out, ROOT)}")
    print(line)
    if not a.summary:
        for r in out:
            if r["shared"] and r["cls"] != "LOCAL":
                print(f"  split   {r['addr']:>9s} {r['ident'][:40]:40s} {r['cls']:7s} {r['source'][:45]}  "
                      f"shared with {r['shared'][:60]}")
        by = collections.Counter((r["cls"], r["origin"]) for r in out)
        print("  by origin: " + ", ".join(f"{c}/{o} {n}" for (c, o), n in sorted(by.items(), key=lambda kv: (
            rank.index(kv[0][0]), kv[0][1]))))
        for r in out:
            if r["cls"] in ("BUG", "DIFFERS", "BUG?", "DIFFERS?"):
                print(f"  {r['cls']:7s} {r['addr']:>9s} {r['ident'][:40]:40s} {r['origin']:7s} {r['how']:11s} "
                      f"{r['source'][:50]}  {r['note'][:70]}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
