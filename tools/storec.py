"""storec.py (i3x, promoted in i3n): constants a NONMATCHING function STORES to memory or pushes, game vs our last
harness build, compared per field and as multisets of VALUES regardless of alignment.

constset.py compares the constants a function reads, so a wrong constant hides when the right value occurs elsewhere
in the function and is loaded once (0xEDDC0 stored a width of 110 where the game stores 500). Here every store of a
known value counts: the constant is followed through registers (movss / movaps / xorps / mov, `mov reg, imm`,
`xor reg, reg`, `or reg, -1`) over the function's control flow; where two paths bring different values the register is
unknown, and so are values reloaded from stack slots.

Row classes, strongest first:
    FIELD   the same displacement [reg+disp] gets different constants, and every store to that displacement is known
            on both sides: a wrong value, or two objects that share the displacement
    COUNT   both sides store the same values there, the same number of stores in all, but each value a different number
            of times ({500, 110} against {110, 110}): often stores merged on one side
    FIELD?  as FIELD, but one side also stores unknown values at that displacement
    VALUE   (--loose) float constants stored or pushed anywhere, as multisets: a value only one side stores, or one
            the game stores more often AND one ours stores more often. Mostly values that are unknown on the other side
            (the `unknown` column counts them); --sites prints where each one is stored.
Integers are compared by field only; code and data addresses are left out (fieldcheck.py --codeargs / --abs). Every row is a lead: check it with tools/xbedis.py.

Read-only: uses the last progress.py builds (build/harness/src__<tu>/case.dll + case.map) and build/progress.json;
never compiles; ~20 s tree-wide.

usage:
    python tools/storec.py                      # every NONMATCHING function with a harness build
    python tools/storec.py 0xEDDC0 0xACB90      # only these function VAs
    python tools/storec.py --tu net/ --loose
    python tools/storec.py --matches            # MATCH functions too (expect no rows)
Writes build/reports/storec.tsv (va, tu, class, field, game, ours, unknown) and prints the same rows
(tests: tools/test_storec.py).
"""
import argparse
import json
import os
import re
import struct
import sys
from collections import Counter, defaultdict

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repo_paths  # noqa: E402

ROOT = repo_paths.ROOT
RDATA = (0x2CC200, 0x3B2360)          # .rdata and the library sections in front of it: LTCG also took a pool value
#                                       from the D3D section (64.0f at 0x35BF1C, read by 0xB1660, 0x837F0, 0xC5B20)
ABS = re.compile(r"\[(0x[0-9a-f]+)\]$")
IMM = re.compile(r"^-?(0x[0-9a-f]+|\d+)$")
MEM = re.compile(r"^(byte|word|dword|qword|xmmword) ptr (?:[a-z]s:)?\[(.+)\]$")
SLOT = re.compile(r"^(esp|ebp)(?: ([+-]) (0x[0-9a-f]+|\d+))?$")
G32 = ("eax", "ecx", "edx", "ebx", "esi", "edi", "ebp")
PART = {p: r for r, ps in (("eax", "ax al ah"), ("ecx", "cx cl ch"), ("edx", "dx dl dh"), ("ebx", "bx bl bh"),
                           ("esi", "si"), ("edi", "di"), ("ebp", "bp")) for p in ps.split()}
NOWRITE = {"cmp", "test", "comiss", "ucomiss", "push", "nop"}


def isfloat(v):
    """An int bit pattern that is a plain float (2^-12 .. 2^20 with few mantissa bits, or a rounded decimal)."""
    e = v >> 23 & 0xFF
    return v == 0x80000000 or (v < 0x100000000 and 0x73 <= e <= 0x93)


def show(v):
    """Readable value of a 32-bit pattern."""
    if v == 0:
        return "0"
    if isfloat(v):
        return "%.6gf" % struct.unpack("<f", struct.pack("<I", v))[0]
    return str(v - (1 << 32)) if v > 0xFFFF0000 else str(v) if v < 0x10000 else hex(v)


def field_of(mem, frame=True):
    """Displacement key of a memory operand's inside, None for stack slots; absolute addresses give 'abs'."""
    if "esp" in mem or frame and mem.startswith("ebp"):
        return None
    if re.match(r"^0x[0-9a-f]+$", mem):
        return "abs"
    m = re.search(r"([+-]) (0x[0-9a-f]+|\d+)$", mem)
    d = int(m[2], 0) if m else 0
    if d >= 0x10000:                  # [reg + table]
        return "abs"
    return ("-" if m and m[1] == "-" else "+") + "%#x" % d


