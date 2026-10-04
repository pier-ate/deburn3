"""Name functions in an XBE section that came from a CIL (/GL, LTCG-intermediate) .lib.

CIL libraries (d3d8ltcg.lib, xgraphicsltcg.lib, dmusicltcg.lib, xactengltcg.lib) hold compiler IR, not
machine code, so tools/libmatch.py cannot byte-match them. This tool makes the code exist first and then
matches it fuzzily:

  1. build: link a DLL with /LTCG from the .lib(s), /INCLUDE'ing every public symbol of the selected
     archive members (the first linker member lists them, including C++ internals). Members whose
     codegen needs a missing PCH (xgraphics' HLSL compiler) are excluded with --skip-members.
  2. match: disassemble every function of the DLL (from the /MAP, publics + statics) and every function
     start in the XBE section (Ghidra functions.csv if given, plus every call/jmp target that lands in
     the section, plus starts after inter-function padding), normalise the instructions (registers
     masked, branch targets dropped, small immediates and struct displacements kept, absolute addresses
     masked), and score every pair:
         0.45 * SequenceMatcher(full tokens) + 0.25 * SequenceMatcher(mnemonics) + 0.30 * constant Jaccard
     then propagate through the call graph: a pair whose callees map to matched pairs gains, a pair
     whose callees contradict loses. Greedy one-to-one assignment by score, iterated 3 times.
  Confidence: high   = score >= 0.80 and margin >= 0.10 over the runner-up (or callees agree);
              medium = score >= 0.60;   low = anything else assigned.
  LTCG context differs between our DLL (all symbols forced) and the game (only what it uses), so register
  choice, custom conventions and inlining differ; that is why matching is fuzzy, not byte-exact.

usage:
  python tools/cilmatch.py build --lib d3d8ltcg.lib [--lib xgraphicsltcg.lib] --out build/cil/d3d
         [--members REGEX] [--skip-members REGEX] [--extra-lib xboxkrnl.lib]
  python tools/cilmatch.py match --out build/cil/d3d [--out build/cil/xg] --section D3D [--section XGRPH]
         [--funcs build/map/functions.csv] [--csv config/cil/d3dnames.csv] [--overrides hand.csv]
         [--xbe orig/default.xbe] [-v]

Libs are looked up in sdk/xdk5849/XDK/xbox/lib unless a path is given. xgraphicsltcg.lib needs
`--extra-lib xboxkrnl.lib --extra-lib libcmt.lib` (swizzler.obj's SEH prolog; without it LINK dies with
LNK1000) and --members to skip the HLSL compiler members (they need a PCH that is not shipped).
Recipe used for B3 (esc16):
  python tools/cilmatch.py build --lib d3d8ltcg.lib --out build/cil/d3d
  python tools/cilmatch.py build --lib xgraphicsltcg.lib --extra-lib xboxkrnl.lib --extra-lib libcmt.lib
         --out build/cil/xg --members "swizzler|header|xgmath|pushbuffer|bitmap|surfacetofile|writexpr|s3_"
  python tools/cilmatch.py match --out build/cil/d3d --out build/cil/xg --section D3D --section XGRPH
         --overrides config/cil/d3d_overrides.csv --csv config/cil/d3dnames.csv `build` writes <out>/cil.dll and
<out>/cil.map. `match` prints and writes va,symbol,confidence,evidence.
"""
import argparse
import csv
import difflib
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(__file__))
import xdk  # noqa: E402
from xbe import Xbe  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
LIBDIR = os.path.join(ROOT, "sdk", "xdk5849", "XDK", "xbox", "lib")


