"""(q38x) What an equal SHA-1 of the final link does not say: every byte taken from the original, every operand that points somewhere else in our link, every
symbol our link lacks and every setting that steers the linker. Called by tools/imagestatus.py --covered FILE; all numbers are read from the link's folder.

  1. bytes of the original in the file        must add up to the states `copied` + `wrong` of imagestatus.py, else the table says so
  2. operands that our link points at another object of equal value (placerun.py writes the game's address)
  3. symbols that tools/finallink.py defined as traps, with the places that refer to them in the finished program
  4. names of ours that are an object of their own in our link and a part of another one in the game (tools/placerun.py lets them coincide)
  5. what only steers: no byte of it is in the file, and it is no fact about the original"""
import bisect
import collections
import csv
import json
import os
import re
import struct

import finaldata
import finallink
import repo_paths

ROOT = repo_paths.ROOT
BEGIN, END = "<!-- covered: begin (written by tools/imagestatus.py --covered) -->", "<!-- covered: end -->"
FONTS = (0x3C84D8, 0x3E7B98)                    # three bitmap fonts, artwork: they stay in the original (final-link.md "q36x")
OWN = [(0x3830E0, 0x3B2354), (0x3B2390, 0x3BFDA8), (0x3C7DC0, 0x41A7AC)]        # imagestatus.OWN_DATA


def table(head, rows):
    return ["| " + " | ".join(head) + " |", "|" + "---|" * len(head)] + ["| " + " | ".join(str(c).replace("|", "\\|") for c in r) + " |" for r in rows] + [""]


def read_csv(*path, **kw):
    p = os.path.join(*path)
    return list(csv.DictReader(open(p, encoding="utf-8", errors="replace"), **kw)) if os.path.exists(p) else []


def merged(spans):
    """[(first, end, key)] in order, neighbours of one key joined"""
    out = []
    for a, b, k in sorted(spans):
        if out and out[-1][1] == a and out[-1][2] == k:
            out[-1][1] = b
        else:
            out.append([a, b, k])
    return [tuple(r) for r in out]


def data_kind(a, summary):
    """whose data a copied stretch of .rdata / .data / XON_RD is"""
    for lib, _sec, p, q in finallink.LIB_BLOB_DATA:
        if p <= a < q:
            return "RenderWare's data" if "rw" in lib else "data of the XHV voice wrapper"
    if any(p <= a < q for p, q in OWN):
        return "game: fonts (artwork)" if FONTS[0] <= a < FONTS[1] else "game: data without an object of ours"
    for obj, parts in summary.get("qfe_blobs", {}).items():
        for s in parts:
            p, q = (int(v, 16) for v in re.findall(r"0x[0-9a-f]+", s))
            if p <= a < q:
                return "data of " + obj
    return "data of library files of another version"


def copied_data(d, summary, state=("copied",)):
    spans = [(int(r["first"], 16), int(r["end"], 16)) for r in read_csv(d, "data_places.csv") if r["state"] in state]
    out = []
    for a, b in spans:
        cuts = sorted({a, b} | {c for _l, _s, p, q in finallink.LIB_BLOB_DATA for c in (p, q) if a < c < b} | {c for r in OWN + [FONTS] for c in r if a < c < b})
        for p, q in zip(cuts, cuts[1:]):
            k = data_kind(p, summary)
            if k == "data of library files of another version" and q - p <= 16 and p < OWN[0][0]:
                k = "literals of libraries"
            out.append((p, q, k))
    return merged(out)


def names_at(rows, a, b):
    return ", ".join(sorted({r["name"] for r in rows if a <= r["_va"] < b}))[:160]


def known_names():
    out = []
    for r in read_csv(ROOT, "config", "symbols.csv"):
        try:
            out.append(dict(r, _va=int(r["address"], 16)))
        except (TypeError, ValueError):
            pass
    return out


def region_of(o):
    """address of code -> what it belongs to"""
    rows = sorted((int(r["start_va"], 16), int(r["end_va"], 16), r["library"], r["object"], r["kind"]) for r in read_csv(ROOT, "config", "text_regions.csv"))
    starts = [r[0] for r in rows]

    def f(v):
        if v < 0x1CF05E:
            return "game"
        if 0x210710 <= v < 0x2276EA:
            return "EA online SDK"
        s = next((s["name"] for s in o.sections if s["va"] <= v < s["va"] + s["vsize"]), "?")
        if s != ".text":
            return "Xbox libraries (section %s)" % s
        i = bisect.bisect_right(starts, v) - 1
        r = rows[i] if i >= 0 and v < rows[i][1] else None
        if not r:
            return "Xbox libraries (.text)"
        return "RenderWare" if r[4] == "rw" else "start-up functions" if r[4] == "init" else r[2] or "Xbox libraries (.text)"
    return f


