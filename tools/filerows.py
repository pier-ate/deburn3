"""Which functions belong to which original source file (q2x). See docs/research/header-constants.md "Rows and files".

config/xcu/header_profiles.csv has one row per source file of the game, in link order (p7x). Code, constants, data and start-up code all follow
that order, so the functions in address order are cut into consecutive groups, one per row. The cut is the best path of a dynamic programme:

  for a row     T  the function takes the address of / indexes a table in the row's const run (0x3830E8-0x3AA000)
                B  it reads a float that the row's start-up code writes (0x4A4390-0x754798)
                V  it reads the row's header vectors (.data 0x3F7CA0-..), Z the row's zero vector (.bss 0x4A1FC0-0x4A4390)
                W  it reads another object of the row in the vector stream     C  the row's start-up code calls it
                v  it reads a float value that is one of the row's own constants (a hint: equal values share one address)
  for a cut     one class = one file (the 56 menu states against rows 129-184, the pages against 186-250): another vtable, another PS2 file name
                a run of header-inline copies stands at the head of the first file that needs one
  against it    calls between functions with few callers, data only few functions use, objects crossed in one of the data streams
                (every stream runs through the files in link order), a class that goes on
  rules         config/xcu/row_rules.csv: ranges put into rows by hand, with the reason

Confidence of a file's start: the probability of the cut over all paths (forward-backward) with the evidence as log weights. high >= 0.9,
medium >= 0.6, low. These are weights, not measured error rates.

usage: python tools/filerows.py [--write]        # best path, summary; --write: config/xcu/row_functions.csv, link_order.csv, file_moves.csv
       python tools/filerows.py --rows 126 200   # rows with their functions, classes, evidence
       python tools/filerows.py --funcs 0x64230 0x6FC90   # functions: class, cut weight, P(cut), row, name, evidence
No compile, ~5 s. Needs build/map/relocs.csv; uses build/ps2/ (tools/ps2map.py) for the PS2 names when it is there.
"""
import bisect
import collections
import csv
import glob
import math
import os
import re
import struct
import sys

import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import hdrconsts as H  # noqa: E402
import repo_paths  # noqa: E402

ROOT = os.path.dirname(HERE)
CFG = os.path.join(ROOT, "config", "xcu")
GAME_END = 0x1CF100
ANN = re.compile(r"^// FUNCTION: (0x[0-9A-Fa-f]+)")
SIG = re.compile(r"([A-Za-z_]\w*(?:::~?[A-Za-z_]\w*)*(?:::operator\s*\S+?)?)\s*\(")
STREAMS = ((0x3AA000, 0x3B1700), (0x3C7F70, 0x3F7CA0), (0x41A7AC, 0x4A1C70), (0x4A1C70, 0x4A1F70), (0x754798, 0x755F48))
WEIGHT = {"V": 4, "Z": 4, "B": 3.5, "W": 1.2, "T": 5, "C": 12}
SKIP = 3.2          # cost of a row without functions
SMALL = 32          # inline virtuals up to this size stand where their vtable is made: no class evidence


def rows_():
    out = H.load()
    for r in out:
        r["row"], r["a"], r["b"] = int(r["row"]), int(r["const_va"], 16), int(r["const_end"], 16)
        r["d"] = int(r["data_va"], 16) if r["data_va"] else 0
        r["seg"] = int(r["segment"]) if r["segment"] else None
    return out


def ps2_names():
    """((class, method) -> files, class -> Counter(files), free function -> files) of the PS2 map; empty without build/ps2"""
    meth, cls, free = collections.defaultdict(set), collections.defaultdict(collections.Counter), collections.defaultdict(set)
    p = os.path.join(repo_paths.build_map("relocs.csv").replace("\\", "/").rsplit("/map/", 1)[0], "ps2", "symbols.csv")
    if os.path.exists(p):
        with open(p, encoding="utf-8", errors="replace") as f:
            for q in csv.DictReader(f):
                if q["section"] == ".text" and q["file"].endswith(".cpp"):
                    if q["class"]:
                        c = q["class"].split("::")[0]
                        cls[c][q["file"]] += 1
                        meth[(c, q["method"])].add(q["file"])
                    else:
                        free[q["method"]].add(q["file"])
    return meth, cls, free


