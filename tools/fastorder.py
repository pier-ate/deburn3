"""fastorder: ECX-first vs EDX-first call set-up for every function our source declares __fastcall (esc293/esc295).

Rule (docs/RULES.md esc293): register arguments are set up right to left in DECLARATION order, `this` last,
whichever registers LTCG assigns. An explicit __fastcall (ECX = first declared, EDX = second) therefore always
sets EDX before ECX. A game callee whose every call site sets ECX before EDX cannot be an explicit __fastcall:
its EDX operand is declared before the ECX one (free function, e.g. __stdcall (edxArg, ecxArg, ...)) or is
`this` (member, this=EDX).

What it does:
  1. scans src/ and include/ (and harness/ with --harness) for `__fastcall NAME(` declarations/definitions and
     for PIN_FUNC(NAME) of such names;
  2. maps each name to a VA: `// FUNCTION: 0x..` directly above a definition, a `// 0x..` comment on the
     declaration line or the line above, else config/symbols.csv (qualified name, then the unique last
     component);
  3. reads the game callee's convention (convprobe analyse: reg-in) and every direct E8/E9 call/jmp site in the
     XBE, and for each site finds the last instruction in the set-up slice (since the previous call/jump/label
     boundary) that writes ECX and the one that writes EDX; the site is `ecx` (ECX set first), `edx` or `?`
     (one of them not set in the slice);
  4. classifies the callee: ECX-FIRST (every decided site ECX first, >= 1 decided), EDX-FIRST, MIXED, UNKNOWN
     (no decided site), plus whether the callee reads both ECX and EDX;
  5. crosses with NONMATCHING callers: the game function containing each site, its score from
     build/reports/scores.tsv and its status in build/progress.json.

Output build/reports/fastorder.tsv (sorted: ECX-FIRST with both registers first, then by the number of
NONMATCHING callers and their best score). Columns:
  class  va  name  regs  sites(ecx/edx/?)  nm_callers  best_score  callers(va:score|M)  decl(file:line)

usage: python tools/fastorder.py [--harness] [--va 0x..] [--name SUBSTR]
"""
import argparse
import bisect
import csv
import json
import os
import re
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)
import repo_paths  # noqa: E402

import capstone  # noqa: E402
import capstone.x86  # noqa: E402
import convprobe  # noqa: E402
from xbe import Xbe  # noqa: E402

DECL = re.compile(r"__fastcall\s+([A-Za-z_][\w]*(?:::[~A-Za-z_][\w]*)*)\s*\(")
FUNC = re.compile(r"//\s*(?:FUNCTION|STUB|NONMATCHING)?:?\s*0x([0-9A-Fa-f]{4,8})")
ANYVA = re.compile(r"\b0x([0-9A-Fa-f]{5,8})\b")
ECX = {"ecx", "cx", "cl", "ch"}
EDX = {"edx", "dx", "dl", "dh"}


def scan_decls(dirs):
    out = {}  # name -> list of (file, line, va or None)
    for d in dirs:
        for dp, _, fs in os.walk(os.path.join(ROOT, d)):
            for f in fs:
                if not f.endswith((".cpp", ".h", ".hpp", ".c", ".inl")):
                    continue
                p = os.path.join(dp, f)
                try:
                    lines = open(p, encoding="utf-8", errors="replace").read().splitlines()
                except OSError:
                    continue
                rel = os.path.relpath(p, ROOT).replace("\\", "/")
                for n, ln in enumerate(lines):
                    s = ln.split("//")[0]
                    m = DECL.search(s)
                    if not m or "typedef" in s or "(*" in s or "(__fastcall *" in ln:
                        continue
                    va = None
                    for k in range(n - 1, max(-1, n - 30), -1):
                        fm = re.search(r"//\s*FUNCTION:\s*0x([0-9A-Fa-f]+)", lines[k])
                        if fm:
                            va = int(fm.group(1), 16)
                            break
                        if lines[k].strip() and not lines[k].strip().startswith("//"):
                            break
                    if va is None:
                        cm = ln.split("//", 1)[1] if "//" in ln else ""
                        am = ANYVA.search(cm)
                        if am:
                            va = int(am.group(1), 16)
                    out.setdefault(m.group(1), []).append((rel, n + 1, va))
    return out


def scan_pins(dirs):
    """name -> files that PIN_FUNC(name) (a pinned explicit __fastcall keeps ECX/EDX and sets EDX first)."""
    out = {}
    pin = re.compile(r"PIN_FUNC\s*\(\s*(?:[\w]+::)*([~\w]+)\s*\)")
    for d in dirs:
        for dp, _, fs in os.walk(os.path.join(ROOT, d)):
            for f in fs:
                if f.endswith((".cpp", ".h", ".hpp", ".c", ".inl")):
                    p = os.path.join(dp, f)
                    rel = os.path.relpath(p, ROOT).replace("\\", "/")
                    for m in pin.finditer(open(p, encoding="utf-8", errors="replace").read()):
                        out.setdefault(m.group(1), set()).add(rel)
    return out