def trap_rows(d):
    """[(name, who names it in the libraries, addresses of it in the finished program)]"""
    traps = [r["symbol"] for r in read_csv(d, "traps.csv")]
    exe = finaldata.Pe(os.path.join(d, "default.unplaced.exe"))
    at = {s: a for a, s, _f, o in finaldata.read_map(os.path.join(d, "default.map")) if "mvp_traps" in o}
    refs, va = collections.Counter(), {a: s for s, a in at.items()}
    for fo in exe.highlow_sites():
        v = struct.unpack_from("<I", exe.d, fo)[0]
        if v in va:
            refs[va[v]] += 1
    lo, hi = (min(va), max(va)) if va else (1, 0)
    for s in exe.secs:
        if s[0] in (".rdata", ".data", ".reloc"):
            continue
        raw, base = exe.d[s[4]:s[4] + s[3]], s[2] + exe.base
        for i in range(len(raw) - 5):
            if raw[i] in (0xE8, 0xE9) or raw[i] == 0x0F and raw[i + 1] & 0xF0 == 0x80:
                j = i + 1 + (raw[i] == 0x0F)
                t = base + j + 4 + struct.unpack_from("<i", raw, j)[0]
                if lo <= t <= hi and t in va:
                    refs[va[t]] += 1
    who = collections.defaultdict(set)
    for log in ("link_pass1.log", "link_pass2.log"):
        p = os.path.join(d, log)
        for l in open(p, errors="replace") if os.path.exists(p) else ():
            m = re.match(r"\s*(\S+) : error LNK2\d+: unresolved external symbol .*?\(?(\?\S+@@\S+?|_\S+?)\)?(?: referenced|\s*$)", l)
            if m:
                who[m.group(2).rstrip(")")].add(m.group(1))
    return [(s, ", ".join(sorted(who.get(s, ()))) or "-", refs[s]) for s in traps]


def second_objects(d):
    """[(name, its object, uses in the code, game address)] of the data stand-ins of tools/ltcgfull.py that the program uses"""
    exe = finaldata.Pe(os.path.join(d, "default.unplaced.exe"))
    names = sorted((a, s, o) for a, s, f, o in finaldata.read_map(os.path.join(d, "default.map")) if not f)
    keys, uses = [n[0] for n in names], collections.Counter()
    for fo in exe.highlow_sites():
        i = bisect.bisect_right(keys, struct.unpack_from("<I", exe.d, fo)[0]) - 1
        if i >= 0:
            uses[names[i][1]] += 1
    runs = []
    for l in open(os.path.join(d, "placed_runs.tsv")):
        if l.startswith("0x"):
            runs.append(tuple(int(v, 16) for v in l.split("\t")[:3]))
    out = []
    for a, s, o in names:
        if "standin" in o:
            g = next((g + a - p for p, q, g in runs if p <= a < q), None)
            out.append((s, o, uses[s], g))
    return out


def config_count(name):
    p = os.path.join(ROOT, "config", name)
    if not os.path.exists(p):
        return 0
    return sum(1 for l in open(p, encoding="utf-8", errors="replace") if l.strip() and not l.lstrip().startswith("#"))


