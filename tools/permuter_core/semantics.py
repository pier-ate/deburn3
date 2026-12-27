"""Semantic guard (esc587): what a masked instruction score can't see.

The harness score masks call targets and absolute addresses (a consistent mapping between the game's addresses and
ours), so a variant that swaps two calls, tests one more global or drops the high word of a 64-bit global read can
score as well as (or better than) the base, even 0. esc582/esc585 caught such variants by hand: 0x154800's raw best
swapped Func_154460 / Func_1543B0, 0x89DC0's added a g_feCurrentScreen test, 0xE2780's dropped a group id's high
word, 0x11A810's read an uninitialised copy.

`signature(insns, resolve, lo, hi)` reduces a built function (capstone instructions with detail) to what masking
hides: the direct call targets by symbol name with the order relation the control flow imposes on them, and the
absolute data references as (symbol, offset). `compare(base, sig)` returns None, or ("reject" | "flag", kind, reason)
for a variant against the base build:

  reject  call-order    two callees run in the opposite order (one reaches the other along the control flow in the
                        base, the reverse in the variant; calls in exclusive if/else arms are unordered, so a branch
                        layout flip is not a reorder)
  reject  new-data      a data symbol the base never references (a new global test)
  reject  dropped-data  a data symbol the base references, no longer referenced
  reject  data-offset   another offset set of one data symbol accessed through absolute operands, when neither
                        build takes the symbol's address (`lea` / `push offset`) that could explain a register-
                        relative access instead (the dropped high word)
  reject  data-store    a store to symbol+offset added or dropped (same address-taking exception)
  reject  data-read     a read of symbol+offset the base only stores (a new test of a global the function sets)
  flag    data-read     a read dropped while the store stays (store-to-load forwarding may do that)
  reject  uninit        more C4700/C4701 (uninitialised local) warnings inside the function than the base had
  flag    callee-set    the set of callees changed (an inline-vs-call flip, or a dropped call): kept in the search,
                        never applied; with it, the data rules above only flag (an inlined body brings its own data)
  flag    data-offset   offsets differ where an address-taking form exists on either side
  reject  width         (esc614) a memory access at a known place (register base + displacement, or symbol+offset)
                        now has a width the base never used there, or a width the base used there disappeared
                        while the place is still accessed: a member read as a byte instead of a pointer (esc611
                        0x26C20 `((char *)session)[0x1BC]`), a field replaced by a raw offset of another width, a
                        `(char)` truncation added to / dropped from a stored or compared field
  reject  width-type    same place and width, the other number class: movsx vs movzx (signed vs unsigned char /
                        short), fild/fist vs fld/fst/movss (int vs float)
  flag    width-ext     a new register-to-register sign/zero extension kind (a `(char)` / `(short)` / `(unsigned
                        char)` cast on a value in a register)

Generic x86 (capstone) and nothing project-specific: the adapter supplies the resolver (address -> (symbol, offset))
and the image range.
"""
import bisect

try:
    import capstone
    _X = capstone.x86
    OP_IMM, OP_MEM, OP_REG = _X.X86_OP_IMM, _X.X86_OP_MEM, _X.X86_OP_REG
except ImportError:          # the comparison side needs no capstone
    OP_IMM, OP_MEM, OP_REG = 2, 3, 1

UNCOND = ("jmp", "ret", "retn", "iret", "ud2", "int3")


def resolver(syms):
    """resolve(addr) -> (name, offset) from a {name: address} map (the nearest symbol at or below the address;
    the alphabetically first name when several share an address)."""
    by = {}
    for n, a in syms.items():
        if a not in by or n < by[a]:
            by[a] = n
    addrs = sorted(by)

    def resolve(addr):
        k = bisect.bisect_right(addrs, addr) - 1
        if k < 0:
            return None
        return by[addrs[k]], addr - addrs[k]
    return resolve


def _name(r):
    if r is None:
        return "?"
    n, off = r
    return n if off == 0 else f"{n}+{off:#x}"


_FP_CONTROL = ("fldcw", "fnstcw", "fstcw", "fnstsw", "fstsw", "fldenv", "fnstenv", "fstenv", "fnsave", "fsave",
               "frstor", "fxsave", "fxrstor", "fbld", "fbstp")
_STRING_OPS = {p + s for p in ("movs", "stos", "lods", "scas", "cmps") for s in "bwd"}
_SSE_INT = ("cvtsi2ss", "cvtsi2sd", "cvtpi2ps")
_SSE_COPY = ("movaps", "movups", "movapd", "movupd", "movq", "movd", "movdqa", "movdqu", "movntps", "movlps",
             "movhps", "movlpd", "movhpd")


