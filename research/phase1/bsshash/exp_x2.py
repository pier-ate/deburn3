import sys
from ltcgx import build
from exp_x1 import tu
def perm(tag, names):
    dests, sec_of, _ = build("x2_" + tag, [("m", tu(names, True))])
    dd = dests[1:]
    return [i for _, i in sorted((d[0], i) for i, d in enumerate(dd) if d)]
N = 20
A = [f"v{i:02d}" for i in range(N)]
B = [f"x{i:02d}" for i in range(N)]
C = [f"v{i:02d}" for i in range(N)]; C[3], C[4] = C[4], C[3]
for tag, nm in (("A", A), ("B", B), ("C", C)):
    print(tag, perm(tag, nm))
