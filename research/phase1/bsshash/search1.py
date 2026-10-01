import zlib, math
from groups import buckets
f = open("fwd2.txt").read().split(); r = open("rev2.txt").read().split()
B = buckets(f, r)
names = [n for b in B for n in b]
M32 = 0xffffffff

def lhash(s):  # PDB LHashPbCb, without modulus
    b = s.encode(); h = 0; n = len(b); i = 0
    while n - i >= 4:
        h ^= int.from_bytes(b[i:i+4], "little"); i += 4
    if n - i >= 2:
        h ^= int.from_bytes(b[i:i+2], "little"); i += 2
    if n - i == 1:
        h ^= b[i]
    h |= 0x20202020; h ^= h >> 11; h ^= h >> 16
    return h & M32

def mk_mul(m, seed=0, null=False):
    def H(s):
        h = seed
        for c in s.encode() + (b"\0" if null else b""):
            h = (h * m + c) & M32
        return h
    return H
def mk_xmul(m, seed=0):
    def H(s):
        h = seed
        for c in s.encode():
            h = ((h * m) ^ c) & M32
        return h
    return H
def mk_rot(k, seed=0, xor=True):
    def H(s):
        h = seed
        for c in s.encode():
            h = ((h << k) | (h >> (32 - k))) & M32
            h = h ^ c if xor else (h + c) & M32
        return h
    return H
def elf(s):
    h = 0
    for c in s.encode():
        h = ((h << 4) + c) & M32
        g = h & 0xf0000000
        if g: h ^= g >> 24
        h &= ~g & M32
    return h
def fnv(s):
    h = 2166136261
    for c in s.encode(): h = ((h ^ c) * 16777619) & M32
    return h
def fnv1(s):
    h = 2166136261
    for c in s.encode(): h = ((h * 16777619) ^ c) & M32
    return h

cands = {"lhash": lhash, "elf": elf, "fnv1a": fnv, "fnv1": fnv1, "crc32": lambda s: zlib.crc32(s.encode()),
         "crc32u": lambda s: zlib.crc32(s.upper().encode())}
for m in list(range(2, 300)) + [65599, 31, 131, 1313, 13131, 16777619, 0x01000193, 33, 37, 65587]:
    cands[f"mul{m}"] = mk_mul(m)
    cands[f"mul{m}n"] = mk_mul(m, null=True)
    cands[f"xmul{m}"] = mk_xmul(m)
    cands[f"mul{m}s5381"] = mk_mul(m, 5381)
for k in range(1, 32):
    cands[f"rotx{k}"] = mk_rot(k); cands[f"rota{k}"] = mk_rot(k, xor=False)


def divisors(n):
    out = set()
    i = 1
    while i * i <= n:
        if n % i == 0: out.add(i); out.add(n // i)
        i += 1
    return sorted(out)
def check(hv):
    H = dict(zip(names, hv))
    g = 0
    for b in B:
        for x in b[1:]:
            g = math.gcd(g, abs(H[x] - H[b[0]]))
    if g == 0: return []
    hits = []
    for T in divisors(g) if g < 10**12 else []:
        if T < len(B): continue
        seq = [H[b[0]] % T for b in B]
        if len(set(seq)) != len(seq): continue
        hits.append((T, seq == sorted(seq), seq == sorted(seq, reverse=True)))
    return hits

for nm, Hf in cands.items():
    for tn, tf in (("", lambda s: s), ("U", lambda s: s.upper())):
        hv = [Hf(tf(n)) for n in names]
        res = check(hv)
        if res: print(nm, tn, res[:5])
print("done")