def _num_class(mn):
    """The number class a memory operand's instruction implies: 's' / 'z' (movsx / movzx: a signed / unsigned
    narrow type), 'i' / 'f' (an x87 / SSE integer / floating access), '' (neutral: a plain mov copies anything)."""
    if mn.startswith("movsx"):
        return "s"
    if mn.startswith("movzx"):
        return "z"
    if mn.startswith("f") and mn not in _FP_CONTROL:
        return "i" if mn.startswith("fi") else "f"
    if mn in _SSE_INT:
        return "i"
    if mn in _SSE_COPY:
        return ""
    if mn.endswith(("ss", "sd", "ps", "pd")) and mn not in ("cmpsd", "movsd") or mn in ("comiss", "ucomiss",
                                                                                      "comisd", "ucomisd"):
        return "f"
    if mn == "movsd":            # SSE2 movsd xmm, m64 (capstone also names the string op movsd: no memory operand)
        return "f"
    return ""


def _frame_ebp(insns):
    """EBP is the frame pointer (`mov ebp, esp`), so EBP-relative operands are stack slots, not object fields."""
    return any(ins.mnemonic == "mov" and ins.op_str.replace(" ", "") == "ebp,esp" for ins in insns)


def signature(insns, resolve, lo, hi, warnings=None):
    """{calls: [(index, name)], pairs: set((a, b)), data: set((sym, off, kind)), callees: sorted names,
    uninit: {code: count}, widths: set((place, size, class)), exts: set((src size, 's'|'z'))} of one function.
    lo/hi = the build image's address range (absolute operands)."""
    if not insns:
        return dict(calls=[], pairs=set(), data=set(), callees=[], uninit=dict(warnings or {}), widths=set(),
                    exts=set())
    start = insns[0].address
    end = insns[-1].address + insns[-1].size
    at = {ins.address: k for k, ins in enumerate(insns)}
    calls, data = [], set()
    widths, exts = set(), set()
    frame = _frame_ebp(insns)
    stack_regs = {_X.X86_REG_ESP} | ({_X.X86_REG_EBP} if frame else set())     # (signature needs capstone)
    succ = []
    for k, ins in enumerate(insns):
        mn = ins.mnemonic
        ops = ins.operands
        nxt = [k + 1] if k + 1 < len(insns) else []
        branch = mn.startswith("j") or mn.startswith("loop")
        if mn == "call" or (branch and ops and ops[0].type == OP_IMM and not start <= ops[0].imm < end):
            op = ops[0] if ops else None
            if op is not None and op.type == OP_IMM:
                calls.append((k, _name(resolve(op.imm))))
            elif op is not None and op.type == OP_MEM and op.mem.base == 0 and op.mem.index == 0 and lo <= op.mem.disp < hi:
                r = resolve(op.mem.disp)
                calls.append((k, f"*[{_name(r)}]"))
            elif op is not None and op.type == OP_MEM:
                calls.append((k, f"*[+{op.mem.disp:#x}]"))
            else:
                calls.append((k, "*reg"))
            if mn == "jmp":                   # a tail call ends the path (a conditional one may fall through)
                nxt = []
        elif branch and ops and ops[0].type == OP_IMM:
            t = at.get(ops[0].imm)
            nxt = ([] if mn == "jmp" else nxt) + ([t] if t is not None else [])
        elif mn == "jmp":                     # jump table / indirect: every later instruction may follow
            nxt = list(range(k + 1, len(insns)))
        elif mn in UNCOND:
            nxt = []
        succ.append(nxt)
        if mn == "call" or branch:
            continue
        # (string ops: rep movsd / stosd copy blocks through esi/edi with no field displacement)
        if mn != "lea" and not mn.startswith(("nop", "prefetch")) and "es:" not in ins.op_str \
                and not (mn in _STRING_OPS and "xmm" not in ins.op_str):
            cls = _num_class(mn)
            for op in ops:
                if op.type != OP_MEM or op.mem.segment not in (0, _X.X86_REG_DS):
                    continue
                m = op.mem
                if m.base in stack_regs or m.index in stack_regs:
                    continue
                if m.base == 0 and lo <= m.disp < hi:
                    r = resolve(m.disp)
                    if r is None:
                        continue
                    place = ("abs", r[0], r[1], m.scale if m.index else 0)
                elif m.base == 0 and m.index == 0:
                    continue
                else:
                    # register-relative: the base register is masked (register allocation), the displacement and
                    # the scale of an index are not
                    place = ("rel", m.disp, m.scale if m.index else 0)
                widths.add((place, op.size, cls))
            # (movzx from a byte register is left out: bool results (setcc, `c ? 1 : 0`) produce it as codegen,
            # moviectl 0x1C92C0's if/else rewrite of `(flags & 2) ? 1 : 0` did)
            if mn.startswith(("movsx", "movzx")) and len(ops) == 2 and ops[1].type == OP_REG \
                    and not (cls == "z" and ops[1].size == 1):
                exts.add((ops[1].size, cls))
        for op in ops:
            if op.type == OP_MEM and lo <= op.mem.disp < hi:
                r = resolve(op.mem.disp)
                if r is None:
                    continue
                if mn == "lea":
                    data.add((r[0], r[1], "addr"))
                    continue
                acc = getattr(op, "access", 1) or 1          # capstone: 1 read, 2 write, 3 both
                if acc & 1:
                    data.add((r[0], r[1], "r"))
                if acc & 2:
                    data.add((r[0], r[1], "w"))
            elif op.type == OP_IMM and lo <= op.imm < hi:
                r = resolve(op.imm)
                if r is not None:
                    data.add((r[0], r[1], "addr"))
    # order relation between call sites: (a, b) when some call of b is reachable from some call of a
    pairs = set()
    if len({n for _, n in calls}) > 1:
        for k, a in calls:
            seen, todo = set(), list(succ[k])
            while todo:
                j = todo.pop()
                if j in seen:
                    continue
                seen.add(j)
                todo.extend(succ[j])
            for j, b in calls:
                if b != a and j in seen:
                    pairs.add((a, b))
    return dict(calls=calls, pairs=pairs, data=data, callees=sorted({n for _, n in calls}),
                uninit=dict(warnings or {}), widths=widths, exts=exts)


