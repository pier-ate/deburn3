"""Scan every function start in the game's LTCG code regions and tally the conventions convprobe sees."""
import collections, os, sys, json
sys.path.insert(0, os.path.join(os.path.dirname(__file__), ".."))
import convprobe as cp
img = cp.xbe_image()
regions = [(0x11000, 0x1CF05E)]
out = {}
for va in img.starts:
    if not any(lo <= va < hi for lo, hi in regions):
        continue
    try:
        c = cp.analyse(img, va)
    except Exception as e:
        continue
    if c:
        out[va] = c
json.dump({hex(k): v for k, v in out.items()}, open(os.path.join(os.environ.get("OUT", "."), "game_conv.json"), "w"))
tally = collections.Counter()
for va, c in out.items():
    key = (" ".join(c["reg_in"]) or "-") + " | stack=%d" % len([o for o in c["stack"] if o <= 0x40]) + (" pop" if c["ret"] else "")
    tally[key] += 1
for k, n in tally.most_common(60):
    print(f"{n:6d}  {k}")
print(len(out))
