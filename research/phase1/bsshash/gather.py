"""Gather LTCG dynamic-global orders for random name sets / definition orders -> JSON lines."""
import json, random, sys
from exp_x6 import order
from predict import bucket
out = sys.argv[1]; n = int(sys.argv[2]); count = int(sys.argv[3]); seed = int(sys.argv[4])
rng = random.Random(seed)
pool = [f"w{i:03d}" for i in range(400)]
with open(out, "a") as f:
    for k in range(count):
        names = rng.sample(pool, n)
        o = order(names, tag=f"g{seed}")
        f.write(json.dumps({"def": names, "bss": o}) + "\n"); f.flush()
