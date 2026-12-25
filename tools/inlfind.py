"""(m49x) Which blocks of a big function are a SMALLER FUNCTION, EXPANDED (rules 263, 266, 269)?

    python tools/inlfind.py 0x123FD0 [0x.. ..]          # callees expanded in it (every game function is a candidate)
      --cover 0.6      least share of the callee (weighted by how rare each feature is)
      --weight 14      least total weight of the callee's own features (small, common functions say nothing)
      --top 25         rows per function
      --frag           blocks shared with OTHER functions (a header inline that both expand), best partner per block
      --repeat         blocks that occur twice or more inside the function itself (a helper called several times)
      --dll DIR|all    also try the out-of-line copies of header inlines in a harness / ltcgfull folder (all = every
                       folder in build/harness): functions whose name has no address of the game
      --show           list the features of the callee that the block does not have

How it works: every instruction becomes features that do not depend on registers, stack slots or addresses of code: the float
VALUE it reads from the pool, the global, the called function, an immediate, the displacement of a field, and its shape (mnemonic +
operand kinds). A feature weighs log(functions / functions that have it). For every candidate a window of 1.3 x its length slides
over the open function; the share is the weight of the features found there over the weight of all the candidate's features
(prologue, epilogue, pushes and stack parameters left out). `strong` is the same share without the plain shapes.

A share of 0.7 with a strong share of 0.7 is nearly always an expansion (0x12FA40 in 0x123FD0: 0.92 / 0.91); below 0.6 look at the
partner's source first. Rows are leads: constants given as arguments, folded branches and shared set-up all lower the share.
Helpers of less than about 15 instructions (getters, operators) stay under --weight: look for them with --repeat (0xDB4E0).
Cache: build/inlfind/toks.pkl (about 15 seconds the first time)."""
import argparse
import collections
import glob
import math
import os
import pickle
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import capstone  # noqa: E402
import harness  # noqa: E402
import repo_paths  # noqa: E402
from xbe import Xbe  # noqa: E402

ROOT = repo_paths.ROOT
OUT = os.path.join(ROOT, 'build', 'inlfind')
GAME = (0x11000, 0x1CF05E)
X = capstone.x86
KIND = {X.X86_OP_REG: 'r', X.X86_OP_IMM: 'i', X.X86_OP_MEM: 'm'}
SKIP = ('push', 'pop', 'ret', 'nop', 'leave')
VERSION = 4


def fmt_float(b):
    v = struct.unpack('<f', b)[0]
    return '%.9g' % v


class Image:
    """bytes at an address, for the XBE or a harness DLL"""
    def __init__(self, reader, lo, hi, names=None):
        self.read, self.lo, self.hi, self.names = reader, lo, hi, names or {}

    def __contains__(self, a):
        return self.lo <= a < self.hi


def features(ins, img):
    """[(feature, strong)] and the masked token of one instruction"""
    mn = ins.mnemonic
    ops = ins.operands
    if mn in SKIP:
        return [], mn
    if mn == 'call':
        if ops[0].type == X.X86_OP_IMM:
            t = img.names.get(ops[0].imm, ops[0].imm)
            t = t if isinstance(t, str) else '%x' % t
            return [('C:' + t, 1)], 'call ' + t
        if ops[0].type == X.X86_OP_MEM:
            return [('CV:%x' % (ops[0].mem.disp & 0xFFFFFFFF), 1)], 'call [%x]' % (ops[0].mem.disp & 0xFFFFFFFF)
        return [('S:call r', 0)], 'call r'
    if mn.startswith('j'):
        return [('S:' + mn, 0)], mn
    out, tok, strong = [], [mn], []
    for o in ops:
        if o.type == X.X86_OP_REG:
            tok.append('r')
        elif o.type == X.X86_OP_IMM:
            v = o.imm & 0xFFFFFFFF
            if v in img:
                n = img.names.get(v, '%x' % v)
                strong.append('A:%s' % n)
                tok.append('&' + str(n))
            else:
                if v not in (0, 1, 0xFFFFFFFF):
                    strong.append('I:%x' % v)
                tok.append('%x' % v)
        else:
            m = o.mem
            base = ins.reg_name(m.base) if m.base else ''
            d = m.disp & 0xFFFFFFFF
            if base in ('esp', 'ebp'):
                tok.append('[S]')
                if base == 'ebp' and m.disp < 0 or base == 'esp':
                    continue
                continue
            if d in img:
                n = img.names.get(d, None)
                if mn.endswith('ss') or mn.startswith(('f', 'cvt', 'comi', 'ucomi')):
                    try:
                        b = img.read(d, 4)
                    except Exception:
                        b = None
                    if b and len(b) == 4 and not m.base and img.const(d):
                        strong.append('F:' + fmt_float(b))
                        tok.append('F' + fmt_float(b))
                        continue
                strong.append('G:%s' % (n or '%x' % d))
                tok.append('[g%s%s]' % (n or '%x' % d, '+r' if m.base or m.index else ''))
            else:
                if m.disp:
                    strong.append('D:%s:%x' % (mn, d))
                tok.append('[r%s+%x]' % ('*%d' % m.scale if m.index else '', d))
    for s in strong:
        out.append((s, 1))
    out.append(('S:%s %s' % (mn, ','.join(KIND.get(o.type, '?') for o in ops)), 0))
    return out, ' '.join(tok)