# ---------------------------------------------------------------- archive / build
def archive_index(path):
    """[(symbol, member_name)] from the first linker member of a COFF archive."""
    d = open(path, "rb").read()
    if d[:8] != b"!<arch>\n":
        raise ValueError(f"{path}: not an archive")
    size = int(d[8 + 48:8 + 58])
    body = d[68:68 + size]
    n = struct.unpack(">I", body[:4])[0]
    offs = struct.unpack(">%dI" % n, body[4:4 + 4 * n])
    names = body[4 + 4 * n:].split(b"\0")[:n]
    # member names (resolve long names)
    longnames, off, mname = b"", 8, {}
    while off + 60 <= len(d):
        hdr = d[off:off + 60]
        nm = hdr[:16].decode("latin1").strip()
        sz = int(hdr[48:58])
        if nm == "//":
            longnames = d[off + 60:off + 60 + sz]
        elif nm.startswith("/") and nm[1:].isdigit():
            o = int(nm[1:])
            mname[off] = longnames[o:longnames.index(b"\0", o)].decode("latin1").rstrip("/")
        elif nm not in ("/", "//"):
            mname[off] = nm.rstrip("/")
        off += 60 + sz + (sz & 1)
    return [(s.decode("latin1"), mname.get(o, "?")) for s, o in zip(names, offs)]


def libpath(p):
    return p if os.path.exists(p) else os.path.join(LIBDIR, p)


def cmd_build(a):
    os.makedirs(a.out, exist_ok=True)
    syms = []
    for lib in a.lib:
        for s, m in archive_index(libpath(lib)):
            if s.startswith(("??_C@", "__real@", "__xmm@", "__imp_")):
                continue
            if a.members and not re.search(a.members, m):
                continue
            if a.skip_members and re.search(a.skip_members, m):
                continue
            if a.symbols and not re.search(a.symbols, s):
                continue
            syms.append(s)
    rsp = os.path.join(a.out, "include.rsp")
    with open(rsp, "w") as f:
        f.write("\n".join(f"/INCLUDE:{s}" for s in sorted(set(syms))))
    dll, mp = os.path.join(a.out, "cil.dll"), os.path.join(a.out, "cil.map")
    args = ["/nologo", "/DLL", "/NOENTRY", "/NODEFAULTLIB", "/LTCG", "/MACHINE:X86", "/OPT:REF", "/OPT:NOICF",
            "/FORCE:UNRESOLVED", f"/MAP:{mp}", f"/OUT:{dll}", f"@{rsp}",
            *[libpath(x) for x in a.lib], *[libpath(x) for x in a.extra_lib]]
    r = xdk.run("link", args, capture_output=True, text=True)
    errs = [ln for ln in r.stdout.splitlines() if "error" in ln and "LNK2001" not in ln and "LNK2019" not in ln]
    print(f"{len(set(syms))} symbols included; link rc={r.returncode}")
    for ln in errs[:20]:
        print(" ", ln)
    if not os.path.exists(dll):
        sys.exit("link failed")


# ---------------------------------------------------------------- loading functions
def load_dll(out):
    """{va: (names, bytes)} for each function in the map, plus an address->bytes reader."""
    dll = open(os.path.join(out, "cil.dll"), "rb").read()
    pe = struct.unpack_from("<I", dll, 0x3C)[0]
    nsec = struct.unpack_from("<H", dll, pe + 6)[0]
    opt = struct.unpack_from("<H", dll, pe + 20)[0]
    base = struct.unpack_from("<I", dll, pe + 24 + 28)[0]
    secs = []
    for i in range(nsec):
        o = pe + 24 + opt + i * 40
        vsz, rva, rsz, raw = struct.unpack_from("<4I", dll, o + 8)
        ch = struct.unpack_from("<I", dll, o + 36)[0]
        secs.append((base + rva, max(vsz, rsz), raw, rsz, ch))

    def read(va, n):
        for sva, sz, raw, rsz, ch in secs:
            if sva <= va < sva + rsz:
                return dll[raw + va - sva: raw + min(va - sva + n, rsz)]
        return b""

    def is_code(va):
        return any(sva <= va < sva + rsz and ch & 0x20 for sva, sz, raw, rsz, ch in secs)

    names, all_addrs = {}, set()
    for ln in open(os.path.join(out, "cil.map"), encoding="latin1"):
        m = re.match(r"\s*[0-9a-f]{4}:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8})\s+(f?)\s*(i?)\s*(\S*)", ln)
        if not m:
            continue
        va = int(m.group(2), 16)
        all_addrs.add(va)
        if m.group(3) == "f" and is_code(va):
            names.setdefault(va, []).append((m.group(1), m.group(5)))
    ends = sorted(all_addrs | {s[0] + s[3] for s in secs})
    funcs = {}
    for va, nm in names.items():
        nxt = next((e for e in ends if e > va), va + 0x1000)
        funcs[va] = (nm, trim(read(va, nxt - va)))
    return funcs


