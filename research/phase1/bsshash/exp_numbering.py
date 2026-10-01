"""Which declarations consume $E/$S numbers before the dynamic globals? Put a prefix in front of
N dynamic globals and find the numbering offset c (n = 2k + c) that the LTCG order fits."""
import random, sys
from ltcgx import build
from exp_x6 import M0
from predict import bucket

PREFIXES = {
    "none": "",
    "3 literal const floats": "const float L0 = 640.0f; const float L1 = 480.0f; const float L2 = 2.5f;\n",
    "3 const float exprs": "const float L0 = 640.0f; const float L1 = L0 - 30.0f; const float L2 = L0 * 0.125f;\n",
    "3 extern-used literal": "const float L0 = 640.0f; const float L1 = 480.0f; const float L2 = 2.5f;\n"
                             'extern "C" __declspec(dllexport) float uL(){ return L0+L1+L2; }\n',
    "3 static float literal": "static float L0 = 640.0f; static float L1 = 480.0f; static float L2 = 2.5f;\n"
                              'extern "C" __declspec(dllexport) float uL(){ return L0+L1+L2; }\n',
    "3 const int": "const int L0 = 640; const int L1 = 480; const int L2 = 3;\n",
    "inline fn w/ local static": "inline float lsf(){ static float s = 2.0f * (float)lsf; return s; }\n",
}

def fit(prefix, trials=6, n=8, seed=0):
    rng = random.Random(seed)
    pool = [f"w{i:03d}" for i in range(1000)]
    res = []
    for t in range(trials):
        names = rng.sample(pool, n)
        src = "extern int barrier_m;\n" + prefix + "".join(f"float {x} = barrier_m * {i}.5f;\n" for i, x in enumerate(names))
        dests, _, _ = build("num", [("m0", M0), ("m", src)])
        dd = [d for d in dests[1:] if d][-n:]
        got = [x for _, x in sorted((d[0], x) for x, d in zip(names, dd))]
        res.append((names, got))
    good = []
    for c in range(0, 40):
        if all(sorted(nm, key=lambda x: (-min(bucket(x), bucket(f"$S{2 * (nm.index(x) + 1) + c}")), nm.index(x))) == got
               for nm, got in res):
            good.append(c)
    return good

if __name__ == "__main__":
    for k, p in PREFIXES.items():
        print(f"{k:28s} offsets fitting: {fit(p)}")