def game_image():
    x = Xbe(repo_paths.orig('default.xbe'))
    img = Image(x.read_va, 0x1D7030, x.base + x.hdr['size_image'])
    lo, hi = 0x39A000, 0x46D000
    for s in x.sections:
        n = s['name'] if isinstance(s, dict) else getattr(s, 'name', '')
        if n == '.rdata':
            lo = s['va'] if isinstance(s, dict) else s.va
            hi = lo + (s['vsize'] if isinstance(s, dict) else s.vsize)
    img.const = lambda a: lo <= a < hi
    return x, img


def load():
    """{va: [(address, features, token)]} of every game function"""
    starts = [s for s in harness.original_function_starts() if GAME[0] <= s < GAME[1]]
    p = os.path.join(OUT, 'toks.pkl')
    if os.path.exists(p):
        with open(p, 'rb') as f:
            d = pickle.load(f)
        if d.get('v') == VERSION and d.get('n') == len(starts):
            return d['f']
    x, img = game_image()
    fs = {}
    for s, e in zip(starts, starts[1:] + [GAME[1]]):
        ins = harness.func_insns(harness.orig_code(x, s, e), s, e)
        fs[s] = [(i.address,) + features(i, img) for i in ins]
    os.makedirs(OUT, exist_ok=True)
    with open(p, 'wb') as f:
        pickle.dump({'v': VERSION, 'n': len(starts), 'f': fs}, f)
    return fs


def names():
    out = {}
    p = os.path.join(ROOT, 'config', 'symbols.csv')
    for line in open(p, encoding='utf-8', errors='replace'):
        c = line.split(',')
        if len(c) > 2 and c[0].startswith('0x'):
            out[int(c[0], 16)] = c[1]
    return out


def statuses():
    import lookalike
    return lookalike.statuses()


def body(rows):
    """rows without the entry and exit code and the loads of stack parameters"""
    return [r for r in rows if r[1] and not (r[2].startswith('mov r [S]'))]


def dll_functions(d):
    """{name: rows} of the functions in a built folder whose name the game's symbol list does not have"""
    import dllcmp
    dll, mapf = dllcmp.locate(d)
    base, tva, text = harness.pe_text(dll)
    raw = open(dll, 'rb').read()
    pe = struct.unpack_from('<I', raw, 0x3C)[0]
    nsec = struct.unpack_from('<H', raw, pe + 6)[0]
    sh = pe + 24 + struct.unpack_from('<H', raw, pe + 20)[0]
    secs = []
    for i in range(nsec):
        vsz, va, rsz, off = struct.unpack_from('<4I', raw, sh + i * 40 + 8)
        secs.append((raw[sh + i * 40:sh + i * 40 + 8].rstrip(b'\0'), base + va, max(vsz, rsz), rsz, off))

    def read(a, n):
        for _, va, vs, rsz, off in secs:
            if va <= a and a + n <= va + rsz:
                return raw[off + a - va:off + a - va + n]
        raise ValueError
    syms = harness.map_symbols(mapf)
    inv = {}
    for n, v in syms.items():
        inv.setdefault(v, n)
    img = Image(read, base + 0x1000, base + 0x1000000, {})
    img.names = {v: gname(n) for v, n in inv.items()}
    rd = [(va, va + vs) for nm, va, vs, _, _ in secs if nm == b'.rdata']
    img.const = lambda a: any(lo <= a < hi for lo, hi in rd)
    st = sorted(set(syms.values()))
    out = {}
    for n, v in syms.items():
        if tva <= v < tva + len(text) and re.match(r'\?', n):
            ins = harness.func_insns(text[v - tva:], v, next((s for s in st if s > v), None))
            out[n] = [(i.address,) + features(i, img) for i in ins]
    return out


