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

(esc684) Two modes run that test from the report instead of by hand (no scan; one target written 0xVA:reg):

  python tools/hubscan.py 0x1c9e50:ebx --try hud/crashtimer widgets/rewardtext:2=build/x/copy.cpp [--extra TU,..]
      per TU: BASE rows below its culprit depth + the TU compiled fresh from src/ (or the scratch copy);
      prints `<tu> d<N> | <ebxhunt line> GOOD|LOST` (GOOD = the register is kept)
  python tools/hubscan.py 0x1c9e50:ebx --calls src/hud/crashtimer.cpp 120 180 [--base-depth N] [--extra TU,..]
      one copy of the file per call statement in lines 120..180 with that call removed (`f(..);` -> `;`,
      `x = f(..);` -> `x = 0;`), each sublinked with the BASE rows: GOOD = the call to wrap (esc683 rule 5).
      Copies go to $B3_EBXHUNT_WORK/hubscan_calls (build/ebxhunt/hubscan_calls); src/ is never written.

--tsv names the scan report (default --out, build/reports/hubscan.tsv). --extra adds objects to every sublink:
use it when the TU calls into a SETCULPRIT object that is outside the base (esc683 rule 4).
"""
import argparse
import csv
import os
import re
import subprocess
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


# --- (esc684, from esc683's try.py / callloop.py) testing a fix against a finished scan's BASE rows ---------------

def tu_of_obj(obj):
    """'hud__crashtimer.obj' -> 'hud/crashtimer' (pure; tested)."""
    return (obj[:-4] if obj.endswith(".obj") else obj).replace("__", "/")


def tsv_depths(rows, va):
    """{TU: depth} of the CULPRIT / SETCULPRIT rows of one hub in a hubscan.tsv (pure; tested)."""
    out = {}
    for r in rows:
        if r["va"] == va and "CULPRIT" in r["kind"]:
            for o in r["objects"].split():
                out[tu_of_obj(o)] = int(r["depth"])
    return out


def tsv_base(rows, va, depth):
    """The BASE objects of the depths below `depth` (the clean context a culprit of that depth is tested in)."""
    out = []
    for r in rows:
        if r["va"] == va and r["kind"] == "BASE" and int(r["depth"]) < depth:
            out += r["objects"].split()
    return out


def parse_try_spec(spec):
    """'TU[:depth][=scratch.cpp]' -> (tu, depth or None, scratch or None) (pure; tested)."""
    scratch = None
    if "=" in spec:
        spec, scratch = spec.split("=", 1)
    depth = None
    if ":" in spec:
        spec, d = spec.rsplit(":", 1)
        depth = int(d)
    return spec, depth, scratch


_STMT = re.compile(r"^(\s*)(?:case [^:]+:\s*|default:\s*)?([A-Za-z_][\w.>:&<\-\[\]\* ()]*?)\((.*)\);"
                   r"(\s*(break;)?\s*(//.*)?)$")
_ASSIGN = re.compile(r"^(\s*)([^=!<>]+?[^=!<>+\-*/|&])\s*=\s*([A-Za-z_(][^;]*\(.*\));\s*(//.*)?$")
_KEYWORDS = ("if", "for", "while", "switch", "return", "sizeof")


def call_variant(line):
    """The source line with its call removed, or None when the line holds no removable call (pure; tested):
    `f(..);` -> `;` (a trailing `break;` kept), `x = f(..);` -> `x = 0;`."""
    if line.lstrip().startswith("//") or "(" not in line:
        return None
    m = _ASSIGN.match(line)
    if m and m.group(2).strip().split("(")[0] not in _KEYWORDS:
        return m.group(1) + m.group(2) + " = 0;"
    m = _STMT.match(line)
    if m and m.group(2).strip().split()[-1] not in _KEYWORDS and not m.group(2).strip().startswith(_KEYWORDS):
        return m.group(1) + ";" + (" break;" if m.group(5) else "")
    return None


def sublink_kept(name, objs, tu, src, va, reg, timeout=230):
    """One `ebxhunt.py sub --ltcgfull` of objs + tu (compiled from src): (kept, the result line or the error)."""
    cmd = [sys.executable, os.path.join(ROOT, "tools", "ebxhunt.py"), "sub", "--ltcgfull", "--name", name] + \
        list(objs) + [tu, "--cc", f"{src}={tu}", "--va", va]
    try:
        r = subprocess.run(cmd, cwd=ROOT, capture_output=True, text=True, timeout=timeout)
    except subprocess.TimeoutExpired:
        return False, f"timeout after {timeout}s"
    res = [x for x in r.stdout.splitlines() if x.startswith("0x")]
    if not res:
        return False, "ERR " + (r.stdout[-200:] + r.stderr[-200:]).replace("\n", " ")
    return reg in res[0].split("sub=")[1].split(" ?")[0].split(), res[0][:100]


def read_tsv(path):
    with open(path) as f:
        return list(csv.DictReader(f, delimiter="\t"))


def try_tus(a, va, reg):
    """--try: per TU, the scan's BASE rows below the culprit's depth + the TU compiled fresh. GOOD = register kept."""
    rows = read_tsv(a.tsv)
    depth_of = tsv_depths(rows, va)
    extra = [e for e in a.extra.split(",") if e]

    def one(spec):
        tu, d, scratch = parse_try_spec(spec)
        d = depth_of.get(tu, 2) if d is None else d
        kept, line = sublink_kept("t_" + tu.replace("/", "_"), tsv_base(rows, va, d) + extra, tu,
                                  scratch or f"src/{tu}.cpp", va, reg)
        return f"{tu} d{d} | {line} " + ("GOOD" if kept else "LOST")

    with ThreadPoolExecutor(a.jobs) as ex:
        for line in ex.map(one, a.try_tus):
            print(line, flush=True)
    return 0


def try_calls(a, va, reg):
    """--calls SRC FIRST LAST: one copy of SRC per call statement in the line range, with that call removed,
    sublinked with the BASE rows. GOOD = register kept without the call = the call to wrap (esc683 rule 5)."""
    src, first, last = a.calls[0], int(a.calls[1]), int(a.calls[2])
    tu = os.path.splitext(os.path.relpath(os.path.abspath(src), os.path.join(ROOT, "src")).replace("\\", "/"))[0]
    rows = read_tsv(a.tsv)
    d = tsv_depths(rows, va).get(tu, 2) if a.base_depth is None else a.base_depth
    base = tsv_base(rows, va, d) + [e for e in a.extra.split(",") if e]
    lines = open(src, encoding="utf-8", errors="replace").read().split("\n")
    work = os.path.join(os.environ.get("B3_EBXHUNT_WORK") or os.path.join(ROOT, "build", "ebxhunt"), "hubscan_calls")
    os.makedirs(work, exist_ok=True)

    def run(i):
        v = call_variant(lines[i])
        if v is None:
            return None
        out = os.path.join(work, f"{os.path.basename(tu)}_c{i + 1}.cpp")
        with open(out, "w", encoding="utf-8") as f:
            f.write("\n".join(lines[:i] + [v] + lines[i + 1:]))
        kept, line = sublink_kept(f"c{os.path.basename(tu)}{i + 1}", base, tu, out, va, reg)
        tag = "GOOD" if kept else ("lost" if line.startswith("0x") else line)
        return f"{i + 1} {tag} | {lines[i].strip()[:90]}"

    with ThreadPoolExecutor(a.jobs) as ex:
        for line in ex.map(run, range(first - 1, last)):
            if line:
                print(line, flush=True)
    return 0


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("targets", nargs="+", help="0xVA[:reg]")
    ap.add_argument("--depth", type=int, default=4)
    ap.add_argument("--jobs", type=int, default=6)
    ap.add_argument("--max-sets", type=int, default=6)
    ap.add_argument("--with", dest="with_objs", default="", help="OBJ|TU,..: always linked with the hub's object")
    ap.add_argument("--out", default=os.path.join(ROOT, "build", "reports", "hubscan.tsv"))
    ap.add_argument("--try", dest="try_tus", nargs="+", metavar="TU[:depth][=scratch.cpp]",
                    help="no scan: test each TU (fresh compile of src/ or the scratch copy) against the BASE rows "
                         "of --tsv below its culprit depth; one target 0xVA:reg")
    ap.add_argument("--calls", nargs=3, metavar=("SRC", "FIRST", "LAST"),
                    help="no scan: remove one call statement at a time in lines FIRST..LAST of SRC and sublink "
                         "with the BASE rows; GOOD = the call to wrap")
    ap.add_argument("--tsv", default=None, help="--try / --calls: the scan report to take BASE rows from (--out)")
    ap.add_argument("--extra", default="", help="--try / --calls: OBJ|TU,.. added to every sublink (esc683 rule 4)")
    ap.add_argument("--base-depth", type=int, default=None,
                    help="--calls: use the BASE rows below this depth (default: the TU's culprit depth, else 2)")
    a = ap.parse_args()
    if a.try_tus or a.calls:
        if len(a.targets) != 1 or ":" not in a.targets[0]:
            ap.error("--try / --calls take exactly one target written 0xVA:reg")
        va, _, reg = a.targets[0].partition(":")
        va = f"{int(va, 16):#x}"
        a.tsv = a.tsv or a.out
        if not os.path.exists(a.tsv):
            ap.error(f"no scan report {a.tsv}: run the scan first or pass --tsv")
        return try_tus(a, va, reg) if a.try_tus else try_calls(a, va, reg)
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
