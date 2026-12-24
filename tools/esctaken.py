"""(g4) Is the address of an escaped global taken in the game's image? One table for every escape list we keep.

A harness driver escapes globals (`void *volatile X[] = { &g, .. }`), the whole-program link exports its data
stand-ins, and src/ holds `g_linkEscape*` arrays. An escape makes LTCG assume that any store through a pointer may
change the global. Where the image never takes the address, the escape is wrong and costs a reload or moves a load,
store or pop by a row or two (m22p: 0x17E8A0, 0x184BE0, 0x183140 matched when one entry was dropped).

Lists read:
  harness   every escape array / `void *volatile X = &g;` scalar in harness/**/*.cpp and .h (escprune's parser)
  src       the `g_linkEscape*` arrays in src/ (they act on the whole-program link and on the TU's own harness)
  export    data /EXPORTs of a finished whole-program link (--link DIR: its link.rsp and standins/*.cpp)
  cppesc    config/data_cppescape.csv

Column `taken` (evidence from tools/escapeaudit.py: capstone over every function + a dword scan of the data
sections; push/mov immediate, `lea` with or without an index and a dword in .rdata/.data count as taken, `[abs]` and
`[reg+abs]` loads, stores and compares do not):
  yes       an address inside the global's own extent is taken
  member    not itself, but it lies in a larger object with a taken address, by size evidence (column `why`)
  no        nothing taken; the extent is known (a scalar, pointer, or a declaration with a known size)
  no?       nothing taken, but the extent is a guess (distance to the next known address): check before acting
  noref     the image has no reference to it
  func      the entry is a function
  unknown   no game address known for the name
`no` is a lead: measure it with tools/escprune.py on the TU. Column `open` lists the TU's NONMATCHING functions,
`open_use` those of them whose game body reads the global.

usage: python tools/esctaken.py [--link build/ltcgfull_NAME] [--progress build/progress.json] [--tu SUBSTR]
                                [--taken no,no?] [--open] [--va 0xADDR ..] [--out build/reports/esctaken.tsv]
  --open    print only rows of TUs with a NONMATCHING function     --tu   print only these files
  --va      print every reference to an address and exit (kind, site, instruction, function)
Always writes the full table; ~1 min, no compile. Tests: tools/test_esctaken.py.
"""
import argparse
import bisect
import csv
import glob
import json
import os
import re
import sys
from collections import Counter

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import escapeaudit  # noqa: E402
import escprune  # noqa: E402

CAST_RX = re.compile(r"^\(\s*(?:const\s+)?(?:void|char|unsigned char|int|float)\s*\*+\s*\)\s*")
EXPORT_RX = re.compile(r"/EXPORT:([^\s,\"]+),DATA", re.I)
COLS = ["list", "file", "line", "tu", "array", "entry", "global", "addr", "size", "taken", "loads", "stores", "addrs",
        "data", "why", "open", "open_use"]


def base_name(entry):
    """(identifier, is_member) of an escape entry: `(void *)&g_a.m_b` -> ('g_a', True), `g_arr` -> ('g_arr', False)."""
    e = entry.strip()
    while CAST_RX.match(e):
        e = CAST_RX.sub("", e)
    m = re.match(r"[&(\s]*((?:\w+::)*[A-Za-z_]\w*)\s*(.*)$", e, re.S)
    if not m or m.group(1) in ("NULL",):
        return None, False
    rest = m.group(2).strip().rstrip(")").strip()
    return m.group(1), bool(rest)


def undecorate(sym):
    """`?g_x@@3HA` -> g_x, `_g_x` -> g_x, `?m@C@@2HA` -> m; None for anything else."""
    m = re.match(r"\?([A-Za-z_]\w*)@", sym)
    if m:
        return m.group(1)
    return sym[1:] if re.match(r"_[A-Za-z]\w*$", sym) else None


def verdict(n_addr, n_data, n_ref, encl, exact):
    """The `taken` word of one global (see the module docstring)."""
    if n_addr or n_data:
        return "yes"
    if encl:
        return "member"
    if not n_ref:
        return "noref"
    return "no" if exact else "no?"


