"""Globals our source declares separately whose original address lies inside another declared global's extent.

usage: python tools/nestedglobals.py [--min-users N]

In the game such a global is a member (or a sub-object) of the outer one, so the compiler there cannot prove the two
disjoint and keeps loads/stores in order across them; ours, as unrelated globals, reorders freely. esc129 found it
for g_trackList and the set-ups inside g_race (0x5FB20 matched when addressed through g_race), esc115 for the
0x5707xx layout floats. Addresses: tools/datadefs.data_address_map() (src/include declarations, symbols.csv).
Extents: build/map/sizeof_cache.json (mvplink's sizeof probes). Prints each outer global, the inner ones with
their offsets, and how many src functions name an inner one (with how many of those are NONMATCHING)."""
import glob
import json
import os
import re
import sys

sys.path.insert(0, os.path.dirname(__file__))
import datadefs  # noqa: E402

ROOT = datadefs.ROOT


def main():
    min_users = int(sys.argv[sys.argv.index("--min-users") + 1]) if "--min-users" in sys.argv else 1
    addr = datadefs.data_address_map()
    sizes = {}
    p = os.path.join(ROOT, "build", "map", "sizeof_cache.json")
    if os.path.exists(p):
        for v in json.load(open(p)).values():
            sizes.update({k: s for k, s in (v.get("sizes") or {}).items() if s})
    outers = sorted(((addr[g], addr[g] + s, g) for g, s in sizes.items() if g in addr and s >= 8))
    # which src functions name each global, and whether they match
    funcs = {}
    for f in glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True):
        if os.path.basename(f).startswith("_variant_"):
            continue
        text = open(f, encoding="utf-8", errors="replace").read()
        parts = re.split(r"(?m)^//\s*FUNCTION:\s*(0x[0-9a-fA-F]+)([^\n]*)", text)
        for k in range(1, len(parts) - 2, 3):
            funcs[(f, parts[k])] = ("NONMATCHING" in parts[k + 1], parts[k + 2])
    by_ident = {}
    for (f, va), (nm, body) in funcs.items():
        for ident in set(re.findall(r"\bg_\w+", body)):
            by_ident.setdefault(ident, []).append(nm)
    found = 0
    for lo, hi, outer in outers:
        inner = sorted((a - lo, g) for g, a in addr.items() if lo < a < hi and g != outer and g not in sizes or
                       (g in sizes and lo < a < hi and g != outer and a + sizes[g] <= hi))
        inner = [(o, g) for o, g in inner if len(by_ident.get(g, [])) >= min_users]
        if not inner:
            continue
        found += 1
        print(f"{outer} {lo:#x}-{hi:#x} ({hi - lo:#x} bytes):")
        for o, g in inner:
            us = by_ident.get(g, [])
            print(f"    +{o:#06x} {g}: named in {len(us)} src functions, {sum(us)} NONMATCHING")
    print(f"{found} outer globals with separately declared globals inside them")


if __name__ == "__main__":
    main()
