"""diffiv.py (f42d/f42f): 'difference' induction offsets, game vs our last harness build, per NONMATCHING function.

The signature is `mov r,<data address>` followed within a few instructions by `sub r,<register>` (r = <global> -
<pointer>), then `[r + walker]` accesses in a loop: the strength reducer hangs a global's reads off another
walker. Two source causes give it:
  * f42d's rule: the global is read as a MEMBER whose innermost member offset equals the walker's own member
    offset (LayoutTexts 0xCD5E0: `g_game.crashSetup2P` view `.m_tally.m_numbers[i]` next to `this->numbers[i]`,
    both +0x38), so `<data address>` is the enclosing object, not the array;
  * two pointers walked in step, one of them starting at a global (an inlined string compare / copy:
    FeListScroll 0xEAC60's WStrCmp of g_defaultRecordName against a row name).
A function is a lead only when the game has MORE such pairs than our build (class MISSING: ours gives the global
its own pointer); EXTRA is the reverse (ours shares an induction value the game keeps apart: a global declared as a
member that the game reads as a stand-alone object). SAME rows (both sides have the pair: nothing to do) are
listed with --all. Reads the last harness builds (tools/progress.py), no compile, ~40 s tree-wide.
Columns: class, score, va, src, game pairs / our pairs, then each game pair as `+off mov-operand - sub-operand`.
usage: python tools/diffiv.py [--all] [--lowprio] [--tu S] [--va 0x..] [tu-substr ..]  -> build/reports/diffiv.tsv"""
import json
import os
import re
import sys

TOOLS = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(TOOLS)
sys.path.insert(0, TOOLS)
import storescan  # noqa: E402
import harness, datacheck, repo_paths, fieldcheck  # noqa: E401,E402
from xbe import Xbe  # noqa: E402

MOVI = re.compile(r"^(e[a-ds][xi]|ebp), (0x[0-9a-f]+)$")
WINDOW = 8


def pairs(ins, lo, hi):
    """[(index, 'reg, 0xADDR', 'reg, reg2')] for `mov r,<address in lo..hi>` .. `sub r,reg2` with r not redefined
    in between."""
    out = []
    for k, i in enumerate(ins):
        m = MOVI.match(i.op_str) if i.mnemonic == "mov" else None
        if not m or not (lo <= int(m.group(2), 16) < hi):
            continue
        r = m.group(1)
        for j in ins[k + 1:k + 1 + WINDOW]:
            if j.mnemonic == "sub" and re.match(r + r", e\w\w$", j.op_str):
                out.append((k, i.op_str, j.op_str))
                break
            if j.mnemonic in ("call", "ret", "jmp"):
                break
            if j.mnemonic in ("mov", "lea", "xor", "pop", "movzx", "movsx") and re.match(r + r"\b", j.op_str):
                break
    return out


def main():
    argv = sys.argv[1:]
    allf = "--all" in argv
    only_va = int(argv[argv.index("--va") + 1], 16) if "--va" in argv else None
    filt = []
    skip = set()
    for k, a in enumerate(argv):
        if a in ("--tu", "--va"):
            skip.add(k + 1)
            if a == "--tu":
                filt.append(argv[k + 1])
        elif not a.startswith("--") and k not in skip:
            filt.append(a)
    low = set()
    lp = os.path.join(ROOT, "build", "lowprio_tus.txt")
    if "--lowprio" not in argv and os.path.exists(lp):
        low = {l.strip().replace("src/", "").replace("/", "\\") for l in open(lp) if l.strip()}
    scores = storescan.load_scores()
    led = json.load(open(os.path.join(ROOT, "build", "progress.json")))
    tus = led.get("files") or led
    orig = Xbe(repo_paths.orig("default.xbe"))
    # data the game's code can name: .rdata / .data / .bss of the image, past .text
    o_data = (0x2CC200, orig.base + orig.hdr["size_image"])
    starts = harness.original_function_starts()
    out = []
    for rel, entry in sorted(tus.items()):
        if not isinstance(entry, dict) or "results" not in entry or rel in low:
            continue
        relf = rel.replace("\\", "/")
        if filt and not any(f in relf for f in filt):
            continue
        bad = {int(k, 16) for k, v in entry["results"].items() if v not in ("MATCH", "symbol not found")}
        if only_va is not None:
            bad &= {only_va}
        if not bad:
            continue
        outdir = os.path.join(ROOT, "build", "harness",
                              "src__" + os.path.splitext(rel)[0].replace("\\", "__").replace("/", "__"))
        dll, mapf = os.path.join(outdir, "case.dll"), os.path.join(outdir, "case.map")
        if not os.path.exists(dll):
            continue
        try:
            _files, targets = datacheck.tu_targets(rel)
        except Exception:
            continue
        syms = harness.map_symbols(mapf)
        new_starts = sorted(set(syms.values()))
        _, tva, text = harness.pe_text(dll)
        for va_s, name in targets:
            va = int(va_s, 16)
            if va not in bad:
                continue
            sva = fieldcheck.resolve_symbol(name, syms)
            if sva is None:
                continue
            o, n = fieldcheck.function_pair(orig, va, starts, text, tva, syms, new_starts, sva)
            if not o or not n:
                continue
            go = pairs(o, *o_data)
            gn = pairs(n, 0x10000000, 0x11000000)
            if not go and not gn:
                continue
            cls = "MISSING" if len(go) > len(gn) else "EXTRA" if len(go) < len(gn) else "SAME"
            if cls == "SAME" and not allf:
                continue
            detail = "; ".join("+0x%x %s - %s" % (o[k].address - o[0].address, a.split(", ")[1], b.split(", ")[1])
                               for k, a, b in go)
            out.append((cls, scores.get(va, -1), va, relf, len(go), len(gn), detail))
    order = {"MISSING": 0, "EXTRA": 1, "SAME": 2}
    out.sort(key=lambda r: (order[r[0]], r[1] if r[1] >= 0 else 9999, r[2]))
    path = os.path.join(ROOT, "build", "reports", "diffiv.tsv")
    with open(path, "w", encoding="utf-8") as fh:
        fh.write("class\tscore\tva\tsrc\tgame\tours\tgame_pairs\n")
        for r in out:
            fh.write("%s\t%d\t0x%X\t%s\t%d\t%d\t%s\n" % r)
            print("%s\t%d\t0x%X\t%s\t%d/%d\t%s" % r)
    counts = {}
    for r in out:
        counts[r[0]] = counts.get(r[0], 0) + 1
    print("%d functions (%s) -> %s" % (len(out), ", ".join("%s %d" % kv for kv in sorted(counts.items())), path))


if __name__ == "__main__":
    main()