def _ops(ins):
    return [s.strip() for s in ins.op_str.split(",")] if ins.op_str else []


def _step(st, ins, readv, emit=None, pops=None):
    """Applies one instruction to the state: register or stack slot -> 32-bit pattern (absent = unknown), 'sp' = esp
    relative to the entry, 'frame' = ebp is the frame pointer. emit(kind, field, value); pops(call) = the bytes the
    callee removes from the stack, None if unknown."""
    m, o = ins.mnemonic, _ops(ins)

    def slot(mem):
        q = SLOT.match(mem)
        if not q:
            return None
        n = int(q[3], 0) * (-1 if q[2] == "-" else 1) if q[3] else 0
        if q[1] == "ebp":
            return ("b", n) if st.get("frame") else None
        return ("s", st["sp"] + n) if "sp" in st else None

    def val(s):
        if IMM.match(s):
            return int(s, 0) & 0xFFFFFFFF
        q = MEM.match(s)
        if q:
            a = ABS.search(s)
            if a and q[1] == "dword":
                return readv(int(a[1], 16))
            return st.get(slot(q[2])) if q[1] == "dword" else None
        return st.get(s)

    def move(n):
        if "sp" in st:
            st["sp"] += n
    if m == "call":
        for r in ("eax", "ecx", "edx"):
            st.pop(r, None)
        for k in [k for k in st if k[0] == "taken"]:          # the callee can write through the pointer
            for n in range(0, 16, 4):
                st.pop((k[1][0], k[1][1] + n), None)
            st.pop(k)
        n = pops(ins) if pops else 0
        if n is None:                 # unknown callee: esp may have moved, so every esp slot is forgotten
            for k in [k for k in st if k[0] == "s"]:
                st.pop(k)
        else:
            move(n)
        return
    if m == "push" and o:
        v = val(o[0])
        move(-4)
        if "sp" in st:
            st.pop(("s", st["sp"]), None)
            if v is not None:
                st["s", st["sp"]] = v
        if emit:
            emit("push", None, v)
        return
    if m in NOWRITE or m.startswith("j") or not o:
        return
    if m == "pop":
        move(4)
    elif o[0] == "esp":
        if m in ("sub", "add") and IMM.match(o[1]):
            move(int(o[1], 0) * (1 if m == "add" else -1))
        return
    elif m == "mov" and o == ["ebp", "esp"]:
        st["frame"] = 1
        return
    elif m == "lea":
        k = slot(o[1].strip("[]"))
        if k:
            st["taken", k] = 1
    q = MEM.match(o[0])
    if q:
        k, s, v = slot(q[2]), o[1] if len(o) > 1 else "", None
        if m in ("mov", "movss") and q[1] not in ("qword", "xmmword"):
            v = val(PART.get(s, s) if not s.endswith("h") or s in G32 else s)
            if v is not None and q[1] != "dword":
                v &= 0xFF if q[1] == "byte" else 0xFFFF
        if k:
            for n in range(0, 16 if q[1] == "xmmword" else 8 if q[1] == "qword" else 4, 4):
                st.pop((k[0], k[1] + n), None)
            if v is not None and q[1] == "dword":
                st[k] = v
        if emit:
            heap = field_of(q[2], st.get("frame"))
            if m in ("mov", "movss") and q[1] not in ("qword", "xmmword"):
                emit("store" if heap else "stack", heap, v)
            elif heap:
                emit("store", heap, None)
        return
    d = PART.get(o[0], o[0])
    v = None
    if m in ("mov", "movss", "movaps") and len(o) == 2 and o[0] == d:
        v = val(o[1])
    elif m in ("xor", "xorps", "sub", "pxor") and len(o) == 2 and o[0] == o[1]:
        v = 0
    elif m == "or" and len(o) == 2 and o[1] in ("0xffffffff", "-1"):
        v = 0xFFFFFFFF
    elif m == "xchg" and len(o) == 2:
        st.pop(o[1], None)
    st.pop(d, None)
    if m == "cdq":
        st.pop("edx", None)
    if v is not None:
        st[d] = v