_OPPOSITE = {"s": "z", "z": "s", "i": "f", "f": "i"}


def _place_name(p):
    if p[0] == "abs":
        return (p[1] if not p[2] else f"{p[1]}+{p[2]:#x}") + (f"[*{p[3]}]" if p[3] else "")
    return f"[reg{p[1]:+#x}" + (f"+idx*{p[2]}" if p[2] else "") + "]"


def width_changes(base, sig):
    """[(kind, reason)] for the esc614 access-width rules: places accessed on both sides whose set of widths
    differs (a width added or dropped there), or whose number class flipped at one width."""
    bw, vw = base.get("widths"), sig.get("widths")
    if bw is None or vw is None:
        return []
    bs, vs = {}, {}
    for tbl, src in ((bs, bw), (vs, vw)):
        for place, size, cls in src:
            tbl.setdefault(place, {}).setdefault(size, set()).add(cls)
    # A rebased pointer (a loop IV or a CSE'd `&c->e[1]`) moves every displacement of one object by the same
    # delta: fx/crashrecorder 0x17AAC0's match reads c->e[1] at [reg+4] and its type byte at [reg+8] where the start body had
    # [reg+0] / [reg+4]. A (displacement, size) found on one side only is explained when some delta maps it onto
    # the other side AND maps one of the other side's own unpaired items back (the same shift both ways).
    bp = {(p[1], p[2], s) for p in bs if p[0] == "rel" for s in bs[p]}
    vp = {(p[1], p[2], s) for p in vs if p[0] == "rel" for s in vs[p]}
    only_b, only_v = bp - vp, vp - bp

    def explained(item, other_all, other_only, mine_all):
        d, sc, s = item
        for d2, sc2, s2 in other_all:
            if sc2 != sc or s2 != s or d2 == d:
                continue
            delta = d2 - d                          # this item <-> the other side's (d + delta)
            if any((e - delta, esc, t) in mine_all for e, esc, t in other_only):
                return True
        return False

    out = []
    for place in sorted(set(bs) & set(vs), key=repr):
        b, v = bs[place], vs[place]
        if set(b) != set(v):
            if place[0] == "rel":
                new = [(place[1], place[2], s) for s in set(v) - set(b)]
                gone = [(place[1], place[2], s) for s in set(b) - set(v)]
                if all(explained(x, bp, only_b, vp) for x in new) and \
                        all(explained(x, vp, only_v, bp) for x in gone):
                    continue
            out.append(("width", f"{_place_name(place)}: {sorted(b)} -> {sorted(v)} bytes"))
            continue
        for size in sorted(b):
            for cls in sorted(v[size] - b[size]):
                if cls and _OPPOSITE[cls] in b[size] and cls not in b[size]:
                    out.append(("width-type", f"{_place_name(place)}: {size}-byte "
                                f"{'/'.join(sorted(c for c in b[size] if c))} -> {cls}"))
    return out


