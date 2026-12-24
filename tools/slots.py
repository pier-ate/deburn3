"""(m15s) slots.py TU 0xVA [DLLDIR] [--all] [--uses] [--g 0x18,0x1c] [--o 0x30] [--pairs]

Game slot <-> our slot table of one function, use by use. Push depth is followed over the control flow; a call pops what
its callee's `ret N` pops (read from the image), an indirect call what is on top of the depth when no `add esp` follows.
Slots are offsets from esp behind the prologue (`sub esp` + callee-saved pushes).
Default: per game slot the runs `[first..last]kinds -> our slot`; then per our slot the runs back. '*' = not one to one.
--uses prints every use with the instruction that made the stored value; --g / --o restrict to slots."""
import collections, os, re, sys
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import harness, tsweep
from difflib import SequenceMatcher

RET = {}


def retn(get, va, n=0):
    """bytes popped by the function at va (None = unknown)"""
    if va in RET:
        return RET[va]
    RET[va] = None
    r = None
    try:
        for i in get(va):
            if i.mnemonic == "ret":
                r = int(i.op_str, 0) if i.op_str else 0
                break
            if i.mnemonic == "jmp" and re.match(r"0x[0-9a-f]+$", i.op_str) and n < 6:
                t = int(i.op_str, 0)
                if not va <= t < va + 0x3000:
                    r = retn(get, t, n + 1)
                    break
    except Exception:
        r = None
    RET[va] = r
    return r


def slots(ins, get):
    """[(slot or None, kind)] per instruction, relative to esp after the prologue"""
    at = {i.address: k for k, i in enumerate(ins)}
    dep = [None] * len(ins)
    # prologue: up to the last callee-saved push in front of the first other esp use / call / branch
    pro = 0
    d = 0
    seen = False
    for i in ins:
        if i.mnemonic == "sub" and i.op_str.startswith("esp"):
            d += int(i.op_str.split(",")[1], 0); seen = True
        elif i.mnemonic == "push":
            if i.op_str in ("ebx", "esi", "edi", "ebp"):
                d += 4
                if seen or True:
                    pro = d
                continue
            break
        elif i.mnemonic == "call" or i.mnemonic[0] == "j":
            break
        if seen:
            pro = max(pro, d)
    work = [(0, 0)]
    while work:
        k, d = work.pop()
        while k < len(ins) and dep[k] is None:
            i = ins[k]
            dep[k] = d
            m, o = i.mnemonic, i.op_str
            if m == "push":
                d += 4
            elif m == "pop":
                d -= 4
            elif m in ("sub", "add") and o.startswith("esp,"):
                v = int(o.split(",")[1], 0)
                d += v if m == "sub" else -v
            elif m == "call":
                n = retn(get, int(o, 0)) if re.match(r"0x[0-9a-f]+$", o) else None
                if n is None:
                    n = 0
                    p = d - pro
                    if p > 0:
                        for q in ins[k + 1:k + 40]:
                            if q.mnemonic == "add" and q.op_str.startswith("esp,"):
                                p -= int(q.op_str.split(",")[1], 0)
                                break
                            if q.mnemonic in ("call", "ret") or q.mnemonic == "push":
                                break
                        n = max(p, 0)
                d -= n
            elif m == "ret":
                break
            elif m[0] == "j":
                t = re.match(r"0x[0-9a-f]+$", o)
                if t and int(o, 0) in at:
                    work.append((at[int(o, 0)], d))
                if m == "jmp":
                    break
            k += 1
    r = []
    for k, i in enumerate(ins):
        m = re.search(r"\[esp(?: ([-+]) (0x[0-9a-f]+|\d+))?\]", i.op_str)
        mm = re.search(r"\[esp \+ (\w+)(?:\*\d)?(?: \+ (0x[0-9a-f]+|\d+))?\]", i.op_str)
        if not m and mm and not mm[1][0].isdigit():
            r.append((int(mm[2] or "0", 0) - ((dep[k] if dep[k] is not None else pro) - pro), "idx")); continue
        if not m:
            r.append((None, "")); continue
        x = int(m[2], 0) if m[2] else 0
        s = x - ((dep[k] if dep[k] is not None else pro) - pro)
        kind = "&" if i.mnemonic == "lea" else "W" if i.op_str.split(",")[0].endswith("]") and "," in i.op_str and i.mnemonic not in ("cmp", "test", "ucomiss", "comiss") \
            else "W" if i.mnemonic in ("fst", "fstp", "pop") or i.mnemonic.startswith("set") else "p" if i.mnemonic == "push" else "R"
        r.append((s, kind))
    return r


def norm(ins, img):
    r = []
    for i in ins:
        t = i.op_str
        if i.mnemonic[0] == "j" or i.mnemonic == "call":
            t = "T"
        t = re.sub(r"\[esp[^\]]*\]", "[S]", t)
        t = re.sub(r"0x[0-9a-f]+", lambda m: "A" if img[0] <= int(m.group(), 16) < img[1] else m.group(), t)
        r.append(i.mnemonic + " " + t)
    return r