def tu_of(path):
    """harness/a/b/x.anything.cpp or src/a/b/x.cpp -> a/b/x.cpp; a header -> ''."""
    p = path.replace("\\", "/")
    if not p.endswith(".cpp") or "/" not in p:
        return ""
    d, b = os.path.split(p.split("/", 1)[1])
    return (d + "/" if d else "") + b.split(".")[0] + ".cpp"


def array_entries(files, name_rx=None):
    """[(file, line, array, entry)] of every escape array / scalar in the files."""
    out = []
    for f in files:
        t = open(f, encoding="utf-8", errors="replace").read()
        if "volatile" not in t:
            continue
        rel = os.path.relpath(f, ROOT).replace("\\", "/")
        for name, line, ents, _, _ in escprune.find_arrays(t):
            if name_rx and not re.search(name_rx, name):
                continue
            out += [(rel, line, name, re.sub(r"\s+", " ", e[0])) for e in ents if e[0].strip() != "0"]
    return out


def link_exports(link):
    """Data symbols a finished whole-program link exports: link.rsp + the pragmas of its stand-in sources."""
    out = {}
    for f in [os.path.join(link, "link.rsp")] + sorted(glob.glob(os.path.join(link, "standins", "*.cpp"))):
        if not os.path.exists(f):
            continue
        for i, line in enumerate(open(f, encoding="utf-8", errors="replace"), 1):
            for s in EXPORT_RX.findall(line):
                out.setdefault(s, (os.path.basename(f), i))
    return out


def newest_link():
    runs = [d for d in glob.glob(os.path.join(ROOT, "build", "ltcgfull*"))
            if os.path.exists(os.path.join(d, "ltcgfull.json")) and os.path.exists(os.path.join(d, "link.rsp"))]
    return max(runs, key=os.path.getmtime) if runs else None


def rel_any(path):
    try:
        return os.path.relpath(path, ROOT).replace("\\", "/")
    except ValueError:
        return path


def site_kind(before):
    """Kind of a reference in code outside the known functions, from the bytes in front of the address dword (escapeaudit
    calls every such site `code?`): direct / indexed / imm by the opcode or modrm byte, else `code?` (counted as taken)."""
    if len(before) < 2:
        return "code?"
    p2, p = before[-2], before[-1]
    if p in (0xA0, 0xA1, 0xA2, 0xA3):
        return "direct" if p < 0xA2 else "direct-st"
    if p == 0x68 or 0xB8 <= p <= 0xBF:                  # push imm32 / mov reg, imm32
        return "imm"
    if p2 == 0x8D:                                      # lea reg, [abs] / [reg+abs]
        return "lea"
    if p2 & 0xC7 == 0x04 and p & 7 == 5:                # modrm rm=sib mod=0, sib base = disp32
        return "lea" if len(before) > 2 and before[-3] == 0x8D else "indexed"
    if p2 != 0xC7 and p & 0xC7 == 0x05 and p != 0x05:   # modrm [disp32] with a register field
        return "direct"
    if p == 0x05 and p2 in (0x89, 0x8B, 0x8A, 0x88, 0xFF, 0x80, 0x83, 0x81, 0xD9, 0xD8, 0x10, 0x11, 0xC6, 0xC7, 0x39, 0x3B):
        return "direct"
    return "code?"


