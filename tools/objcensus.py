"""Objects our source has split: globals whose game address lies inside the extent of another object we define (p3x, moved here by p8x).

A harness match masks data addresses, so two globals for one game object never show there; in a real link the writer through the
container's pointer and the reader of the part's own name then use two different places.

usage: python tools/objcensus.py LINKDIR [--query 0x<va> ..] [--out F]      no compile, ~2 min
  LINKDIR   a finished ltcgfull or relink directory: its map names the objects a whole-program link really has
  --query   print the game's widest extents that cover these addresses

-> build/reports/objcensus.tsv (one row per container and part, with the evidence) + a list per container on stdout. The parts are
sorted by what the game does with their own address (build/map/datarefs.csv): `read` = only read, so every write goes through the
container and our readers see nothing but the start value (repair these first); `write`, `mixed`, `none` = no direct reference.
A row is a lead: a header group of constants, a table stepped past its end or a register the analysis lost gives false ones.
Repair: a class with typed members in the header that owns it, then tools/partmember.py (ltcg-matching.md "p8x").
Tests: tools/test_objcensus.py.

Extents:
  SIZE   our own definition of the container is bigger than the distance (sizeof caches, clipped by the map gap)
  COPY   the game clears / copies [base, base+n) with rep stos / rep movs / memcpy / memset with a constant n
  FIELD  the game takes the container's address into a register and one function (or a callee that gets the pointer)
         reads or writes [ptr + d] up to the inner object
"""
import argparse
import bisect
import collections
import csv
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
os.chdir(ROOT)
from capstone import x86  # noqa: E402
import convprobe as cp  # noqa: E402
import datacheck  # noqa: E402
import dllcmp  # noqa: E402
import harness  # noqa: E402
import repo_paths  # noqa: E402

LO, HI = 0x39A000, 0x764000
IMM, MEM, REG = x86.X86_OP_IMM, x86.X86_OP_MEM, x86.X86_OP_REG
FULL = {}
for f, *subs in (("eax", "ax", "al", "ah"), ("ebx", "bx", "bl", "bh"), ("ecx", "cx", "cl", "ch"), ("edx", "dx", "dl", "dh"),
                 ("esi", "si"), ("edi", "di"), ("ebp", "bp"), ("esp", "sp")):
    for s in (f, *subs):
        FULL[s] = f
MEMSET, MEMCPY = set(), {0x2442A0}


def names(link):
    exp = datacheck.expected_addresses()
    dll, mapf = dllcmp.locate(link)
    img, syms = cp.dll_image(dll, mapf)
    where = {}
    for l in open(mapf, errors="replace"):
        m = re.match(r"\s*[0-9a-f]{4}:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{8})\s+(?:f\s+)?(?:i\s+)?(\S+)", l)
        if m:
            where[m.group(1)] = m.group(3)
    order = sorted(set(syms.values()))
    out = {}
    for s, q in syms.items():
        n = datacheck.ident(s)
        if n and n not in exp:
            m = re.search(r"(?:_|k|g)([0-9A-F]{6})(?:_|$)", n)
            if m:
                exp[n] = int(m.group(1), 16)
        if n in exp and LO <= exp[n] < HI:
            i = bisect.bisect_right(order, q)
            gap = order[i] - q if i < len(order) else 0
            out[n] = (exp[n], gap, where.get(s, "?"))
    return out


def statics():
    """file-scope statics with an address comment (the map does not list them)"""
    out = {}
    for d, _s, fs in os.walk("src"):
        for f in fs:
            if f.endswith(".cpp") and not f.startswith("_variant"):
                p = os.path.join(d, f).replace(os.sep, "/")
                for l in open(p, encoding="utf-8", errors="replace"):
                    m = re.match(r"static\s+(?!const\b|__forceinline|inline)([^;(){}]*?)\b([A-Za-z_]\w*)((?:\[[^\]]*\])*)\s*(?:=[^;]*)?;\s*//.*?\b0x0*([0-9A-Fa-f]{6})\b", l)
                    if m and LO <= int(m.group(4), 16) < HI:
                        out["%s@%s" % (m.group(2), p[4:])] = int(m.group(4), 16)
    return out


class Sum:
    """what a function does with pointers: {arg: {disp end: (address, copy?, moving?)}}, plus absolute extents"""
    __slots__ = ("arg", "abs", "calls", "pops")

    def __init__(self):
        self.arg, self.abs, self.calls, self.pops = collections.defaultdict(list), [], [], 0


