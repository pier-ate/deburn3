"""Compare the hybrid final link (tools/finallink.py) with orig/default.xbe.

usage: python tools/finaldiff.py [--dir build/finallink] [--top N]

Reports (stdout and DIR/finaldiff.txt, DIR/finaldiff.json):
  - SHA-1 of both files, the section table side by side, the .text size delta;
  - per game function (the original's function list, finallink.game_functions): placed at the same address? slot
    size (start to next function start, padding included) equal? bytes identical, exactly and with addresses masked
    (harness.compare: instruction text equal once image addresses on both sides are treated as alike, with a 1:1
    mapping check), cross-tabulated against the harness status in build/progress.json;
  - the first divergence in .text and how the layout drifts after it (address delta runs; order vs the original by
    longest increasing subsequence; the object sequence of our .text);
  - .rdata/.data/.bss: sizes, first divergence, differing dwords;
  - causes of non-identity ranked by bytes (original slot bytes per function category, plus structural rows).
Only the full-link SHA-1 proves byte identity; per-function "identical" here is evidence only.
"""
import argparse
import bisect
import collections
import contextlib
import csv
import hashlib
import io
import json
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(__file__))
import repo_paths  # noqa: E402
import xdk  # noqa: E402
import harness  # noqa: E402
import finallink  # noqa: E402
from xbe import Xbe  # noqa: E402

ROOT = xdk.ROOT
MAPLINE = re.compile(r"\s*([0-9a-f]{4}):([0-9a-f]{8})\s+(\S+)\s+([0-9a-f]{8})\s+(f\s+)?(i\s+)?(\S+)\s*$")


def pe_sections(exe):
    d = open(exe, "rb").read()
    pe = struct.unpack_from("<I", d, 0x3C)[0]
    nsec = struct.unpack_from("<H", d, pe + 6)[0]
    opt = struct.unpack_from("<H", d, pe + 20)[0]
    base = struct.unpack_from("<I", d, pe + 24 + 28)[0]
    out = []
    for i in range(nsec):
        o = pe + 24 + opt + i * 40
        out.append((d[o:o + 8].rstrip(b"\0").decode(), base + struct.unpack_from("<I", d, o + 12)[0]))
    return base, out


def read_map(mapf, delta):
    """[(xbe_va, symbol, is_func, object)] for every public symbol, PE addresses moved to XBE addresses."""
    out = []
    for line in open(mapf, errors="replace"):
        m = MAPLINE.match(line)
        if m and m.group(3) != "___ImageBase":
            out.append((int(m.group(4), 16) + delta, m.group(3), bool(m.group(5)), m.group(7)))
    return out


def lis_keep(seq):
    """Indices of a longest increasing subsequence of seq."""
    tails, tails_i, prev = [], [], [-1] * len(seq)
    for i, v in enumerate(seq):
        k = bisect.bisect_left(tails, v)
        if k == len(tails):
            tails.append(v)
            tails_i.append(i)
        else:
            tails[k], tails_i[k] = v, i
        prev[i] = tails_i[k - 1] if k else -1
    keep, i = set(), tails_i[-1] if tails_i else -1
    while i >= 0:
        keep.add(i)
        i = prev[i]
    return keep


DATA_RANGE = (0x36B7C0, 0x76B940)     # the original .rdata + .data (with its zero-fill tail)


def addr_pairs(o, ni, orig_img, new_img):
    """(original, ours) image-address operand pairs of two equal-length instruction lists (harness.same's pairs)."""
    o_lo, o_hi = o[0].address, o[-1].address + o[-1].size
    n_lo, n_hi = ni[0].address, ni[-1].address + ni[-1].size
    pairs = []
    for x, y in zip(o, ni):
        harness.same(harness.text(x, o_lo, o_hi), harness.text(y, n_lo, n_hi), orig_img, new_img, pairs)
    return pairs


