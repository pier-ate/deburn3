import itertools, sys
from exp_x3 import order
from predict import bucket
names = sys.argv[1:] or ["v01", "v05", "v08"]
for p in itertools.permutations(names):
    o = order("x4_" + "_".join(p), list(p))
    print("def", " ".join(p), " -> bss", " ".join(o))
