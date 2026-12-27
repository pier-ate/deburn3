"""The final-link gap on tools/ltcgfull.py output: why harness-MATCH functions differ in the whole-program link.

usage:
  python tools/fullgap.py [--va 0x.. ..] [--depth 6] [--top 25] [--out build/reports/fullgap.tsv]
  python tools/fullgap.py --finaldiff DIR      (write DIR/finaldiff.json for `ebxhunt.py --dir DIR`; see below)
  python tools/fullgap.py --cmp A.json B.json  (per-function ltcgfull comparison: gained / lost)

Reads build/ltcgfull/{ltcgfull.json, game.dll, game.map, link.log} (run tools/ltcgfull.py first) and
build/progress.json. For every function whose harness state is MATCH and whose ltcgfull state is differs it prints:

  conv   the entry convention, game vs ltcgfull (convprobe): SAME, or DIFF with the callee-saved register
         parameters (EBX/EDI/ESI) the game has and ours lost (`lost=`)
  kinds  linkctx.py's context kinds on the ltcgfull image (no finallink directory needed):
         1+ / 1- a callee keeps a register live across the call in ours / in the game (COMDAT or stand-in clobbers)
         2  a global the harness driver escapes that src never takes the address of (link-only escape)
         3+ / 3- ours / the game calls X more often (inline-vs-call; `3- SetState` = ours tail-jumps)
         4  a pinned member the XBE never takes the address of
         5  ours calls X where the game calls Y (same count)
         U  the function references an unresolved symbol (link.log)
  align  for conv rows that lost a callee-saved register param: its ancestors in the ORIGINAL call graph (depth
         --depth) that are src functions and align the stack (`and esp,-8/-16`) in ltcgfull, nearest first.
         `A o-` = aligns only in our link (an aligned object the game lacks: remove it, or wrap; esc568's
         Func_636D0), `A oA` = aligns in both (wrap the direct call on the path in a `static __forceinline` helper,
         esc500/esc568). Each is printed with its path and the WRAP edge (the aligned function's direct callee on
         the path). Static: a call the game wrote inside an inline function carries no aligned context (esc500),
         which the binary does not show, so confirm a candidate with `ebxhunt.py hunt` (bisection) before editing.

Output: build/reports/fullgap.tsv (one row per function and finding: va, name, tu, class, detail) and a summary
(class counts, hub callees, the aligned ancestors blamed for the most losers).

--finaldiff DIR writes a minimal finaldiff.json (rows va/name/kind/harness/state) from ltcgfull.json, so that
`python tools/ebxhunt.py snap --ltcgfull` (= --dir build/ebxhunt/ltcgfull --objs build/ltcgfull/obj, copying only
link.rsp's objects) and then `conv` / `hunt` / `path` / `show` with --dir build/ebxhunt/ltcgfull work on ltcgfull's
objects (esc568/esc570).
"""
import argparse
import bisect
import collections
import glob
import json
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import capstone  # noqa: E402
import constalias  # noqa: E402
import convprobe as cp  # noqa: E402
import finalclass  # noqa: E402
import harness  # noqa: E402
import linkctx as L  # noqa: E402
import ltcgfull  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
D = os.path.abspath(os.environ.get("B3_LTCGFULL_OUT") or os.path.join(ROOT, "build", "ltcgfull"))   # esc593
CALLEE_SAVED = ("ebx", "edi", "esi")
_MD = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)


def load_states(path):
    """{va: (tu, state)} of an ltcgfull.json."""
    d = json.load(open(path))
    return d.get("matched"), {int(v, 16): (f, s) for f, r in d["files"].items() for v, s in r.items()}


def harness_states():
    prog = json.load(open(os.path.join(ROOT, "build", "progress.json")))
    return {int(v, 16): s for r in prog["files"].values() for v, s in (r.get("results") or {}).items()}


def src_names(lf_files, syms, objof):
    """{game va: our map symbol} for every annotated function of the TUs in ltcgfull.json (unique picks only)."""
    out = {}
    for rel in lf_files:
        src = os.path.join(ROOT, rel)
        for va_s, name in harness.find_targets([src]):
            cand = ltcgfull._pick(syms, objof, name, src)
            if len(cand) == 1:
                out[int(va_s, 16)] = cand[0]
    return out


def aligns(img, va, n=40):
    """True if the prologue (first n instructions, before the first ret/jmp) has `and esp, -2^k`."""
    try:
        code = img.read(va, 160)
    except Exception:  # noqa: BLE001
        return None
    for i, ins in enumerate(_MD.disasm(bytes(code), va)):
        if i >= n:
            break
        if ins.mnemonic == "and" and ins.op_str.startswith("esp, 0xfffffff"):
            return True
        if ins.mnemonic in ("ret", "jmp") and i > 2:
            break
    return False