def flow(insns, readv, sites=None, pops=None):
    """[(kind, field, value or None)] of every store / push, constants followed over the control flow; sites (a list)
    gets each event's instruction."""
    if not insns:
        return []
    at = {i.address: k for k, i in enumerate(insns)}
    heads, succ = {0}, {}
    for k, i in enumerate(insns):
        if i.mnemonic.startswith("j") or i.mnemonic.startswith("ret"):
            heads.add(k + 1)
            if IMM.match(i.op_str) and int(i.op_str, 0) in at:
                heads.add(at[int(i.op_str, 0)])
    hs = sorted(h for h in heads if h < len(insns))
    end = {h: (hs[n + 1] if n + 1 < len(hs) else len(insns)) for n, h in enumerate(hs)}
    seen, indirect = {0}, []
    for h in hs:
        last, out = insns[end[h] - 1], []
        if last.mnemonic.startswith("j"):
            if IMM.match(last.op_str):
                out += [at[int(last.op_str, 0)]] if int(last.op_str, 0) in at else []
            else:
                indirect.append(h)
        if not last.mnemonic.startswith("ret") and last.mnemonic != "jmp" and end[h] < len(insns):
            out.append(end[h])
        succ[h] = out
        seen.update(out)
    for h in indirect:                # a switch: every block without another way in
        succ[h] = [x for x in hs if x not in seen]
    state, work = {0: {"sp": 0}}, [0]
    while work:
        h = work.pop()
        st = dict(state[h])
        for i in insns[h:end[h]]:
            _step(st, i, readv, None, pops)
        for t in succ[h]:
            new = dict(st) if t not in state else {r: v for r, v in state[t].items() if st.get(r) == v}
            if t not in state or new != state[t]:
                state[t] = new
                work.append(t)
    out = []
    for h in hs:
        st = dict(state.get(h, {}))
        for i in insns[h:end[h]]:
            _step(st, i, readv, lambda *e: out.append(e), pops)
            if sites is not None:
                sites += [i] * (len(out) - len(sites))
    return out


def popper(body, cache):
    """pops() for _step: the `ret N` of a direct callee whose instructions body(address) returns."""
    def pops(ins):
        if not IMM.match(ins.op_str):
            return None
        t = int(ins.op_str, 0)
        if t not in cache:
            try:
                r = [i for i in body(t) if i.mnemonic.startswith("ret")]
            except Exception:  # noqa: BLE001: a target outside the text section
                r = []
            cache[t] = (int(r[0].op_str, 0) if r[0].op_str else 0) if r else None
        return cache[t]
    return pops


