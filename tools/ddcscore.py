"""Where does the sibling decompdecomp project's build do better? Score both harness builds of every function that
doesn't match here, with our diff engine, and list the ones whose ddc build is closer to the game.

usage: python tools/ddcscore.py [--ddc DIR] [--tu SUBSTR] [--all]
  --ddc  the decompdecomp project root (default %USERPROFILE%/Decomp/burnout-3-burnout3)
  --tu   only our TUs whose path contains SUBSTR
  --all  print every scored function, not only the ones ddc does better
  (a --tu run writes build/reports/ddcscore_<tu>.tsv, leaving the tree-wide ranking alone)

Ours: the last progress.py build of each TU (build/harness/src__<tu>/case.dll + case.map, targets from src/<tu>.cpp).
Theirs: ddc's last build of the same unit (build/burnout3/ltcg/<unit>/<unit>.dll + .map, targets from its
src/auto/<unit>.cpp in the live tree: the DLL is built from the working tree). No compile. Units map through
ddc's config/burnout3/b3_units.json. Output: build/reports/ddcscore.tsv (va, tu, ours, ddc, gain), best gain first.

esc248 (2026-11-01) did this by hand for corona and found the leads that took 0x183BD0 290 -> 18 and 0x180520 to
MATCH; ddc's harness links with /FORCE:UNRESOLVED and raw D_<addr> externs, so a better ddc score is a lead, not
proof (port with our names: build/reports/esc246.txt has the recipe).
"""
import argparse
import json
import os
import sys

sys.path.insert(0, os.path.dirname(__file__))
import harness as H  # noqa: E402
import repo_paths  # noqa: E402

ROOT = H.ROOT


def scorer():
    orig = H.Xbe(repo_paths.orig("default.xbe"))
    starts = H.original_function_starts()
    img = (orig.base, orig.base + orig.hdr["size_image"])
    def orig_insns(va):
        # (no cache: each function is scored once per side, and caching every function's insns took ~1.8 GB)
        end = next((f for f in starts if f > va), None)
        return H.func_insns(H.orig_code(orig, va, end), va, end)

    def score_dll(dll, mapf, src):
        """{va: score} for every target of src found in the DLL's map."""
        if not (os.path.exists(dll) and os.path.exists(mapf) and os.path.exists(src)):
            return {}
        try:
            base, tva, text = H.pe_text(dll)
            syms = H.map_symbols(mapf)
            targets = H.find_targets([src])
        except Exception:  # (a stale or broken build: skip the TU)
            return {}
        new_starts = sorted(set(syms.values()))
        out = {}
        for v, name in targets:
            want = int(v, 16)
            cand = [s for s in syms if name in s]
            if len(cand) > 1 and name in syms:
                cand = [name]
            if len(cand) != 1:
                continue
            sva = syms[cand[0]]
            end = next((x for x in new_starts if x > sva), None)
            n = H.func_insns(text[sva - tva:], sva, end)
            out[want] = H.score(orig_insns(want), n, img, (base, base + 0x1000000))
        return out
    return score_dll


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--ddc", default=os.path.join(os.path.expanduser("~"), "Decomp", "burnout-3-burnout3"))
    ap.add_argument("--tu", default="")
    ap.add_argument("--all", action="store_true")
    a = ap.parse_args()
    units = json.load(open(os.path.join(a.ddc, "config", "burnout3", "b3_units.json")))
    unit_of = {tu[4:-4]: u for u, tu in units.items()}   # "fx/effectsmanager" -> "b3_physics_corona"
    prog = json.load(open(os.path.join(ROOT, "build", "progress.json")))
    score_dll = scorer()
    rows = []
    for tu, f in sorted(prog["files"].items()):
        res = (f or {}).get("results") or {}
        nm = {int(v, 16) for v, s in res.items() if s != "MATCH"}
        key = tu.replace("\\", "/")[:-4]
        if not nm or a.tu not in key or key not in unit_of:
            continue
        u = unit_of[key]
        ours_dir = os.path.join(ROOT, "build", "harness", "src__" + key.replace("/", "__"))
        ours = score_dll(os.path.join(ours_dir, "case.dll"), os.path.join(ours_dir, "case.map"),
                         os.path.join(ROOT, "src", key + ".cpp"))
        ddir = os.path.join(a.ddc, "build", "burnout3", "ltcg", u)
        theirs = score_dll(os.path.join(ddir, u + ".dll"), os.path.join(ddir, u + ".map"),
                           os.path.join(a.ddc, "src", "auto", u + ".cpp"))
        for va in sorted(nm):
            o, t = ours.get(va), theirs.get(va)
            if o is None or t is None:
                continue
            if a.all or t < o:
                rows.append((va, key, o, t, o - t))
    rows.sort(key=lambda r: (-(r[3] == 0), -r[4]))
    # a filtered run writes its own file: agents run --tu, and it used to replace the tree-wide ranking (2026-11-01)
    out = os.path.join(ROOT, "build", "reports", "ddcscore.tsv" if not a.tu else
                       "ddcscore_" + a.tu.replace("/", "_").replace("\\", "_") + ".tsv")
    os.makedirs(os.path.dirname(out), exist_ok=True)
    with open(out, "w") as fh:
        fh.write("va\ttu\tours\tddc\tgain\n")
        for va, key, o, t, g in rows:
            fh.write(f"{va:#010x}\t{key}\t{o}\t{t}\t{g}\n")
    zero = sum(1 for r in rows if r[3] == 0)
    print(f"{len(rows)} functions where ddc's build scores better ({zero} at 0 there) -> {out}")
    for va, key, o, t, g in rows[:25]:
        print(f"{va:#010x}  {key:45s} ours {o:5d}  ddc {t:5d}")


if __name__ == "__main__":
    main()
