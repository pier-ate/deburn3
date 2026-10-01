"""Pairwise .bss order of LTCG dynamic globals: for each pair (a, b) build {barrier_m, a, b}."""
import itertools, json, sys
from exp_x5 import order
from predict import bucket
names = [f"v{i:02d}" for i in range(12)]
res = {}
for a, b in itertools.combinations(names, 2):
    o = order([a, b], tag="pairs")
    res[f"{a},{b}"] = o
json.dump(res, open("pairs.json", "w"), indent=0)
# rank: count wins
wins = {n: 0 for n in names + ["barrier_m"]}
for k, o in res.items():
    for i, n in enumerate(o):
        for m in o[i + 1:]:
            wins[n] += 1
rank = sorted(wins, key=lambda n: -wins[n])
print(" ".join(f"{n}:{wins[n]}:{bucket(n)}" for n in rank))
# consistency
pos = {n: i for i, n in enumerate(rank)}
bad = [(k, o) for k, o in res.items() if [pos[x] for x in o] != sorted(pos[x] for x in o)]
print("inconsistent:", len(bad), bad[:10])
