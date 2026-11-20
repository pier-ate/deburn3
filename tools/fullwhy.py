"""(esc694) Why does each harness-MATCH function differ in a finished ltcgfull dir? Prints, per function, the head of
tools/harness.py's diff against the game: the mismatch counts, the first rows, and the `addresses map
inconsistently` conflicts (one game address under two of our names, or two game addresses on one of ours), which
the fullgap / convroots tables do not show. No compile; ~1 min for the whole list.

usage: python tools/fullwhy.py <ltcgfull dir> [progress.json] [--lines N] [--va 0x.. ..]
  progress.json   harness results that say which functions are MATCH (default build/progress.json)
  rows of lowprio TUs (build/lowprio_tus.txt) start with `L `

Reading the output (esc694):
  `orig A -> new X and Y`   two extern names for one game object in one function: use one name in that TU
                            (0x71AF0: `#define g_feLobby (*(CFeLobby *)&g_widgetMgr.m_w61C0)`), unless the game
                            needs two lvalues (0x1BFD0 stores the same bytes twice).
  `new X <- orig A and B`   an object declared smaller than it is read (0x19AE10: `extern int` read as a 16-byte
                            CLock), or a one-past-the-end loop bound that lands on the next stand-in (0x17EE00).
  `push obj | mov ecx, obj` an unresolved member whose `this` the game pushes: declare it `__stdcall` (0x69340).
  `and esp` / pad rows      R7b alignment: check the chain up to main (`B3_LTCGFULL_NATIVE_CALLED=1`).
"""
import contextlib
import io
import json
import os
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repo_paths  # noqa: E402


def main():
    if len(sys.argv) < 2 or sys.argv[1] in ("-h", "--help"):
        print(__doc__)
        return 2
    out = os.path.abspath(sys.argv[1])
    os.environ["B3_LTCGFULL_OUT"] = out
    import harness
    import ltcgfull
    from xbe import Xbe

    args = sys.argv[2:]
    nlines, only = 12, set()
    prog = os.path.join(ROOT, "build", "progress.json")
    i = 0
    while i < len(args):
        if args[i] == "--lines":
            nlines = int(args[i + 1])
            i += 2
        elif args[i] == "--va":
            i += 1
            while i < len(args) and not args[i].startswith("--"):
                only.add(int(args[i], 16))
                i += 1
        else:
            prog = args[i]
            i += 1

    pj = json.load(open(prog))
    pj = pj.get("files", pj)
    hm = {int(va, 16) for info in pj.values() for va, st in (info.get("results") or {}).items() if st == "MATCH"}
    lj = json.load(open(os.path.join(out, "ltcgfull.json")))["files"]
    lowf = os.path.join(ROOT, "build", "lowprio_tus.txt")
    low = [l.strip() for l in open(lowf) if l.strip() and not l.startswith("#")] if os.path.exists(lowf) else []

    dll, mapf = os.path.join(out, "game.dll"), os.path.join(out, "game.map")
    base, tva, text = harness.pe_text(dll)
    syms = harness.map_symbols(mapf)
    orig = Xbe(repo_paths.orig("default.xbe"))
    orig_starts = harness.original_function_starts()
    new_starts = sorted(set(syms.values()))
    orig_img = (orig.base, orig.base + orig.hdr["size_image"])
    new_img = (base, base + 0x1000000)
    unresolved = (base, base + 0x1000)
    objof = ltcgfull.map_objects(mapf)

    n_fn = 0
    for rel, res in sorted(lj.items()):
        src = os.path.join(ROOT, rel)
        lp = any(x in rel for x in low)
        todo = [v for v, st in res.items()
                if st == "differs" and int(v, 16) in hm and (not only or int(v, 16) in only)]
        if not todo:
            continue
        names = dict(harness.find_targets([src]))
        for va_s in todo:
            va = int(va_s, 16)
            name = names[va_s]
            cand = ltcgfull._pick(syms, objof, name, src)
            if len(cand) != 1:
                continue
            sva = syms[cand[0]]
            o_end = next((f for f in orig_starts if f > va), None)
            n_end = next((v for v in new_starts if v > sva), None)
            o = harness.func_insns(harness.orig_code(orig, va, o_end), va, o_end)
            n = harness.func_insns(text[sva - tva:], sva, n_end)
            buf = io.StringIO()
            with contextlib.redirect_stdout(buf):
                harness.compare(o, n, orig_img, new_img, True, unresolved)
            keep = [l for l in buf.getvalue().splitlines()
                    if l.lstrip().startswith(("!", "orig", "new", "diff", "note", "..."))]
            print("%s%s %s %s (ours 0x%x)" % ("L " if lp else "", va_s, rel.replace("src/", ""), name, sva))
            for l in keep[:nlines]:
                print("   " + l[:170])
            n_fn += 1
    print("%d harness-MATCH functions differ in %s" % (n_fn, os.path.relpath(out, ROOT)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