def maker(ins, k):
    """the instruction that made the register stored at k"""
    m = re.search(r", (\w+)$", ins[k].op_str)
    if not m or m[1].startswith("0x"):
        return ""
    reg = m[1]
    for j in range(k - 1, max(-1, k - 40), -1):
        if ins[j].op_str.split(",")[0] == reg and ins[j].mnemonic not in ("cmp", "test", "comiss", "ucomiss", "push"):
            return "%s %s" % (ins[j].mnemonic, ins[j].op_str)
        if ins[j].mnemonic == "call" and reg in ("eax", "xmm0"):
            return "call " + ins[j].op_str
    return ""


def load(tu, va, d=None):
    src = tsweep.find_tu(tu)
    if d is None:
        d = os.path.join(ROOT, "build", "harness", "src__" + os.path.splitext(os.path.relpath(src, os.path.join(ROOT, "src")))[0].replace("\\", "__").replace("/", "__"))
    dll, mapf = os.path.join(d, "case.dll"), os.path.join(d, "case.map")
    if not os.path.exists(dll):
        import glob
        dll, mapf = glob.glob(os.path.join(d, "*.dll"))[0], glob.glob(os.path.join(d, "*.map"))[0]
    nm = [n for q, n in harness.find_targets([src]) if int(q, 16) == va][0]
    base, tva, text = harness.pe_text(dll)
    syms = harness.map_symbols(mapf)
    s = [x for x in syms if nm in x][0]
    st = sorted(set(syms.values()))
    end = next((x for x in st if x > syms[s]), None)
    n = harness.func_insns(text[syms[s] - tva:], syms[s], end)
    o = tsweep.Scorer().orig_ins(va)
    md = harness.capstone.Cs(harness.capstone.CS_ARCH_X86, harness.capstone.CS_MODE_32)
    sc = tsweep.Scorer()
    return o, n, (lambda v: sc.orig_ins(v)), (lambda v: md.disasm(text[v - tva:v - tva + 0x4000], v)), (base, base + 0x1000000)


def main():
    a = [x for x in sys.argv[1:]]
    tu, va = a[0], int(a[1], 16)
    d = a[2] if len(a) > 2 and not a[2].startswith("--") else None
    o, n, go, gn, img = load(tu, va, d)
    so = slots(o, go); RET.clear(); sn = slots(n, gn)
    A, B = norm(o, (0x40000, 0x800000)), norm(n, img)
    pair = [None] * len(o); back = [None] * len(n)
    for op, a0, a1, b0, b1 in SequenceMatcher(None, A, B, autojunk=False).get_opcodes():
        if op == "equal" or (op == "replace" and a1 - a0 == b1 - b0):
            for k in range(a1 - a0):
                if op == "equal" or o[a0 + k].mnemonic == n[b0 + k].mnemonic:
                    pair[a0 + k] = b0 + k; back[b0 + k] = a0 + k
    print("insns %d / %d" % (len(o), len(n)))
    opt = lambda k: [int(x, 16) for x in a[a.index(k) + 1].split(",")] if k in a else None
    G, O = opt("--g"), opt("--o")

    def table(s1, s2, p, title):
        t = collections.defaultdict(list)
        for k, (s, kd) in enumerate(s1):
            if s is None: continue
            q = s2[p[k]][0] if p[k] is not None else None
            if t[s] and t[s][-1][0] == q: t[s][-1][2] = k; t[s][-1][3] += kd
            else: t[s].append([q, k, k, kd])
        print(title)
        for s in sorted(t):
            same = len(t[s]) == 1 and t[s][0][0] == s
            if same and "--all" not in a: continue
            print("%s %4s: %s" % (" " if same else "*", "%x" % s if s >= 0 else "-%x" % -s, "  ".join("%s[%d..%d]%s" % ("?" if q is None else "%x" % q if q >= 0 else "-%x" % -q, x, y, kd[:14]) for q, x, y, kd in t[s])))
        return t
    if G is None and O is None:
        t1 = table(so, sn, pair, "GAME slot -> ours")
        t2 = table(sn, so, back, "OUR slot -> game's")
    for want, s1, s2, p, x, y in ((G, so, sn, pair, o, n), (O, sn, so, back, n, o)):
        for g in want or []:
            print("%s slot %x" % ("game" if x is o else "ours", g))
            for k, (s, kd) in enumerate(s1):
                if s == g:
                    q = p[k]
                    print("  %4d %x %s %-46s <- %-44s | %s" % (k, x[k].address, kd, (x[k].mnemonic + " " + x[k].op_str).replace("ptr ", ""), maker(x, k) if kd == "W" else "",
                          "%s" % (None if q is None else "%x" % s2[q][0] if s2[q][0] is not None else "-")))


if __name__ == "__main__":
    main()
