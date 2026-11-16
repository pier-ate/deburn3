#!/usr/bin/env python3
"""(esc682) Layered culprit scan for a hub function that loses a register parameter in the whole-program link.

A keep-ddmin (esc591/esc600) names ONE culprit object per round. This scan names every single-object culprit
of a call-graph layer in one pass, and costs one link for a clean layer:

  base = [the hub's own object]
  for depth 1..N over the game's call graph (callers, callers' callers, ..):
      layer = the objects of that depth's ancestors that are not in the base yet
      link base + layer                -> register kept: base += layer (1 link), next depth
      else link base + X for each X    -> LOST = a single-object culprit (in parallel)
      link base + the clean ones       -> still lost: a SET culprit; delta-search a minimal set, drop it, repeat
      base += the clean ones

Culprit objects stay out of the base, so paths through them are scanned only after they are fixed
(recompile with `ebxhunt.py cc --ltcgfull <src>` into the snapshot and run again).

Works on tools/ebxhunt.py's snapshot (`ebxhunt.py snap --ltcgfull`; $B3_LTCGFULL_OUT / $B3_EBXHUNT_WORK),
with ltcgfull's /EXPORTs.

  python tools/hubscan.py 0x1b2ef0:eax [0x1b2ff0:ebx ..] [--depth 4] [--jobs 6] [--max-sets 6] [--with TU,..]

Output: one line per layer, `CULPRIT <obj>` / `SETCULPRIT <objs>` rows followed by the path functions of that
object (ebxhunt's path report: the call to wrap in a `static __forceinline` helper). Report:
build/reports/hubscan.tsv; its BASE rows list the clean objects per depth, i.e. the base to test a fix against:
`ebxhunt.py sub --ltcgfull <BASE objects of the depths below the culprit's> <culprit TU> --cc src/<culprit>.cpp
--va <hub>` (a few seconds).
"""
import argparse
import os
import sys
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import ebxhunt as eh  # noqa: E402


def layers(ctx, va, depth):
    """[set of ancestor VAs at BFS depth 1, depth 2, ..] over the game's call graph."""
    seen, frontier, out = {va}, [va], []
    for _ in range(depth):
        new = []
        for f in frontier:
            for c in sorted(ctx.callers[f]):
                if c not in seen:
                    seen.add(c)
                    new.append(c)
        out.append(set(new))
        frontier = new
    return out


def plan_layer(base, layer_objs, skip):
    """The objects of a layer still to test, sorted (pure; tested)."""
    return sorted(set(layer_objs) - set(base) - set(skip))


def scan(ctx, va, reg, depth, jobs, max_sets, with_objs, log=print):
    r = ctx.rows.get(va)
    if not r or r["name"] not in ctx.syms:
        log(f"{va:#x}: not in finaldiff rows or not emitted in 'all'")
        return []
    sym = r["name"]
    own = ctx.objof[sym]
    if reg is None:
        a = eh.regs_in(ctx.orig, va) or []
        b = eh.regs_in(ctx.img, ctx.syms[sym]) or []
        reg = next((g for g in ("eax", "edx") + eh.REGS if g in a and g not in b), None)
        if reg is None:
            log(f"{va:#x} {sym[:60]}: no lost register param (game {a}, all {b})")
            return []
    base = [own] + [eh.obj_name(w) for w in with_objs if eh.obj_name(w) != own]
    count = [0]

    def lost(objs):
        count[0] += 1
        return eh.lost_with(ctx, sym, reg, objs)

    rows = [(va, reg, 0, "BASE", " ".join(base))]
    log(f"# {va:#x} {sym[:70]} reg={reg} own={own}")
    if lost(base):
        log(f"{va:#x} {reg}: lost with {' + '.join(base)} alone (esc577: add the objects whose callers keep it "
            f"with --with)")
        return [(va, reg, 0, "OWN", own)]
    culprits = []
    for d, vas in enumerate(layers(ctx, va, depth), 1):
        objs = {ctx.objof[ctx.name(x)] for x in vas if ctx.name(x) in ctx.objof}
        layer = plan_layer(base, objs, culprits)
        if not layer:
            continue
        if not lost(base + layer):
            base += layer
            rows.append((va, reg, d, "BASE", " ".join(layer)))
            log(f"depth {d}: {len(layer)} objects clean (1 link)")
            continue
        with ThreadPoolExecutor(jobs) as ex:
            res = list(ex.map(lambda c: lost(base + [c]), layer))
        singles = [c for c, bad in zip(layer, res) if bad]
        ok = [c for c, bad in zip(layer, res) if not bad]
        for c in singles:
            rows.append((va, reg, d, "CULPRIT", c))
            log(f"depth {d}: CULPRIT {c}")
            for line in eh.path_report(ctx, va, c, depth + 2):
                log(line)
        culprits += singles
        sets = 0
        while ok and sets < max_sets and lost(base + ok):
            s = eh.bisect_objs(ctx, sym, reg, base, ok, count)
            sets += 1
            rows.append((va, reg, d, "SETCULPRIT", " ".join(s)))
            log(f"depth {d}: SETCULPRIT {' '.join(s)}")
            for c in s:
                for line in eh.path_report(ctx, va, c, depth + 2):
                    log(line)
            if not s:
                break
            culprits += s
            ok = [c for c in ok if c not in s]
        if sets >= max_sets and ok and lost(base + ok):
            log(f"depth {d}: more than {max_sets} set culprits; stopping at this depth")
            rows.append((va, reg, d, "UNFINISHED", ""))
            break
        base += ok
        rows.append((va, reg, d, "BASE", " ".join(ok)))
        log(f"depth {d}: {len(layer)} objects, {len(singles)} single culprit(s), {sets} set culprit(s), "
            f"{len(ok)} clean")
    log(f"# {va:#x} {reg}: {len([x for x in rows if 'CULPRIT' in x[3]])} culprit row(s), base {len(base)} objects, "
        f"{count[0]} links")
    return rows


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("targets", nargs="+", help="0xVA[:reg]")
    ap.add_argument("--depth", type=int, default=4)
    ap.add_argument("--jobs", type=int, default=6)
    ap.add_argument("--max-sets", type=int, default=6)
    ap.add_argument("--with", dest="with_objs", default="", help="OBJ|TU,..: always linked with the hub's object")
    ap.add_argument("--out", default=os.path.join(ROOT, "build", "reports", "hubscan.tsv"))
    a = ap.parse_args()
    eh.EXPORTS[:] = eh.ltcgfull_exports()
    ctx = eh.Ctx(eh.LTCGFULL_DIR)
    rows = []
    for t in a.targets:
        v, _, reg = t.partition(":")
        rows += scan(ctx, int(v, 16), reg or None, a.depth, a.jobs, a.max_sets,
                     [w for w in a.with_objs.split(",") if w],
                     log=lambda s: print(s, flush=True))
    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    with open(a.out, "w") as f:
        f.write("va\treg\tdepth\tkind\tobjects\n")
        for va, reg, d, kind, objs in rows:
            f.write(f"{va:#x}\t{reg}\t{d}\t{kind}\t{objs}\n")
    return 0


if __name__ == "__main__":
    sys.exit(main())
