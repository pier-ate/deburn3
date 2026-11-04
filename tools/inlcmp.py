"""Inline-vs-call candidates: NONMATCHING functions whose last harness build calls something out of line that the
game's copy does not call (the signature of a driver -inlT too low for that callee, esc419).

usage: python tools/inlcmp.py [tu-substr] [--out build/reports/inlcmp.tsv] [--threshold-only]

No compile. Reads build/progress.json (which functions differ), our last harness DLLs (build/harness/src__<tu>/
case.dll, through tools/callsiteaudit.py) and the game's direct calls by disassembly over build/map/functions.csv
sizes (build/map/calls.csv misses many callers, so it is not used), names via config/symbols.csv. A row is a
function where ours makes more direct calls than the game and at least one callee name ours calls more often than
the game's named callees do. Columns: tu, va, game_calls, our_calls, our_extra (those names), drv_inlT (the
driver's `// HARNESS-LINK: /d2:"-inlT<n>"`, empty = the default T74).

Read a row as a lead, not a verdict: most rows of TUs without a driver threshold are stand-ins or source shape,
not the inliner. For a row with a drv_inlT, sweep the TU with tools/tsweep.py (keep T56 unless a higher value
expands the callee with no MATCH lost and no NONMATCHING score worse: ltcg-matching.md "esc419").
(Promoted from build/agent_esc419/inlcmp.py, tools1104b.)
"""
import argparse
import collections
import csv
import glob
import json
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
RE_INLT = re.compile(r"//\s*HARNESS-LINK:.*?-inlT(\d+)")


def short(sym):
    """`?Name@Class@@...` -> `Class::Name`, `?Name@@...` -> `Name`, `_name@8` -> `name`."""
    m = re.match(r"\?(\?[0-9A-Z_]|[^@?]+)@([^@]+)@@", sym)
    if m:
        return m.group(2) + "::" + m.group(1)
    m = re.match(r"\?([^@?]+)@@", sym)
    if m:
        return m.group(1)
    return sym.lstrip("_@").split("@")[0]


def extra_calls(game, ours):
    """The callee names ours calls more often than the game's named callees (game names `Class::Name(...)` or
    `0x...`), or [] when ours does not make more calls in total."""
    gc = collections.Counter(g.split("(")[0].split("::")[-1] for g in game)
    oc = collections.Counter(o.split("::")[-1] for o in ours)
    if len(ours) <= len(game):
        return []
    return sorted({o for o in ours if not o.startswith("0x") and oc[o.split("::")[-1]] > gc[o.split("::")[-1]]})


def driver_inlt(tu):
    """The -inlT of the TU's harness files' HARNESS-LINK line, or '' (default)."""
    base = os.path.join(ROOT, "harness", tu[len("src/"):-len(".cpp")] if tu.startswith("src/") else tu[:-4])
    for f in sorted(glob.glob(base + ".*.cpp")):
        m = RE_INLT.search(open(f, encoding="utf-8", errors="replace").read())
        if m:
            return m.group(1)
    return ""


def game_calls_reader():
    import callsiteaudit as ca
    fsize = {int(r["va"], 16): int(r["size"])
             for r in csv.DictReader(open(os.path.join(ROOT, "build", "map", "functions.csv"), newline=""))}
    xbe, secs = ca.sa.load_xbe()
    cs = ca.new_cs()

    def calls(va):
        n = fsize.get(va)
        if not n:
            return []
        return [int(i.op_str, 16) for i in cs.disasm(ca.sa.read(xbe, secs, va, n), va)
                if i.mnemonic == "call" and i.op_str.startswith("0x") and int(i.op_str, 16) != 0x11000]
    return calls


def scan(flt=""):
    import callsiteaudit as ca
    names = {}
    for r in csv.DictReader(open(os.path.join(ROOT, "config", "symbols.csv"), newline="")):
        try:
            names[int(r["address"], 16)] = r["name"]
        except ValueError:
            pass
    gcalls = game_calls_reader()
    prog = json.load(open(os.path.join(ROOT, "build", "progress.json")))["files"]
    cs = ca.new_cs()
    out = []
    for tu, v in sorted(prog.items()):
        tu = tu.replace("\\", "/")
        if flt not in tu or not tu.endswith(".cpp"):
            continue
        bad = {int(k, 16) for k, s in (v.get("results") or {}).items() if s != "MATCH"}
        if not bad:
            continue
        try:
            ann = ca.annotated(tu)
        except Exception:   # noqa: BLE001 - a TU that moved or no longer parses: skip it
            continue
        dll = ca.Dll(tu)
        if not dll.ok:
            continue
        inlt = None
        for va, deco, name, nm in ann:
            if va not in bad:
                continue
            n, sym = dll.count(deco, name)
            if n is None:
                continue
            ins = dll.func_ins(cs, sym)
            if ins:
                nxt = [s for s in dll.starts if s > ins[0].address]
                end = min(nxt) if nxt else 1 << 32
                ins = [i for i in ins if i.address < end]
            ours = []
            for i in ins:
                if i.mnemonic == "call" and i.op_str.startswith("0x"):
                    t = int(i.op_str, 16)
                    s = short(dll.rev.get(t, hex(t)))
                    if "chkstk" not in s and "alloca_probe" not in s:
                        ours.append(s)
            game = [names.get(t, hex(t)) for t in gcalls(va)]
            extra = extra_calls(game, ours)
            if extra:
                if inlt is None:
                    inlt = driver_inlt(tu if tu.startswith("src/") else "src/" + tu)
                out.append((tu, "0x%X" % va, len(game), len(ours), ";".join(extra), inlt))
    return out


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("filter", nargs="?", default="", help="TU path substring (default: every TU)")
    ap.add_argument("--out", default=os.path.join(ROOT, "build", "reports", "inlcmp.tsv"))
    ap.add_argument("--threshold-only", action="store_true", help="only TUs whose driver sets -inlT")
    a = ap.parse_args(argv)
    rows = scan(a.filter)
    if a.threshold_only:
        rows = [r for r in rows if r[5]]
    os.makedirs(os.path.dirname(os.path.abspath(a.out)), exist_ok=True)
    with open(a.out, "w", encoding="utf-8") as f:
        f.write("tu\tva\tgame_calls\tour_calls\tour_extra\tdrv_inlT\n")
        for r in rows:
            f.write("\t".join(map(str, r)) + "\n")
    print(f"{len(rows)} rows -> {os.path.relpath(a.out, ROOT)}")
    for r in rows[:15]:
        print("  " + "  ".join(map(str, r)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