def write_finaldiff(out, lf_path=os.path.join(D, "ltcgfull.json")):
    """Minimal finaldiff.json for tools/ebxhunt.py (--dir out) from ltcgfull results; returns the row count."""
    os.makedirs(out, exist_ok=True)
    lf = json.load(open(lf_path))
    _m, fst = load_states(lf_path)
    hst = harness_states()
    syms = harness.map_symbols(os.path.join(D, "game.map"))
    objof = ltcgfull.map_objects(os.path.join(D, "game.map"))
    rows = {}
    for va, name in src_names(lf["files"], syms, objof).items():
        st = fst.get(va, (None, None))[1]
        rows[va] = dict(va=hex(va), name=name, kind="src", harness=hst.get(va, "?"),
                        state="identical" if st == "MATCH" else "differs")
    for s, o in finalclass.callgraph(False).items():
        for v in [s, *o]:
            rows.setdefault(v, dict(va=hex(v), name=f"_f_{v:08x}", kind="blob", harness="not decompiled", state="?"))
    json.dump(dict(rows=list(rows.values()), source="ltcgfull"), open(os.path.join(out, "finaldiff.json"), "w"))
    return len(rows)


def cmp(a_path, b_path):
    na, a = load_states(a_path)
    nb, b = load_states(b_path)
    print(f"matched {na} -> {nb}")
    for tag, cond in (("gained", lambda x, y: x != "MATCH" and y == "MATCH"),
                      ("lost", lambda x, y: x == "MATCH" and y != "MATCH")):
        rows = [(v, b[v][0]) for v in sorted(set(a) & set(b)) if cond(a[v][1], b[v][1])]
        print(f"{tag} {len(rows)}")
        for v, f in rows:
            print(f"  {v:#x} {f}")


class Ctx:
    def __init__(self, lf_path):
        self.lf = json.load(open(lf_path))
        self.hst = harness_states()
        self.fst = {int(v, 16): (f, s) for f, r in self.lf["files"].items() for v, s in r.items()}
        mapf = os.path.join(D, "game.map")
        self.syms = harness.map_symbols(mapf)
        self.objof = ltcgfull.map_objects(mapf)
        self.base, self.tva, self.text = harness.pe_text(os.path.join(D, "game.dll"))
        self.img, _s = cp.dll_image(os.path.join(D, "game.dll"), mapf)
        self.gimg = cp.xbe_image()
        self.src_va = src_names(self.lf["files"], self.syms, self.objof)
        self.our_names = set(self.src_va.values())
        self.name_at = collections.defaultdict(list)
        for s, v in self.syms.items():
            self.name_at[v].append(s)
        self.fstarts = sorted(set(self.syms.values()))
        self.ostarts = harness.original_function_starts()
        self.cg = finalclass.callgraph(False)
        self.callers = collections.defaultdict(set)
        for s, o in self.cg.items():
            for t in o:
                self.callers[t].add(s)
        self._oal, self._nal = {}, {}

    def nname(self, t):
        if self.base <= t < self.base + 0x1000:
            return "UNRESOLVED"
        n = self.name_at.get(t)
        if not n:
            return f"?{t:#x}"
        return next((s for s in n if s in self.our_names), n[0])

    def oname(self, t):
        return self.src_va.get(t) or f"_f_{t:08x}"

    def ours_aligns(self, va):
        if va not in self._nal:
            n = self.src_va.get(va)
            self._nal[va] = aligns(self.img, self.syms[n]) if n in self.syms else None
        return self._nal[va]

    def game_aligns(self, va):
        if va not in self._oal:
            self._oal[va] = aligns(self.gimg, va)
        return self._oal[va]

    def ancestors(self, va, depth):
        """{ancestor: (distance, next hop toward va)} over the original call graph (BFS)."""
        nxt, frontier, seen = {}, [va], {va}
        for d in range(1, depth + 1):
            new = []
            for f in frontier:
                for c in sorted(self.callers[f]):
                    if c not in seen:
                        seen.add(c)
                        nxt[c] = (d, f)
                        new.append(c)
            frontier = new
        return nxt


