"""Zero-initialised and dynamically initialised globals in one /GL module (LTCG link)."""
import random, re
from ltcgx import build
from exp_x6 import M0
from predict import bucket, bss_order
def run(seed=1, nz=8, nd=8):
    rng = random.Random(seed)
    pool = rng.sample([f"w{i:03d}" for i in range(1000)], nz + nd)
    zs, ds = pool[:nz], pool[nz:]
    lines = ["extern int barrier_m;"]
    order_src = zs + ds
    rng.shuffle(order_src)
    k = 0; kof = {}
    for n in order_src:
        if n in zs: lines.append(f"float {n};")
        else:
            k += 1; kof[n] = k; lines.append(f"float {n} = barrier_m * {k}.5f;")
    lines.append('extern "C" __declspec(dllexport) float usez(int i){ return ' + "+".join(zs) + "; }")
    src = "\n".join(lines) + "\n"
    dests, sec_of, mp = build(f"mixed{seed}", [("m0", M0), ("m", src)])
    addr = {}
    for line in open(mp):
        m = re.match(r"\s*0003:([0-9a-f]+)\s+\?(w\d+)@@3MA", line)
        if m: addr[m.group(2)] = int(m.group(1), 16)
    got = [n for _, n in sorted((a, n) for n, a in addr.items())]
    print("def :", " ".join(f"{n}{'z' if n in zs else 'd'+str(kof[n])}" for n in order_src))
    print("bss :", " ".join(f"{n}{'z' if n in zs else 'd'}:{bucket(n)}" for n in got))
    zpred = bss_order([n for n in order_src if n in zs])
    S = lambda k: bucket(f"$S{2*k}")
    dpred = sorted(ds, key=lambda n: (-min(bucket(n), S(kof[n])), kof[n]))
    print("zero part as predicted:", [n for n in got if n in zs] == zpred,
          " dyn part as predicted:", [n for n in got if n in ds] == dpred)
for s in (1, 2, 3):
    run(s)
