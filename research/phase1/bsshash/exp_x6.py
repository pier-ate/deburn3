"""Like exp_x5 but the promotion barrier lives in its own module (linked first), so the TU under
test holds only the dynamic globals. Prints .bss order of the TU's globals."""
import itertools, sys
from ltcgx import build
from predict import bucket
M0 = ('extern "C" int opaque_(void);\nint barrier_m = opaque_();\n'
      'extern "C" __declspec(dllexport) int keep_(){ return barrier_m; }\n')
INIT = "barrier_m * 3.0f"
def tu(names, decl="float"):
    s = ["extern int barrier_m;"]
    for n in names: s.append(f"{decl} {n} = {INIT};")
    return "\n".join(s) + "\n"
def order(names, tag="x6", decl="float", extra_mods=()):
    dests, _, _ = build(tag, [("m0", M0), ("m", tu(names, decl)), *extra_mods])
    dd = dests[1:1 + len(names)]
    return [n for _, n in sorted((d[0], n) for n, d in zip(names, dd) if d)]
if __name__ == "__main__":
    N = sys.argv[1:]
    print("buckets:", {n: bucket(n) for n in N})
    for p in itertools.permutations(N):
        print("def", *p, "->", *order(list(p)))
