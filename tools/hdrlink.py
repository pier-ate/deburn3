"""(q1x) The header constants (include/core/consts, config/xcu/header_profiles.csv) in the whole-program link and in the final link.
See docs/research/header-constants.md "The switch" and "q1x".

The switch is history (q21x): every file of src/ with a row in header_profiles.csv has its include lines itself (tools/oldnames_out.py), so the header
constants are always in the link. What is left of it: tools/ltcgfull.py passes /DB3_HEADER_CONSTS to those files ($B3_HEADER_CONSTS=0 leaves the
define out; nothing depends on it there, B3_WHOLE_PROGRAM shuts core/consts/barrier.h too) and writes "header_consts" into its json.

usage:
  python tools/hdrlink.py measure DIR [-v] [--json F]   a finished ltcgfull / relink / finallink directory against the XBE: start-up
                                                        functions per file (code, order), .bss order and offsets, const runs, which copy
                                                        of a constant the code reads
  python tools/hdrlink.py startup DIR                   (q36x) every start-up function of a link compared whole with the game's, addresses
                                                        masked; exit 1 if one differs (tools/tiepads.py asks the same)
  python tools/hdrlink.py final DIR                   after finallink.py --own-inits --data-redirect and finaldiff.py: our start-up functions
                                                        byte by byte, and what the functions with moved data addresses read

In the final link (tools/finallink.py --own-inits) init_plan() finds which of the game's start-up functions our objects produce; only the
others are carried over. With --data-redirect data_pairs() gives finaldata.py the game's address of every derived constant (paired through
the start-up functions that store them) and of the constants in the const runs.
"""
import bisect
import collections
import csv
import json
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repo_paths  # noqa: E402

ROOT = repo_paths.ROOT
ALIAS = {}              # normalised path of a scratch copy -> the TU (path under src/ without .cpp) it stands for (relink.py)
INIT_CODE = (0x257580, 0x2CC1F0)        # the start-up functions; g_game's atexit function 0x2CC1F0 follows (.text$yd)
XCU = 0x3B2390                          # their table
CONST_BLOCK = (0x3830E8, 0x3AA000)
GAME_DATA = (0x36BA10, 0x76B940)        # .rdata behind the kernel thunks, .data and its zeros: finallink.py's data blob
D3D_POOL = (0x35BF1C, 0x35BEE0, 0x35BF14)       # 64, 0.53125, -8: read by game code, but in D3D's own part of the image
_ROWS = None


# ---------------------------------------------------------------- the switch
def enabled():
    return os.environ.get("B3_HEADER_CONSTS", "1") not in ("", "0")


def norm(p):
    return os.path.normcase(os.path.abspath(p))


def rows():
    """{TU (path under src/ without .cpp): row of config/xcu/header_profiles.csv}, one file per row. The file of a row is the one
    config/xcu/link_order.csv names (tools/filerows.py), not the table's own `src` column: that lists a file for every row it still holds
    functions of, and the last of them won (i35on: 41 files with another row's headers, 15 functions lost in the whole-program link)."""
    global _ROWS
    if _ROWS is None:
        _ROWS = {}
        with open(os.path.join(ROOT, "config", "xcu", "header_profiles.csv"), encoding="utf-8") as f:
            prof = {r["row"]: r for r in csv.DictReader(f)}
        with open(os.path.join(ROOT, "config", "xcu", "link_order.csv"), encoding="utf-8") as f:
            for q in csv.DictReader(f):
                if q["row"] in prof and q["src"] and os.path.exists(os.path.join(ROOT, q["src"])):
                    _ROWS[q["src"][4:-4]] = prof[q["row"]]
                m = re.match(r"start-up segment (\d+), behind row (\d+), headers ([\w ]+)", q["note"] or "")
                if m and q["src"]:              # (q25x) a file without header constants in .rdata, so without a row in header_profiles.csv
                    _ROWS[q["src"][4:-4]] = dict.fromkeys(next(iter(prof.values())), "") | {
                        "row": m.group(2) + ".5", "segment": m.group(1), "headers": m.group(3), "src": q["src"], "own_inits": "0", "own_consts": "0"}
    return _ROWS


def tu_of(src):
    """TU of a source file: its path under src/ without .cpp, or what ALIAS says for a scratch copy; None outside src/."""
    if norm(src) in ALIAS:
        return ALIAS[norm(src)]
    rel = os.path.relpath(src, os.path.join(ROOT, "src")).replace("\\", "/")
    return None if rel.startswith("..") else os.path.splitext(rel)[0]