def load_symbols():
    full, last = {}, {}
    with open(os.path.join(ROOT, "config", "symbols.csv"), encoding="utf-8") as fh:
        for row in csv.DictReader(fh):
            try:
                va = int(row["address"], 16)
            except (ValueError, KeyError):
                continue
            nm = row["name"].strip()
            full.setdefault(nm, va)
            last.setdefault(nm.split("::")[-1], set()).add(va)
    return full, last


def load_status():
    scores = {}
    p = os.path.join(ROOT, "build", "reports", "scores.tsv")
    if os.path.exists(p):
        for ln in open(p).read().splitlines()[1:]:
            c = ln.split("\t")
            try:
                scores[int(c[1], 16)] = (int(c[0]), c[3] if len(c) > 3 else "")
            except (ValueError, IndexError):
                pass
    status = {}
    p = os.path.join(ROOT, "build", "progress.json")
    if os.path.exists(p):
        for tu, e in json.load(open(p)).get("files", {}).items():
            for v, st in (e.get("results") or {}).items():
                status[int(v, 16)] = (st, tu)
    return scores, status


def norm(regs, img_ins):
    return {img_ins.reg_name(r) for r in regs}


def site_order(slice_ins):
    """'ecx' / 'edx' / 'mix' / '?': which of ECX and EDX is set up first in the set-up slice.

    Each register's argument chain starts at its last fresh definition (a write that does not read the
    register; a read without a write, e.g. `push ecx` of a temp, ends the earlier chain) and ends at its last
    write. Disjoint chains decide the site; overlapping (scheduled-together) chains give 'mix'; a register not
    written in the slice gives '?'."""
    ch = {}
    free = False
    for name, grp in (("ecx", ECX), ("edx", EDX)):
        start = last = None
        srcs = set()
        for k, p in enumerate(slice_ins):
            r, w = convprobe.regs_rw(p)
            rn = {x if isinstance(x, str) else p.reg_name(x) for x in r}
            wn = {x if isinstance(x, str) else p.reg_name(x) for x in w}
            if p.mnemonic == "xor" and len(p.operands) == 2 and p.op_str.split(",")[0].strip() == p.op_str.split(",")[1].strip():
                rn = set()
            if wn & grp:
                if not (rn & grp):
                    start, srcs = k, set()
                srcs |= rn - grp - {"eflags"}
                last = k
            elif rn & grp:
                start = last = None
        ch[name] = (start, last)
        # a one-instruction chain from no register but ESP/EBP (constant, `lea r,[esp+N]`, global load) is free for
        # the scheduler: it says nothing about the argument evaluation order (FindListener 0x148295 `mov ecx,edi;
        # mov edx,0x40b830` vs its EDX-first MATCH callers; SetupBar's two stack leas come in both orders).
        # Register copies are NOT free: they follow the declaration order (FeRowSetText's 23 sites, esc293's
        # KeyNodeFlags `mov ecx,ebp; mov edx,esi`).
        if start is not None and start == last and srcs <= {"esp", "ebp"}:
            free = True
    (se, le), (sd, ld) = ch["ecx"], ch["edx"]
    if le is None or ld is None:
        return "?"
    if free:
        return "free"
    if se is None:
        se = 0
    if sd is None:
        sd = 0
    if le < sd:
        return "ecx"
    if ld < se:
        return "edx"
    return "mix"


def sites(img, xb_text, tva, target):
    out = []
    for mt in re.finditer(b"[\xE8\xE9]", xb_text):
        i = mt.start()
        if i + 5 > len(xb_text):
            break
        if tva + i + 5 + struct.unpack_from("<i", xb_text, i + 1)[0] != target:
            continue
        site = tva + i
        fi = img.starts[bisect.bisect_right(img.starts, site) - 1]
        ins = [x for x in img.func(fi) if x.address <= site]
        if not ins or ins[-1].address != site:
            continue
        sl = []
        for p in reversed(ins[:-1]):
            if p.mnemonic == "call" or p.mnemonic.startswith("j") or p.mnemonic == "ret" or len(sl) >= 14:
                break
            sl.append(p)
        out.append((site, fi, site_order(list(reversed(sl)))))
    return out


def slice_before(ins, k, n=14):
    sl = []
    for p in reversed(ins[:k]):
        if p.mnemonic == "call" or p.mnemonic.startswith("j") or p.mnemonic == "ret" or len(sl) >= n:
            break
        sl.append(p)
    return list(reversed(sl))