def kinds(ctx, va, name, tu, srcf, unres, esc_cache, src_escaped, orig_dw):
    """linkctx kinds of one function on the ltcgfull image: [(kind, detail, key)]."""
    out = []
    n = ctx.syms[name]
    nend = ctx.fstarts[bisect.bisect_right(ctx.fstarts, n)] if n < ctx.fstarts[-1] else n + 0x1000
    oend = next((f for f in ctx.ostarts if f > va), None)
    oi = harness.func_insns(harness.orig_code(_orig(), va, oend), va, oend)
    ni = harness.func_insns(ctx.text[n - ctx.tva:], n, nend)
    ok, nk = collections.defaultdict(set), collections.defaultdict(set)
    for t, live in L.kept_across(oi):
        ok[ctx.oname(t)] |= live
    for t, live in L.kept_across(ni):
        nk[ctx.nname(t)] |= live
    for c in sorted(set(ok) | set(nk)):
        more, less = nk[c] - ok[c], ok[c] - nk[c]
        if more and c in ok:
            out.append(("1+", f"{c} keeps {','.join(sorted(more))}", c))
        if less and c in nk:
            out.append(("1-", f"{c} game keeps {','.join(sorted(less))}", c))
    oc = collections.Counter(ctx.oname(t) for t in map(L.call_target, oi) if t is not None)
    nc = collections.Counter(ctx.nname(t) for t in map(L.call_target, ni) if t is not None)
    more = sorted(c for c in nc if nc[c] > oc[c])
    less = sorted(c for c in oc if oc[c] > nc[c])
    for c in more:
        for d in less:
            if nc[c] - oc[c] == oc[d] - nc[d]:
                out.append(("5", f"ours calls {c} where the game calls {d} ({nc[c] - oc[c]}x)", f"{c} -> {d}"))
                break
    for c in sorted(set(oc) | set(nc)):
        if nc[c] > oc[c]:
            out.append(("3+", f"{c} ours {nc[c]} game {oc[c]}", c))
        elif oc[c] > nc[c]:
            out.append(("3-", f"{c} ours {nc[c]} game {oc[c]}", c))
    for u in sorted(unres.get(name, ())):
        out.append(("U", u, u))
    if tu in srcf_tus(srcf):
        if tu not in esc_cache:
            esc, pins = set(), set()
            for f in L.harness_files(tu):
                t = L.COMMENT_RE.sub("", open(f, encoding="utf-8", errors="replace").read())
                for m in L.ESC_RE.finditer(t):
                    for it in m.group(2).split(","):
                        ids = re.findall(r"[A-Za-z_]\w*", it.replace("void", ""))
                        if ids:
                            esc.add(ids[-1] if not it.strip().startswith("&") else ids[0])
                for m in L.PIN_RE.finditer(t):
                    pins.add((m.group(1) or m.group(3), m.group(2) or m.group(4)))
            esc_cache[tu] = (esc, pins)
        esc, pins = esc_cache[tu]
        body = L.COMMENT_RE.sub("", srcf[va][1]) if va in srcf else ""
        for g in sorted(esc - src_escaped):
            if re.search(r"\b%s\b" % re.escape(g), body):
                out.append(("2", f"{g} escaped in harness, not in src", g))
        for cls, m in sorted(pins):
            if name.startswith(f"?{m}@{cls}@@") and struct.pack("<I", va) not in orig_dw:
                out.append(("4", f"pinned {cls}::{m} not address-taken in the XBE", f"{cls}::{m}"))
    return out


_ORIG = []


def _orig():
    if not _ORIG:
        from xbe import Xbe
        _ORIG.append(Xbe(ltcgfull.repo_paths.orig("default.xbe")))
    return _ORIG[0]


_TUS = {}


def srcf_tus(srcf):
    if "t" not in _TUS:
        _TUS["t"] = {p for p, _b in srcf.values()}
    return _TUS["t"]


