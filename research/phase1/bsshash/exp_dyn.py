"""Dynamically initialised const floats (the header-constant pattern of the XCU table): does the
name-hash order hold for them, including bucket collisions?"""
import random
from objbss import bss_order
from predict import bss_order as predicted, bucket
from validate import rname, KW
rng = random.Random(11)
names = []
while len(names) < 300:
    s = rname(rng)
    if s not in names and s not in KW and not s.startswith("_") and len(s) > 1:
        names.append(s)
names += ["qb", "sb", "kk", "tk"]
src = ["static const float BASE_ = 640.0f;", "float opaque_(float);"]
prev = "BASE_"
for n in names:
    src.append(f"static const float {n} = {prev} - 1.0f;")
    prev = n
src.append("float use_(int i){ return " + "+".join(names) + "; }")
for flags in ([], ["/GL"]):
    if flags:
        continue   # /GL objects hold IL, not COFF data; see ltcg_check.py for the link-level check
    got = [x.lstrip("_") for x in bss_order(src, flags=flags, all_classes=True) if x != ".bss"]
    got = [g for g in got if g in names]
    print("dynamic const floats predicted exactly:", got == predicted(names), len(got))
