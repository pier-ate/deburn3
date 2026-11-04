"""alignconv: NONMATCHING targets whose original takes a parameter (or `this`) in a register that our last harness
build moves to the stack, with the aligned-frame context of our build (esc422/esc423, R7d).

esc422 (0x53ED0): `this`=EBX in the game came out on the stack because the driver's HarnessEntry made a
CVec2-returning call for another case, which aligned HarnessEntry (`and esp,-16`/`-8`) and re-homed the target's
register param. Moving that call into a noinline helper (harness/common NOINLINE_CALL) gave conv SAME.

For every `// FUNCTION: 0x<va>` target of every src TU with a progress.py harness build
(build/harness/src__<tu>/case.dll + case.map; this tool never builds) whose ledger status is not MATCH, it runs
convprobe.analyse on the original and on our build and keeps the targets with a game register input our build
lacks (`lost`). For each it reports:
  entry_aligned   our HarnessEntry has `and esp,0xfffffff0/8` in its first 24 instructions
  anc_aligned     aligned functions of our DLL from which the target is reachable by direct calls (the chain
                  R7d is about), nearest first; `direct` = an aligned direct caller
  game_aligned    the target's own game frame is aligned (then the alignment context is the game's too)
  game_callers    aligned/total game callers (alignscan kind realign8/16 or ebp8); all aligned = the game's
                  context is aligned as well, so the frame is not the cause (0x111750)
  score           harness score (as harness.py --score)
Rows with an aligned ancestor, at least one plain game caller and at least one lost register the game reads
itself are the esc423 candidates (`cand` column = yes). The target's OWN frame does not matter: 0x53ED0 is
realign16 in the game and in ours; what differed was its caller (game 0x52D50 plain, ours the aligned
HarnessEntry). Validated on the pre-esc422 driver (hud_010 built with /DKH0): 0x53ED0 lost[ebx] entry=yes. `ebx(fwd)` = the game only forwards that register to a callee
(convprobe's `fwd`): a stand-in convention question, not the driver's frame.
cand=rehome is the reverse R7d side: ours takes a callee-saved register param (`gained`) the game reads from the
stack, every game caller is aligned and nothing in our chain is: call the target from an aligned helper.

--any adds cand=ctx rows: same registers, but an aligned ancestor in our DLL while the game function and all its
game callers are plain (the esc160/esc187 alignment-pad and slot-offset context, without a convention change).

usage:
  python tools/alignconv.py [--jobs N] [--tu SUBSTR] [--va 0xVA ...] [--top N] [--any]
Output: build/reports/alignconv.tsv and a stdout summary (~1 min tree-wide)."""
import argparse
import bisect
import glob
import json
import os
import re
import sys
import time
from multiprocessing import Pool

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, ".."))
sys.path.insert(0, HERE)

OUT = os.path.join(ROOT, "build", "reports", "alignconv.tsv")
ALIGN_RE = re.compile(r"^esp, 0xffffff[f][08]$")
PROLOGUE = 24
_W = {}


def is_align(ins):
    """`and esp, -16` / `and esp, -8`."""
    return ins.mnemonic == "and" and bool(ALIGN_RE.match(ins.op_str))


def prologue_aligned(insns):
    return any(is_align(i) for i in insns[:PROLOGUE])


def _init(status, any_=False):
    _W["any"] = any_
    import convprobe as C
    import harness as H
    import mixconv as M
    from xbe import Xbe
    import repo_paths
    import alignscan as A
    M._init()
    _W.update(C=C, H=H, M=M, A=A, status=status, cidx=A.callers_index_cached())
    _W["oimg"] = C.xbe_image()
    _W["orig"] = Xbe(repo_paths.orig("default.xbe"))
    _W["ostarts"] = H.original_function_starts()
    o = _W["orig"]
    _W["oimg_range"] = (o.base, o.base + o.hdr["size_image"])