def align_rows(ctx, va, depth):
    """Aligned src ancestors of va in ltcgfull: [(distance, anc, game_aligns, path, wrap callee)], nearest first."""
    nxt = ctx.ancestors(va, depth)
    rows = []
    for a, (d, _h) in nxt.items():
        if a not in ctx.src_va or not ctx.ours_aligns(a):
            continue
        path, x = [a], a
        while x != va:
            x = nxt[x][1]
            path.append(x)
        rows.append((d, a, ctx.game_aligns(a), path, path[1]))
    rows.sort(key=lambda r: (r[2], r[0], r[1]))   # aligned-only-in-ours first, then nearest
    return rows


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--json", default=os.path.join(D, "ltcgfull.json"))
    ap.add_argument("--out", default=os.path.join(ROOT, "build", "reports", "fullgap.tsv"))
    ap.add_argument("--va", nargs="+")
    ap.add_argument("--depth", type=int, default=6)
    ap.add_argument("--top", type=int, default=15)
    ap.add_argument("--finaldiff", metavar="DIR")
    ap.add_argument("--cmp", nargs=2, metavar=("A", "B"))
    a = ap.parse_args()
    if a.cmp:
        return cmp(*a.cmp)
    if a.finaldiff:
        print(write_finaldiff(a.finaldiff, a.json), "rows ->", os.path.join(a.finaldiff, "finaldiff.json"))
        return
    ctx = Ctx(a.json)
    if a.va:
        want = [int(v, 16) for v in a.va]
    else:
        want = sorted(v for v, (_f, s) in ctx.fst.items() if s == "differs" and ctx.hst.get(v) == "MATCH")
    srcf = L.src_functions()
    unres = collections.defaultdict(set)
    lp = os.path.join(D, "link.log")
    if os.path.exists(lp):
        for line in open(lp, errors="replace"):
            m = re.search(r"unresolved external symbol (\S+) referenced in function (\S+)", line)
            if m:
                unres[m.group(2)].add(m.group(1))
    src_escaped = set()
    for p in glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True):
        t = L.COMMENT_RE.sub("", open(p, encoding="utf-8", errors="replace").read())
        src_escaped |= set(re.findall(r"&\s*(g_\w+)", constalias.expand(t)))
    orig = _orig()
    orig_dw = b"".join(orig.d[s["raw"]:s["raw"] + s["rsize"]] for s in orig.sections)
    esc_cache = {}
    rows = []
    agg = collections.defaultdict(lambda: collections.defaultdict(set))
    blame = collections.defaultdict(set)
    nconv = nlost = 0
    for va in want:
        name = ctx.src_va.get(va)
        if not name:
            continue
        tu = ctx.fst.get(va, ("?",))[0]
        g = o = None
        try:
            g = cp.analyse(ctx.gimg, va)
            o = cp.analyse(ctx.img, ctx.syms[name])
        except Exception:  # noqa: BLE001
            pass
        if g and o and not cp.same_conv(g, o):
            nconv += 1
            lost = [r for r in CALLEE_SAVED if r in g["reg_in"] and r not in o["reg_in"]]
            rows.append((va, name, tu, "conv", f"lost={','.join(lost) or '-'} game {cp.fmt_conv(g)} | ours {cp.fmt_conv(o)}"))
            agg["conv"]["lost " + (",".join(lost) or "-")].add(va)
            if lost:
                nlost += 1
                for d, anc, gal, path, wrap in align_rows(ctx, va, a.depth):
                    tag = "A oA" if gal else "A o-"
                    an = ctx.src_va[anc]
                    rows.append((va, name, tu, "align",
                                 f"{tag} d{d} {anc:#x} {an} ({ctx.fst.get(anc, ('?', '?'))[0]}, harness "
                                 f"{ctx.hst.get(anc, '?')}) WRAP -> {wrap:#x} {ctx.oname(wrap)} path "
                                 + " -> ".join(f"{p:#x}" for p in path)))
                    blame[(anc, tag)].add(va)
        for k, det, key in kinds(ctx, va, name, tu, srcf, unres, esc_cache, src_escaped, orig_dw):
            rows.append((va, name, tu, k, det))
            agg[k][key].add(va)
    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    with open(a.out, "w", encoding="utf-8") as f:
        f.write("va\tname\ttu\tclass\tdetail\n")
        for va, nm, tu, k, det in rows:
            f.write(f"{va:#x}\t{nm}\t{tu}\t{k}\t{det}\n")
    fn = collections.defaultdict(set)
    for va, _n, _t, k, _d in rows:
        fn[k].add(va)
    print(f"ltcgfull matched {ctx.lf.get('matched')}/{ctx.lf.get('total')}; {len(want)} harness-MATCH functions differ"
          f"; {nconv} with another entry convention ({nlost} lost a callee-saved register param) -> {a.out}")
    for k in ("conv", "align", "1+", "1-", "2", "3+", "3-", "4", "5", "U"):
        print(f"  {k:5}: {len(fn[k]):4} functions")
    print("aligned src ancestors blamed (losers below them; `A o-` = aligns only in ours):")
    for (anc, tag), s in sorted(blame.items(), key=lambda kv: (-len(kv[1]), kv[0]))[:a.top]:
        print(f"  {len(s):3} {tag} {anc:#x} {ctx.src_va[anc][:60]} ({ctx.fst.get(anc, ('?',))[0]}) "
              f"[{' '.join(hex(v) for v in sorted(s)[:6])}]")
    for k in ("conv", "1+", "1-", "5", "3+", "3-", "U", "2"):
        print(f"class {k} by key:")
        for c, s in sorted(agg[k].items(), key=lambda kv: -len(kv[1]))[:a.top]:
            print(f"  {len(s):3} {c}  [{' '.join(hex(v) for v in sorted(s)[:8])}]")


if __name__ == "__main__":
    main()