def trim(b):
    b = bytes(b)
    while b and b[-1] in (0xCC, 0x90, 0x00):
        b = b[:-1]
    return b


def xbe_funcs(x, section, funcs_csv):
    s = x.section(section)
    lo, hi = s["va"], s["va"] + s["rsize"]
    starts = set()
    if funcs_csv and os.path.exists(funcs_csv):
        for r in csv.DictReader(open(funcs_csv)):
            va = int(r["va"], 16)
            if lo <= va < hi:
                starts.add(va)
    # call / jmp rel32 targets from every executable section
    for sec in x.sections:
        if not sec["flags"] & 0x4:  # executable
            continue
        d = x.d[sec["raw"]:sec["raw"] + sec["rsize"]]
        for m in re.finditer(b"\xE8", d):
            i = m.start()
            if i + 5 > len(d):
                break
            t = (sec["va"] + i + 5 + struct.unpack_from("<i", d, i + 1)[0]) & 0xFFFFFFFF
            if lo <= t < hi and x.read_va(t, 1)[0] not in (0xCC, 0x00) and (t & 3 == 0 or t in starts):
                starts.add(t)
    # starts after padding at 16-byte boundaries
    d = x.read_va(lo, hi - lo)
    for i in range(16, len(d), 16):
        if d[i - 1] in (0xCC, 0x90) and d[i] not in (0xCC, 0x90, 0x00) and d[i - 2] in (0xCC, 0x90, 0xC3, 0xC2 & 0xFF):
            starts.add(lo + i)
    starts = sorted(starts)
    out = {}
    for i, va in enumerate(starts):
        nxt = starts[i + 1] if i + 1 < len(starts) else hi
        out[va] = trim(x.read_va(va, nxt - va))
    return out


# ---------------------------------------------------------------- normalisation
_md = None


def disasm(code, va):
    global _md
    if _md is None:
        import capstone
        _md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
        _md.detail = True
    return list(_md.disasm(code, va))


def norm(code, va, lo, hi):
    """tokens, mnemonics, constants, call targets"""
    from capstone.x86 import X86_OP_IMM, X86_OP_MEM, X86_OP_REG
    toks, mns, consts, calls = [], [], [], []
    for ins in disasm(code, va):
        mn = ins.mnemonic
        mns.append(mn)
        ops = []
        if mn == "call" or mn.startswith("j") or mn.startswith("loop"):
            o = ins.operands[0] if ins.operands else None
            if mn == "call" and o is not None and o.type == X86_OP_IMM:
                calls.append(o.imm)
            ops.append("L" if o is not None and o.type == X86_OP_IMM else "*")
        else:
            for o in ins.operands:
                if o.type == X86_OP_REG:
                    ops.append("r")
                elif o.type == X86_OP_IMM:
                    v = o.imm & 0xFFFFFFFF
                    if v < 0x10000 or v >= 0xFFFF0000:
                        ops.append(hex(v))
                        if v not in (0, 1, 0xFFFFFFFF):
                            consts.append(v)
                    else:
                        ops.append("A")
                elif o.type == X86_OP_MEM:
                    disp = o.mem.disp & 0xFFFFFFFF
                    sz = o.size  # access width tells template instantiations (BYTE/WORD/DWORD) apart
                    if o.mem.base == 0 and o.mem.index == 0:
                        ops.append(f"[A]{sz}")
                    elif disp < 0x10000 or disp >= 0xFFFF0000:
                        ops.append(f"[{disp:x}]{sz}" if o.mem.base not in (30, 44) else f"[s]{sz}")  # esp/ebp: frame
                        if disp not in (0, 4) and o.mem.base not in (30, 44):
                            consts.append(("d", disp))
                    else:
                        ops.append(f"[A]{sz}")
        toks.append(mn + " " + ",".join(ops))
    return toks, mns, consts, calls