OWN_INCLUDE = re.compile(r'^\s*#\s*include\s+"core/consts/', re.M)


def cl_flags(src):
    """Extra compiler flags of a source file: the define for a file with a row, [] for the others or with $B3_HEADER_CONSTS=0. A file
    with a row and without include lines of its own is an error (q21x: tools/oldnames_out.py --check; no forced include any more)."""
    tu = tu_of(src) if enabled() else None
    if rows().get(tu) is None:
        return []
    with open(src, encoding="utf-8", errors="replace") as f:
        if not OWN_INCLUDE.search(f.read()):
            print("hdrlink: %s has a row in config/xcu/link_order.csv and no core/consts include lines (python tools/oldnames_out.py src/%s.cpp --apply)" % (src, tu))
    return ["-DB3_HEADER_CONSTS"]


def follow(snap):
    """The switch as the ltcgfull run `snap` had it ("header_consts" of its json), unless $B3_HEADER_CONSTS is set."""
    if "B3_HEADER_CONSTS" not in os.environ:
        try:
            with open(os.path.join(snap, "ltcgfull.json")) as f:
                os.environ["B3_HEADER_CONSTS"] = "1" if json.load(f).get("header_consts") else "0"
        except (OSError, ValueError):
            pass


# ---------------------------------------------------------------- images
class Image:
    """A linked PE file and its map: rd(va, n), secs [(name, va, bytes)], xcu (its start-up functions, in table order)."""

    def __init__(self, pe, mapf):
        b = open(pe, "rb").read()
        o = struct.unpack_from("<I", b, 0x3C)[0]
        n, opt = struct.unpack_from("<H", b, o + 6)[0], struct.unpack_from("<H", b, o + 20)[0]
        self.base = struct.unpack_from("<I", b, o + 52)[0]
        self.path, self.secs = pe, []
        for i in range(n):
            q = o + 24 + opt + 40 * i
            vs, a, rs, ro = struct.unpack_from("<IIII", b, q + 8)
            c = b[ro:ro + min(rs, vs) if vs else ro + rs]
            self.secs.append((b[q:q + 8].rstrip(b"\0").decode(), self.base + a, c + bytes(max(vs - len(c), 0))))
        self.groups = []            # (contribution group name, va, size)
        with open(mapf, errors="replace") as f:
            for l in f:
                m = re.match(r"\s*([0-9a-f]{4}):([0-9a-f]{8}) ([0-9a-f]{8})H (\S+)", l)
                if m:
                    self.groups.append((m.group(4), self.secs[int(m.group(1), 16) - 1][1] + int(m.group(2), 16), int(m.group(3), 16)))
                elif self.groups and "Publics by Value" in l:
                    break
        self.xcu = []
        for g, a, n in self.groups:
            if g == ".CRT$XCU":
                self.xcu += [v for v in struct.unpack("<%dI" % (n // 4), self.rd(a, n // 4 * 4)) if v]

    def rd(self, va, n):
        for _s, a, c in self.secs:
            if a <= va < a + len(c):
                q = c[va - a:va - a + n]
                return q + bytes(n - len(q))
        return bytes(n)

    def section(self, name):
        return next(((a, c) for s, a, c in self.secs if s == name), (0, b""))


def image_of(d):
    """Image of a link directory: ltcgfull / relink (game.dll) or finallink (default.exe)."""
    for e, m in (("game.dll", "game.map"), ("default.exe", "default.map")):
        if os.path.exists(os.path.join(d, e)):
            return Image(os.path.join(d, e), os.path.join(d, m))
    raise SystemExit("no linked image in " + d)


# ---------------------------------------------------------------- start-up functions
ADDR = re.compile(r"0x[0-9a-f]{5,8}\b")


def code_key(H, text):
    """A start-up function's instructions without addresses: hdrconsts.key plus calls, jumps and address immediates masked."""
    return ADDR.sub("A", H.key(text))


def header_forms(H, G):
    """{header: [key of each of its start-up functions, in order]}, read from the game's files that consist of headers only."""
    out = {}
    for r in H.load():
        if not r["segment"] or r["segment"] == "0" or int(r["own_inits"]):
            continue
        hs = [h for h in r["headers"].split() if h in H.CNT]
        a, b = G.seg[int(r["segment"])]
        if all(h in out for h in hs) or b - a + 1 != sum(H.CNT[h] for h in hs):
            continue
        keys = [H.key(t) for t, _ in H.inits(G.rd, G.tab[a:b + 1])]
        k = 0
        for h in hs:
            out.setdefault(h, keys[k:k + H.CNT[h]])
            k += H.CNT[h]
    return out


def split_table(keys, want, limit=400):
    """Cut our start-up table into files by its contents (the map gives every _$E<number> of one name the same object, so it cannot tell).
    keys: hdrconsts.key of each entry; want: [(tu, [key of each header function of its row])] in link order. A file's header functions are
    found in order; what stands behind the last of them, up to the next file's first, counts as the file's own.
    Returns ({tu: [our index of each, None if missing]}, {tu: (first index, end index)})."""
    per, at = collections.OrderedDict(), 0
    for tu, ks in want:
        for k in ks:
            j = next((j for j in range(at, min(len(keys), at + limit)) if keys[j] == k), None)
            per.setdefault(tu, []).append(j)
            at = at if j is None else j + 1
    starts = [(min(q for q in v if q is not None), tu) for tu, v in per.items() if any(q is not None for q in v)]
    return per, {tu: (a, b) for (a, tu), (b, _t) in zip(starts, starts[1:] + [(len(keys), None)])}


def lcs(a, b):
    """[(i, j)] of a longest common subsequence of two short lists."""
    n, m = len(a), len(b)
    L = [[0] * (m + 1) for _ in range(n + 1)]
    for i in range(n - 1, -1, -1):
        for j in range(m - 1, -1, -1):
            L[i][j] = L[i + 1][j + 1] + 1 if a[i] == b[j] else max(L[i + 1][j], L[i][j + 1])
    i = j = 0
    out = []
    while i < n and j < m:
        if a[i] == b[j]:
            out.append((i, j))
            i, j = i + 1, j + 1
        elif L[i + 1][j] >= L[i][j + 1]:
            i += 1
        else:
            j += 1
    return out


_KNOWN = {}


def link_files(names):
    """[(tu, row or None)] of object file names in link order (only objects of files under src/)."""
    known = _KNOWN
    if not known:
        for base, _dirs, fs in os.walk(os.path.join(ROOT, "src")):
            for f in fs:
                if f.endswith(".cpp"):
                    tu = os.path.relpath(os.path.join(base, f), os.path.join(ROOT, "src")).replace("\\", "/")[:-4]
                    known[tu.replace("/", "__").lower()] = tu
    out = []
    for b in names:
        k = os.path.basename(b.replace("\\", "/"))[:-4].lower()
        while k not in known and k.startswith("rep_") and "__" in k:     # (q25x) `while`: a replaced object that is replaced again keeps both names
            k = k.split("__", 1)[1]
        if k not in known and k.startswith("add_"):       # (q25x) add_<file>__<the object in front>: its own name is the first part
            own = [q for q in known if q.rpartition("__")[2] == k[4:].split("__", 1)[0]]
            if len(own) > 1:                                # two sources of that name: the one without an object of its own
                have = [os.path.basename(n.replace("\\", "/"))[:-4].lower() for n in names]
                own = [q for q in own if not any(n == q or n.startswith("rep_") and n.endswith("__" + q) for n in have)]
            k = own[0] if len(own) == 1 else k
        if k in known:
            out.append((known[k], rows().get(known[k])))
    return out


class Startup:
    """Our start-up functions paired with the game's, file by file."""

    def __init__(self, img, files):
        import hdrconsts as H
        self.H, self.G, self.img, self.files = H, H.Game(), img, files
        self.bodies = H.inits(img.rd, img.xcu)
        forms = header_forms(H, self.G)
        # segment 0 is g_game's own file: its derived constants stand in front of the barrier and are plain data, here as in the game
        self.per, self.parts = split_table([H.key(t) for t, _ in self.bodies], [
            (tu, [k for h in r["headers"].split() for k in forms.get(h, ())]) for tu, r in files if r and r["segment"] not in ("", "0")])
        first = min([p[0] for p in self.parts.values()] or [len(self.bodies)])
        self.parts.update({tu: (0, first) for tu, r in files if r and r["segment"] == "0"})
        self.pairs = {}             # game entry -> our entry
        self.header = set()         # game entries of header constants among them
        self.game = {}              # tu -> the game's bodies of its segment
        for tu, row in files:
            if not row or not row["segment"]:
                continue
            a, b = self.G.seg[int(row["segment"])]
            B = self.game[tu] = H.inits(self.G.rd, self.G.tab[a:b + 1])
            lo, hi = self.parts.get(tu, (0, 0))
            for i, j in lcs([code_key(H, t) for t, _ in B], [code_key(H, t) for t, _ in self.bodies[lo:hi]]):
                self.pairs[a + i] = lo + j
            mine = {j for j in self.per.get(tu, ()) if j is not None}
            self.header |= {a + i for i in range(len(B)) if self.pairs.get(a + i) in mine}


def startup_text(rd, va, lo, hi):
    """The instructions of a start-up function up to its ret, addresses inside the image [lo, hi) masked; other numbers (float bits too) stay."""
    import capstone
    md, out, n = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32), [], 0x100
    word = re.compile(r"0x[0-9a-f]+")
    while True:
        out = []
        for q in md.disasm(rd(va, n), va):
            out.append(q.mnemonic + " " + word.sub(lambda m: "A" if lo <= int(m.group(), 16) < hi else m.group(), q.op_str))
            if q.mnemonic in ("ret", "jmp"):
                return out
        if n >= 0x8000:
            return out
        n *= 4


def startup_wrong(d):
    """[(tu, game address, our address or None, first differing instruction)] of the start-up functions of a link that are not the game's, compared whole
    (q36x). The pairing itself stops at 128 instructions: it calls 0x2BF270 (615 of them) equal when the link has crossed two registers in it."""
    img = image_of(d)
    files = link_files(snapshot_order(d))
    S, out = Startup(img, files), []
    top = max(a + len(c) for _s, a, c in img.secs)
    for tu, row in files:
        if tu not in S.game:
            continue
        a, b = S.G.seg[int(row["segment"])]
        for q in range(a, b + 1):
            va = S.G.tab[q]
            if q not in S.pairs:
                out.append((tu, va, None, "missing"))
                continue
            ours = img.xcu[S.pairs[q]]
            x, y = startup_text(S.G.rd, va, 0x10000, 0x780000), startup_text(img.rd, ours, img.base, top)
            if x != y:
                k = next((i for i, (p, r) in enumerate(zip(x, y)) if p != r), min(len(x), len(y)))
                out.append((tu, va, ours, "instruction %d: %s | ours %s" % (k, (x + ["-"])[k] if k <= len(x) else "-", (y + ["-"])[k] if k <= len(y) else "-")))
    return out


def measure(d, verbose=False):
    """Numbers of a finished link directory against the XBE; prints them and returns a dict."""
    img = image_of(d)
    files = link_files(snapshot_order(d))
    S = Startup(img, files)
    G, H = S.G, S.H
    c, bad = collections.OrderedDict(), []

    def add(k, n=1):
        c[k] = c.get(k, 0) + n
    add("files of src/ on the link line", len(files))
    add("files with a row", sum(1 for _t, r in files if r))
    add("entries of our start-up table (the game: %d)" % len(G.tab), len(img.xcu))
    add("  of header constants: expected", sum(len(v) for v in S.per.values()))
    add("  of header constants: found, in order", sum(1 for v in S.per.values() for j in v if j is not None))
    add("  equal to the game's (code, order within the file)", len(S.pairs))
    add("    of them header constants", len(S.header))
    for tu, row in files:
        if tu not in S.per or not row["segment"]:
            continue
        a, b = G.seg[int(row["segment"])]
        B, mine = S.game[tu], [j for j in S.per[tu]]
        add("files with header start-up functions")
        hit = [(q - a, S.pairs[q]) for q in range(a, b + 1) if q in S.header]
        if len(hit) != len(mine):
            bad.append((tu, row["segment"], "start-up %d of %d" % (len(hit), len(mine))))
            continue
        add("  all of them equal, in order")
        oa, ob = sorted(range(len(hit)), key=lambda i: S.bodies[hit[i][1]][1][0]), sorted(range(len(hit)), key=lambda i: B[hit[i][0]][1][0])
        if oa == ob:
            add("  their .bss order the game's")
        else:
            bad.append((tu, row["segment"], ".bss order"))
        la, lb = min(S.bodies[j][1][0] for _q, j in hit), min(B[q][1][0] for q, _j in hit)
        if all(S.bodies[j][1][0] - la == B[q][1][0] - lb for q, j in hit):
            add("  every .bss offset the game's")
        if len(B) == len(hit) == S.parts[tu][1] - S.parts[tu][0]:
            add("  whole start-up segment equal, nothing missing or added")
    # const runs
    runs = const_runs(img, H, files, 0)
    for q in runs:
        add("const runs in our .rdata, paired with the files")
        add("  every dword the game's", int(q["ours"] == q["game"]))
        add("  ours without a wrong dword (the rest is the file's own)", int(len(q["pairs"]) == len(q["ours"])))
        add("  dwords in the game's runs of these files", len(q["game"]))
        add("  dwords of ours at the right place in the order", len(q["pairs"]))
        add("  dwords of ours the game does not have there", len(q["ours"]) - len(q["pairs"]))
    for k, n in reads(img, S, runs, verbose).items():
        add(k, n)
    for k, v in c.items():
        print("  %7d  %s" % (v, k))
    print("  differ (%d): %s" % (len(bad), bad[:20]))
    if verbose:
        for tu, row in files:           # what the files have besides the header constants; a file without a row counts with the one in front
            if tu in S.game:
                a, (lo, hi) = G.seg[int(row["segment"])][0], S.parts.get(tu, (0, 0))
                left = [q for q in range(a, a + len(S.game[tu])) if q not in S.pairs]
                more = hi - lo - sum(1 for q in range(a, a + len(S.game[tu])) if q in S.pairs)
                if left or more:
                    print("   start-up %s segment %s: %d of the game's %d missing, %d of ours without a counterpart; first missing: %s" % (
                        tu, row["segment"], len(left), len(S.game[tu]), more, "; ".join(S.game[tu][left[0] - a][0])[:150] if left else "-"))
        for q in runs:
            if len(q["pairs"]) != len(q["ours"]):
                left = [H.tok(v) for i, v in enumerate(q["ours"]) if i not in {j for _i, j in q["pairs"]}]
                print("   run", q["tu"], "row", q["row"], "not in the game's:", " ".join(left[:20]))
    return dict(counts=dict(c), differ=bad)


# ---------------------------------------------------------------- const runs
def const_runs(img, H, files, lo):
    """Our const runs (at or behind address lo) paired with the rows of the files, in link order:
    [dict(tu, row, va, game, ours, pairs [(index in the game's run, index in ours)])]"""
    G = H.Game()
    T = [(tu, r) for tu, r in files if r and r["const_va"]]
    out = []
    a0, ro = img.section(".rdata")
    off = max(lo - a0, 0) // 4 * 4
    w = struct.unpack("<%dI" % ((len(ro) - off) // 4), ro[off:off + (len(ro) - off) // 4 * 4])
    runs = H.split_runs(list(w))
    if len(runs) != len(T):
        print("  %d const runs in our .rdata for %d files with a row" % (len(runs), len(T)))
    for (tu, r), (a, b) in zip(T, runs):
        x0, x1 = int(r["const_va"], 16), int(r["const_end"], 16)
        xw = struct.unpack("<%dI" % ((x1 - x0) // 4), G.rd(x0, x1 - x0))
        q = w[a:min(b, a + 400 + len(xw))]
        if (tu, r) == T[-1]:            # behind the last run stands the rest of .rdata
            q = q[:len(xw)]
        out.append(dict(tu=tu, row=r["row"], va=a0 + off + 4 * a, game_va=x0, game=xw, ours=q, pairs=lcs(xw[:600], q[:600])))
    return out


def reads(img, S, runs, verbose=False):
    """Which copy of a float value the code reads: the value's address in the game (finaldata.float_reads: one per value) against ours.
    The first function LTCG compiles that reads a value decides: by name, that constant; as a literal, the pool; all others follow."""
    import finaldata
    from xbe import Xbe
    want = finaldata.float_reads(Xbe(repo_paths.orig("default.xbe")))
    for a in D3D_POOL:                  # pool constants the linker took from a library's object
        want[S.G.rd(a, 4)] = a
    pe = finaldata.Pe(img.path)
    here = collections.defaultdict(collections.Counter)
    consts = [(a, a + len(c)) for s, a, c in img.secs if s in (".rdata", "D3D", "XGRPH")]
    tx = next((a, a + len(c)) for s, a, c in img.secs if s == ".text")
    raw = [(img.base + rva, raw_, rsize) for _n, _v, rva, rsize, raw_ in pe.secs]
    for fo in pe.highlow_sites():
        v = struct.unpack_from("<I", pe.d, fo)[0]
        b = pe.d[fo - 4:fo]
        if v % 4 == 0 and any(lo <= v < hi for lo, hi in consts) and b[3] & 0xC7 == 5 and (b[:2] == b"\xf3\x0f" or b[1:3] in (b"\x0f\x2e", b"\x0f\x2f")):
            va = next((a + fo - r for a, r, n in raw if r <= fo < r + n), 0)
            if tx[0] <= va < tx[1]:
                here[img.rd(v, 4)][v] += 1
    place = {}                          # address in one of our const runs -> the game's address of the same constant
    inrun = {}
    for q in runs:
        inrun.update({q["va"] + 4 * j: q["tu"] for j in range(len(q["ours"]))})
        place.update({q["va"] + 4 * j: q["game_va"] + 4 * i for i, j in q["pairs"]})
    c = collections.OrderedDict()
    blk = {v: a for v, a in want.items() if CONST_BLOCK[0] <= a < CONST_BLOCK[1]}
    c["float values the game's code reads from the const block"] = len(blk)
    c["  ours reads them from a const run"] = sum(1 for v in blk if v in here and any(a in inrun for a in here[v]))
    c["  ours reads them at the same file's copy, and only there"] = sum(1 for v, a in blk.items() if v in here and [place.get(q) for q in here[v]] == [a])
    c["float values the game's code reads elsewhere (pool, strings)"] = len(want) - len(blk)
    c["  ours reads them from a const run after all"] = sum(1 for v in want if v not in blk and v in here and any(a in inrun for a in here[v]))
    if verbose:
        T = sorted((int(r["const_va"], 16), int(r["const_end"], 16), r["src"][4:-4] or "row " + r["row"]) for r in S.H.load())
        for v, a in sorted(want.items(), key=lambda q: q[1]):
            r = T[bisect.bisect_right([t[0] for t in T], a) - 1]
            game = "constant of %s" % r[2] if v in blk and r[0] <= a < r[1] else "the pool"
            ours = " + ".join(sorted({"constant of %s" % inrun[q] if q in inrun else "the pool" for q in here.get(v, ())})) or "nowhere"
            if game != ours:
                print("   value %s: the game reads %s (%#x), ours %s" % (S.H.tok(struct.unpack("<I", v)[0]), game, a, ours))
    return c


# ---------------------------------------------------------------- the final link
class Plan:
    """What tools/finallink.py --own-inits carries over of the start-up code: files [(TU, row)] in link order; pieces, each a list of
    neighbouring start-up functions of the game that our objects do not produce; hits, the addresses of those they do; cut, those left out."""

    def __init__(self, files):
        self.files, self.pieces, self.hits, self.cut, self.next = files, [], set(), set(), {}

    def size(self, p):
        return self.next[p[-1]] - p[0] if p else 0


def init_plan(exe, mapf, objs, init_cut=0):
    """The plan for a first link of the same objects (its image and map). Our functions and the pieces together must not be longer than
    the game's (nor than that less init_cut): whole functions are taken off the ends of the longest pieces until they fit. A linker puts
    native contributions of .text$yc in front of LTCG's, so none of these functions can lie at the game's address yet."""
    p = Plan(link_files(objs))
    img = Image(exe, mapf)
    S = Startup(img, p.files)
    tab = S.G.tab
    p.next = dict(zip(sorted(tab), sorted(tab)[1:] + [INIT_CODE[1]]))
    p.hits = {tab[q] for q in S.pairs}
    for q, va in enumerate(tab):
        if q in S.pairs:
            continue
        if p.pieces and p.next[p.pieces[-1][-1]] == va:
            p.pieces[-1].append(va)
        else:
            p.pieces.append([va])
    a, n = next((a, n) for g, a, n in img.groups if g == ".text$yc")
    yc = [v for v in img.xcu if a <= v < a + n]          # not the handful of the native libraries, which lie in .text
    ours = min(max(yc) + 0x40, a + n) - min(yc)
    over = ours + sum(p.size(q) for q in p.pieces) - (INIT_CODE[1] - INIT_CODE[0]) + init_cut
    while over > 0 and any(p.pieces):
        q = max(p.pieces, key=p.size)
        n = p.size(q)
        p.cut.add(q.pop())
        over -= n - p.size(q)
    p.pieces = sorted((q for q in p.pieces if q), key=p.size)
    print("start-up code: %d of the game's %d functions come from our objects (%d of header constants; ours: %d functions, %#x bytes); carried over: "
          "%d in %d pieces, %#x bytes; left out for lack of room: %d" % (len(p.hits), len(tab), len(S.header), len(img.xcu), ours,
          sum(map(len, p.pieces)), len(p.pieces), sum(map(p.size, p.pieces)), len(p.cut)), flush=True)
    return p


def init_regions(plan, chars):
    """The blob regions of the plan's pieces; the longest one has the name of the whole blob, which finallink.py may shorten further."""
    names = ["g_%06x" % q[0] for q in plan.pieces[:-1]] + ["xcu_init"]
    return [dict(name=n, sec=".text$yc", start=q[0], end=plan.next[q[-1]], chars=chars, align=16) for n, q in zip(names, plan.pieces)]


def keep_reloc(plan, r):
    """False for the start-up table's pointers to functions that are not carried over: the word keeps the game's address, which is right
    once our function lies there."""
    return not (r[2] in plan.hits or r[2] in plan.cut or r[2] == INIT_CODE[1])


def blob_shift(mapf):
    """Our address less the game's of the data blob (its _d_<va> labels)."""
    with open(mapf, errors="replace") as f:
        for l in f:
            m = re.match(r"\s*[0-9a-f]{4}:[0-9a-f]{8}\s+_d_([0-9a-f]{8})\s+([0-9a-f]{8})", l)
            if m and GAME_DATA[0] <= int(m.group(1), 16) < GAME_DATA[1]:
                return int(m.group(2), 16) - int(m.group(1), 16)
    raise SystemExit("no _d_ label in " + mapf)


def data_pairs(out_dir, plan):
    """For finaldata.redirect: [(our address, size, the game's address, label)] of what the start-up functions store (derived constants,
    paired through these functions) and of the constants in the const runs (paired within their file). The map has no names for either."""
    img = image_of(out_dir)
    S = Startup(img, plan.files)
    out = {}
    for q, j in S.pairs.items():
        for x, y in zip(S.bodies[j][1], S.H.inits(S.G.rd, [S.G.tab[q]])[0][1]):
            out.setdefault(x, (x, 4, y, "start-up %d" % q))
    behind = GAME_DATA[1] + blob_shift(os.path.join(out_dir, "default.map"))        # the game's own runs lie in the blob in front
    if img.section("B3COPY")[0]:                # (q26x) finallink.py --own-data: no copy in front; ours begin where the library data ends
        behind += CONST_BLOCK[0] - 0x100 - GAME_DATA[1]
    for r in const_runs(img, S.H, plan.files, behind):
        for i, j in r["pairs"]:
            x = r["va"] + 4 * j
            out.setdefault(x, (x, 4, r["game_va"] + 4 * i, "const %s" % r["tu"]))
    with open(os.path.join(out_dir, "startup_pairs.csv"), "w", newline="") as f:         # for final(): the redirect hides what pairs them
        w = csv.writer(f)
        w.writerow(["game", "ours", "kind"])
        w.writerows([("0x%08X" % S.G.tab[q], "0x%08X" % img.xcu[j], "header" if q in S.header else "own") for q, j in sorted(S.pairs.items())])
    return sorted(out.values())


def startup_size(x, va):
    """Bytes of a start-up function up to its last ret."""
    import capstone
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    n = 0
    for q in md.disasm(x.read_va(va, 0x2000), va):
        n = q.address + q.size - va
        if q.mnemonic == "ret":
            break
    return n


def final(d):
    """After finallink.py --own-inits --data-redirect and finaldiff.py in directory d: our start-up functions against the game's bytes, and
    what kind of data the game functions with a moved data address read."""
    import finaldiff
    from xbe import Xbe
    game, ours = Xbe(repo_paths.orig("default.xbe")), Xbe(os.path.join(d, "default.retail.xbe"))
    img = image_of(d)
    text = next(s["va"] for s in ours.sections if s["name"] == ".text")
    delta = text - img.section(".text")[0]
    import hdrconsts as H
    G, same, derived, shown = H.Game(), collections.Counter(), set(), 0
    for r in csv.DictReader(open(os.path.join(d, "startup_pairs.csv"))):
        va, our = int(r["game"], 16), int(r["ours"], 16)
        t, stores = H.inits(G.rd, [va])[0]
        if r["kind"] == "header":
            derived |= set(stores)
        n = startup_size(game, va)
        a, b = game.read_va(va, n), ours.read_va(our + delta, n)
        k = "calls something" if any(i.startswith("call") for i in t) else "bytes equal" if a == b else "bytes differ"
        same[r["kind"], k] += 1
        if k == "bytes differ" and shown < 6:
            shown += 1
            print("   e.g. %s ours %#x: %s | %s" % (r["game"], our + delta, a.hex(), b.hex()))
    print("start-up functions paired with the game's: " + ", ".join("%s: %s %d" % (k + (n,)) for k, n in sorted(same.items())))
    syms = {s: v for v, s, _f, _o in finaldiff.read_map(os.path.join(d, "default.map"), delta)}
    name = {int(r["va"], 16): r["symbol"] for r in csv.DictReader(open(os.path.join(d, "src_va.csv")))}
    sites = collections.defaultdict(list)
    rel = sorted((int(r["site_va"], 16), int(r["target_va"], 16)) for r in csv.DictReader(open(repo_paths.build_map("relocs.csv"))))
    starts = [s for s, _t in rel]
    words, funcs, kinds = collections.Counter(), collections.Counter(), {}
    for r in csv.DictReader(open(os.path.join(d, "finaldiff_funcs.csv"))):
        va, size = int(r["va"], 16) if r["va"].startswith("0x") else int(r["va"]), int(r["size"])
        if r["state"] != "masked-equal" or not int(r["data_moved"] or 0) or name.get(va) not in syms:
            continue
        n, ks = syms[name[va]], set()
        for s, t in rel[bisect.bisect_left(starts, va):bisect.bisect_left(starts, va + size)]:
            if not GAME_DATA[0] <= t < GAME_DATA[1]:
                continue
            v = struct.unpack("<I", ours.read_va(n + s - va, 4))[0]
            if v == t:
                continue
            k = "derived constant" if t in derived else "same value, other copy, the game's in the const block" \
                if CONST_BLOCK[0] <= t < CONST_BLOCK[1] and ours.read_va(v, 4) == game.read_va(t, 4) else \
                "const block, other" if CONST_BLOCK[0] <= t < CONST_BLOCK[1] else ".rdata" if t < 0x3B2360 else ".data / .bss"
            words[k] += 1
            ks.add(k)
        kinds[va] = ks
        funcs[" + ".join(sorted(ks)) or "(only in jump tables or not aligned)"] += 1
    print("game functions with a moved data address: %d; addresses by kind: %s" % (len(kinds), dict(words.most_common())))
    for k, n in funcs.most_common():
        print("  %5d  %s" % (n, k))


def snapshot_order(d):
    """Object names in link order of a finallink directory (its last response file) or of a ltcgfull / relink directory."""
    import relink
    names = ["link.rsp"] + sorted((f for f in os.listdir(d) if re.match(r"link_.*\.rsp$", f)), key=lambda f: -os.path.getmtime(os.path.join(d, f)))
    for f in names:
        if os.path.exists(os.path.join(d, f)):
            objs = [l.strip().strip('"') for l in open(os.path.join(d, f), errors="replace") if l.strip().strip('"').lower().endswith(".obj")]
            if link_files(objs):
                return objs
    return relink.rsp_object_order(os.path.join(d, "link.rsp"))


def main():
    a = sys.argv[1:]
    if len(a) >= 2 and a[0] == "measure":
        r = measure(a[1], "-v" in a)
        if "--json" in a:
            with open(a[a.index("--json") + 1], "w") as f:
                json.dump(r, f, indent=1)
    elif len(a) == 2 and a[0] == "final":
        final(a[1])
    elif len(a) == 2 and a[0] == "startup":
        bad = startup_wrong(a[1])
        for tu, va, ours, why in bad:
            print("%#x %s ours %s: %s" % (va, tu, "%#x" % ours if ours else "-", why))
        print("%d start-up functions are not the game's" % len(bad))
        raise SystemExit(bool(bad))
    else:
        raise SystemExit(__doc__)


if __name__ == "__main__":
    main()
