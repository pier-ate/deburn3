"""All definition orders of a small set of independent dynamic globals (LTCG): print .bss order."""
import itertools, sys
from ltcgx import build
from predict import bucket
def tu(names):
    s = ['extern "C" int opaque_(void);', "int barrier_m = opaque_();"]
    for n in names: s.append(f"float {n} = barrier_m * 3.0f;")
    s.append('extern "C" __declspec(dllexport) int keep_(){ return barrier_m; }')
    return "\n".join(s) + "\n"
def order(names, tag="x5"):
    dests, _, _ = build(tag, [("m", tu(names))])
    allv = ["barrier_m"] + list(names)
    return [n for _, n in sorted((d[0], n) for n, d in zip(allv, dests) if d)]
if __name__ == "__main__":
    N = sys.argv[1:]
    print("buckets:", {n: bucket(n) for n in N + ["barrier_m"]})
    for p in itertools.permutations(N):
        print("def", *p, "->", *order(list(p)))