def jacc(a, b):
    from collections import Counter
    ca, cb = Counter(a), Counter(b)
    u = sum((ca | cb).values())
    return sum((ca & cb).values()) / u if u else 0.5


# ---------------------------------------------------------------- match
def cmd_match(a):
    x = Xbe(a.xbe)
    L = {}
    for i, out in enumerate(a.out):
        shift = i << 28  # keep several DLLs (all based at 0x10000000) apart
        for va, (nm, code) in load_dll(out).items():
            if len(code) < 3:
                continue
            t, mn, c, calls = norm(code, va, 0, 0)
            L[va + shift] = (nm, t, mn, c, [v + shift for v in calls])
    X = {}
    for sec in a.section:
        for va, code in xbe_funcs(x, sec, a.funcs).items():
            if len(code) < 3:
                continue
            X[va] = (sec,) + norm(code, va, 0, 0)
    print(f"{len(L)} library functions, {len(X)} XBE functions")

    # pass 0: candidate scores
    cand = {}
    for xv, (sec, xt, xm, xc, xcalls) in X.items():
        sc = []
        for lv, (nm, lt, lm, lc, lcalls) in L.items():
            r = min(len(xm), len(lm)) / max(len(xm), len(lm))
            if r < 0.35:
                continue
            sm = difflib.SequenceMatcher(None, xm, lm, autojunk=False)
            if sm.real_quick_ratio() < 0.4 or sm.quick_ratio() < 0.45:
                continue
            q = sm.ratio()
            sc.append((q, lv))
        sc.sort(reverse=True)
        out = []
        for q, lv in sc[:12]:
            nm, lt, lm, lc, lcalls = L[lv]
            f = difflib.SequenceMatcher(None, xt, lt, autojunk=False).ratio()
            s = 0.45 * f + 0.25 * q + 0.30 * jacc(xc, lc)
            out.append([s, lv])
        cand[xv] = out

    assign = {}
    for it in range(4):
        rev = {lv: xv for xv, lv in assign.items()}
        scored = []
        for xv, cl in cand.items():
            xcalls = X[xv][4]
            for c in cl:
                s, lv = c[0], c[1]
                lcalls = L[lv][4]
                agree = dis = 0
                for t in xcalls:
                    if t in assign:
                        if assign[t] in lcalls:
                            agree += 1
                        else:
                            dis += 1
                bonus = 0.04 * min(agree, 4) - 0.02 * min(dis, 4) if it else 0
                scored.append((s + bonus, xv, lv, agree, dis))
        scored.sort(reverse=True)
        best = {}
        for s, xv, lv, ag, di in scored:
            best.setdefault(xv, []).append((s, lv, ag, di))
        assign, used, info = {}, set(), {}
        for s, xv, lv, ag, di in scored:
            if xv in assign or lv in used:
                continue
            assign[xv] = lv
            used.add(lv)
            alts = [b for b in best[xv] if b[1] != lv]
            info[xv] = (s, alts[0][0] if alts else 0.0, ag, di, alts[0][1] if alts else None)

    # ---- order refinement: the XBE keeps each object's functions contiguous and in the same order as the
    # DLL, so confident matches (anchors) bound the candidates for the functions between them.
    cache = {}

    def full(xv, lv):
        k = (xv, lv)
        if k not in cache:
            xt, xm, xc = X[xv][1], X[xv][2], X[xv][3]
            nm, lt, lm, lc, lcalls = L[lv]
            q = difflib.SequenceMatcher(None, xm, lm, autojunk=False).ratio()
            f = difflib.SequenceMatcher(None, xt, lt, autojunk=False).ratio()
            cache[k] = 0.45 * f + 0.25 * q + 0.30 * jacc(xc, lc)
        return cache[k]

    obj = {lv: L[lv][0][0][1] for lv in L}
    lorder = sorted(L)
    anchors = []
    for xv in sorted(assign):
        s, s2, ag, di, alt = info[xv]
        if s >= 0.80 and s - s2 >= 0.05 and ((s - s2) >= 0.10 or ag >= 2 or s >= 0.95):
            anchors.append(xv)
    # drop anchors that break the per-object order (keep the stronger of a crossing pair)
    changed = True
    while changed:
        changed = False
        for i in range(len(anchors) - 1):
            p, q = anchors[i], anchors[i + 1]
            lp, lq = assign[p], assign[q]
            if obj[lp] == obj[lq] and lp > lq and X[p][0] == X[q][0]:
                anchors.remove(p if info[p][0] < info[q][0] else q)
                changed = True
                break
    aset = set(anchors)
    used = {assign[v] for v in anchors}
    final = {v: (assign[v], info[v][0], "anchor") for v in anchors}
    xs = sorted(X)
    bounds = [None] + anchors + [None]
    for i in range(len(bounds) - 1):
        A, B = bounds[i], bounds[i + 1]
        G = [v for v in xs if (A is None or v > A) and (B is None or v < B) and v not in aset]
        if A is not None and B is not None:
            G = [v for v in G if X[v][0] == X[A][0] or X[v][0] == X[B][0]]
        if not G:
            continue
        la = assign[A] if A is not None else None
        lb = assign[B] if B is not None else None
        oa = obj[la] if la is not None else None
        ob = obj[lb] if lb is not None else None
        W = []
        for lv in lorder:
            if lv in used:
                continue
            if oa is not None and obj[lv] == oa and lv > la and (oa != ob or lv < lb):
                W.append(lv)
            elif ob is not None and oa != ob and obj[lv] == ob and lv < lb:
                W.append(lv)
        if not W:
            continue
        n, m = len(G), len(W)
        if n == m:  # same count between two anchors: pair in order (wrappers whose inlining differs score low)
            for g, w in zip(G, W):
                final[g] = (w, full(g, w), "order" if full(g, w) >= 0.55 else "forced")
                used.add(w)
            continue
        if n * m > 40000:
            continue
        D = [[0.0] * (m + 1) for _ in range(n + 1)]
        P = [[0] * (m + 1) for _ in range(n + 1)]
        for gi in range(1, n + 1):
            for wj in range(1, m + 1):
                best, how = D[gi - 1][wj], 1
                if D[gi][wj - 1] > best:
                    best, how = D[gi][wj - 1], 2
                sc = full(G[gi - 1], W[wj - 1])
                if sc >= 0.45 and D[gi - 1][wj - 1] + sc > best:
                    best, how = D[gi - 1][wj - 1] + sc, 3
                D[gi][wj], P[gi][wj] = best, how
        gi, wj = n, m
        while gi and wj:
            how = P[gi][wj]
            if how == 3:
                g, w = G[gi - 1], W[wj - 1]
                final[g] = (w, full(g, w), "order")
                used.add(w)
                gi, wj = gi - 1, wj - 1
            elif how == 1:
                gi -= 1
            else:
                wj -= 1
    for xv in xs:  # leftovers keep their global best if still free
        if xv not in final and xv in assign and assign[xv] not in used:
            final[xv] = (assign[xv], info[xv][0], "global")
            used.add(assign[xv])

    # identical-code aliases (same normalised tokens and same callees)
    sig = {}
    for lv, (nm, lt, lm, lc, lcalls) in L.items():
        sig.setdefault((tuple(lt), obj[lv]), []).append(lv)

    rows = []
    for xv in xs:
        sec = X[xv][0]
        if xv not in final:
            rows.append((xv, sec, "", "none", "no candidate", ""))
            continue
        lv, s, how = final[xv]
        if how == "anchor":
            conf = "high"
        elif how == "forced":
            conf = "medium"
        elif how == "order":
            conf = "high" if s >= 0.75 else "medium" if s >= 0.55 else "low"
        else:
            conf = "medium" if s >= 0.80 else "low"
        nm = L[lv][0]
        name, o = nm[0]
        twins = [t for t in sig[(tuple(L[lv][1]), obj[lv])] if t != lv]
        aliases = [n for n, _ in nm[1:]] + [L[t][0][0][0] for t in twins]
        s2, altn = 0.0, ""
        if xv in info:
            s2 = info[xv][1]
            altn = L[info[xv][4]][0][0][0] if info[xv][4] else ""
        ev = (f"{how} score={s:.2f} global_runnerup={s2:.2f}({altn}) xn={len(X[xv][2])} ln={len(L[lv][2])} obj={o}")
        if aliases:
            ev += " identical=" + "|".join(aliases)
        rows.append((xv, sec, name, conf, ev, lv))
    if a.overrides:  # hand-checked rows: va,symbol,confidence,evidence (symbol "-" = not a function)
        ov = {int(r["va"], 16): r for r in csv.DictReader(open(a.overrides))}
        rows = [(xv, sec, ov[xv]["symbol"], ov[xv]["confidence"], "manual: " + ov[xv]["evidence"], lv)
                if xv in ov else (xv, sec, name, conf, ev, lv) for xv, sec, name, conf, ev, lv in rows]
    ghidra = {}
    if a.funcs and os.path.exists(a.funcs):
        ghidra = {int(r["va"], 16): r["name"] for r in csv.DictReader(open(a.funcs)) if r["source"] != "DEFAULT"}
    if a.csv:
        with open(a.csv, "w", newline="") as f:
            w = csv.writer(f)
            w.writerow(["va", "symbol", "confidence", "evidence"])
            for xv, sec, name, conf, ev, lv in rows:
                if name == "-":
                    continue
                g = f" ghidra={ghidra[xv]}" if xv in ghidra else ""
                w.writerow([f"0x{xv:08X}", name, conf, f"{sec} {ev}{g}"])
    from collections import Counter
    for sec in a.section:
        c = Counter(r[3] for r in rows if r[1] == sec)
        print(sec, dict(c))
    if a.verbose:
        for xv, sec, name, conf, ev, lv in rows:
            print(f"0x{xv:08X} {conf:6} {name} {ev}")


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sp = p.add_subparsers(dest="cmd", required=True)
    b = sp.add_parser("build")
    b.add_argument("--lib", action="append", required=True)
    b.add_argument("--extra-lib", action="append", default=["xboxkrnl.lib"])
    b.add_argument("--members")
    b.add_argument("--skip-members")
    b.add_argument("--symbols", help="only /INCLUDE symbols matching this regex (some CIL members crash"
                   " LINK with LNK1000 when every internal is forced, e.g. xgraphics swizzler.obj)")
    b.add_argument("--out", required=True)
    m = sp.add_parser("match")
    m.add_argument("--out", action="append", required=True, help="one or more build dirs")
    m.add_argument("--section", action="append", required=True)
    m.add_argument("--xbe", default=os.path.join(ROOT, "orig", "default.xbe"))
    m.add_argument("--funcs", default=os.path.join(ROOT, "build", "map", "functions.csv"))
    m.add_argument("--csv")
    m.add_argument("--overrides", help="CSV va,symbol,confidence,evidence of hand-checked rows")
    m.add_argument("-v", "--verbose", action="store_true")
    a = p.parse_args()
    {"build": cmd_build, "match": cmd_match}[a.cmd](a)


if __name__ == "__main__":
    main()
