"""Predictive check of predict.dyn_order on fresh LTCG builds: random names, random sizes."""
import random, sys
from exp_x6 import order
from predict import dyn_order
from validate import rname, KW
ok = tot = 0
for seed in range(int(sys.argv[1]) if len(sys.argv) > 1 else 8):
    rng = random.Random(1000 + seed)
    n = rng.choice([5, 12, 30, 60])
    names = []
    while len(names) < n:
        s = rname(rng)
        if s not in names and s not in KW and not s.startswith("_") and s != "barrier_m":
            names.append(s)
    got = order(names, tag="vdyn")
    exp = dyn_order(names)
    tot += 1; ok += got == exp
    print(seed, n, got == exp)
print(f"{ok}/{tot}")