def functions():
    """va -> file, name, inline, ps2 file: every annotated function of src/ (without EA's SDK)"""
    meth, cls, free = ps2_names()
    sym = {}
    with open(os.path.join(ROOT, "config", "symbols.csv"), encoding="utf-8") as f:
        for q in csv.reader(f):
            if q and q[0].startswith("0x"):
                sym[int(q[0], 16)] = q
    out = {}
    for p in sorted(glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True)):
        rel = os.path.relpath(p, ROOT).replace("\\", "/")
        if "_variant_" in rel or rel.startswith("src/eaonline"):
            continue
        with open(p, encoding="utf-8", errors="replace") as f:
            t = f.read().split("\n")
        for i, line in enumerate(t):
            m = ANN.match(line)
            if not m:
                continue
            va, d = int(m.group(1), 16), ""
            for s in t[i + 1:i + 30]:
                s = s.strip()
                if s and not s.startswith(("//", "#", "/*", "*")):
                    d += " " + s
                if "(" in d and ("{" in d or ";" in d):
                    break
            d = d.split("{")[0]
            n = SIG.search(re.sub(r"__declspec\([^)]*\)|CONV_\w+\([^)]*\)", "", d))
            n = n.group(1) if n else "?"
            ps2, q = None, sym.get(va)
            for nm in (n, q[1] if q else ""):
                a, b = nm.split("::")[0], nm.split("::")[-1]
                if ps2 is None and "::" in nm:
                    if len(meth.get((a, b), ())) == 1:
                        ps2 = next(iter(meth[(a, b)]))
                    elif a in cls and cls[a].most_common(1)[0][1] >= .7 * sum(cls[a].values()):
                        ps2 = cls[a].most_common(1)[0][0]
                elif ps2 is None and len(free.get(nm, ())) == 1 and len(nm) > 5:
                    ps2 = next(iter(free[nm]))
            m = re.search(r"ps2(?:sig|name)=([A-Za-z_]\w*)::(~?\w+)", ",".join(q)) if q and not ps2 else None
            if m and m.groups() in meth:
                ps2 = sorted(meth[m.groups()])[0]
            out.setdefault(va, dict(p=rel, n=n, ps2=ps2, inl=bool(re.search(r"\binline\b|__forceinline|template", d)) or "HEADER_INLINE" in n))
    return out