_bynames = {}


def gname(deco):
    """game address (hex text) of a decorated name, else the name itself"""
    if not _bynames:
        for va, n in names().items():
            _bynames[n] = va
    s = re.sub(r'^\?+(\w+)@.*', r'\1', deco)
    m = re.search(r'_([0-9A-Fa-f]{5,6})$', s)
    if s in _bynames:
        return '%x' % _bynames[s]
    if m:
        return m.group(1).lower()
    return deco


class Finder:
    def __init__(self, fs):
        self.fs = fs
        df = collections.Counter()
        self.cnt = {}
        for va, rows in fs.items():
            c = collections.Counter(f for r in body(rows) for f in r[1])
            self.cnt[va] = c
            df.update(c.keys())
        n = len(fs)
        self.idf = {f: math.log(n / c) for f, c in df.items()}
        self.maxidf = math.log(n)

    def w(self, f):
        return self.idf.get(f, self.maxidf)

    def slide(self, o, kc, m):
        """best (share, strong share, start, end) of the counter kc over windows of the rows o"""
        L = min(len(o), int(m * 1.3) + 8)
        tot = sum(self.w(f) * n for f, n in kc.items())
        tots = sum(self.w(f) * n for f, n in kc.items() if f[1]) or 1e-9
        have = collections.Counter()
        cur = curs = 0.0
        best = (0, 0, 0, 0)
        for i, r in enumerate(o):
            for f in r[1]:
                if f in kc:
                    have[f] += 1
                    if have[f] <= kc[f]:
                        cur += self.w(f)
                        curs += self.w(f) if f[1] else 0
            if i >= L:
                for f in o[i - L][1]:
                    if f in kc:
                        have[f] -= 1
                        if have[f] < kc[f]:
                            cur -= self.w(f)
                            curs -= self.w(f) if f[1] else 0
            if cur > best[0]:
                best = (cur, curs, max(0, i - L + 1), i)
        return best[0] / tot, best[1] / tots, best[2], best[3]

    def callees(self, o, cands, cover, weight, minlen=6):
        """rows (score, share, strong, weight, key, start, end, length) of the candidates that `o` contains"""
        oc = collections.Counter(f for r in o for f in r[1])
        out = []
        for key, kc, m in cands:
            if m < minlen or m > len(o):
                continue
            ws = sum(self.w(f) * n for f, n in kc.items() if f[1])
            if ws < weight:
                continue
            tot = sum(self.w(f) * n for f, n in kc.items())
            up = sum(self.w(f) * min(n, oc[f]) for f, n in kc.items() if f in oc)
            if up < cover * tot:
                continue
            sh, st, a, b = self.slide(o, kc, m)
            if sh >= cover:
                out.append((st * ws, sh, st, ws, key, a, b, m))
        out.sort(key=lambda r: -r[0])
        return out


def grams(rows, n=3):
    t = [r[2] for r in rows]
    return [(' | '.join(t[i:i + n]), i) for i in range(len(t) - n + 1)]


def fragments(fs, o_va, dfmax=40):
    """clusters of rare 3-instruction sequences shared with other functions / with itself"""
    df = collections.Counter()
    at = collections.defaultdict(list)
    og = collections.defaultdict(list)
    for g, i in grams(fs[o_va]):
        og[g].append(i)
    for va, rows in fs.items():
        seen = set()
        for g, i in grams(rows):
            if g in og:
                at[g].append((va, i))
                if g not in seen:
                    seen.add(g)
                    df[g] += 1
    n = len(fs)
    hits = collections.defaultdict(list)
    for g, l in at.items():
        if df[g] <= dfmax:
            w = math.log(n / df[g])
            for va, mi in l:
                for oi in og[g]:
                    if va != o_va or mi - oi > 12:
                        hits[va].append((oi, mi, w))
    return hits