def harness_status():
    p = os.path.join(ROOT, "build", "progress.json")
    st = {}
    if os.path.exists(p):
        for f, e in json.load(open(p))["files"].items():
            for va, v in (e.get("results") or {}).items():
                st[int(va, 16)] = "MATCH" if v == "MATCH" else "differs"
    return st


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--dir", default=os.path.join(ROOT, "build", "finallink"))
    ap.add_argument("--top", type=int, default=25)
    ap.add_argument("--show", nargs="+", help="print the instruction diff of these original VAs (hex) and stop")
    a = ap.parse_args()
    D = a.dir
    lines = []

    def out(s=""):
        print(s)
        lines.append(s)

    orig_p = repo_paths.orig("default.xbe")
    ours_p = os.path.join(D, "default.retail.xbe")
    orig, ours = Xbe(orig_p), Xbe(ours_p)
    rep = {}
    sha_o = hashlib.sha1(open(orig_p, "rb").read()).hexdigest()
    sha_n = hashlib.sha1(open(ours_p, "rb").read()).hexdigest()
    final = os.path.join(D, "default.final.xbe")
    out(f"original SHA-1 {sha_o}  ({os.path.getsize(orig_p)} bytes)")
    out(f"ours     SHA-1 {sha_n}  ({os.path.getsize(ours_p)} bytes; default.final.xbe "
        f"{'exists' if os.path.exists(final) else 'not produced (xbe_finalize refused)'})")
    rep["sha1"] = dict(orig=sha_o, ours=sha_n, size_orig=os.path.getsize(orig_p), size_ours=os.path.getsize(ours_p))

    # ---- sections
    out("\nsections (name va vsize rsize): original | ours")
    so = {s["name"]: s for s in orig.sections}
    sn = {s["name"]: s for s in ours.sections}
    rep["sections"] = []
    for name in list(so) + [n for n in sn if n not in so]:
        o, n = so.get(name), sn.get(name)
        f = lambda s: f"{s['va']:#09x} {s['vsize']:#09x} {s['rsize']:#09x}" if s else "-" * 29
        dv = (n["vsize"] - o["vsize"]) if o and n else None
        same = o and n and orig.section_bytes(name) == ours.section_bytes(name)
        out(f"  {name:10} {f(o)} | {f(n)}  {'' if dv is None else f'dvsize {dv:+#x}'}{'  IDENTICAL' if same else ''}")
        rep["sections"].append(dict(name=name, orig=o and [o["va"], o["vsize"], o["rsize"]],
                                    ours=n and [n["va"], n["vsize"], n["rsize"]], identical=bool(same)))

    # ---- our symbols in XBE address space
    base, pesecs = pe_sections(os.path.join(D, "default.exe"))
    pe_text = dict(pesecs)[".text"]
    delta = sn[".text"]["va"] - pe_text
    syms = read_map(os.path.join(D, "default.map"), delta)
    addr = {s: v for v, s, _f, _o in syms}
    objof = {s: o for v, s, _f, o in syms}
    tlo, thi = sn[".text"]["va"], sn[".text"]["va"] + sn[".text"]["vsize"]
    src_va = {int(r["va"], 16): r["symbol"] for r in csv.DictReader(open(os.path.join(D, "src_va.csv")))}
    gfuncs = finallink.game_functions()
    # function boundaries on our side: every function symbol except the _f_<va> labels a blob defines inside a game
    # function (Ghidra fragment starts, e.g. inside 0x14860), which would cut the blob copy short
    gstart = {f"_f_{va:08x}" for va, _ in gfuncs}
    fstarts = sorted({v for v, s, f, o in syms if f and tlo <= v < thi and (not s.startswith("_f_") or s in gstart
                                                                           or not o.startswith("g_"))} | {thi})
    hstat = harness_status()
    orig_img = (orig.base, orig.base + orig.hdr["size_image"])
    new_img = (ours.base, ours.base + ours.hdr["size_image"])

    if a.show:      # side-by-side instruction diff of the given original VAs, then stop
        ends = dict(gfuncs)
        for s in a.show:
            va = int(s, 16)
            name = src_va.get(va) or f"_f_{va:08x}"
            n = addr.get(name)
            print(f"== {va:#x} {name} -> {n and hex(n)} (harness {hstat.get(va)})")
            if n is None:
                continue
            nend = fstarts[bisect.bisect_right(fstarts, n)]
            o = harness.func_insns(harness.orig_code(orig, va, ends.get(va)), va, ends.get(va))
            ni = harness.func_insns(ours.read_va(n, nend - n + 0x40), n, nend)
            harness.compare(o, ni, orig_img, new_img, True)
        return
    rsites_t, rtype = {}, {}
    for r in csv.DictReader(open(repo_paths.build_map("relocs.csv"))):
        rsites_t[int(r["site_va"], 16)] = int(r["target_va"], 16)
        rtype[int(r["site_va"], 16)] = r["type"]
    rsites = sorted(rsites_t)
    rows = []
    for va, end in gfuncs:
        name = src_va.get(va) or f"_f_{va:08x}"
        kind = "src" if va in src_va else "blob"
        h = hstat.get(va, "not decompiled") if kind == "src" else ("blob (decompiled, not in our link)"
                                                                    if va in hstat else "blob")
        n = addr.get(name)
        r = dict(va=va, end=end, size=end - va, name=name, kind=kind, harness=h, ours=n)
        if n is None:
            r.update(state="not emitted", same_addr=False)
            rows.append(r)
            continue
        nend = fstarts[bisect.bisect_right(fstarts, n)] if bisect.bisect_right(fstarts, n) < len(fstarts) else thi
        r["our_size"] = nend - n
        ob, nb = orig.read_va(va, end - va), ours.read_va(n, end - va)
        r["same_addr"] = n == va
        if ob == nb and r["our_size"] == end - va:
            r["state"] = "identical"
        elif kind == "blob":
            # a blob copy differs only at the original's relocation sites unless delinking broke it; the
            # instruction-level comparison misreads relocated jump tables (0x14860), so mask the sites instead
            ob, nb = bytearray(ob), bytearray(nb)
            i = bisect.bisect_left(rsites, va)
            while i < len(rsites) and rsites[i] < end:
                k = rsites[i] - va
                ob[k:k + 4] = nb[k:k + 4] = b"\0\0\0\0"
                i += 1
            r["state"] = "masked-equal" if ob == nb else "differs"
            if r["state"] == "masked-equal":
                # data operands: the original's relocation sites that point into .rdata/.data
                ob0 = orig.read_va(va, end - va)
                nb0 = ours.read_va(n, end - va)
                dk = [rsites_t[s] for s in rsites[bisect.bisect_left(rsites, va):bisect.bisect_left(rsites, end)]
                      if DATA_RANGE[0] <= rsites_t[s] < DATA_RANGE[1]]
                sites = [s for s in rsites[bisect.bisect_left(rsites, va):bisect.bisect_left(rsites, end)]
                         if DATA_RANGE[0] <= rsites_t[s] < DATA_RANGE[1]]
                r["data_refs"] = len(dk)
                r["data_moved"] = sum(1 for s in sites if ob0[s - va:s - va + 4] != nb0[s - va:s - va + 4])
                # code operands (esc63): every other relocation site, compared as the absolute target (a REL32
                # displacement differs whenever the function itself moved)
                csites = [s for s in rsites[bisect.bisect_left(rsites, va):bisect.bisect_left(rsites, end)]
                          if not DATA_RANGE[0] <= rsites_t[s] < DATA_RANGE[1]]

                def tgt(b, base, s):
                    v = struct.unpack_from("<I", b, s - va)[0]
                    return (base + (s - va) + 4 + v) & 0xFFFFFFFF if rtype.get(s) == "REL32" else v
                r["code_refs"] = len(csites)
                r["code_moved"] = sum(1 for s in csites if tgt(ob0, va, s) != tgt(nb0, n, s))
        else:
            o = harness.func_insns(harness.orig_code(orig, va, end), va, end)
            ni = harness.func_insns(ours.read_va(n, max(nend - n, 1) + 0x40), n, nend)
            with contextlib.redirect_stdout(io.StringIO()):
                ok = bool(o and ni) and harness.compare(o, ni, orig_img, new_img, False)
            r["state"] = "masked-equal" if ok else "differs"
            if ok:
                ap_ = addr_pairs(o, ni, orig_img, new_img)
                dp = {(x, y) for x, y in ap_ if DATA_RANGE[0] <= x < DATA_RANGE[1]}
                r["data_refs"] = len(dp)
                r["data_moved"] = sum(1 for x, y in dp if x != y)
                cp = {(x, y) for x, y in ap_ if not DATA_RANGE[0] <= x < DATA_RANGE[1]}
                r["code_refs"] = len(cp)
                r["code_moved"] = sum(1 for x, y in cp if x != y)
        rows.append(r)

    # per-function table (finaldiff_funcs.csv): which functions sit in each cell of the cross-tab below, e.g. the
    # harness MATCHes the whole-program link loses (2026-10-16: 312 of them, only counted until now)
    keys = ["va", "kind", "harness", "state", "size", "our_size", "data_refs", "data_moved", "code_refs", "code_moved"]
    with open(os.path.join(D, "finaldiff_funcs.csv"), "w", newline="") as f:
        w = csv.DictWriter(f, keys, extrasaction="ignore")
        w.writeheader()
        for r in rows:
            w.writerow({k: (f"0x{r[k]:08X}" if k == "va" and isinstance(r.get(k), int) else r.get(k, "")) for k in keys})

    # ---- cross-tab
    out("\nper game function: harness status x final-link state (count / original bytes)")
    states = ["identical", "masked-equal", "differs", "not emitted"]
    tab = collections.defaultdict(lambda: collections.Counter())
    tabb = collections.defaultdict(lambda: collections.Counter())
    for r in rows:
        key = r["harness"] if r["kind"] == "src" else r["harness"]
        tab[key][r["state"]] += 1
        tabb[key][r["state"]] += r["size"]
    out(f"  {'harness':36}" + "".join(f"{s:>22}" for s in states))
    for k in sorted(tab):
        out(f"  {k:36}" + "".join(f"{tab[k][s]:>8} /{tabb[k][s]:>10}  " for s in states))
    tot = collections.Counter(r["state"] for r in rows)
    out(f"  {'total':36}" + "".join(f"{tot[s]:>22}" for s in states))
    same_addr = sum(1 for r in rows if r.get("same_addr"))
    out(f"  at the original address: {same_addr}/{len(rows)}; same slot size: "
        f"{sum(1 for r in rows if r.get('our_size') == r['size'])}/{len(rows)}")
    rep["crosstab"] = {k: dict(tab[k]) for k in tab}
    rep["crosstab_bytes"] = {k: dict(tabb[k]) for k in tabb}
    rep["same_addr"] = same_addr
    # data placement (esc61): of the masked-equal functions, how many have every data operand (an address in the
    # original .rdata/.data) at the original address, i.e. would be identical if code were placed right
    me = [r for r in rows if r["state"] == "masked-equal"]
    nod = sum(1 for r in me if not r.get("data_refs"))
    dok = sum(1 for r in me if r.get("data_refs") and not r.get("data_moved"))
    dbad = sum(1 for r in me if r.get("data_moved"))
    nref = sum(r.get("data_refs", 0) for r in me)
    nmov = sum(r.get("data_moved", 0) for r in me)
    out(f"  masked-equal by data operands: {nod} without data operands, {dok} with every data operand at the "
        f"original address, {dbad} with some moved ({nmov} of {nref} distinct data operands moved)")
    rep["masked_equal_data"] = dict(no_data=nod, data_at_orig=dok, data_moved=dbad, refs=nref, moved=nmov)
    # code placement (esc63): the same for code operands (call/jmp targets, code pointers), as absolute targets
    ncd = sum(1 for r in me if not r.get("code_refs"))
    cok = sum(1 for r in me if r.get("code_refs") and not r.get("code_moved"))
    cbad = sum(1 for r in me if r.get("code_moved"))
    both = sum(1 for r in me if not r.get("code_moved") and not r.get("data_moved"))
    out(f"  masked-equal by code operands: {ncd} without code operands, {cok} with every code operand at the original "
        f"address, {cbad} with some moved; {both} with every code and data operand at the original address")
    rep["masked_equal_code"] = dict(no_code=ncd, code_at_orig=cok, code_moved=cbad, all_operands_at_orig=both)

    # ---- first divergence and drift
    ot, nt = orig.section_bytes(".text"), ours.section_bytes(".text")
    first = next((i for i in range(min(len(ot), len(nt))) if ot[i] != nt[i]), None)
    out("\n.text: original %#x bytes, ours %#x (delta %+d)" % (len(ot), len(nt), len(nt) - len(ot)))
    if first is not None:
        fva = so[".text"]["va"] + first
        gi = bisect.bisect_right([g[0] for g in gfuncs], fva) - 1
        g = rows[gi] if gi >= 0 and fva < gfuncs[gi][1] else None
        out(f"first differing .text byte: {fva:#x}" + (f" in game function {g['va']:#x} ({g['name']}, {g['kind']}, "
                                                        f"harness {g['harness']}, final {g['state']})" if g else ""))
        rep["first_text_divergence"] = fva
    placed = [r for r in rows if r["ours"] is not None]
    out("\nlayout drift (our address - original address), runs of equal delta, first 30:")
    runs, prev = [], None
    for r in placed:
        d = r["ours"] - r["va"]
        if d != prev:
            runs.append([r["va"], d, 1])
            prev = d
        else:
            runs[-1][2] += 1
    for va, d, c in runs[:30]:
        out(f"  from {va:#08x}: delta {d:+#x} ({c} functions)")
    out(f"  {len(runs)} runs in total")
    rep["drift_runs"] = len(runs)
    by_ours = sorted(placed, key=lambda r: r["ours"])
    keep = lis_keep([r["va"] for r in by_ours])
    moved = [r for i, r in enumerate(by_ours) if i not in keep]
    out(f"\norder: {len(placed) - len(moved)}/{len(placed)} placed game functions in original relative order "
        f"(longest increasing subsequence); {len(moved)} out of order, first 15:")
    for r in sorted(moved, key=lambda r: r["va"])[:15]:
        out(f"  {r['va']:#08x} {r['name'][:60]} ({r['kind']}) at {r['ours']:#08x}")
    rep["out_of_order"] = len(moved)

    # object sequence of our .text (runs of the same kind of contributor)
    def kind_of(o):
        if o.startswith("g_") or o.startswith("xcu_init") or o.startswith("code_"):
            return "blob:" + ("game" if o.startswith("g_") else o.split(".")[0])
        if o.endswith(".lib") or ":" in o:
            return "lib:" + o.split(":")[0]
        if o.startswith("mvp_") or o.startswith("stubs"):
            return "stub"
        return "src"
    out("\nour .text contributors in address order (runs; kind, start, functions):")
    seq = []
    for v, s, f, o in sorted(x for x in syms if x[2] and tlo <= x[0] < thi):
        k = kind_of(o)
        if seq and seq[-1][0] == k:
            seq[-1][2] += 1
        else:
            seq.append([k, v, 1])
    for k, v, c in seq[:40]:
        out(f"  {v:#08x} {k:24} {c}")
    out(f"  ... {len(seq)} runs")
    rep["text_runs"] = len(seq)

    # ---- data
    out("\ndata sections:")
    rep["data"] = {}
    for name in (".rdata", ".data"):
        if name not in sn:
            continue
        ob, nb = orig.section_bytes(name), ours.section_bytes(name)
        f1 = next((i for i in range(min(len(ob), len(nb))) if ob[i] != nb[i]), None)
        nd = sum(1 for i in range(0, min(len(ob), len(nb)) - 3, 4) if ob[i:i + 4] != nb[i:i + 4])
        bss_o = so[name]["vsize"] - so[name]["rsize"]
        bss_n = sn[name]["vsize"] - sn[name]["rsize"]
        out(f"  {name}: raw {len(ob):#x} -> {len(nb):#x} ({len(nb) - len(ob):+d}); first divergence "
            f"{'none' if f1 is None else hex(so[name]['va'] + f1)}; differing dwords {nd}; zero-fill tail (bss) "
            f"{bss_o:#x} -> {bss_n:#x}")
        rep["data"][name] = dict(raw_orig=len(ob), raw_ours=len(nb), first=f1 is not None and so[name]["va"] + f1,
                                 diff_dwords=nd, bss_orig=bss_o, bss_ours=bss_n)
    # the original's data range read at the same VAs on both sides (raw part only; the zero-fill tail is zero in both)
    eqd = totd = 0
    for name in (".rdata", ".data"):
        s = so[name]
        try:
            ob, nb = orig.read_va(s["va"], s["rsize"]), ours.read_va(s["va"], s["rsize"])
        except Exception:
            continue
        totd += len(ob) // 4
        eqd += sum(1 for i in range(0, len(ob) - 3, 4) if ob[i:i + 4] == nb[i:i + 4])
    out(f"  original .rdata+.data raw dwords equal at the same VA: {eqd}/{totd}")
    rep["data_same_va_dwords"] = [eqd, totd]
    iat_o = orig.read_va(orig.kthunk, 0x250)
    iat_n = ours.read_va(ours.kthunk, 0x250)
    out(f"  kernel thunk table: original {orig.kthunk:#x}, ours {ours.kthunk:#x}; first 0x250 bytes "
        f"{'identical' if iat_o == iat_n else 'differ'}")
    rep["iat_identical"] = iat_o == iat_n

    # ---- causes
    out("\ncauses of non-identity, game functions by original slot bytes:")
    cause = collections.Counter()
    ccount = collections.Counter()
    for r in rows:
        if r["state"] == "identical":
            continue
        if r["state"] == "not emitted":
            c = "src function not emitted (inlined away or MVP-only)"
        elif r["state"] == "masked-equal":
            c = "relocated operands only (layout/data shift)"
        elif r["kind"] == "blob":
            c = "blob function differs beyond addresses (delink/boundary)"
        elif r["harness"] == "MATCH":
            c = "harness MATCH lost in the whole-program link (convention/inlining)"
        else:
            c = "function not matched yet (harness differs)"
        cause[c] += r["size"]
        ccount[c] += 1
    for c, b in cause.most_common():
        out(f"  {b:>9} bytes  {ccount[c]:>5} functions  {c}")
    rep["causes"] = {c: dict(bytes=b, functions=ccount[c]) for c, b in cause.items()}
    gsrc = {s for s in src_va.values()}
    extra = [(v, s, o) for v, s, f, o in syms if f and tlo <= v < thi and kind_of(o) == "src" and s not in gsrc]
    eb = 0
    for v, s, o in extra:
        i = bisect.bisect_right(fstarts, v)
        eb += (fstarts[i] if i < len(fstarts) else thi) - v
    out(f"  extra src code not in the original's function list (unannotated helpers, out-of-line copies): "
        f"{len(extra)} functions, {eb} bytes")
    rep["extra_src"] = dict(functions=len(extra), bytes=eb, first=[s for _, s, _ in extra[:40]])
    json.dump(dict(rep, rows=[{k: (hex(v) if k in ("va", "end", "ours") and v is not None else v)
                               for k, v in r.items()} for r in rows]),
              open(os.path.join(D, "finaldiff.json"), "w"), indent=1)
    open(os.path.join(D, "finaldiff.txt"), "w").write("\n".join(lines) + "\n")


if __name__ == "__main__":
    main()