def ancestors(target, callers_of):
    """{va: depth} of every function that reaches target through direct calls (BFS)."""
    seen, front, d = {}, [target], 0
    while front:
        d += 1
        nxt = []
        for v in front:
            for c in callers_of.get(v, ()):
                if c not in seen and c != target:
                    seen[c] = d
                    nxt.append(c)
        front = nxt
    return seen


def job(src):
    C, H, M = _W["C"], _W["H"], _W["M"]
    rel = os.path.relpath(src, ROOT).replace(os.sep, "/")
    outdir = os.path.join(ROOT, "build", "harness", os.path.splitext(rel)[0].replace("/", "__"))
    dll, mapf = os.path.join(outdir, "case.dll"), os.path.join(outdir, "case.map")
    if not (os.path.exists(dll) and os.path.exists(mapf)):
        return []
    try:
        targets = M.parse_targets(open(src, encoding="utf-8", errors="replace").read())
    except Exception:
        return []
    targets = [t for t in targets if _W["status"].get(t[0]) not in (None, "MATCH")]
    if not targets:
        return []
    try:
        img, syms = C.dll_image(dll, mapf)
        base, tva, ctext = H.pe_text(dll)
    except Exception:
        return []
    starts = sorted(set(v for v in syms.values() if tva <= v < tva + len(ctext)))
    names = {}
    for s, v in syms.items():
        names.setdefault(v, s)
    # per-function disassembly of our DLL: aligned prologues and the direct-call graph
    aligned, callers_of, insns_of = set(), {}, {}
    for k, s in enumerate(starts):
        end = starts[k + 1] if k + 1 < len(starts) else None
        try:
            ins = H.func_insns(ctext[s - tva:(end - tva + 0x40) if end else None], s, end)
        except Exception:
            continue
        insns_of[s] = ins
        if prologue_aligned(ins):
            aligned.add(s)
        for i in ins:
            if i.mnemonic == "call" and i.op_str.startswith("0x"):
                try:
                    callers_of.setdefault(int(i.op_str, 16), set()).add(s)
                except ValueError:
                    pass
    entry = [v for s, v in syms.items() if "HarnessEntry" in s]
    entry_aligned = any(v in aligned for v in entry)
    oimg, orig, ostarts = _W["oimg"], _W["orig"], _W["ostarts"]
    out = []
    for (va, sym, name, is_method, params, cs, note) in targets:
        cand = [s for s in syms if sym in s]
        if len(cand) > 1 and sym in syms:
            cand = [sym]
        if len(cand) != 1:
            continue
        nva = syms[cand[0]]
        try:
            oc, nc = C.analyse(oimg, va), C.analyse(img, nva)
        except Exception:
            continue
        if not oc or not nc:
            continue
        lost = [r for r in oc["reg_in"] if r not in nc["reg_in"]]
        # the reverse (R7d re-homed side): a callee-saved register param of ours the game reads from the stack
        gained = [r for r in nc["reg_in"] if r not in oc["reg_in"] and r in ("ebx", "esi", "edi")
                  and len(C.arg_slots(oc)) > len(C.arg_slots(nc))]
        if not lost and not gained and not _W.get("any"):
            continue
        # a register the game only forwards to a callee (convprobe `fwd`) is the callee stand-in's business
        why = oc.get("why", {})
        fwd = [r for r in lost if why.get(r, (0, None))[1]]
        lost = [r + "(fwd)" if r in fwd else r for r in lost]
        i = bisect.bisect_right(ostarts, va)
        o_end = ostarts[i] if i < len(ostarts) else None
        o_ins = H.func_insns(H.orig_code(orig, va, o_end), va, o_end)
        n_ins = insns_of.get(nva) or []
        anc = ancestors(nva, callers_of)
        anc_al = sorted((d, v) for v, d in anc.items() if v in aligned)
        direct = [v for v in callers_of.get(nva, ()) if v in aligned]
        try:
            score = H.score(o_ins, n_ins, _W["oimg_range"], (base, base + 0x1000000))
        except Exception:
            score = None
        game_al = prologue_aligned(o_ins)
        gk = []
        for c in sorted({c for c, _ in _W["cidx"].get(va, [])}):
            s = _W["A"].simulate(c)
            gk.append(s["kind"] if s else "?")
        gcal = sum(k != "plain" for k in gk)
        out.append(dict(va=va, name=name, tu=rel, status=_W["status"].get(va), score=score,
                        lost=" ".join(lost), game_regs=" ".join(oc["reg_in"]), our_regs=" ".join(nc["reg_in"]),
                        slots=f"{len(C.arg_slots(oc))}/{len(C.arg_slots(nc))}",
                        self_aligned="yes" if nva in aligned else "no",
                        game_aligned="yes" if game_al else "no",
                        entry_aligned="yes" if entry_aligned else "no",
                        direct="yes" if direct else "no",
                        anc_aligned=" ".join(f"{names.get(v, hex(v))}@{d}" for d, v in anc_al[:4]),
                        game_callers=f"{gcal}/{len(gk)}", gained=" ".join(gained),
                        cand="yes" if lost and anc_al and len(fwd) < len(lost) and gcal < len(gk)
                        else "rehome" if gained and not anc_al and not game_al and gk and gcal == len(gk)
                        else "ctx" if not lost and not gained and anc_al and not game_al and gk and gcal == 0
                        else "no"))
    if _W.get("any"):
        out = [r for r in out if r["lost"] or r["gained"] or r["cand"] == "ctx"]
    return out


