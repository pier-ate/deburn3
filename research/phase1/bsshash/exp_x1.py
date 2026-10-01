import sys
from ltcgx import build, bss_rank
from predict import bucket
def tu(names, uses=True, barrier=True):
    s = ['extern "C" int opaque_(void);']
    if barrier: s.append("int barrier_m = opaque_();")
    prev = "640.0f"
    for n in names:
        s.append(f"const float {n} = {prev} * 0.5f + 1.0f;"); prev = n
    if uses:
        s.append('extern "C" __declspec(dllexport) float use_(int i){ return ' + "+".join(f"{n}*i" for n in names) + "; }")
    s.append('extern "C" __declspec(dllexport) int keep_(){ return barrier_m; }')
    return "\n".join(s) + "\n"
names = [f"v{i:02d}" for i in range(40)]
for tag, nm, uses in (("fwd", names, True), ("rev", names[::-1], True), ("fwd_nouse", names, False)):
    dests, sec_of, _ = build("x1_" + tag, [("m", tu(nm, uses))])
    dd = dests[1:]   # skip barrier initialiser
    pairs = sorted((d[0], n) for d, n in zip(dd, nm) if d)
    print(tag, len(pairs), sec_of(pairs[0][0]) if pairs else None)
    print("   ", " ".join(f"{n}:{bucket(n)}" for _, n in pairs))
