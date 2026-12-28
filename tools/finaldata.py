"""Point src-defined data at the original's copy in the final link's data blob (tools/finallink.py --data-redirect).

A measurement step (esc61, docs/research/final-link.md "esc61 data placement"), not a build step. In the hybrid link
the src objects are /GL, so their data (globals, string and float literals, vtables) is emitted by LTCG after every
non-LTCG contribution, i.e. after the data blob that already holds the original's copy of the same objects at the
original's offsets. LTCG decides that placement; no object or section order moves an LTCG data item into the blob.
So this rewrites, in default.exe before imagebld, every HIGHLOW base-relocation site whose value lies in a
src-defined data object to the same offset in the blob copy of that object. Code generation is unchanged (the
objects and the link are the same); only the addresses stored in code and data move. Read the result as "what the
link would look like if src data were placed at its original address".

Which original object a src symbol is:
  - global (`?g_x@@3HA`, C names): config/symbols.csv / declaration comments (mvplink.load_name_maps datas, by
    identifier), else the address the name spells (g_ps3E8288, (p9x) name_address), else the row of
    build/reports/dataaddr.tsv (tools/dataaddr.py: the operands of our MATCHes against the game's); size from the decoration, build/map/sizeof_cache.json, else the gap to the next map symbol;
  - string literal (`??_C@_0`/`??_C@_1`): our bytes up to the terminator, found once in the original .rdata at a
    string start (the byte before is NUL); the LTCG string area (from 0x383000) is preferred when it holds a copy;
  - float literal (`__real@<hex>`): the address the game's own code reads that value from (float_reads), else the value
    found once in the original float pool 0x3B1684-0x3B2354 (else once in all of .rdata), aligned to its size;
  - vtable (`??_7`): its slots translated to original function addresses (src functions by src_va.csv, blob
    functions by `_f_<va>`), found once in the original .rdata.
Ambiguous or unknown objects are left where LTCG put them and counted.
Writes DIR/data_redirects.csv (one row per object: kind, symbol, ours, original, size, sites, why).
"""
import bisect
import collections
import csv
import json
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(__file__))
import mvplink  # noqa: E402

MAPLINE = re.compile(r"\s*([0-9a-f]{4}):([0-9a-f]{8})\s+(\S+)\s+([0-9a-f]{8})\s+(f\s+)?(i\s+)?(\S+)\s*$")
FLOAT_POOL = (0x3B1684, 0x3B2354)
LTCG_STRINGS = 0x383000
GAME_CODE_END = 0x1CF100        # end of the game's compiled functions (RenderWare and the CRT follow)
LTCG_LIBS = ("d3d8ltcg:", "xgraphicsltcg:")


def read_map(mapf):
    out = []
    for line in open(mapf, errors="replace"):
        m = MAPLINE.match(line)
        if m and m.group(3) != "___ImageBase":
            out.append((int(m.group(4), 16), m.group(3), bool(m.group(5)), m.group(7)))
    return out


class Pe:
    def __init__(self, path):
        self.path = path
        self.d = bytearray(open(path, "rb").read())
        d = self.d
        pe = struct.unpack_from("<I", d, 0x3C)[0]
        nsec, opt = struct.unpack_from("<H", d, pe + 6)[0], struct.unpack_from("<H", d, pe + 20)[0]
        self.base = struct.unpack_from("<I", d, pe + 24 + 28)[0]
        self.rel_rva, self.rel_size = struct.unpack_from("<II", d, pe + 24 + 96 + 5 * 8)
        self.secs = []
        for k in range(nsec):
            o = pe + 24 + opt + 40 * k
            vsize, rva, rsize, raw = struct.unpack_from("<IIII", d, o + 8)
            self.secs.append((d[o:o + 8].rstrip(b"\0").decode(), vsize, rva, rsize, raw))

    def foff(self, rva):
        for _n, vsize, srva, rsize, raw in self.secs:
            if srva <= rva < srva + min(vsize, rsize):
                return raw + rva - srva
        return None

    def read(self, va, n):
        fo = self.foff(va - self.base)
        return bytes(self.d[fo:fo + n]) if fo is not None else None

    def highlow_sites(self):
        """file offsets of every HIGHLOW base-relocation site"""
        d, p = self.d, self.foff(self.rel_rva)
        end = p + self.rel_size
        while p < end:
            page, bsize = struct.unpack_from("<II", d, p)
            if bsize < 8:
                break
            for k in range(8, bsize, 2):
                e = struct.unpack_from("<H", d, p + k)[0]
                if e >> 12 == 3:
                    fo = self.foff(page + (e & 0xFFF))
                    if fo is not None:
                        yield fo
            p += bsize