def analyse(img, va):
    ins = img.func(va) or []
    s = Sum()
    if not ins:
        return s
    writes = collections.Counter()
    targets = set()
    for i in ins:
        if i.mnemonic.startswith("j") and i.operands and i.operands[0].type == IMM:
            targets.add(i.operands[0].imm)
        for r in i.regs_access()[1]:
            r = FULL.get(i.reg_name(r))
            if r:
                writes[r] += 1
    reg = {r: ("a", r, 0) for r in ("eax", "ebx", "ecx", "edx", "esi", "edi")}
    reg["esp"] = ("sp", 0, 0)
    stack = {}
    moving = set()          # registers a loop steps through memory
    for i in ins:
        if i.mnemonic in ("add", "sub", "inc", "dec") and i.operands[0].type == REG:
            moving.add(FULL.get(i.reg_name(i.operands[0].reg)))
        if i.mnemonic == "lea" and i.operands[1].mem.base == i.operands[0].reg:
            moving.add(FULL.get(i.reg_name(i.operands[0].reg)))

    def use(v, r, d, size, addr, copy=False):
        if v and v[0] == "i":
            s.abs.append((v[1], v[1] + d + size, addr, copy, r in moving))
        elif v and v[0] == "a":
            s.arg[v[1]].append((v[2] + d + size, addr, copy, r in moving))

    def adv(v, n):
        return ("i", v[1] + n, 0) if v[0] == "i" else ("a", v[1], v[2] + n) if v[0] == "a" else None

    def sp():
        v = reg.get("esp")
        return v[1] if v and v[0] == "sp" else None

    def slot(m, i):
        b = FULL.get(i.reg_name(m.base)) if m.base else None
        v = reg.get(b) if b else None
        if v and v[0] == "sp" and not m.index:
            return v[1] + m.disp
        return None

    for i in ins:
        if i.address in targets:
            for r in list(reg):
                if r != "esp" and not (reg[r] and (writes[r] <= 1 or reg[r][0] == "a" and writes[r] == 0)):
                    reg[r] = None
        mn = i.mnemonic
        ops = i.operands
        if mn.startswith("rep"):
            c = reg.get("ecx")
            w = 4 if mn.endswith("d") else 2 if mn.endswith("w") else 1
            if c and c[0] == "i":
                for r in (("edi",) if "stos" in mn else ("edi", "esi")):
                    if reg.get(r):
                        use(reg[r], r, 0, c[1] * w, i.address, True)
                        reg[r] = adv(reg[r], c[1] * w)
            else:
                reg["edi"] = reg["esi"] = None
            reg["ecx"] = ("i", 0, 0)
            continue
        if mn in ("stosd", "stosw", "stosb", "movsd", "movsw", "movsb") and (not ops or ops[0].type == MEM and FULL.get(i.reg_name(ops[0].mem.base)) == "edi" and mn != "movsd" or mn == "movsd" and ops and ops[0].type == MEM and ops[1].type == MEM):
            w = {"d": 4, "w": 2, "b": 1}[mn[-1]]
            for r in (("edi",) if mn.startswith("stos") else ("edi", "esi")):
                v = reg.get(r)
                if v:
                    use(v, r, 0, w, i.address, True)
                    reg[r] = adv(v, w)
            continue
        # memory operands
        if mn != "lea":
            for o in ops:
                if o.type == MEM and o.mem.base:
                    b = FULL.get(i.reg_name(o.mem.base))
                    v = reg.get(b)
                    if v and v[0] in "ia" and (v[0] != "i" or LO <= v[1] < HI) and 0 <= o.mem.disp < 0x100000:
                        use(v, b, o.mem.disp, o.size, i.address)
                    elif v and v[0] == "sp" and not o.mem.index:
                        off = v[1] + o.mem.disp
                        # nothing: stack
        if mn == "call":
            t = ops[0].imm if ops[0].type == IMM else None
            p = sp()
            args = {r: reg[r] for r in ("eax", "ebx", "ecx", "edx", "esi", "edi") if reg.get(r) and reg[r][0] in "ia"}
            if p is not None:
                for k in range(8):
                    if p + 4 * k in stack:
                        args[k] = stack[p + 4 * k]
            if t:
                if t in MEMCPY | MEMSET and args.get(2) and args[2][0] == "i":
                    for k in ((0, 1) if t in MEMCPY else (0,)):
                        if args.get(k):
                            use(args[k], None, 0, args[2][1], i.address, True)
                else:
                    s.calls.append((t, args, i.address))
                rb = img.ret_bytes(t) or 0
                if p is not None:
                    reg["esp"] = ("sp", p + rb, 0)
            for r in ("eax", "ecx", "edx"):
                reg[r] = None
            continue
        p = sp()
        if mn == "push":
            v = None
            o = ops[0]
            if o.type == IMM:
                v = ("i", o.imm & 0xFFFFFFFF, 0)
            elif o.type == REG:
                v = reg.get(FULL.get(i.reg_name(o.reg)))
            elif o.type == MEM and (sl := slot(o.mem, i)) is not None:
                v = stack.get(sl) or (("a", sl // 4 - 1, 0) if sl >= 4 and sl % 4 == 0 else None)
            if p is not None:
                reg["esp"] = ("sp", p - 4, 0)
                stack[p - 4] = v
                if v is None:
                    stack.pop(p - 4)
            continue
        if mn == "pop":
            r = FULL.get(i.reg_name(ops[0].reg)) if ops[0].type == REG else None
            if r:
                reg[r] = None
            if p is not None:
                reg["esp"] = ("sp", p + 4, 0)
            continue
        if ops and ops[0].type == REG:
            r = FULL.get(i.reg_name(ops[0].reg))
            if r is None:
                continue
            if mn in ("cmp", "test"):
                continue
            full = ops[0].size == 4
            new = None
            if mn == "mov" and full:
                o = ops[1]
                if o.type == IMM:
                    new = ("i", o.imm & 0xFFFFFFFF, 0)
                elif o.type == REG:
                    new = reg.get(FULL.get(i.reg_name(o.reg)))
                elif o.type == MEM and (sl := slot(o.mem, i)) is not None:
                    new = stack.get(sl) or (("a", sl // 4 - 1, 0) if sl >= 4 and sl % 4 == 0 and sl < 40 else None)
            elif mn == "lea" and full and not ops[1].mem.index and ops[1].mem.base:
                v = reg.get(FULL.get(i.reg_name(ops[1].mem.base)))
                d = ops[1].mem.disp
                if v:
                    new = ("i", v[1] + d, 0) if v[0] == "i" else ("sp", v[1] + d, 0) if v[0] == "sp" else ("a", v[1], v[2] + d)
            elif mn in ("add", "sub") and full and ops[1].type == IMM:
                v, d = reg.get(r), ops[1].imm if mn == "add" else -ops[1].imm
                if v and (v[0] == "sp" or writes[r] <= 2):
                    new = ("i", v[1] + d, 0) if v[0] == "i" else ("sp", v[1] + d, 0) if v[0] == "sp" else ("a", v[1], v[2] + d)
            elif mn == "xor" and ops[1].type == REG and ops[1].reg == ops[0].reg:
                new = ("i", 0, 0)
            reg[r] = new
        elif ops and ops[0].type == MEM and mn == "mov":
            sl = slot(ops[0].mem, i)
            if sl is not None:
                o = ops[1]
                v = ("i", o.imm & 0xFFFFFFFF, 0) if o.type == IMM else reg.get(FULL.get(i.reg_name(o.reg)))
                if v:
                    stack[sl] = v
                else:
                    stack.pop(sl, None)
    return s


def ref_class(kinds):
    """how the game uses an address: from the set of its reference types in datarefs.csv"""
    if not kinds:
        return "none"
    if not kinds & {"WRITE", "READ_WRITE", "DATA", "PARAM", "POINTER"}:
        return "read"
    return "write" if kinds == {"WRITE"} else "mixed"


def extents(img):
    """[(lo, hi, function, access address, copy?, moving?, callee)]: how far the game's code reads or writes from every address it takes (also used by
    tools/objextent.py)"""
    starts = [v for v in sorted(harness.original_function_starts()) if v < 0x2CC200]
    sums = {}
    for v in starts:
        try:
            sums[v] = analyse(img, v)
        except Exception as e:  # noqa: BLE001
            print("fail %#x %r" % (v, e), file=sys.stderr)
    # callee summaries: pointer arguments handed on (4 rounds)
    for _ in range(4):
        for v, s in sums.items():
            for t, args, at in s.calls:
                c = sums.get(t)
                if not c:
                    continue
                for k, a in args.items():
                    if a[0] == "a" and c.arg.get(k):
                        best = max(c.arg[k], key=lambda x: (x[0]))
                        row = (a[2] + best[0], best[1], best[2], best[3])
                        if row not in s.arg[a[1]]:
                            s.arg[a[1]].append(row)
    ext = []                                     # (lo, hi, function, access address, copy, moving, callee)
    for v, s in sums.items():
        for lo, hi, at, cpy, mv in s.abs:
            if LO <= lo < HI:
                ext.append((lo, hi, v, at, cpy, mv, 0))
        for t, args, at in s.calls:
            c = sums.get(t)
            for k, a in args.items() if c else ():
                if a[0] == "i" and LO <= a[1] < HI and c.arg.get(k):
                    for q in (True, False):
                        g = [x for x in c.arg[k] if x[2] == q]
                        if g:
                            b = max(g)
                            ext.append((a[1], a[1] + b[0], v, b[1], b[2], b[3], t))
    return ext


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("link")
    ap.add_argument("--query", nargs="*", default=[])
    ap.add_argument("--out", default=os.path.join(ROOT, "build", "reports", "objcensus.tsv"))
    opt = ap.parse_args()
    refs = collections.defaultdict(set)
    for r in csv.DictReader(open(repo_paths.build_map("datarefs.csv"))):
        refs[int(r["target_va"], 16)].add(r["ref_type"])
    objs = names(opt.link)
    for n, a in statics().items():
        objs.setdefault(n, (a, 0, "static"))
    print(len(objs), "objects", file=sys.stderr)
    ext = extents(cp.xbe_image())
    for q in (int(x, 16) for x in opt.query):                  # the game's best extents that start at / cover an address
        c = sorted((x for x in ext if x[0] <= q < x[1] and x[1] - x[0] < 0x100000), key=lambda x: (x[0], -x[1]))
        seen = set()
        for x in c:
            if x[0] not in seen and len(seen) < 6:
                seen.add(x[0])
                print("%#x in %#x..%#x by %#x -> %#x at %#x%s%s" % (q, x[0], x[1], x[2], x[6], x[3], " copy" if x[4] else "", " stepped" if x[5] else ""))
        if not c:
            print("%#x: no extent through a pointer" % q)
    # our objects
    by = collections.defaultdict(list)
    for n, (a, gap, o) in objs.items():
        by[a].append(n)
    addrs = sorted(by)
    size = datacheck.sizes() or {}
    if not size:
        import json
        for e in json.load(open(repo_paths.build_map("sizeof_cache.json"))).values():
            for n, z in e.get("sizes", {}).items():
                size[n] = max(z, size.get(n, 0))
    rows = {}

    def container(a):
        """the object that holds address a: the last one starting at or before it"""
        i = bisect.bisect_right(addrs, a) - 1
        return addrs[i] if i >= 0 else None

    def put(ca, b, kind, ev, rank):
        key = (ca, b)
        rows.setdefault(key, [])
        rows[key].append((rank, kind, ev))

    for a in addrs:
        for n in by[a]:
            z = size.get(n, 0)
            gap = objs[n][1]
            if gap and z > gap:
                z = gap
            j = bisect.bisect_right(addrs, a)
            while j < len(addrs) and addrs[j] < a + z:
                put(a, addrs[j], "SIZE", "sizeof(%s)=%#x" % (n, z), 0)
                j += 1
    for lo, hi, f, at, cpy, mv, t in ext:
        ca = container(lo)
        if ca is None or hi - lo > 0x100000:
            continue
        j = bisect.bisect_right(addrs, ca)
        while j < len(addrs) and addrs[j] < hi:
            put(ca, addrs[j], "COPY" if cpy else "FIELD", "%#x..%#x by %#x%s at %#x%s%s" % (
                lo, hi, f, " -> %#x" % t if t else "", at, " (stepped)" if mv else "", "" if lo == ca else " (base inside %+#x)" % (lo - ca)),
                1 if cpy else 2 + (2 if mv else 0) + (0 if lo == ca else 1))
            j += 1
    cons = collections.defaultdict(list)
    for (ca, b), ev in rows.items():
        ev.sort()
        cons[ca].append((b, ev))
    out = open(opt.out, "w")
    out.write("container\tcname\tcobj\tinner\toff\tiname\tiobj\trefs\tbest\tn_evidence\tevidence\n")
    for ca in sorted(cons):
        parts = collections.defaultdict(list)
        for b, _ev in sorted(cons[ca]):
            parts[ref_class(refs[b])].append("%#x=%s" % (b, sorted(by[b])[0].split("@")[0]))
        print("%#x %s: %d parts" % (ca, "/".join(sorted(by[ca])[:3]), len(cons[ca])),
              " ".join("%s %d" % (k, len(v)) for k, v in sorted(parts.items())))
        for k in ("read", "none", "mixed", "write"):
            if parts[k]:
                print("    %s: %s" % (k, " ".join(parts[k])))
        for b, ev in sorted(cons[ca]):
            fns = {e[2].split(" by ")[-1].split(" at ")[0] for e in ev}
            out.write("\t".join(["%#x" % ca, "/".join(sorted(by[ca])[:3]), objs[by[ca][0]][2], "%#x" % b, "+%#x" % (b - ca),
                                 "/".join(sorted(by[b])[:3]), objs[by[b][0]][2], ref_class(refs[b]), ev[0][1] + str(ev[0][0]), str(len(fns)),
                                 " | ".join(e[2] for e in ev[:3])]) + "\n")
    print(len(rows), "pairs", len(cons), "containers", file=sys.stderr)


if __name__ == "__main__":
    main()
