import math, sys
from groups import buckets
f = open("fwd2.txt").read().split(); r = open("rev2.txt").read().split()
B = buckets(f, r)
pairs = [(b[0], x) for b in B for x in b[1:]]
M32 = 0xffffffff
def ok_T(H, g):
    hits = []
    i = 1
    divs = set()
    while i * i <= g:
        if g % i == 0: divs.add(i); divs.add(g // i)
        i += 1
    for T in sorted(divs):
        if T < len(B): continue
        seq = [H(b[0]) % T for b in B]
        if len(set(seq)) == len(seq):
            hits.append((T, seq == sorted(seq), seq == sorted(seq, reverse=True)))
    return hits
def test(name, H):
    g = 0
    for a, b in pairs:
        g = math.gcd(g, abs(H(a) - H(b)))
        if g and g < len(B): return
    if g == 0: return
    res = ok_T(H, g)
    if res: print(name, res[:4], flush=True)

forms = {"id": lambda s: s, "_id": lambda s: "_" + s, "id0": lambda s: s + "\0", "U": lambda s: s.upper(),
         "_id0": lambda s: "_" + s + "\0"}
for M in range(1, 1 << 17):
    for fn, tf in forms.items():
        def H(s, M=M, tf=tf):
            h = 0
            for c in tf(s).encode():
                h = (h * M + c) & M32
            return h
        test(f"mul{M}/{fn}", H)
        def X(s, M=M, tf=tf):
            h = 0
            for c in tf(s).encode():
                h = ((h * M) ^ c) & M32
            return h
        test(f"xmul{M}/{fn}", X)
        def F(s, M=M, tf=tf):
            h = 0
            for c in tf(s).encode():
                h = ((h ^ c) * M) & M32
            return h
        test(f"fmul{M}/{fn}", F)
    if M % 5000 == 0: print("M", M, flush=True)
