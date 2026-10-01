from interp import *
import string
def cstr_at(va):
    o = off(va)
    if o is None: return None
    s = bytearray()
    while len(s) < 120 and X.d[o] != 0:
        c = X.d[o]
        if c < 0x20 or c > 0x7e: return None
        s.append(c); o += 1
    return s.decode() if len(s) >= 4 else None
hexre = re.compile(r'0x[0-9a-f]+')
def fstrings(f, depth=0, seen=None):
    out = []
    for a,sz,m,o in D.get(f, []):
        for h in hexre.findall(o):
            v = int(h,16)
            if 0x36B7C0 <= v < 0x3B2354 or 0x3B2360 <= v < 0x76B940:
                s = cstr_at(v)
                if s: out.append(s)
    return out
if __name__ == '__main__':
    import sys
    use = collections.Counter(s for d in VT.values() for s in set(d['slots']))
    for v,d in sorted(VT.items()):
        ss = []
        for s in d['slots']:
            if use[s] == 1: ss += fstrings(s)
        if ss: print(hex(v), len(d['slots']), sorted(set(ss))[:12])
