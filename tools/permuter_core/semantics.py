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


def signature(insns, resolve, lo, hi, warnings=None):
    """{calls: [(index, name)], pairs: set((a, b)), data: set((sym, off, kind)), callees: sorted names,
    uninit: {code: count}} of one function. lo/hi = the build image's address range (absolute operands)."""
    if not insns:
        return dict(calls=[], pairs=set(), data=set(), callees=[], uninit=dict(warnings or {}))
    start = insns[0].address
    end = insns[-1].address + insns[-1].size
    at = {ins.address: k for k, ins in enumerate(insns)}
    calls, data = [], set()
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
                uninit=dict(warnings or {}))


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