def report(d, o, spans, total):
    """spans: [(first, end, part)] of the bytes imagestatus.py calls copied or wrong outside .rdata / .data / XON_RD; total: its copied + wrong"""
    s = json.load(open(os.path.join(d, "summary.json")))
    names, fin = known_names(), (s.get("finalize") or {}).get("out", [])
    out = ["Link: `%s`. Every number is read from that folder." % os.path.basename(d), ""]
    # 1 -------------------------------------------------------------------------------------------------------------------------------------------
    rows, n = [], 0
    head = [re.match(r"\s*(0x[0-9a-f]+)\s+(\d+) bytes\s+(.*)$", l) for l in fin]
    for m in head:
        if m and not m.group(3).startswith("copied"):
            rows.append(("header " + m.group(1), int(m.group(2)), m.group(3), "cannot be made"))
    data = copied_data(d, s)
    by = collections.Counter()
    where = collections.defaultdict(list)
    for a, b, p in spans:
        by[p] += b - a
        where[p].append((a, b))
    for p, c in sorted(by.items(), key=lambda t: -t[1]):
        w = merged([(a, b, "") for a, b in where[p]])
        rows.append((", ".join("0x%X-0x%X" % r[:2] for r in w[:3]) + (" and %d more" % (len(w) - 3) if len(w) > 3 else ""), c, p,
                     "code" if "picture" not in p.lower() else "artwork"))
    by = collections.Counter()
    where = collections.defaultdict(list)
    for a, b, p in data:
        by[p] += b - a
        where[p].append((a, b))
    for p, c in sorted(by.items(), key=lambda t: -t[1]):
        w = where[p]
        rows.append((", ".join("0x%X-0x%X" % r for r in w[:3]) + (" and %d more" % (len(w) - 3) if len(w) > 3 else ""), c, p, "data"))
    wrong = copied_data(d, s, ("wrong",))
    if wrong:
        rows.append((", ".join("0x%X-0x%X" % r[:2] for r in wrong), sum(b - a for a, b, _k in wrong), "data of ours with another value (`wrong`)", "data"))
    n = sum(r[1] for r in rows)
    out += ["**1. Bytes of the original in the file: %s of %s.**" % (format(n, ","), format(os.path.getsize(repo_paths.orig("default.xbe")), ",")), ""]
    out += table(("where", "bytes", "what", "kind"), [(a, format(b, ","), c, k) for a, b, c, k in rows])
    header = sum(int(m.group(2)) for m in head if m and not m.group(3).startswith("copied"))
    if n - header != total:
        out += ["The parts above without the header are %d bytes, imagestatus.py's copied + wrong %d: %+d not explained." % (n - header, total, total - n + header), ""]
    game = [(a, b, k) for a, b, k in data if k == "game: data without an object of ours"]
    if game:
        out += ["The game's data without an object of ours, piece by piece:", ""]
        out += table(("where", "bytes", "names in config/symbols.csv"), [("0x%X-0x%X" % (a, b), b - a, names_at(names, a, b) or "-") for a, b, _k in game])
    # 2 -------------------------------------------------------------------------------------------------------------------------------------------
    eq = [l.rstrip("\n").split("\t") for l in open(os.path.join(d, "equal_constants.tsv")) if l.startswith("0x")] if os.path.exists(os.path.join(d, "equal_constants.tsv")) else []
    f, groups = region_of(o), collections.defaultdict(list)
    for r in eq:
        groups[f(int(r[0], 16))].append(r)
    dr = s.get("data_redirect") or {}
    out += ["**2. Operands: %d read another object of equal value in our link** (their 4 bytes are the game's address all the same; `todo` in imagestatus.py). "
            "%s more are at the edge of an object, where the address alone does not say which of the two neighbours is meant; there the game's distance decides."
            % (len(eq), dr.get("references_at_edges", "?")), ""]
    out += table(("in", "operands", "which"), [(k, len(v), ", ".join("%s (%s for %s)" % (r[0], r[2], r[3]) for r in v[:14 if k == "game" else 3]) +
                                                (" .." if len(v) > (14 if k == "game" else 3) else "")) for k, v in sorted(groups.items(), key=lambda t: (t[0] != "game", -len(t[1])))])
    # 3 -------------------------------------------------------------------------------------------------------------------------------------------
    t = trap_rows(d)
    out += ["**3. Symbols our link lacks: %d, used at %d places of the finished program.** /OPT:REF drops the functions that name them." % (len(t), sum(r[2] for r in t)), ""]
    groups = collections.defaultdict(list)
    for name, who, k in t:
        cls = re.match(r"\?{1,2}[^@]*@([\w@]+?)@@", name)
        groups[(cls.group(1) if cls else "-", who)].append((name, k))
    out += table(("class", "named by", "symbols", "uses"), [(c, w, ", ".join(re.sub(r"@.*", "", n.lstrip("?")) or n for n, _k in v), sum(k for _n, k in v))
                                                           for (c, w), v in sorted(groups.items())])
    # 4 -------------------------------------------------------------------------------------------------------------------------------------------
    sec = second_objects(d)
    used = [r for r in sec if r[2]]
    out += ["**4. Names that no source file defines: %d, %d of them used.** tools/ltcgfull.py defines them in stand-in files, so our link has a second object where the game "
            "has a part of another one (or RenderWare's variable); in the file they coincide only because tools/placerun.py writes the game's address." % (len(sec), len(used)), ""]
    by_name = {r["name"]: r["_va"] for r in reversed(names)}
    rows = []
    for n, _o, k, g in used:
        m = re.match(r"\?(\w+)@@", n)
        n = m.group(1) if m else n
        g = g or by_name.get(n) or next((int(v, 16) for v in re.findall(r"_(00[0-9a-f]{6})(?=_|$)", n)), 0)     # (data stand-ins with a size carry their address)
        rows.append((g, n, k))
    out += table(("name", "game address", "operands"), [(n, "0x%X" % g if g else "?", k) for g, n, k in sorted(rows)])
    # 5 -------------------------------------------------------------------------------------------------------------------------------------------
    b, lib = dr.get("bytes", {}), dr.get("library", {})
    kinds = s.get("alias_kinds", {})
    out += ["**5. What only steers.** No byte of it is in the file; none of it is a fact about the original.", ""]
    out += table(("what", "how much", "where"), [
        ("our data put at the game's address after the link", "%s bytes (%s stand there by the linker alone)" % (
            format(sum(v.get("tool", 0) for v in b.values()), ","), format(sum(v.get("linker", 0) for v in b.values()), ",")), "tools/placerun.py"),
        ("library data put at the game's address after the link", "%s bytes (%s by the linker)" % (format(lib.get("library, moved", 0), ","), format(lib.get("library, in place", 0), ",")), "tools/placerun.py"),
        ("address of the TLS directory", "24 bytes set anew", "tools/placerun.py"),
        ("order of the functions", "%s functions by /ORDER, %d second names of folded ones" % (format(s.get("game_functions", 0), ","), len(s.get("folded_second_names") or [])), "tools/finallink.py order.txt"),
        ("order of the library files", "%d names in a first object" % config_count("library_order.txt"), "config/library_order.txt"),
        ("which copy of equal functions is kept", "dummy COMDATs: " + ", ".join("%s %s" % (k, " + ".join(str(n) for n, _z in v)) for k, v in finallink.LIBRARY_PADS.items()), "finallink.LIBRARY_PADS, tools/linkicf.py CHOICES"),
        ("load-order ties", "%d pads of dummy symbols" % config_count("ltcgfull_pad.txt"), "config/ltcgfull_pad.txt (made for each link by tools/tiepads.py auto), config/ties.csv"),
        ("first visitors of the call graph", "%d functions called from the first object" % config_count("ltcgfull_root_order.txt"), "config/ltcgfull_root_order.txt"),
        ("addresses taken by native code", "%d names" % config_count("ltcgfull_native_refs.txt"), "config/ltcgfull_native_refs.txt"),
        ("globals defined where LTCG cannot see their values", "%d in a stand-in file, and one source file compiled without /GL" % max(config_count("data_native.csv") - 1, 0),
         "config/data_native.csv; core/pooldata.cpp"),
        ("names tied to another name", ", ".join("%s %d" % (k, v) for k, v in kinds.items()), "aliases.csv of the link"),
        ("title data of the certificate (id, name, region, ratings, media, version, two keys) and the stack size",
         "given to imagebld as options, the values read from the original's header", "tools/blobrelink.py imagebld_args"),
        ("names for functions of equal code in a library", "%d + %d" % (len(finallink.BYTE_ORDER), len(finallink.EA_NAMES)), "finallink.BYTE_ORDER, EA_NAMES, MAP_TIES"),
    ])
    return out


def write(path, lines):
    """between the two marks of a document, or a file of its own"""
    text = open(path, encoding="utf-8").read() if os.path.exists(path) else ""
    body = "\n".join([BEGIN, ""] + lines + [END])
    if BEGIN in text and END in text:
        a, b = text.index(BEGIN), text.index(END) + len(END)
        text = text[:a] + body + text[b:]
    elif text.strip():
        raise SystemExit("%s has no place for the table: add the two marks\n%s\n%s" % (path, BEGIN, END))
    else:
        text = body + "\n"
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write(text)