def _objs(sig):
    return {s for s, _, _ in sig["data"]}


def compare(base, sig):
    """None when nothing masked changed, else (verdict, kind, reason): verdict "reject" or "flag" (see the module
    docstring). The first reject wins; otherwise the first flag."""
    if base is None or sig is None:
        return None
    flags = []
    bc, vc = set(base["callees"]), set(sig["callees"])
    for a, b in sorted(base["pairs"]):
        if (b, a) not in base["pairs"] and (b, a) in sig["pairs"] and (a, b) not in sig["pairs"] and {a, b} <= vc:
            return "reject", "call-order", f"{a} ran before {b}; now after"
    for code, n in sorted(sig.get("uninit", {}).items()):
        if n > base.get("uninit", {}).get(code, 0):
            return "reject", "uninit", f"{code} x{n} (base x{base.get('uninit', {}).get(code, 0)})"
    flip = bc != vc
    if flip:
        added, gone = sorted(vc - bc), sorted(bc - vc)
        flags.append(("flag", "callee-set", "callees" + (f" +{','.join(added)}" if added else "")
                      + (f" -{','.join(gone)}" if gone else "")))
    verdict = "flag" if flip else "reject"
    bo, vo = _objs(base), _objs(sig)
    new, dropped = sorted(vo - bo), sorted(bo - vo)
    if new:
        r = (verdict, "new-data", "references " + ", ".join(new[:4]))
        if not flip:
            return r
        flags.append(r)
    if dropped:
        r = (verdict, "dropped-data", "no longer references " + ", ".join(dropped[:4]))
        if not flip:
            return r
        flags.append(r)
    for o in sorted(bo & vo):
        bm, vm = {}, {}
        for tbl, src in ((bm, base["data"]), (vm, sig["data"])):
            for s, off, kd in src:
                if s == o and kd != "addr":
                    tbl.setdefault(off, set()).add(kd)
        if bm == vm:
            continue
        # an address-taking form on either side can explain a register-relative access instead of an absolute one
        soft = flip or any(s == o and kd == "addr" for s, _, kd in base["data"] | sig["data"])
        found = []
        if set(bm) != set(vm):
            found.append(("data-offset", f"{o}: offsets {sorted(bm)} -> {sorted(vm)}"))
        for off in sorted(set(bm) & set(vm)):
            b, v = bm[off], vm[off]
            if ("w" in b) != ("w" in v):
                found.append(("data-store", f"{o}+{off:#x}: store {'dropped' if 'w' in b else 'added'}"))
            elif "r" in v and "r" not in b:
                found.append(("data-read", f"{o}+{off:#x}: read added (the base only stores it)"))
            elif "r" in b and "r" not in v:
                # the read gone while the store stays: store-to-load forwarding can do that legitimately
                flags.append(("flag", "data-read", f"{o}+{off:#x}: read dropped"))
        for kind, why in found:
            if not soft:
                return "reject", kind, why
            flags.append(("flag", kind, why))
    # esc614: access widths (an inlined body brings its own accesses, so with a callee flip they only flag)
    for kind, why in width_changes(base, sig):
        if not flip:
            return "reject", kind, why
        flags.append(("flag", kind, why))
    bx, vx = base.get("exts"), sig.get("exts")
    if bx is not None and vx is not None and vx - bx:
        flags.append(("flag", "width-ext", "new register extension " + ", ".join(
            f"{'movsx' if c == 's' else 'movzx'} from {n} byte(s)" for n, c in sorted(vx - bx))))
    return flags[0] if flags else None


def uninit_warnings(log, path_tail, first_line, last_line):
    """{code: count} of the C4700/C4701 warnings in a compiler/linker log that point into `path_tail` (a file
    name, case-insensitive) between the two lines (inclusive)."""
    import re
    out = {}
    for m in re.finditer(r"^(.*?)\((\d+)\)\s*:\s*warning (C470[01])\b", log, re.M):
        if m.group(1).replace("\\", "/").lower().endswith(path_tail.lower()) and first_line <= int(m.group(2)) <= last_line:
            out[m.group(3)] = out.get(m.group(3), 0) + 1
    return out