def clusters(h, span=45):
    """[(weight, first o, last o, first m, last m)] greedy, best first, not overlapping in o"""
    h = sorted(h)
    out = []
    used = set()
    while True:
        best = None
        for a in range(len(h)):
            if a in used:
                continue
            o0, m0, _ = h[a]
            s, seeno, seenm, mem = 0.0, set(), set(), []
            for b in range(a, len(h)):
                if b in used:
                    continue
                oi, mi, w = h[b]
                if oi - o0 > span:
                    break
                if abs((mi - m0) - (oi - o0)) <= 12 and oi not in seeno and mi not in seenm:
                    seeno.add(oi)
                    seenm.add(mi)
                    s += w
                    mem.append(b)
            if mem and (best is None or s > best[0]):
                best = (s, mem)
        if not best or best[0] < 18 or len(out) > 12:
            return out
        used.update(best[1])
        os_ = [h[b][0] for b in best[1]]
        ms = [h[b][1] for b in best[1]]
        out.append((best[0], min(os_), max(os_) + 2, min(ms), max(ms) + 2))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('va', nargs='+')
    ap.add_argument('--cover', type=float, default=0.6)
    ap.add_argument('--weight', type=float, default=14)
    ap.add_argument('--top', type=int, default=25)
    ap.add_argument('--frag', action='store_true')
    ap.add_argument('--repeat', action='store_true')
    ap.add_argument('--dll')
    ap.add_argument('--show', action='store_true')
    a = ap.parse_args()
    fs = load()
    fd = Finder(fs)
    nm, st = names(), statuses()
    cands = [(va, fd.cnt[va], len(body(r))) for va, r in fs.items()]
    dl = []
    if a.dll:
        seen = {}
        for d in (sorted(glob.glob(os.path.join(ROOT, 'build/harness/*'))) if a.dll == 'all' else [a.dll]):
            try:
                for n, r in dll_functions(d).items():
                    if n not in seen and gname(n) == n:
                        seen[n] = r
            except (OSError, ValueError, KeyError):
                continue
        dl = [(n, collections.Counter(f for x in body(r) for f in x[1]), len(body(r))) for n, r in seen.items()]
        print('%d out-of-line copies without a game address' % len(dl))
    for v in a.va:
        va = int(v, 16)
        if va not in fs:
            near = max([k for k in fs if k < va] or [0])
            print('\n== 0x%X is not the start of a game function (the one before it: 0x%X %s)' % (va, near, nm.get(near, '')))
            continue
        o = fs[va]
        print('\n== 0x%X %s %s, %d instructions' % (va, nm.get(va, ''), st.get(va, '-'), len(o)))
        called = {f[0][2:] for r in o for f in r[1] if f[0].startswith('C:')}
        rows = fd.callees(o, [c for c in cands if c[0] != va] + dl, a.cover, a.weight)
        if rows:
            print('  share strong weight len  block                  callee')
        for sc, sh, s, ws, key, i, j, m in rows[:a.top]:
            if isinstance(key, int):
                lab = '0x%X %s %s%s' % (key, nm.get(key, ''), st.get(key, '-'), ' (also CALLED here)' if '%x' % key in called else '')
            else:
                lab = key
            print('  %.2f  %.2f  %5.0f %4d  0x%X-0x%X  %s' % (sh, s, ws, m, o[i][0], o[j][0], lab))
            if a.show and isinstance(key, int):
                have = collections.Counter(f for r in o[i:j + 1] for f in r[1])
                miss = [f[0] + ('x%d' % (n - have[f]) if n - have[f] > 1 else '') for f, n in fd.cnt[key].items() if have[f] < n and f[1]]
                print('        missing: ' + ' '.join(miss)[:400])
        if a.frag or a.repeat:
            hits = fragments(fs, va)
            if a.repeat:
                print('  repeated inside:')
                for w, o0, o1, m0, m1 in clusters(hits.get(va, [])):
                    print('    %5.0f  0x%X-0x%X  ~  0x%X-0x%X' % (w, o[o0][0], o[min(o1, len(o) - 1)][0], o[m0][0], o[min(m1, len(o) - 1)][0]))
            if a.frag:
                al = []
                for k, h in hits.items():
                    if k != va and sum(x[2] for x in h) >= 18:
                        for c in clusters(h):
                            al.append((c, k))
                al.sort(key=lambda r: -r[0][0])
                print('  shared with other functions (best 3 per block):')
                shown = collections.Counter()
                lines = []
                for (w, o0, o1, m0, m1), k in al:
                    b = (o0 + o1) // 2 // 25
                    if shown[b] >= 3:
                        continue
                    shown[b] += 1
                    r = fs[k]
                    lines.append((o0, '    %5.0f  0x%X-0x%X  ~  0x%X %s %s at 0x%X-0x%X' % (
                        w, o[o0][0], o[min(o1, len(o) - 1)][0], k, nm.get(k, ''), st.get(k, '-'), r[m0][0], r[min(m1, len(r) - 1)][0])))
                for _, l in sorted(lines):
                    print(l)


if __name__ == '__main__':
    main()