def classify(names, refs, csvaddr=None):
    """({name: (address, size)}, {address: row fields}) for the identifiers with a known game address: library use for
    tools that hold their own list of globals."""
    csvaddr = csvaddr or {}
    book, known = escapeaudit.address_book(names)
    try:
        import datacheck
        extra = datacheck.expected_addresses()
    except Exception as e:                      # the table still works with the comment/symbols.csv addresses
        print("note: datacheck addresses not available:", e)
        extra = {}
    addrs = {}
    for n in names:
        if n in book and escapeaudit.DATA_LO <= book[n][0] < escapeaudit.DATA_HI:
            addrs[n] = book[n]
        else:
            v = extra.get(n) or csvaddr.get(n)
            if v and escapeaudit.DATA_LO <= v < escapeaudit.DATA_HI:
                addrs[n] = (v, None)
    known = sorted(set(known) | {v for v, _ in addrs.values()})
    allh = refs.scan([(escapeaudit.DATA_LO, escapeaudit.DATA_HI, 0)])[0]

    def before(site):
        for _, va, raw, rsize in refs.secs:
            if va <= site < va + rsize:
                o = raw + site - va
                return refs.data[max(raw, o - 3):o]
        return b""
    allh = [(site_kind(before(s)) if k == "code?" else k, s, t) for k, s, t in allh]
    encl = escapeaudit.enclosing_objects(refs, [s for k, s, _ in allh if k in ("imm", "lea")])
    exact = {}
    for lo, hi, n, how in encl:                 # declared extents (struct with a known size, array with a count)
        if how == "decl":
            exact[lo] = max(exact.get(lo, 0), hi - lo)
    ext = {}
    for n, (ad, size) in addrs.items():
        sz = max(size or 0, exact.get(ad, 0))
        ok = bool(sz)
        if not sz:
            i = bisect.bisect_right(known, ad)
            sz = max(1, min((known[i] - ad) if i < len(known) else 0x2000, 0x2000))
        old = ext.get(ad)
        if old is None or (ok, sz) > (old[1], old[0]):
            ext[ad] = (sz, ok)
    points = []                                 # (address, kind, site) of every reference, one per address operand
    for kind, site, txt in allh:
        for tok in re.findall(r"0x[0-9a-fA-F]+", txt):
            v = int(tok, 16)
            if escapeaudit.DATA_LO <= v < escapeaudit.DATA_HI:
                points.append((v, kind, site))
    points.sort()
    keys = [q[0] for q in points]
    taken = sorted({q[0] for q in points if q[1] in ("imm", "lea", "data", "code?")})

    def enclosing(ad, size):
        best = None
        for lo, hi, n, how in encl:
            if lo > ad:
                break
            if not (lo <= ad < hi) or (lo == ad and hi <= ad + size):
                continue
            i = bisect.bisect_left(taken, lo)
            tk = None
            while i < len(taken) and taken[i] < hi:
                if not (ad <= taken[i] < ad + size):
                    tk = taken[i]
                    break
                i += 1
            if tk is not None and (best is None or hi - lo < best[0]):
                best = (hi - lo, "%s@0x%06X+0x%X(%s) taken 0x%06X" % (n, lo, ad - lo, how, tk))
        return best[1] if best else ""

    info = {}
    for ad, (size, ok) in ext.items():
        h = points[bisect.bisect_left(keys, ad):bisect.bisect_left(keys, ad + size)]
        st = sum(1 for q in h if q[1].endswith("-st"))
        rd = sum(1 for q in h if q[1] in ("direct", "indexed"))
        na = [q for q in h if q[1] in ("imm", "lea", "code?")]
        nd = [q for q in h if q[1] == "data"]
        en = "" if na or nd else enclosing(ad, size)
        why = en or ";".join("%s@0x%X" % (q[1], q[2]) for q in (na + nd)[:4])
        info[ad] = dict(size="0x%X%s" % (size, "" if ok else "?"), taken=verdict(len(na), len(nd), rd + st, en, ok),
                        loads=rd, stores=st, addrs=len(na), data=len(nd), why=why, _sites=[q[2] for q in h])
    return addrs, info


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--link", help="finished whole-program link whose exports are listed (default: the newest)")
    ap.add_argument("--progress", default=os.path.join(ROOT, "build", "progress.json"))
    ap.add_argument("--tu", action="append", default=[], help="print only files containing this substring")
    ap.add_argument("--taken", default="no,no?", help="comma list of verdicts to print (default no,no?)")
    ap.add_argument("--open", action="store_true", help="print only TUs with a NONMATCHING function")
    ap.add_argument("--va", nargs="*", help="list every reference to these addresses and exit")
    ap.add_argument("--out", default=os.path.join(ROOT, "build", "reports", "esctaken.tsv"))
    a = ap.parse_args(argv)
    refs = escapeaudit.Refs()
    if a.va:
        for s in a.va:
            v = int(s, 16)
            for kind, site, txt in refs.scan([(v, v + 1, v)])[v]:
                f = refs.func_at(site)
                print("0x%06X %-10s 0x%06X %-44s fn=%s" % (v, kind, site, txt, "0x%X" % f[0] if f else "-"))
        return 0

    # 1. the lists
    hfiles = sorted(glob.glob(os.path.join(ROOT, "harness", "**", "*.cpp"), recursive=True) +
                    glob.glob(os.path.join(ROOT, "harness", "**", "*.h"), recursive=True))
    items = [("harness",) + e for e in array_entries(hfiles)]
    items += [("src",) + e for e in array_entries(
        sorted(glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True)), r"^g_linkEscape")]
    link = a.link or newest_link()
    if link:
        for s, (f, ln) in sorted(link_exports(link).items()):
            items.append(("export", os.path.basename(link.rstrip("/\\")) + "/" + f, ln, "", s))
    p = os.path.join(ROOT, "config", "data_cppescape.csv")
    csvaddr = {}
    if os.path.exists(p):
        for i, r in enumerate(csv.DictReader(open(p, encoding="utf-8")), 2):
            items.append(("cppesc", "config/data_cppescape.csv", i, "", r["name"]))
            csvaddr[r["name"]] = int(r["address"], 16)

    # 2. addresses and extents
    rows = []
    for lst, f, ln, arr, ent in items:
        n, mem = (undecorate(ent), False) if lst == "export" else base_name(ent)
        rows.append(dict(list=lst, file=f, line=ln, tu=tu_of(f) if lst in ("harness", "src") else "", array=arr,
                         entry=ent, **{"global": n or ""}, _mem=mem))
    names = {r["global"] for r in rows if r["global"]}
    funcs = set()
    for r in csv.DictReader(open(os.path.join(ROOT, "config", "symbols.csv"), newline="", encoding="utf-8")):
        if r.get("kind") in ("func", "function", "method"):
            funcs.add(r["name"].split("::")[-1])
    addrs, info = classify(names, refs, csvaddr)

    # 3. the open functions
    prog = {}
    if os.path.exists(a.progress):
        for f, r in json.load(open(a.progress, encoding="utf-8"))["files"].items():
            prog[f.replace("\\", "/")] = [int(v, 16) for v, s in ((r or {}).get("results") or {}).items() if s != "MATCH"]
    for r in rows:
        n = r["global"]
        op = prog.get(r["tu"], [])
        r["open"] = " ".join("0x%X" % v for v in sorted(op))
        if n in addrs:
            ad = addrs[n][0]
            i = info[ad]
            r.update({k: v for k, v in i.items() if k != "_sites"})
            r["addr"] = "0x%06X" % ad
            use = []
            for v in sorted(op):
                f = refs.func_at(v)
                if f and any(f[0] <= s < f[0] + f[1] for s in i["_sites"]):
                    use.append("0x%X" % v)
            r["open_use"] = " ".join(use)
        else:
            r.update(addr="", size="", loads="", stores="", addrs="", data="", why="", open_use="",
                     taken="func" if n.split("::")[-1] in funcs else "unknown")
    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    with open(a.out, "w", newline="", encoding="utf-8") as fh:
        w = csv.DictWriter(fh, COLS, delimiter="\t", extrasaction="ignore", lineterminator="\n")
        w.writeheader()
        w.writerows(rows)
    for lst in ("harness", "src", "export", "cppesc"):
        c = Counter(r["taken"] for r in rows if r["list"] == lst)
        print("%-8s %5d entries: %s" % (lst, sum(c.values()), "  ".join("%s %d" % kv for kv in c.most_common())))
    want = {t.strip() for t in a.taken.split(",")}
    if a.tu or a.open:
        for r in rows:
            if r["taken"] in want and (not a.tu or any(t in r["file"] for t in a.tu)) and (not a.open or r["open"]):
                print("%-3s %s:%s %s %s %s ld=%s st=%s use=%s" % (r["taken"], r["file"], r["line"], r["array"], r["entry"],
                                                                  r["addr"], r["loads"], r["stores"], r["open_use"]))
    print("->", rel_any(a.out))
    return 0


if __name__ == "__main__":
    sys.exit(main())