def compare(g, n, loose=False):
    """Rows (class, field, game, ours, unknown) of two flow() lists."""
    def fields(ev):
        d = defaultdict(Counter)
        for k, f, v in ev:
            if k == "store" and f not in (None, "abs"):
                d[f][v] += 1
        return d
    rows, fg, fn = [], fields(g), fields(n)
    for f in sorted(set(fg) & set(fn), key=lambda s: int(s, 0)):
        unk = (fg[f].pop(None, 0), fn[f].pop(None, 0))
        a, b = fg[f] - fn[f], fn[f] - fg[f]
        # code and data addresses: fieldcheck.py --codeargs / --abs compare those by name
        pa, pb = ([v for v in c if lo <= v < hi] for c, lo, hi in ((a, 0x11000, 0x7B0000), (b, 1 << 28, 0x10800000)))
        if pa and pb:
            for v in pa:
                del a[v]
            for v in pb:
                del b[v]
        if not a or not b:
            continue
        if set(a) - set(fn[f]) and set(b) - set(fg[f]):
            rows.append(("FIELD?" if any(unk) else "FIELD", f, sorted(a), sorted(b), unk))
        elif not any(unk) and sum(fg[f].values()) == sum(fn[f].values()):
            rows.append(("COUNT", f, sorted(a.elements()), sorted(b.elements()), unk))
    if loose:
        for where in ("heap", "stack"):
            eg, en = ([v for k, _, v in ev if (k == "stack") == (where == "stack")] for ev in (g, n))
            cg, cn = (Counter(v for v in ev if v is not None and v and isfloat(v)) for ev in (eg, en))
            if set(cg) ^ set(cn) or where == "heap" and cg - cn and cn - cg:
                rows.append(("VALUE", where, sorted((cg - cn).elements()), sorted((cn - cg).elements()),
                             (eg.count(None), en.count(None))))
    return rows


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("vas", nargs="*", help="only these function VAs")
    ap.add_argument("--tu", action="append", default=[], help="only TUs whose path contains this (repeatable)")
    ap.add_argument("--loose", action="store_true", help="also the VALUE rows (noisy)")
    ap.add_argument("--sites", action="store_true", help="print the instructions behind each row's values")
    ap.add_argument("--matches",action="store_true", help="also check MATCH functions")
    ap.add_argument("--out", default=os.path.join(ROOT, "build", "reports", "storec.tsv"))
    a = ap.parse_args()
    import datacheck as dc
    import harness
    from xbe import Xbe
    want = {int(v, 16) for v in a.vas}
    tus = json.load(open(os.path.join(ROOT, "build", "progress.json"), encoding="utf-8"))["files"]
    orig = Xbe(repo_paths.orig("default.xbe"))
    starts = harness.original_function_starts()

    def oread(addr):
        try:
            return struct.unpack("<I", orig.read_va(addr, 4))[0] if RDATA[0] <= addr < RDATA[1] else None
        except (ValueError, struct.error):
            return None
    def gbody(x):
        e = next((f for f in starts if f > x), None)
        return harness.func_insns(harness.orig_code(orig, x, e), x, e)
    rows, done, gpop = [], 0, {}
    for rel, entry in sorted(tus.items()):
        rel = rel.replace("\\", "/")
        if a.tu and not any(s.replace("\\", "/") in rel for s in a.tu):
            continue
        bad = {int(k, 16) for k, v in entry["results"].items() if v == "differs" or a.matches and v == "MATCH"}
        bad = bad & want if want else bad
        d = os.path.join(ROOT, "build", "harness", "src__" + os.path.splitext(rel)[0].replace("/", "__"))
        dll, mapf = os.path.join(d, "case.dll"), os.path.join(d, "case.map")
        if not bad or not (os.path.exists(dll) and os.path.exists(mapf)):
            continue
        try:   # a build may be in progress in another process: skip a half-written DLL or map
            img = dc.Image(dll, mapf)
            _, targets = dc.tu_targets(rel)
            syms = harness.map_symbols(mapf)
            _, tva, text = harness.pe_text(dll)
        except Exception as e:  # noqa: BLE001
            print("skip %s: %s" % (rel, e), file=sys.stderr)
            continue
        new_starts, npop = sorted(set(syms.values())), {}

        def nread(addr):
            b = img.read(addr, 4) if img.readonly(addr) else None
            return struct.unpack("<I", b)[0] if b and len(b) == 4 else None
        for va_s, name in targets:
            va = int(va_s, 16)
            cand = [name] if name in syms else [s for s in syms if name in s]
            if va not in bad or len(cand) != 1:
                continue
            sva, o_end = syms[cand[0]], next((f for f in starts if f > va), None)
            sg, sn = [], []

            def nbody(x):
                return harness.func_insns(text[x - tva:], x, next((v for v in new_starts if v > x), None))
            g = flow(gbody(va), oread, sg, popper(gbody, gpop))
            n = flow(nbody(sva), nread, sn, popper(nbody, npop))
            done += 1
            for r in compare(g, n, a.loose):
                rows.append((va, rel) + r)
                if a.sites:
                    print("0x%X %s %s" % (va, r[0], r[1]))
                    for who, ev, ins in (("game", g, sg), ("ours", n, sn)):
                        for (_, fld, v), i in zip(ev, ins):
                            if v in r[2] + r[3] and r[1] in ("*", fld):
                                print("    %s %-6s %#x  %s %s" % (who, show(v), i.address, i.mnemonic, i.op_str))
    rows.sort(key=lambda r: (("FIELD", "COUNT", "FIELD?", "VALUE").index(r[2]), r[0]))
    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    with open(a.out, "w", encoding="utf-8") as f:
        f.write("va\ttu\tclass\tfield\tgame\tours\tunknown\n")
        for va, rel, c, fld, x, y, unk in rows:
            line = "0x%X\t%s\t%s\t%s\t%s\t%s\t%d/%d" % (va, rel, c, fld, " ".join(map(show, x)),
                                                        " ".join(map(show, y)), *unk)
            f.write(line + "\n")
            print(line)
    print("%d rows in %d functions checked -> %s" % (len(rows), done, os.path.relpath(a.out, ROOT)), file=sys.stderr)


if __name__ == "__main__":
    main()