def ours_mode(a):
    """Game vs our harness DLL: ECX/EDX set-up order per call site of every NONMATCHING src function (any callee)."""
    import collections
    import retslot as rs
    ca, sa = rs.ca, rs.sa
    cs = rs.new_cs()
    d, secs = sa.load_xbe()
    names = rs.build_names()
    scores, _ = load_status()
    prog = json.load(open(os.path.join(ROOT, "build", "progress.json")))["files"]
    # every src annotation names its VA too (symbols.csv names are often not the source name)
    for k in prog:
        tu = k.replace("\\", "/")
        if os.path.exists(os.path.join(ROOT, "src", tu)):
            for va, deco, name, _ in ca.annotated(tu):
                names[va].insert(0, (deco, name))
    rows = []
    stats = collections.Counter()
    for k, ent in sorted(prog.items()):
        tu = k.replace("\\", "/")
        if a.tu and a.tu not in tu:
            continue
        res = {int(v, 16): st for v, st in ent.get("results", {}).items()}
        if not os.path.exists(os.path.join(ROOT, "src", tu)):
            continue
        ann = [x for x in ca.annotated(tu) if res.get(x[0]) not in ("MATCH", None)]
        if not ann:
            continue
        dll = ca.Dll(tu)
        if not dll.ok:
            continue
        local = {va: (deco, name) for va, deco, name, _ in ca.annotated(tu)}
        for va, deco, name, _ in ann:
            gins = rs.func_ins(cs, sa.read(d, secs, va, rs.FMAX), va)
            n, sym = dll.count(deco, name)
            if n is None:
                continue
            oins = dll.func_ins(cs, sym)
            gby, oby = collections.defaultdict(list), collections.defaultdict(list)
            for kk, i in enumerate(gins):
                if i.mnemonic == "call" and i.bytes[0] == 0xE8:
                    gby[i.operands[0].imm].append((i.address, site_order(slice_before(gins, kk))))
            tmap = {}
            for t in gby:
                cands = list(names.get(t, []))
                if t in local:
                    cands.insert(0, local[t])
                for de, nm_ in cands:
                    sy = rs.resolve(dll, de, nm_)
                    if sy:
                        tmap[dll.syms[sy]] = t
                        break
            for kk, i in enumerate(oins):
                if i.mnemonic == "call" and i.bytes[0] == 0xE8 and i.operands[0].imm in tmap:
                    oby[tmap[i.operands[0].imm]].append((i.address, site_order(slice_before(oins, kk))))
            for t, gs in gby.items():
                if t not in tmap.values():
                    continue
                for n_, (gsite, go) in enumerate(gs):
                    oo = oby[t][n_][1] if n_ < len(oby[t]) else "-"
                    if go in ("ecx", "edx"):
                        stats[oo if oo in ("ecx", "edx") else "other"] += 1
                        stats["same" if go == oo else "x"] += 0
                    if go in ("ecx", "edx") and oo in ("ecx", "edx") and go == oo:
                        stats["agree"] += 1
                    if go in ("ecx", "edx") and (oo not in ("ecx", "edx") or go != oo):
                        rows.append((scores.get(va, ("", ""))[0], va, name, tu, t, rs.pretty(t, names), n_,
                                     gsite, go, oo))
    rows.sort(key=lambda r: (r[0] if r[0] != "" else 9999, r[1]))
    out = os.path.join(ROOT, "build", "reports", "fastorder_ours.tsv")
    with open(out, "w", encoding="utf-8") as fh:
        fh.write("score\tva\tname\ttu\tcallee\tcallee_name\tn\tgame_site\tgame\tours\n")
        for r in rows:
            fh.write("\t".join([str(r[0]), f"{r[1]:#x}", r[2], r[3], f"{r[4]:#x}", r[5], str(r[6]), f"{r[7]:#x}",
                                r[8], r[9]]) + "\n")
    print(f"game sites with a decided ECX/EDX order, paired with ours: {stats['agree']} agree, {len(rows)} opposite, "
          f"{stats['other']} ours undecided (free/mix/one register/no site)")
    print(f"{len(rows)} call sites where the game and our harness set ECX/EDX up in opposite order -> {out}")
    cnt = collections.Counter((r[4], r[5], r[8]) for r in rows)
    for (t, nm, g), c in cnt.most_common(a.top):
        print(f"  {t:#x} {nm[:40]:40} game {g}-first, ours opposite: {c} sites")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--ours", action="store_true",
                    help="compare the game's ECX/EDX set-up order with our last harness DLLs per call site of every "
                         "NONMATCHING src function (any callee) -> build/reports/fastorder_ours.tsv")
    ap.add_argument("--tu", help="--ours: only src TUs whose path contains this")
    ap.add_argument("--top", type=int, default=25)
    ap.add_argument("--harness", action="store_true", help="also scan harness/ declarations")
    ap.add_argument("--va", action="append", default=[])
    ap.add_argument("--name", action="append", default=[])
    ap.add_argument("--out", default=os.path.join(ROOT, "build", "reports", "fastorder.tsv"))
    a = ap.parse_args()
    if a.ours:
        return ours_mode(a)

    decls = scan_decls(["src", "include"] + (["harness"] if a.harness else []))
    pinned = scan_pins(["src", "include", "harness"])
    full, last = load_symbols()
    scores, status = load_status()
    img = convprobe.xbe_image()
    xb = Xbe(repo_paths.orig("default.xbe"))
    s = xb.section(".text")
    text = xb.d[s["raw"]:s["raw"] + s["rsize"]]

    byva = {}
    for nm, locs in decls.items():
        vas = {v for _, _, v in locs if v}
        if not vas:
            if nm in full:
                vas = {full[nm]}
            elif len(last.get(nm.split("::")[-1], ())) == 1:
                vas = set(last[nm.split("::")[-1]])
        for v in vas:
            e = byva.setdefault(v, {"names": set(), "locs": []})
            e["names"].add(nm)
            e["locs"] += locs
    want = {int(x, 16) for x in a.va}
    rows = []
    for va, e in sorted(byva.items()):
        if want and va not in want:
            continue
        if a.name and not any(n in x for x in e["names"] for n in a.name):
            continue
        if not 0x11000 <= va < 0x2CC200:
            continue
        try:
            c = convprobe.analyse(img, va)
        except Exception:
            c = None
        regs = " ".join(c["reg_in"]) if c else "?"
        both = c is not None and "ecx" in c["reg_in"] and "edx" in c["reg_in"]
        ss = sites(img, text, s["va"], va)
        ne = sum(1 for x in ss if x[2] == "ecx")
        nd = sum(1 for x in ss if x[2] == "edx")
        nm_ = sum(1 for x in ss if x[2] == "mix")
        nq = len(ss) - ne - nd - nm_
        cls = "UNKNOWN" if ne + nd == 0 else "ECX-FIRST" if nd == 0 else "EDX-FIRST" if ne == 0 else "MIXED"
        short = {n.split("::")[-1] for n in e["names"]}
        pins = sorted({p for n in short for p in pinned.get(n, ())})
        callers = {}
        for _, f, _ in ss:
            st = status.get(f, ("?", ""))[0]
            sc = scores.get(f, (None, ""))[0]
            callers[f] = "M" if st == "MATCH" else (str(sc) if sc is not None else ("nm" if st != "?" else "-"))
        nm = [f for f, t in callers.items() if t not in ("M", "-")]
        best = min([int(t) for t in callers.values() if t.isdigit()] or [9999])
        verdict = ("CONFLICT" if pins else "REVIEW") if cls == "ECX-FIRST" and both else ""
        rows.append((cls, both, va, "/".join(sorted(e["names"])), regs, f"{ne}/{nd}/{nm_}/{nq}", len(nm),
                     best if best < 9999 else "", " ".join(f"{f:#x}:{t}" for f, t in sorted(callers.items())),
                     " ".join(sorted({f"{p}:{l}" for p, l, _ in e["locs"]})), verdict, " ".join(pins) or "-"))
    order = {"ECX-FIRST": 0, "MIXED": 1, "UNKNOWN": 2, "EDX-FIRST": 3}
    rows.sort(key=lambda r: (order[r[0]], not r[1], -r[6], r[7] if r[7] != "" else 9999))
    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    with open(a.out, "w", encoding="utf-8") as fh:
        fh.write("class\tverdict\tva\tname\tregs\tsites(ecx/edx/mix/?)\tnm_callers\tbest_score\tpinned_in\tcallers\tdecl\n")
        for r in rows:
            fh.write("\t".join([r[0] + ("" if r[1] else "(1reg)"), r[10] or "-", f"{r[2]:#x}"]
                               + [str(x) for x in r[3:8]] + [r[11]] + [str(x) for x in r[8:10]]) + "\n")
    cnt = {}
    for r in rows:
        cnt[r[0]] = cnt.get(r[0], 0) + 1
    print(f"{len(rows)} callees: " + ", ".join(f"{k} {v}" for k, v in sorted(cnt.items())))
    print(f"-> {a.out}")
    for r in rows[:25]:
        if r[0] == "ECX-FIRST" and r[1]:
            print(f"  {r[10]:8} {r[2]:#x} {r[3][:36]:36} regs[{r[4]}] sites {r[5]} nm {r[6]} best {r[7]} pinned {r[11]}")


if __name__ == "__main__":
    main()