def find_unique(hay, hay_va, needle, align=1, lo=None, hi=None, string_start=False):
    """the one VA of `needle` in hay (optionally inside [lo, hi), aligned, preceded by NUL); None if 0 or 2+."""
    hits, i = [], hay.find(needle)
    while i >= 0:
        va = hay_va + i
        if va % align == 0 and (lo is None or lo <= va < hi) and (not string_start or i == 0 or hay[i - 1] == 0):
            hits.append(va)
            if len(hits) > 1:
                return None, 2
        i = hay.find(needle, i + 1)
    return (hits[0], 1) if hits else (None, 0)


DEFLINE = re.compile(r"^(?!extern\b|static\b|typedef\b|return\b)[A-Za-z_][^;(){}=/]*?\b([A-Za-z_]\w*)\s*(?:\[[^\]]*\]\s*)*"
                     r"(?:=[^;]*)?;\s*//\s*(?:0x)?0*([0-9A-Fa-f]{6})\b")


def definition_addresses():
    """{identifier: va} from file-scope definitions WITH an initialiser in src (`float g_x = 1.0f; // 0x003C846C`).
    datadefs.data_address_map misses these: its declarator group also swallows `= value`. Not fixed there, because
    mvplink resolves names through it and its results must not change."""
    import glob
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    out = {}
    for f in glob.glob(os.path.join(root, "src", "**", "*.cpp"), recursive=True):
        for line in open(f, encoding="utf-8", errors="replace"):
            m = DEFLINE.match(line)
            if m:
                out.setdefault(m.group(1), int(m.group(2), 16))
    return out


def name_address(name):
    """(p9x) The data address an identifier spells at its end (g_ps3E8288, g_fe44CFC0_, g_k3A1248__opaque), or None."""
    import dataaddr
    return dataaddr.name_address(name)


def paired_addresses(path=None):
    """(p9x) {decorated symbol: va} of build/reports/dataaddr.tsv, the table tools/dataaddr.py makes from a finished whole-program
    link: rows the code or the pointers of our MATCHes prove. Rows with a CONFLICT (one object of ours, several of the game) and
    address-of-pointer rows with one vote are left out. {} when the table is missing."""
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    path = path or os.path.join(root, "build", "reports", "dataaddr.tsv")
    out = {}
    if os.path.exists(path):
        for r in csv.DictReader(open(path, encoding="utf-8"), delimiter="\t"):
            if r["game"] and r["how"] and "CONFLICT" not in (r["note"] or "") and r["how"].split()[0] in ("code", "pointer", "name", "value", "shift") \
                    and r["how"] not in ("pointer 1", "code 1"):
                out[r["symbol"]] = int(r["game"], 16)
    return out


def float_reads(x):
    """{4 bytes: va}: the .rdata address the game's compiled code reads each float value from. (p2x) Every value has
    exactly one (795 values, 7986 reads: 597 in the float pool, 186 among the header constants, 12 behind the strings),
    so a literal src holds once has one place in the original even where the value occurs many times there."""
    import repo_paths
    seen = collections.defaultdict(collections.Counter)
    for r in csv.DictReader(open(repo_paths.build_map("relocs.csv"))):
        s, t = int(r["site_va"], 16), int(r["target_va"], 16)
        if not (0x11000 < s < GAME_CODE_END and LTCG_STRINGS <= t < FLOAT_POOL[1]) or t % 4:
            continue
        b = x.read_va(s - 4, 4)     # an SSE instruction with a plain [abs] operand: F3 0F op modrm, or 0F 2E/2F modrm
        if b[3] & 0xC7 == 5 and (b[:2] == b"\xf3\x0f" or b[1:3] in (b"\x0f\x2e", b"\x0f\x2f")):
            seen[bytes(x.read_va(t, 4))][t] += 1
    return {v: next(iter(c)) for v, c in seen.items() if len(c) == 1}


def n_slots(rdata, base, va):
    """Number of code pointers at a vtable's address."""
    k = 0
    while 0x11000 <= struct.unpack_from("<I", rdata, va - base + 4 * k)[0] < 0x2CC200:
        k += 1
    return max(k, 1)