def load_status():
    prog = json.load(open(os.path.join(ROOT, "build", "progress.json")))["files"]
    st = {}
    for f, r in prog.items():
        for va, s in (r.get("results") or {}).items():
            st[int(va, 16)] = s
    return st


COLS = ["va", "name", "tu", "status", "score", "cand", "lost", "game_regs", "our_regs", "slots", "entry_aligned", "direct",
        "self_aligned", "game_aligned", "game_callers", "gained", "anc_aligned"]


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--jobs", type=int, default=min(12, os.cpu_count() or 4))
    ap.add_argument("--tu", default="")
    ap.add_argument("--va", action="append", default=[])
    ap.add_argument("--top", type=int, default=40)
    ap.add_argument("--any", action="store_true", help="also targets with the same registers (cand=ctx rows)")
    a = ap.parse_args()
    t0 = time.time()
    srcs = sorted(glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True))
    if a.tu:
        srcs = [s for s in srcs if a.tu in s.replace("\\", "/")]
    with Pool(a.jobs, initializer=_init, initargs=(load_status(), a.any)) as p:
        rows = [r for rs in p.imap_unordered(job, srcs, chunksize=4) for r in rs]
    want = {int(v, 16) for v in a.va}
    if want:
        rows = [r for r in rows if r["va"] in want]
    rows.sort(key=lambda r: (r["cand"] != "yes", r["score"] if r["score"] is not None else 10 ** 9))
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    with open(OUT, "w", encoding="utf-8") as f:
        f.write("\t".join(COLS) + "\n")
        for r in rows:
            f.write("\t".join(f"{r[c]:#x}" if c == "va" else str(r[c]) for c in COLS) + "\n")
    from collections import Counter
    cc = Counter(r["cand"] for r in rows)
    nl = sum(bool(r["lost"]) for r in rows)
    print(f"{nl} NONMATCHING targets lose a register input; cand: yes={cc['yes']} rehome={cc['rehome']} "
          f"ctx={cc['ctx']} ({time.time() - t0:.0f}s) -> {os.path.relpath(OUT, ROOT)}")
    for r in rows[:a.top]:
        print(f"  {r['va']:#9x} {str(r['score']):>5} cand={r['cand']:<3} lost[{r['lost']}] game[{r['game_regs']}] "
              f"ours[{r['our_regs']}] entry={r['entry_aligned']} direct={r['direct']} self={r['self_aligned']} "
              f"{r['name']} [{r['tu']}] {r['anc_aligned']}")


if __name__ == "__main__":
    main()