class Model:
    def __init__(self):
        self.g, self.rows, self.info = H.Game(), rows_(), functions()
        self.F = sorted(self.info)
        self.ix = {f: i for i, f in enumerate(self.F)}
        with open(os.path.join(ROOT, "config", "function_starts_vtable_agent.csv")) as f:
            st = {int(next(iter(q.values())), 16) for q in csv.DictReader(f)}
        self.st = sorted({s for s in st if s < GAME_END} | set(self.F))
        self.rel = []
        with open(repo_paths.build_map("relocs.csv")) as f:
            for q in csv.reader(f):
                if q[0].startswith("0x"):
                    self.rel.append((int(q[0], 16), q[1], int(q[2], 16)))
        self.rel.sort()
        self.evidence()
        self.cuts()
        self.solve()

    def own(self, a):
        i = bisect.bisect_right(self.F, a) - 1
        return self.F[i] if i >= 0 and a < GAME_END else None

    def dw(self, a):
        return struct.unpack("<I", self.g.rd(a, 4))[0]

    def scalar(self, f, site, memo={}):
        """is the reference at site the read of a single float?"""
        if f not in memo:
            i = bisect.bisect_right(self.st, f)
            e = self.st[i] if i < len(self.st) else f + 0x100
            memo[f] = [(q.address, q.address + q.size, q) for q in H.md.disasm(self.g.rd(f, e - f), f)]
        for a, b, q in memo[f]:
            if a <= site < b:
                o = [x for x in q.operands if x.type == H.capstone.x86.X86_OP_MEM]
                return bool(o) and not o[0].mem.base and not o[0].mem.index and (q.mnemonic.endswith("ss") or q.mnemonic[0] == "f" or q.mnemonic == "shufps")
        return True

    def evidence(self):
        g, rows, ix = self.g, self.rows, self.ix
        segrow = {r["seg"]: r["row"] for r in rows if r["seg"] is not None}
        entry = {s: k for k in g.seg for s in g.tab[g.seg[k][0]:g.seg[k][1] + 1]}
        entries, dest, vec = sorted(entry), {}, {}
        for s, (a, b) in g.seg.items():
            for _, st in H.inits(g.rd, g.tab[a:b + 1]):
                for x in st:
                    dest[x] = s
        for r in rows:
            if r["d"]:
                for i in range(4 * (3 + (4 if "matrixaxes" in r["headers"] else 0) + (3 if "objectaxes" in r["headers"] else 0))):
                    vec[r["d"] + 4 * i] = r["row"]
        zero = [r["row"] for r in rows if "worldaxes" in r["headers"].split()]
        runs, vecs = [(r["a"], r["row"]) for r in rows], sorted((r["d"], r["row"]) for r in rows if r["d"])

        def loc(t, a):
            i = bisect.bisect_right(t, (a, 1 << 30)) - 1
            return t[i][1] if i >= 0 else None
        users, what, self.values = collections.defaultdict(set), {}, collections.defaultdict(set)
        for site, ty, t in self.rel:
            if ty == "REL32" and 0x257580 <= site < 0x2CC200 and t < GAME_END and self.own(t) == t:
                k = (t, "C")
                users[k].add(t)
                what[k] = segrow.get(entry[entries[bisect.bisect_right(entries, site) - 1]])
            f = self.own(site) if ty == "DIR32" else None
            if f is None:
                continue
            k = None
            if H.LO <= t < H.HI:
                k = "T" if not self.scalar(f, site) else None
                w = loc(runs, t)
            elif t in vec:
                k, w = "V", vec[t]
            elif t in dest:
                k, w = "B", segrow.get(dest[t])
            elif H.VEC_LO <= t < H.VEC_HI:
                k, w = "W", loc(vecs, t)
            elif 0x4A1FC0 <= t < 0x4A4390:
                i = (t - 0x4A1FC0) // 16
                k, w = "Z", zero[i] if i < len(zero) else None
            if k and w is not None:
                users[(t, k)].add(f)
                what[(t, k)] = w
            if 0x36B7C0 <= t < 0x3B2390 and not t & 3:
                w = self.dw(t)
                if w and 1e-6 < abs(H.fl(w)) < 1e7:
                    self.values[f].add(w)
        E = np.zeros((len(self.F), len(rows)))
        self.why = collections.defaultdict(list)
        for (t, k), us in users.items():
            if what[(t, k)] is None or k == "W" and len(us) > 3:
                continue
            d = ix[max(us)] - ix[min(us)]
            w = WEIGHT[k] * (1 if d <= 60 else .25 if d <= 250 else .02) / len(us) ** .7
            if w >= .05:
                for f in us:
                    E[ix[f], what[(t, k)]] += w
                    self.why[f].append((what[(t, k)], k, t, w))
        np.minimum(E, 12, out=E)
        # a value among the row's own constants
        words, own = struct.unpack("<%dI" % ((H.HI - H.LO) // 4), g.rd(H.LO, H.HI - H.LO)), collections.defaultdict(list)
        for r in rows:
            w = words[(r["a"] - H.LO) // 4:(r["b"] - H.LO) // 4]
            o = H.parse([H.tok(u) for u in w])[2]
            if len(o) < 200:
                for u in {u for u in w if H.tok(u) in o}:
                    own[u].append(r["row"])
        df = collections.Counter(w for s in self.values.values() for w in s)
        V = np.zeros_like(E)
        for f, s in self.values.items():
            for w in s:
                x = min(1.5, 3 / math.sqrt(df[w] * len(own[w]))) if w in own else 0
                if x >= .12:
                    V[ix[f], own[w]] += x
        self.E = E + np.minimum(V, 5)

    def cuts(self):
        F, ix, info = self.F, self.ix, self.info
        n = len(F)
        aff = np.zeros(n + 1)

        def pair(a, b, w):
            i, j = sorted((ix[a], ix[b]))
            if i != j and j - i <= 80:
                aff[i + 1:j + 1] += w * .95 ** (j - i - 1)
        callers, data, slots = collections.defaultdict(set), collections.defaultdict(set), collections.defaultdict(list)
        for site, ty, t in self.rel:
            if ty == "DIR32" and 0x36B7C0 <= site < 0x3B2390 and t in ix:
                slots[t].append(site)
            f = self.own(site)
            if f is None:
                continue
            if t in ix and t != f:
                callers[t].add(f)
            elif ty == "DIR32" and (t >= 0x3AA000 and not H.VEC_LO <= t < H.VEC_HI or 0x36B7C0 <= t < 0x3B2390 and not H.LO <= t < H.HI):
                data[t].add(f)
        for t, c in callers.items():
            for f in c:
                pair(t, f, 1.2 if len(c) <= 2 else .8 if len(c) <= 4 else 2 / len(c))
        for t, us in data.items():
            if 2 <= len(us) <= 8:
                us = sorted(us)
                for a, b in zip(us, us[1:]):
                    pair(a, b, 1.5 * (1 if t >= 0x3AA000 else .4) / (len(us) - 1))
        for lo, hi in STREAMS:
            st = sorted((t, min(u), max(u)) for t, u in data.items() if lo <= t < hi and len(u) <= 3 and ix[max(u)] - ix[min(u)] <= 25
                        and not (t < 0x3B2390 and 0x11000 <= self.dw(t) < 0x1D0000))
            for i, (_, a, b) in enumerate(st):
                for _, a2, b2 in st[i + 1:i + 12]:
                    if b2 < a and ix[b] - ix[a2] <= 40:
                        pair(b2, a, .35)
        cl = lambda x: x["n"].split("::")[0] if "::" in x["n"] else None
        for i in range(1, n):
            a, b = info[F[i - 1]], info[F[i]]
            aff[i] += 1.2 if cl(a) and cl(a) == cl(b) else 0
            aff[i] += .3 if a["p"] == b["p"] else -1.2          # our present files: a weak hint
            aff[i] += 0 if not a["ps2"] or not b["ps2"] else 2 if a["ps2"] == b["ps2"] else -1.5
            aff[i] += 2 if a["inl"] else -1 if b["inl"] else 0
        one = sorted((s[0], t) for t, s in slots.items() if len(s) == 1)
        for (a, f), (b, h) in zip(one, one[1:]):
            if b - a <= 8:
                pair(f, h, 1)
        # classes
        with open(os.path.join(ROOT, "config", "vtables.csv")) as f:
            vt = sorted(int(q["vtable_va"], 16) for q in csv.DictReader(f))
        size = {f: self.st[min(bisect.bisect_right(self.st, f), len(self.st) - 1)] - f for f in F}
        lab = {}
        for t, s in slots.items():
            v = {vt[bisect.bisect_right(vt, a) - 1] for a in s if a >= vt[0]}
            if len(v) == 1:
                lab[t] = v.pop()
        named = collections.defaultdict(collections.Counter)
        for f in F:
            m = re.match(r"C_vt_00([0-9A-F]{6})", info[f]["n"])
            if m:
                lab[f] = int(m.group(1), 16)
            elif f in lab and cl(info[f]):
                named[cl(info[f])][lab[f]] += 1
        for f in F:
            c = cl(info[f])
            if f not in lab and c and len(c) > 3:
                lab[f] = named[c].most_common(1)[0][0] if c in named else c
            if size[f] <= SMALL:
                lab.pop(f, None)
        aff *= .6
        for ty in (int, str):
            fs = [f for f in F if isinstance(lab.get(f), ty)]
            for a, b in zip(fs, fs[1:]):
                i, j = ix[a], ix[b]
                if lab[a] == lab[b]:
                    if j - i < 25:
                        aff[i + 1:j + 1] += 2.5 if ty is int else 1.2
                elif ty is int and not info[a]["inl"]:
                    aff[i + 1 + int(np.argmin(aff[i + 1:j + 1] + 1e-6 * np.arange(j - i)))] -= 5
                elif ty is str and j == i + 1:
                    aff[j] -= 1
        self.aff, self.lab, self.size = aff, lab, size
        self.cost = np.array([math.copysign(math.log1p(abs(a)) * 1.6, a) for a in aff]) + .3

    def solve(self):
        self.rule = {}
        E, NR, n = self.E.copy(), len(self.rows), len(self.F)
        with open(os.path.join(CFG, "row_rules.csv"), encoding="utf-8") as f:
            for q in csv.DictReader(f):
                a, b, lo, hi = int(q["first_va"], 16), int(q["last_va"], 16), int(q["row_lo"]), int(q["row_hi"])
                fs = self.F[bisect.bisect_left(self.F, a):bisect.bisect_right(self.F, b)]
                if q["why"].startswith("one class per row"):       # the k-th vtable class of the range lies in row lo + k
                    cs = []
                    for f_ in fs:
                        c = self.lab.get(f_)
                        if isinstance(c, int) and c not in cs:
                            cs.append(c)
                        if isinstance(c, int):
                            r = lo + cs.index(c)
                            E[self.ix[f_], :r] -= 60
                            E[self.ix[f_], r + 1:] -= 60
                            self.rule[f_] = q["why"]
                    if len(cs) != hi - lo + 1:
                        sys.exit("row_rules.csv: %d classes for %d rows in %s-%s: %s" % (len(cs), hi - lo + 1, q["first_va"], q["last_va"], " ".join("%X" % c for c in cs)))
                for f_ in fs:
                    E[self.ix[f_], :lo] -= 60
                    E[self.ix[f_], hi + 1:] -= 60
                    self.rule[f_] = q["why"]
        r_ = np.arange(NR)

        def before(v, i, acc):         # weights of a new row at function i
            pre = np.full(NR, -1e9)
            pre[1:] = acc(v + SKIP * r_)[:-1] - SKIP * (r_[1:] - 1) - self.cost[i]
            return pre
        dp, back = E[0] - SKIP * r_, np.zeros((n, NR), int)
        for i in range(1, n):
            c = dp + SKIP * r_
            am = np.zeros(NR, int)
            for r in range(1, NR):
                am[r] = r if c[r] > c[am[r - 1]] else am[r - 1]
            pre = before(dp, i, np.maximum.accumulate)
            back[i] = np.where(dp >= pre, r_, np.concatenate(([0], am[:-1])))
            dp = np.maximum(dp, pre) + E[i]
        r = int(np.argmax(dp - SKIP * (NR - 1 - r_)))
        self.out = [0] * n
        for i in range(n - 1, -1, -1):
            self.out[i] = r
            r = int(back[i][r])
        A, B = np.zeros((n, NR)), np.zeros((n, NR))
        A[0] = E[0] - SKIP * r_
        for i in range(1, n):
            A[i] = np.logaddexp(A[i - 1], before(A[i - 1], i, np.logaddexp.accumulate)) + E[i]
        B[n - 1] = -SKIP * (NR - 1 - r_)
        for i in range(n - 2, -1, -1):
            x = B[i + 1] + E[i + 1]
            m, nx = np.logaddexp.accumulate((x - SKIP * r_)[::-1])[::-1], np.full(NR, -1e9)
            nx[:-1] = m[1:] + SKIP * (r_[:-1] + 1) - self.cost[i + 1]
            B[i] = np.logaddexp(x, nx)
        z = np.logaddexp.reduce(A[n - 1] + B[n - 1])
        self.P = np.exp(A + B - z)
        self.pcut = [1.0] + [float(1 - np.exp(np.logaddexp.reduce(A[i - 1] + E[i] + B[i]) - z)) for i in range(1, n)]
        self.byrow = collections.defaultdict(list)
        for f, r in zip(self.F, self.out):
            self.byrow[r].append(f)


def level(p):
    return "high" if p >= .9 else "medium" if p >= .6 else "low"


def show(m, lo, hi):
    for r in m.rows[lo:hi + 1]:
        L, s = m.byrow[r["row"]], []
        for f in L:
            z, n = m.lab.get(f), m.info[f]["n"]
            c = ("%X" % z if isinstance(z, int) else n.split("::")[0]) if z else n
            if s and s[-1][0] == c:
                s[-1][1] += 1
            else:
                s.append([c, 1, f])
        ev = collections.Counter(k for f in L for q, k, _, w in m.why[f] if q == r["row"] and w > .7)
        bad = sorted({q for f in L for q, k, _, w in m.why[f] if q != r["row"] and w >= 2.4})
        print("%3d s%-3s own %s/%s [%s] %s%s | %s" % (r["row"], r["seg"], r["own_consts"], r["own_inits"], " ".join("%s%d" % k for k in ev.items()),
              "%X P%.1f" % (L[0], m.pcut[m.ix[L[0]]]) if L else "-", " against: %s" % bad if bad else "",
              " ".join("%X:%s%s" % (f, c, "*%d" % n if n > 1 else "") for c, n, f in s)[:300]))


def main(argv):
    m = Model()
    if "--rows" in argv:
        i = argv.index("--rows")
        show(m, int(argv[i + 1]), int(argv[i + 2]))
        return
    if "--funcs" in argv:
        i = argv.index("--funcs")
        for f in m.F:
            if int(argv[i + 1], 16) <= f <= int(argv[i + 2], 16):
                k, z = m.ix[f], m.lab.get(f)
                print("0x%06X [%s] cut %.1f P %.2f row %d P %.2f %s %s | %s" % (f, "%X" % z if isinstance(z, int) else z or "", m.aff[k], m.pcut[k], m.out[k], m.P[k, m.out[k]],
                      m.info[f]["p"][4:-4], m.info[f]["n"], " ".join("%s%d=%.1f" % (k_, r, w) for r, k_, _, w in m.why[f] if w > .7)[:80]))
        return
    n = len(m.F)
    nc = [i for i in range(1, n) if m.out[i] != m.out[i - 1]]
    print("functions %d, rows with functions %d of %d | starts high %d, medium %d, low %d | function in its row P >= .9: %d, >= .6: %d" % (
        n, len(m.byrow), len(m.rows), *[sum(level(m.pcut[i]) == q for i in nc) for q in ("high", "medium", "low")],
        sum(m.P[i, m.out[i]] >= .9 for i in range(n)), sum(m.P[i, m.out[i]] >= .6 for i in range(n))))
    if "--write" in argv:
        import filerows_plan
        filerows_plan.write(m)


if __name__ == "__main__":
    main(sys.argv[1:])