def windows(wins):
    """[[first, end, target, name, sites]] sorted and without overlap. LTCG data never overlaps; a window over-long by the gap fallback is cut at
    the next one. (q24x) A run of a file's statics has a sixth item, our addresses at which code proves its distance; it goes on behind a smaller
    window inside it, from the next such address on. One placed start-up constant used to end the run, and everything behind it kept our
    address (accountdetails.cpp's run: 13 of 62 reads placed). Going on without such an address is wrong: 39 functions lost their right address."""
    kept, wins = [], sorted(wins)
    while wins:
        w = wins.pop(0)
        if kept and w[0] < kept[-1][1]:
            p = kept[-1]
            if len(p) > 5 and w[1] < p[1]:
                rest = [u for u in p[5] if u >= w[1]]
                if rest:
                    bisect.insort(wins, [rest[0], p[1], p[2] + rest[0] - p[0], p[3], 0, rest])
            p[1] = w[0]
        kept.append(w)
    return kept


def edges(kept, said, reach=0x84):
    """(q26x, found by q27x) Addresses that belong to the object beside the one they fall into: the end of the object in front (`p < table + n`) and a
    table's start less a few elements (GetPickedVehicle 0x74640 reads g_vehicleIds - 8 = 0x39D868, in our image a place in the constant in front of
    it, which has 0x39D864 there). kept: the windows; said: {our address: where every function with the game's instructions has it}. -> {our address:
    target} where an object that ends there or begins behind it agrees with the code and the object it falls into does not"""
    los, out = [w[0] for w in kept], {}
    for v, t in said.items():
        i = bisect.bisect_right(los, v) - 1
        w = kept[i] if i >= 0 and v < kept[i][1] else None
        if t is None or w and w[2] + v - w[0] == t:
            continue
        front = kept[i - 1] if w and i else kept[i] if i >= 0 else None
        near = [p for p in kept[i + 1:i + 1 + reach // 4] if p[0] - v <= reach]
        if front and front[1] == v and front[2] + v - front[0] == t or any(p[2] + v - p[0] == t for p in near):
            out[v] = t
    return out


def redirect(out_dir, x, blobs, src_obj_names, datas, src_va, unnamed=(), inside=None):
    """Rewrite default.exe in out_dir (see the module docstring). -> summary dict. unnamed (q1x): [(our address, size, original address,
    label)] of objects the map has no name for (header constants, tools/hdrlink.py data_pairs).
    inside (q26x, tools/placerun.py): a test for the game's addresses that are data of the game. With it nothing is rewritten and no copy of the
    original's data is needed: -> (rows, windows [our first, our end, the game's address, name, ..], the image, its map rows)."""
    datas = dict(datas)
    reads = float_reads(x)
    paired = paired_addresses()
    for k, v in definition_addresses().items():
        datas.setdefault(k, v)
    exe = Pe(os.path.join(out_dir, "default.exe"))
    syms = read_map(os.path.join(out_dir, "default.map"))
    addrs = sorted({a for a, *_ in syms})
    rd = next(s for s in x.sections if s["name"] == ".rdata")
    rdata = x.read_va(rd["va"], rd["rsize"])
    # displacement (our PE address - original VA) of each blob data region, from its _d_<va> symbols
    bases = collections.defaultdict(set)
    for a, s, f, o in syms:
        m = re.match(r"_d_([0-9a-f]{8})$", s)
        if m:
            r = blobs.region_of(int(m.group(1), 16))
            if r is not None and r["sec"] != ".text":
                bases[r["name"]].add(a - int(m.group(1), 16))
    bases = {k: next(iter(v)) for k, v in bases.items() if len(v) == 1}

    def blob_addr(va):
        if inside:                  # (q26x)
            return va if inside(va) else None
        r = blobs.region_of(va)
        return va + bases[r["name"]] if r is not None and r["name"] in bases else None
    # our function address -> original VA (for vtable slots)
    sym_addr = {s: a for a, s, f, o in syms}
    fn_orig = {}
    for va, s in src_va.items():
        if s in sym_addr:
            fn_orig[sym_addr[s]] = va
    for a, s, f, o in syms:
        m = re.match(r"_f_([0-9a-f]{8})$", s)
        if m:
            fn_orig.setdefault(a, int(m.group(1), 16))
    cache = {}
    try:
        import mvpsizecheck
        for e in mvpsizecheck.load_size_cache().values():
            for q, n in e.get("sizes", {}).items():
                cache.setdefault(q, n)
    except Exception:   # noqa: BLE001 - sizes are best effort
        mvpsizecheck = None
    text_lo = min(sec[2] for sec in exe.secs if sec[0] == ".text") + exe.base
    text_hi = max(sec[2] + sec[1] for sec in exe.secs if sec[0] == ".text") + exe.base
    rows, wins, seen_orig, found, no_end = [], [], set(), [], frozenset()
    for a, s, f, o in syms:
        # src objects, and the LTCG library members: a literal COMDAT is taken from the LTCG output, so the 1.0f the
        # game code reads can be owned by d3d8ltcg:state.obj (the original's pool copy at 0x3B168C is shared too)
        ltcg = o in src_obj_names or (o.startswith(LTCG_LIBS) and s.startswith(("__real@", "??_C@")))
        if f or not ltcg or text_lo <= a < text_hi:
            continue
        i = bisect.bisect_right(addrs, a)
        gap = (addrs[i] - a) if i < len(addrs) else 0
        kind, va, size, why = None, None, None, ""
        if s.startswith("??_C@_0") or s.startswith("??_C@_1"):
            kind = "string"
            wide = s.startswith("??_C@_1")
            b = exe.read(a, max(gap, 2)) or b""
            term = b"\0\0" if wide else b"\0"
            k = 0
            while k < len(b) and b[k:k + len(term)] != term:
                k += 2 if wide else 1
            if k >= len(b):
                why = "no terminator within the gap"
            else:
                needle = b[:k] + term
                size = len(needle)
                va, n = find_unique(rdata, rd["va"], needle, 2 if wide else 1, LTCG_STRINGS, rd["va"] + rd["rsize"],
                                    True)
                if va is None:
                    va2, n2 = find_unique(rdata, rd["va"], needle, 2 if wide else 1, string_start=True)
                    va, why = (va2, "") if va2 is not None else (None, f"{'ambiguous' if max(n, n2) > 1 else 'absent'}")
                if s in paired:                              # (p9x) the copy our MATCHes' code reads
                    va, why = paired[s], ""
        elif s.startswith("__real@"):
            kind = "float"
            h = s[7:]
            size = len(h) // 2
            needle = int(h, 16).to_bytes(size, "little")
            va = reads.get(needle) if size == 4 else None
            n = 1
            if va is None:
                va, n = find_unique(rdata, rd["va"], needle, size, *FLOAT_POOL)
            if va is None:
                va, n = find_unique(rdata, rd["va"], needle, size)
                why = "" if va is not None else ("ambiguous" if n > 1 else "absent")
        elif s.startswith("??_7"):
            kind = "vtable"
            n = min(gap // 4, 512)
            b = exe.read(a, 4 * n) or b""
            slots = [fn_orig.get(v) for v in struct.unpack(f"<{len(b) // 4}I", b)]
            while slots and slots[-1] is None:
                slots.pop()
            if not slots or None in slots:
                why = "slot not mapped to an original function"
            else:
                size = 4 * len(slots)
                va, n = find_unique(rdata, rd["va"], struct.pack(f"<{len(slots)}I", *slots), 4)
                why = "" if va is not None else ("ambiguous" if n > 1 else "absent")
            if va is None and s in paired:                         # (p9x) the constructor's own store names the table
                va, why = paired[s], ""
                size = size or 4 * n_slots(rdata, rd["va"], va)
        elif mvplink.classify(s) in ("data", "cdata") and not s.startswith(("??_", "__")):
            kind = "global"
            name = mvplink.ident(s) if s.startswith("?") else s[1:]
            va = datas.get(name) or name_address(name) or paired.get(s)
            if va is None:
                why = "no original address"
            else:
                size = (mvpsizecheck.decor_size(s) if mvpsizecheck else None) or cache.get(mvplink.qualified(s) or name)
                if not size:        # (q12x) the way to the next name can hold statics of a file as well: no end for finalpairs
                    size, no_end = gap, no_end | {a}
            if size is None:        # (q12x) also for an object without an address: the code may give one below
                size = (mvpsizecheck.decor_size(s) if mvpsizecheck else None) or cache.get(mvplink.qualified(s) or name)
        elif o in src_obj_names and s.startswith("?"):      # (q12x) statics of functions and their guards: only the code can place them
            kind, why = "local static", "not read by a function with the game's instructions"
        else:
            continue
        found.append([a, s, kind, va, size, why, a + gap])
    # (q12x) the link's own functions say where an object belongs: a function with the game's instructions reads the same objects at the
    # same places (tools/finalpairs.py). That goes before names and comments, which can be wrong or missing
    import finallink
    import finalpairs
    by_function = {}
    pairs, readers = finalpairs.code_pairs(exe, syms, src_va, x, finallink.game_functions(), by_function)
    unnamed = finalpairs.start_up(pairs, unnamed)
    all_votes = {u: collections.Counter(c) for u, c in pairs.items()}
    at_start = {r[0]: r[3] for r in found}
    finalpairs.drop_ends(pairs, [(r[0], r[6], r[3], at_start.get(r[6])) for r in found])       # (q26x)
    finalpairs.drop_fronts(pairs, sorted((r[0], r[3]) for r in found if r[2] == "global" and r[3] is not None))
    named, statics = finalpairs.objects(pairs, sorted((a, a + n if n and a not in no_end else None, nxt, s) for a, s, _k, _v, n, _w, nxt in found),
                                        sorted((a, a + n) for a, n, _v, _s in unnamed))
    started = {a: va for a, _n, va, s in unnamed if s.startswith("start-up")}
    for r in found:
        hit = named.get(r[0])
        r.append("")
        if not (hit and hit[1] > hit[2]) and r[2] == "global" and started.get(r[0], r[3]) != r[3]:
            # (q24x) two files can have a constant of one name each (krBoardTop in lapboard.cpp and groupboard.cpp), and a name's address is
            # that of one of them: the file's own start-up function goes before the name
            if r[3] is not None:
                r[7] = f"declared 0x{r[3]:08X}, the file's start-up function says otherwise"
            r[3], r[5] = started[r[0]], ""
        if hit and hit[1] > hit[2]:
            if r[3] is not None and r[3] != r[0] + hit[0]:
                r[7] = f"declared 0x{r[3]:08X}, the code says otherwise ({hit[1]} : {hit[2]})"
            r[3], r[5] = r[0] + hit[0], ""
            r.append(0)
        else:
            r.append(1)
    for a, s, kind, va, size, why, nxt, note, _p in sorted(found, key=lambda r: (r[8], r[0])):       # what is proved claims first
        size = size or nxt - a
        dst = blob_addr(va) if va is not None else None
        if va is not None and dst is None:
            why, va = why or "original address outside the data blob", None
        # (p2x) a float literal and src's `g_k<addr>` of the same value are one object in the game: both may claim it
        if va is not None and va in seen_orig and not (kind == "float" and size == 4):
            if _p == 0:     # (q12x) two names in src for one object of the game (a source merge item); the code proves both
                note = "second name of one object, proved by the code"
            else:
                why, va = "original object already claimed by another symbol", None
        if va is not None:
            seen_orig.add(va)
            wins.append([a, a + max(size or 4, 1), dst, s, 0])
        rows.append(dict(kind=kind, sym=s, ours=a, orig=va, size=size, why=why or note))
    for lo, hi, delta, votes in statics:        # (q12x) data the map has no name for: statics of a file, read by the functions of that file
        dst = blob_addr(lo + delta)
        k = bisect.bisect_right(addrs, lo) - 1
        rows.append(dict(kind="static", sym="behind %#x, %d reads" % (addrs[k], votes), ours=lo, size=hi - lo, orig=lo + delta if dst is not None else None,
                         why="" if dst is not None else "original address outside the data blob"))
        if dst is not None:
            wins.append([lo, hi, dst, rows[-1]["sym"], 0,
                         sorted(u for u in pairs if lo <= u < hi and finalpairs.best(pairs[u]) - u == delta)])
    for a, n, va, s in unnamed:         # (q1x)
        dst = blob_addr(va)
        rows.append(dict(kind="unnamed", sym=s, ours=a, orig=va if dst is not None else None, size=n,
                         why="" if dst is not None else "original address outside the data blob"))
        if dst is not None:
            wins.append([a, a + n, dst, s, 0])
    rows.sort(key=lambda r: r["ours"])
    kept = windows(wins)
    los = [w[0] for w in kept]
    at_edge = {} if inside else edges(kept, {u: blob_addr(next(iter(c))) for u, c in all_votes.items() if len(c) == 1})
    # (q26x) one address of ours that is two of the game's: the end of g_feGlowOffsetsData in FeTextDrawA / B, g_feBoxShadesData in 0xF9CE0. Each
    # function says for itself which of the two it means
    split, local = {u for u, c in all_votes.items() if len(c) > 1}, []
    for (lo, hi), own in sorted(by_function.items()) if not inside else ():
        e = edges(kept, {u: blob_addr(g) for u, g in own.items() if u in split and g is not None})
        if e:
            local.append((lo, hi, e))
    firsts = [q[0] for q in local]
    sites = 0
    for fo in exe.highlow_sites() if not inside else ():
        v = struct.unpack_from("<I", exe.d, fo)[0]
        i = bisect.bisect_right(los, v) - 1
        j = bisect.bisect_right(firsts, fo) - 1
        t = local[j][2].get(v) if j >= 0 and fo < local[j][1] else None
        t = at_edge.get(v) if t is None else t
        if t is not None:
            struct.pack_into("<I", exe.d, fo, t)
            sites += 1
        elif i >= 0 and v < kept[i][1]:
            w = kept[i]
            struct.pack_into("<I", exe.d, fo, w[2] + v - w[0])
            w[4] += 1
            sites += 1
    if not inside:
        open(exe.path, "wb").write(exe.d)
    nsites = collections.Counter()
    for w in kept:
        nsites[w[3]] += w[4]
    with open(os.path.join(out_dir, "data_redirects.csv"), "w", newline="") as fh:
        wr = csv.writer(fh)
        wr.writerow(["kind", "symbol", "ours", "orig", "size", "sites", "why"])
        for r in rows:
            wr.writerow([r["kind"], r["sym"], f"0x{r['ours']:08X}", r["orig"] and f"0x{r['orig']:08X}", r["size"],
                         nsites.get(r["sym"], ""), r["why"]])
    summ = {}
    for r in rows:
        k = summ.setdefault(r["kind"], dict(redirected=0, left=0, reasons=collections.Counter()))
        if r["orig"] is not None:
            k["redirected"] += 1
        else:
            k["left"] += 1
            k["reasons"][r["why"]] += 1
    summ = {k: dict(v, reasons=dict(v["reasons"])) for k, v in summ.items()}
    summ["sites"] = sites
    # data order: of the redirected objects, how many LTCG emitted in the original's relative order (longest
    # increasing subsequence of original addresses, taken in our address order), per kind and over all
    def lis(seq):
        tails = []
        for v in seq:
            k = bisect.bisect_left(tails, v)
            tails[k:k + 1] = [v]
        return len(tails)
    placed = sorted((r["ours"], r["orig"], r["kind"]) for r in rows if r["orig"] is not None)
    summ["order_lis"] = {k: [lis([o for _a, o, kk in placed if kk == k]), sum(1 for p in placed if p[2] == k)]
                         for k in sorted({p[2] for p in placed})}
    summ["order_lis"]["all"] = [lis([o for _a, o, _k in placed]), len(placed)]
    json.dump(summ, open(os.path.join(out_dir, "data_redirects.json"), "w"), indent=1)
    return (rows, kept, exe, syms) if inside else summ


UNPLACED, ARGS = "default.unplaced.exe", "redirect.pickle"      # (q12x) written by finallink.py before this step


class Regions:
    """(q12x) finallink's data blob regions, read back from redirect.pickle"""

    def __init__(self, regions):
        self.regions = sorted(regions, key=lambda r: r["start"])
        self.starts = [r["start"] for r in self.regions]

    def region_of(self, va):
        i = bisect.bisect_right(self.starts, va) - 1
        return self.regions[i] if i >= 0 and va < self.regions[i]["end"] else None


def main():
    """(q12x) python tools/finaldata.py LINKDIR: the step again on a finished link (default.unplaced.exe -> default.exe -> default.retail.xbe)"""
    import pickle
    import shutil
    import finallink
    import repo_paths
    from xbe import Xbe
    d = os.path.abspath(sys.argv[1])
    with open(os.path.join(d, ARGS), "rb") as f:
        args = pickle.load(f)
    x = Xbe(repo_paths.orig("default.xbe"))
    shutil.copyfile(os.path.join(d, UNPLACED), os.path.join(d, "default.exe"))
    print(json.dumps(redirect(d, x, Regions(args.pop("regions")), **args)))
    r = finallink.build_xbe(x, d)
    return r.returncode


if __name__ == "__main__":
    sys.exit(main())
