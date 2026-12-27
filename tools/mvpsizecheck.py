"""Size audit of the MVP link (tools/mvplink.py): src-defined globals that are SMALLER in our source than what the
original code accesses at/after their address, and globals the original's .CRT$XCU initialisers fill that our src
leaves without an initialiser.

usage: python tools/mvpsizecheck.py [--link DIR] [--out FILE] [--no-probe] [--rescan] [--list N] [--quiet]

Why (build/reports/mvp_loop60.txt, docs/research/mvp-link.md Rounds 60/62): datadefs writes a `char g_xxx;`
placeholder for a global whose type it doesn't know. g_fxTable60DFD0 was one byte in our link while 0x187E40 reads
four floats from the address it is passed (the spark speed ramp, set by XCU 0x2C75B0), so the sparks read their
thresholds from unrelated neighbours. Neither the harness (stand-ins) nor the link (any size links) can see this.

What it does:
1. Our src-defined data globals: every data symbol of DIR/default.map from a src object (DIR/obj/*.obj, i.e. not a
   blob or a generated mvp_*.obj) whose name has an original address (mvplink.load_name_maps). Blob-carried data
   (aliases to _d_<va>) has the original's bytes and size and is out of scope.
2. Our size, best source first:
   - "decor": the decorated name of a scalar (`@@3DA` char = 1, `3MA` float = 4, `3NA` double = 8, ...); it is the
     type of the LINKED object, so it is never stale;
   - "probe": sizeof(name) from mvplink's /Zs probe (round 42: `MvpSize<sizeof(x)>` + C2079), compiled from the
     defining TU with B3_MVP. Results are cached in build/map/sizeof_cache.json (mvplink's interior-alias probe
     adds to it too); --no-probe (the mvplink hook) uses the cache only;
   - "gap": the distance to the next symbol of our map (an UPPER bound: padding and unnamed data follow).
3. The original's access extent, from one capstone pass over the original .text (function by function; cached in
   build/map/size_refs.json keyed by the XBE's size and mtime). Evidence per access, with its strength:
   - strong  `[reg + k]` where reg was set to the global's address (`mov/lea reg, imm32`, 12-instruction window);
             an access at the global's own address whose operand is wider than our size; `rep movs/stos` and
             movs/stos runs through ESI/EDI holding the address (struct copies);
             the address passed to a function (`push imm32` / `mov reg, imm32` / `lea reg, [imm32]` before a
             direct call within 10 instructions), then the callee's `[reg + k]` reads off that argument: register
             arguments (LTCG conventions: EAX/ECX/EDX/ESI/EDI/EBX) and stack arguments (`mov reg, [esp + d]`
             with the push depth tracked, or `[ebp + d]` after `push ebp; mov ebp, esp`), followed one more level
             into calls the callee makes with the same pointer;
   - weak    an absolute access `[imm32]` at va + k, k > 0: could be an undeclared neighbour (only the original
             address of the next KNOWN global bounds the window).
   An access at [va + k] with an index register is an array access; the extent counted is k + size (at least).
   Accesses from the .CRT$XCU initialiser bodies (0x25757B-0x2CC200) are tagged "xcu".
4. XCU values: the original's .data at _main (mvplink.xcu_snapshot_path(), tools/xemurun.py --snapshot) in the
   bytes of the global that the XCU bodies store to (mvplink Blobs.xcu_store_sites) or that are non-zero in .bss.
Classes:
   UNDERSIZED       strong evidence of an extent beyond our size (the round-60 shape) -> fix the type;
   UNDERSIZED-XCU   XCU stores non-zero values beyond our size (mvplink's mvp_xcusrc copies only our size);
   weak             only absolute accesses beyond our size (review: neighbour or real);
   MISSING-INIT     XCU leaves a non-zero value inside our size and the src definition has no initialiser
                    (mvplink's generated mvp_xcusrc.obj covers it in the MVP link; the matching source still lacks it).
Output: DIR/size_audit.txt (+ --out, default build/reports/size_audit.txt). mvplink calls audit(OUT, probe=False,
quiet=True) after the link and prints one `size audit:` line and a WARNING per UNDERSIZED/UNDERSIZED-XCU row; it
never fails the link. Read-only on the link.
"""
import argparse
import bisect
import json
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(__file__))
import repo_paths  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DATA_LO, DATA_HI = 0x36B7C0, 0x780000
INIT = (0x25757B, 0x2CC200)
CACHE_REFS = os.path.join(ROOT, "build", "map", "size_refs.json")
CACHE_SIZES = os.path.join(ROOT, "build", "map", "sizeof_cache.json")
PSIZE = {"byte": 1, "word": 2, "dword": 4, "qword": 8, "tbyte": 10, "xmmword": 16, "fword": 6}
RX_MEM = re.compile(r"(?:(byte|word|dword|qword|tbyte|xmmword|fword) ptr )?(?:\w\w:)?\[([^\]]+)\]")
R32 = ("eax", "ecx", "edx", "ebx", "esp", "ebp", "esi", "edi")
SUB = {"al": "eax", "ah": "eax", "ax": "eax", "cl": "ecx", "ch": "ecx", "cx": "ecx", "dl": "edx", "dh": "edx",
       "dx": "edx", "bl": "ebx", "bh": "ebx", "bx": "ebx", "si": "esi", "di": "edi", "bp": "ebp", "sp": "esp"}
NOWRITE = ("cmp", "test", "push", "call", "jmp", "ucomiss", "comiss", "bt")
# decorated scalar type codes (after `@@3`) -> size; pointers/arrays (P/Q) and classes (U/V) need the probe
DECOR = {"C": 1, "D": 1, "E": 1, "F": 2, "G": 2, "H": 4, "I": 4, "J": 4, "K": 4, "M": 4, "N": 8, "O": 8,
         "_J": 8, "_K": 8, "_N": 1, "_W": 2}


def _mem(ops):
    """(size or None, disp, [regs], indexed) of the first memory operand of `ops`, or None."""
    m = RX_MEM.search(ops)
    if not m:
        return None
    parts = [p.strip() for p in m.group(2).replace("- ", "+ -").split("+")]
    disp, regs, idx = 0, [], False
    for p in parts:
        if re.fullmatch(r"-?0x[0-9a-f]+|-?\d+", p):
            disp += int(p, 0)
        elif "*" in p:
            idx = True
            regs.append(p.split("*")[0])
        else:
            regs.append(p)
    if len(regs) == 2:
        idx = True
    return PSIZE.get(m.group(1)), disp, regs, idx


def _dst(mn, ops):
    """The 32-bit register an instruction writes (first operand), or None."""
    if not ops or mn.startswith(NOWRITE) or mn.startswith("j") or mn.startswith(("fst", "fist")):
        return None
    d = ops.split(",")[0].strip()
    d = SUB.get(d, d)
    return d if d in R32 else None


class Code:
    """Code reader with per-function bounds: the original .text (harness.original_function_starts), or
    Code(blob, base, starts) for one executable section of our linked PE (starts = map symbols)."""

    def __init__(self, blob=None, base=None, starts=None):
        if blob is not None:
            self.base, self.blob, self.starts = base, blob, starts
        else:
            from xbe import Xbe
            import harness
            x = Xbe(repo_paths.orig("default.xbe"))
            t = x.section(".text")
            self.base, self.blob = t["va"], x.read_va(t["va"], t["vsize"])
            self.starts = sorted(s for s in harness.original_function_starts()
                                 if t["va"] <= s < t["va"] + t["vsize"])
        import capstone
        self.md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)

    def end(self, s):
        i = bisect.bisect_right(self.starts, s)
        e = self.starts[i] if i < len(self.starts) else self.base + len(self.blob)
        return min(e, s + 0x8000)

    def insns(self, s, limit=100000):
        if not self.base <= s < self.base + len(self.blob):
            return []
        return list(self.md.disasm_lite(self.blob[s - self.base:self.end(s) - self.base], s, limit))


def callee_reads(code, fn, regs0, argidx, depth, memo):
    """Accesses a function makes through a pointer it receives: regs0 {reg: offset} (register arguments) and/or
    argidx (0-based stack argument). Returns [(k, size, insn va, text, indexed)]: k relative to the pointer."""
    key = (fn, tuple(sorted(regs0.items())), argidx, depth)
    if key in memo:
        return memo[key]
    memo[key] = []
    out = []
    track = dict(regs0)
    delta, ebp_at = 0, None        # bytes pushed since entry; delta when `mov ebp, esp` ran
    pend_push = []                 # tracked regs pushed (for a nested call): offsets, in push order
    pend_regs = {}                 # tracked regs at the time of a nested call
    n = 0
    for addr, size, mn, ops in code.insns(fn, 400):
        n += 1
        ins = f"{mn} {ops}"
        if "es:[edi]" in ops and ("esi" in track or "edi" in track):      # string op (not movss/movsx)
            w = {"b": 1, "w": 2, "d": 4}.get(mn[-1], 4)
            for r in ("esi", "edi"):
                if r in track and (r == "edi" or "movs" in mn):
                    out.append((track[r], w, addr, ins, mn.startswith("rep")))
                    track[r] += w
            continue
        mm = _mem(ops) if "[" in ops else None
        if mm and not mn.startswith("lea"):
            sz, disp, rr, idx = mm
            for r in rr:
                if r in track and sz:
                    out.append((track[r] + disp, sz, addr, ins, idx))
        # stack argument load
        if argidx is not None and mn == "mov" and mm and _dst(mn, ops):
            sz, disp, rr, idx = mm
            if rr == ["esp"] and disp - delta == 4 + 4 * argidx or \
                    rr == ["ebp"] and ebp_at is not None and disp - ebp_at == 4 + 4 * argidx:
                track[_dst(mn, ops)] = 0
                continue
        if mn == "push":
            if ops in track:
                pend_push.append(track[ops])
            else:
                pend_push.append(None)
            delta += 4
            continue
        if mn == "pop":
            delta -= 4
            d = SUB.get(ops, ops)
            track.pop(d, None)
            continue
        if mn in ("sub", "add") and ops.startswith("esp, ") and re.fullmatch(r"0x[0-9a-f]+|\d+", ops[5:]):
            delta += int(ops[5:], 0) * (1 if mn == "sub" else -1)
            continue
        if ins == "mov ebp, esp":
            ebp_at = delta
            continue
        if mn == "call":
            tgt = int(ops, 16) if re.fullmatch(r"0x[0-9a-f]+", ops) else 0
            if tgt and depth > 0:
                regs1 = {r: o for r, o in track.items() if r in ("eax", "ecx", "edx", "esi", "edi", "ebx")}
                pushed = [(i, o) for i, o in enumerate(reversed(pend_push)) if o is not None]
                if regs1 or pushed:
                    sub = callee_reads(code, tgt, regs1, None, depth - 1, memo) if regs1 else []
                    for i, o in pushed[:1]:
                        sub = sub + [(k + o, s, a, t, x) for k, s, a, t, x in
                                     callee_reads(code, tgt, {}, i, depth - 1, memo)]
                    out.extend(sub)
            pend_push = []
            for r in ("eax", "ecx", "edx"):
                track.pop(r, None)
            continue
        if mn.startswith("ret"):
            break
        d = _dst(mn, ops)
        if d:
            src = ops.split(",", 1)[1].strip() if "," in ops else ""
            if mn == "mov" and src in track:
                track[d] = track[src]
            elif mn == "lea" and mm and len(mm[2]) == 1 and mm[2][0] in track and not mm[3]:
                track[d] = track[mm[2][0]] + mm[1]
            elif mn in ("add", "sub") and d in track and re.fullmatch(r"0x[0-9a-f]+|\d+", src):
                track[d] += int(src, 0) * (1 if mn == "add" else -1)
            else:
                track.pop(d, None)
        if not track and argidx is None:
            break
    memo[key] = out
    return out


def scan_original(rescan=False):
    """One pass over the original .text. Returns a list of evidence tuples
    (data va (the address the instruction is based on), k (offset from it), size, insn va, text, kind, indexed)
    kind: 'abs' (absolute [imm32 (+ index)]), 'base' ([reg + k], reg = imm32), 'copy' (movs/stos through esi/edi),
    'arg' (address passed to a call; k, size from the callee's reads), cached in build/map/size_refs.json."""
    xp = repo_paths.orig("default.xbe")
    key = f"v2:{os.path.getsize(xp)}:{int(os.path.getmtime(xp))}"
    if not rescan and os.path.exists(CACHE_REFS):
        c = json.load(open(CACHE_REFS))
        if c.get("key") == key:
            return [tuple(r) for r in c["ev"]]
    ev = scan(Code(), DATA_LO, DATA_HI)
    os.makedirs(os.path.dirname(CACHE_REFS), exist_ok=True)
    json.dump(dict(key=key, ev=ev), open(CACHE_REFS, "w"))
    return ev


def scan_ours(exe, mapf, lo, hi):
    """scan() over our linked PE's executable sections (function starts: every map symbol inside them)."""
    import harness
    d = open(exe, "rb").read()
    pe = struct.unpack_from("<I", d, 0x3C)[0]
    nsec, opt = struct.unpack_from("<H", d, pe + 6)[0], struct.unpack_from("<H", d, pe + 20)[0]
    base = struct.unpack_from("<I", d, pe + 24 + 28)[0]
    allsyms = sorted(set(harness.map_symbols(mapf).values()))
    ev = []
    for k in range(nsec):
        o = pe + 24 + opt + 40 * k
        vsize, rva, rsize, raw = struct.unpack_from("<IIII", d, o + 8)
        if not struct.unpack_from("<I", d, o + 36)[0] & 0x20000000:
            continue
        sva, n = base + rva, min(vsize, rsize)
        starts = allsyms[bisect.bisect_left(allsyms, sva):bisect.bisect_left(allsyms, sva + n)]
        if not starts or starts[0] != sva:
            starts.insert(0, sva)
        ev += scan(Code(d[raw:raw + n], sva, starts), lo, hi)
    return ev


def scan(code, lo, hi):
    """Evidence tuples for every data address in [lo, hi) that `code` accesses (see scan_original)."""
    DATA_LO, DATA_HI = lo, hi     # noqa: N806 - the loop below was written against the module constants
    ev, memo = [], {}
    rx_imm = re.compile(r"^(?:push (0x[0-9a-f]+)|mov (e[a-ds][xip]|e[sd]i), (0x[0-9a-f]+)|"
                        r"lea (e[a-ds][xip]|e[sd]i), \[(0x[0-9a-f]+)\])$")
    for s in code.starts:
        known = {}       # reg -> (imm, offset advanced by movs/stos)
        pend = []        # [va, insn va, ('push', pushes after) | ('reg', reg), countdown]
        for addr, size, mn, ops in code.insns(s):
            ins = f"{mn} {ops}"
            me = rx_imm.match(ins)
            if mn == "push":
                for p in pend:
                    if p[2][0] == "push":
                        p[2] = ("push", p[2][1] + 1)
            if me:
                if me.group(1):
                    v, how = int(me.group(1), 16), ("push", 0)
                else:
                    r = me.group(2) or me.group(4)
                    v, how = int(me.group(3) or me.group(5), 16), ("reg", r)
                    for p in pend:          # the register is overwritten: an earlier pending value is gone
                        if p[2] == ("reg", r):
                            p[3] = 0
                if DATA_LO <= v < DATA_HI:
                    pend.append([v, addr, how, 10])
            if mn == "call" and pend:
                tgt = int(ops, 16) if re.fullmatch(r"0x[0-9a-f]+", ops) else 0
                if tgt:
                    for v, ia, how, _ in pend:
                        if how[0] == "push":
                            rd = callee_reads(code, tgt, {}, how[1], 1, memo)
                        else:
                            rd = callee_reads(code, tgt, {how[1]: 0}, None, 1, memo)
                        for k, sz, ra, txt, idx in rd:
                            if 0 <= k < 0x10000:
                                ev.append((v, k, sz, ia, f"arg to {tgt:#x}: {ra:#x} {txt}",
                                           "arg", idx))
                pend = []
            for p in pend:
                p[3] -= 1
            pend = [p for p in pend if p[3] > 0]
            if "es:[edi]" in ops:          # string op (movss/movsx/SSE movsd have no es:[edi])
                w = {"b": 1, "w": 2, "d": 4}.get(mn[-1], 4)
                for r in ("esi", "edi"):
                    if r in known and (r == "edi" or "movs" in mn):
                        v, o = known[r]
                        cnt = known.get("ecx", (1, 0))[0] if mn.startswith("rep") else 1
                        if cnt < 0x4000:
                            ev.append((v, o, w * cnt, addr, ins, "copy", False))
                            known[r] = (v, o + w * cnt)
                continue
            mm = _mem(ops) if "[" in ops and not mn.startswith("lea") else None
            if mm and mm[0]:
                sz, disp, rr, idx = mm
                if DATA_LO <= disp < DATA_HI:
                    ev.append((disp, 0, sz, addr, ins, "abs", idx))
                elif len(rr) >= 1 and rr[0] in known and 0 <= disp < 0x10000:
                    v, o = known[rr[0]]
                    if DATA_LO <= v < DATA_HI:
                        ev.append((v, o + disp, sz, addr, ins, "base", idx or len(rr) > 1))
            d = _dst(mn, ops)
            if d:
                src = ops.split(",", 1)[1].strip() if "," in ops else ""
                if mn == "mov" and re.fullmatch(r"0x[0-9a-f]+|\d+", src):
                    known[d] = (int(src, 0), 0)
                elif mn == "lea" and re.fullmatch(r"\[0x[0-9a-f]+\]", src):
                    known[d] = (int(src[1:-1], 16), 0)
                elif mn == "mov" and src in known:
                    known[d] = known[src]
                else:
                    known.pop(d, None)
            if mn == "call":
                for r in ("eax", "ecx", "edx"):
                    known.pop(r, None)
    return ev


def load_size_cache():
    try:
        return json.load(open(CACHE_SIZES))
    except (OSError, ValueError):
        return {}


def save_size_cache(sizes_by_file):
    """{src path: {name: size}} -> merged into build/map/sizeof_cache.json with the file's mtime."""
    c = load_size_cache()
    for f, d in sizes_by_file.items():
        rel = os.path.relpath(f, ROOT).replace("\\", "/")
        e = c.setdefault(rel, {"mtime": 0, "sizes": {}})
        mt = int(os.path.getmtime(f)) if os.path.exists(f) else 0
        if e["mtime"] != mt:
            e["mtime"], e["sizes"] = mt, {}
        e["sizes"].update(d)
    os.makedirs(os.path.dirname(CACHE_SIZES), exist_ok=True)
    json.dump(c, open(CACHE_SIZES, "w"), indent=0, sort_keys=True)


def decor_size(sym):
    if re.search(r"@@3P6.*[AB]$", sym):         # one function pointer (an array of them is @@3PAP6): what lies behind it is another object
        return 4
    m = re.search(r"@@3(_?[A-Z])[AB]$", sym)
    return DECOR.get(m.group(1)) if m else None


def has_initialiser(src, name):
    """True/False/None (definition not found): does the definition of `name` in `src` initialise it?"""
    try:
        text = open(src, encoding="utf-8", errors="replace").read()
    except OSError:
        return None
    # a file-scope definition: starts at column 0 with a type, no '=' before the name (not a use in a body)
    rx = re.compile(r"^(?!extern\b)(?!return\b)[A-Za-z_][^\n;(){}=]*?\b" + re.escape(name) +
                    r"\b\s*((?:\[[^\]]*\])*)\s*([=({;])", re.M)
    for m in rx.finditer(text):
        line = text[text.rfind("\n", 0, m.start()) + 1:m.end()]
        if re.match(r"\s*(return|if|while|for|case|#)", line):
            continue
        return m.group(2) in "=({"
    return None


def audit(link, out=None, probe=True, rescan=False, list_n=60, quiet=False):
    """Returns (hits, rows); writes LINK/size_audit.txt (+ out). hits = UNDERSIZED + UNDERSIZED-XCU rows."""
    import harness
    import ltcgfull
    import mvplink
    mapf = os.path.join(link, "default.map")
    if not os.path.exists(mapf) or not os.path.isdir(os.path.join(link, "obj")):
        print(f"  mvpsizecheck: {link} has no default.map/obj; skipped")
        return [], []
    syms = harness.map_symbols(mapf)
    objof = ltcgfull.map_objects(mapf)
    src_objs = {os.path.basename(p) for p in os.listdir(os.path.join(link, "obj"))}
    _, datas = mvplink.load_name_maps()
    bounds = sorted(set(datas.values()))
    ours = sorted(set(syms.values()))
    glist, seen = [], set()
    for sym, our in sorted(syms.items(), key=lambda kv: kv[1]):
        obj = objof.get(sym, "")
        if obj not in src_objs or mvplink.classify(sym) not in ("data", "cdata") or sym.startswith("??_"):
            continue
        name = mvplink.ident(sym)
        va = datas.get(name) if name else None
        if va is None or not DATA_LO <= va < DATA_HI or va in seen:
            continue
        seen.add(va)
        src = os.path.join(ROOT, "src", obj[:-4].replace("__", os.sep) + ".cpp")
        i = bisect.bisect_right(bounds, va)
        j = bisect.bisect_right(ours, our)
        glist.append(dict(name=name, qual=mvplink.qualified(sym) or name, sym=sym, va=va, map=our, src=src,
                          win=min(bounds[i] - va if i < len(bounds) else 0x1000, 0x1000),
                          gap=ours[j] - our if j < len(ours) else 4))
    # our sizes
    cache = load_size_cache()
    need = {}
    for g in glist:
        g["size"], g["how"] = decor_size(g["sym"]), "decor"
        if g["size"] is None:
            rel = os.path.relpath(g["src"], ROOT).replace("\\", "/")
            e = cache.get(rel)
            fresh = e and os.path.exists(g["src"]) and e["mtime"] == int(os.path.getmtime(g["src"]))
            if e and g["qual"] in e["sizes"] and (fresh or not probe):
                g["size"], g["how"] = e["sizes"][g["qual"]], "probe" if fresh else "probe(stale)"
            elif probe and os.path.exists(g["src"]):
                need.setdefault(g["src"], set()).add(g["qual"])
    if need:
        old = mvplink.OUT
        mvplink.OUT = link
        try:
            got = mvplink.sizeof_probe(need, "sz")
        finally:
            mvplink.OUT = old
        byf = {}
        for f, names in need.items():
            byf[f] = {n: got[n] for n in names if n in got}
        save_size_cache(byf)
        for g in glist:
            if g["size"] is None and g["qual"] in got:
                g["size"], g["how"] = got[g["qual"]], "probe"
    for g in glist:
        if g["size"] is None:
            g["size"], g["how"] = g["gap"], "gap"
    # evidence
    ev = scan_original(rescan)
    ev.sort()
    # our own linked code: an access through a src global's address past its size is a definite overrun in OUR
    # image (the round-60 shape after the decompiled caller passes &g_x to a decompiled callee)
    exe = os.path.join(link, "default.exe")
    oev = []
    if os.path.exists(exe):
        try:
            from mvpaligncheck import _sections_pe
            secs = [(sva, vs) for _n, sva, vs, ch in _sections_pe(exe) if not ch & 0x20000000]
            oev = sorted(scan_ours(exe, mapf, min(s for s, _ in secs), max(s + v for s, v in secs)))
        except Exception as e:   # noqa: BLE001 - optional evidence
            print("  mvpsizecheck: scan of our code failed:", e)
    # XCU snapshot
    snap_p = mvplink.xcu_snapshot_path() if hasattr(mvplink, "xcu_snapshot_path") else None
    snap = open(snap_p, "rb").read() if snap_p and os.path.exists(snap_p) else b""
    from xbe import Xbe
    x = Xbe(repo_paths.orig("default.xbe"))
    da = next(s for s in x.sections if s["name"] == ".data")
    bss0 = da["va"] + da["rsize"]
    xsites = set()
    try:
        b = mvplink.Blobs.__new__(mvplink.Blobs)
        b.x = x
        xsites = mvplink.Blobs.xcu_store_sites(b)
    except Exception as e:   # noqa: BLE001 - optional evidence
        print("  mvpsizecheck: xcu_store_sites failed:", e)
    # round 42's interior aliases (a src global inside another object): mvplink redirects them to the container
    interiors = {}
    ia = os.path.join(link, "interior_aliases.csv")
    if os.path.exists(ia):
        import csv
        for r in csv.DictReader(open(ia)):
            interiors[r["symbol"].split(":", 1)[-1] if r["symbol"].startswith("src:") else
                      mvplink.ident(r["symbol"]) or r["symbol"]] = r["inside"]
    rows = []
    for g in glist:
        va, size, win = g["va"], g["size"], g["win"]
        lo = bisect.bisect_left(ev, (va - 0x10000,))
        hi = bisect.bisect_left(ev, (va + win,))
        strong, weak = [], []
        for v, k, sz, ia, txt, kind, idx in ev[lo:hi]:
            off = v - va + k
            if not 0 <= off < win or (v < va and kind == "abs"):
                continue
            if v < va:        # base/arg evidence from a lower address: belongs to another global
                continue
            ext = off + sz
            xcu = INIT[0] <= ia < INIT[1]
            item = (ext, off, sz, ia, txt, kind + ("/xcu" if xcu else ""), idx)
            if kind == "abs" and v > va:
                weak.append(item)
            elif kind == "abs" and v == va and sz <= size:
                continue
            elif v - va >= size:
                # base/arg/copy evidence from an address past our size: the address of an undeclared neighbour
                # (or of a field of a bigger object); only the global's own address (or an interior one) is strong
                weak.append(item)
            else:
                strong.append(item)
        sx = max((e[0] for e in strong), default=0)
        wx = max((e[0] for e in weak), default=0)
        xb = [v for v in range(va, va + win) if 0 <= v - da["va"] < len(snap) and snap[v - da["va"]] and
              (v in xsites or v >= bss0)]
        xb_out = [v for v in xb if v - va >= size]
        xb_in = [v for v in xb if v - va < size]
        init = has_initialiser(g["src"], g["name"])
        our = g["map"]
        mine = [(v - our + k + sz, v - our + k, sz, ia, txt, "ours-" + kind, idx) for v, k, sz, ia, txt, kind, idx in
                oev[bisect.bisect_left(oev, (our,)):bisect.bisect_left(oev, (our + size,))]
                if v - our + k + sz > size and kind != "abs" and k < 0x10000]
        # (absolute accesses of ours past the object are NOT counted: the map has no symbols for file statics and
        # unnamed data, so "the gap to the next map symbol" is not padding; tried in mvploop62, 21 false rows)
        strong = mine + strong
        # UNDERSIZED-XCU needs strong evidence that the address is this global's (base/arg/copy access); XCU stores
        # past our size with only absolute accesses may be undeclared neighbours -> weak
        cls = ("OVERRUN-OURS" if mine else
               "interior" if g["name"] in interiors else
               "UNDERSIZED" if sx > size else
               # the placeholder shape: XCU writes a dword-or-wider value AT the global's own address and our
               # object is smaller than that store (a datadefs `char` for a float/struct)
               "UNDERSIZED-XCU" if xb_out and size < 4 and any(v - va < 4 for v in xb_out) and
               any(e[1] == 0 and e[2] > size for e in weak + strong if e[5].endswith("/xcu"))
               or xb_out and size < 4 and va in xsites and va + 3 in xsites else
               "weak" if wx > size or xb_out else
               "MISSING-INIT" if xb_in and init is False else "")
        if not cls:
            continue
        g.update(cls=cls, strong=sorted(strong, key=lambda e: -e[0]), weak=sorted(weak, key=lambda e: -e[0]),
                 ext=max(sx, wx), xcu=xb, xcu_out=xb_out, init=init,
                 xvals=snap[va - da["va"]:va - da["va"] + min(win, max(16, (max(xb) - va + 1) if xb else 0))]
                 if xb and va >= da["va"] else b"")
        rows.append(g)
    order = ["OVERRUN-OURS", "UNDERSIZED", "UNDERSIZED-XCU", "weak", "MISSING-INIT", "interior"]
    hits = [r for r in rows if r["cls"] in order[:3]]
    lines = [f"mvpsizecheck {link}: {len(glist)} src-defined globals with an original address; "
             + ", ".join(f"{c} {sum(1 for r in rows if r['cls'] == c)}" for c in order)
             + f"; sizes: " + ", ".join(f"{h} {sum(1 for g in glist if g['how'] == h)}"
                                         for h in ("decor", "probe", "probe(stale)", "gap")),
             "UNDERSIZED = the original reads/writes past our size through the global's own address (base+offset,"
             " a callee's reads off the passed address, struct copies). UNDERSIZED-XCU = the original's .CRT$XCU"
             " leaves non-zero bytes past our size. weak = only absolute accesses past our size (an undeclared"
             " neighbour, or a real overrun: check). MISSING-INIT = XCU sets it non-zero, our src definition has"
             " no initialiser (mvplink's mvp_xcusrc.obj patches it in the MVP link only).", ""]
    for c in order:
        sub = [r for r in rows if r["cls"] == c]
        if not sub:
            continue
        lines.append(f"== {c}: {len(sub)}")
        for r in sub[:list_n if c in ("weak", "MISSING-INIT") else len(sub)]:
            lines.append(f"  {r['name']:<34} orig {r['va']:#010x} ours size {r['size']:#x} ({r['how']}) "
                         f"orig extent {r['ext']:#x} window {r['win']:#x} gap {r['gap']:#x} init={r['init']} "
                         f"{os.path.relpath(r['src'], ROOT)}")
            for e in (r["strong"][:4] + r["weak"][:2 if r["strong"] else 3]):
                lines.append(f"      {e[5]:<9} {e[3]:#08x} +{e[1]:#x}/{e[2]}{' idx' if e[6] else ''}: {e[4]}")
            if r["xcu"]:
                lines.append(f"      xcu bytes +{min(r['xcu']) - r['va']:#x}..+{max(r['xcu']) - r['va']:#x} "
                             f"({len(r['xcu'])} non-zero, {len(r['xcu_out'])} past our size): "
                             f"{r['xvals'][:32].hex(' ', 4)}")
        if len(sub) > list_n and c in ("weak", "MISSING-INIT"):
            lines.append(f"  ... {len(sub) - list_n} more")
        lines.append("")
    text = "\n".join(lines) + "\n"
    for p in [os.path.join(link, "size_audit.txt")] + ([out] if out else []):
        os.makedirs(os.path.dirname(p), exist_ok=True)
        open(p, "w", encoding="utf-8").write(text)
    if not quiet:
        print(lines[0])
    return hits, rows


def warnings(hits):
    return [f"WARNING: undersized src global {r['name']} (orig {r['va']:#x}, ours {r['size']:#x} by {r['how']}, "
            f"original extent {max(r['ext'], (max(r['xcu_out']) - r['va'] + 1) if r['xcu_out'] else 0):#x}, "
            f"{r['cls']}, {os.path.relpath(r['src'], ROOT)}): give it the original's type/size (docs/RULES.md)"
            for r in hits]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--link", default=os.path.join(ROOT, "build", "mvp"), help="mvplink output directory")
    ap.add_argument("--out", default=None, help="report (default LINK/size_audit.txt + build/reports/size_audit.txt)")
    ap.add_argument("--no-probe", action="store_true", help="sizes from decoration + cache + map gap only (fast)")
    ap.add_argument("--rescan", action="store_true", help="rebuild build/map/size_refs.json")
    ap.add_argument("--list", type=int, default=60, help="rows listed per weak/MISSING-INIT class")
    ap.add_argument("--quiet", action="store_true")
    a = ap.parse_args()
    link = a.link if os.path.isabs(a.link) else os.path.join(ROOT, a.link)
    out = a.out or os.path.join(ROOT, "build", "reports", "size_audit.txt")
    hits, rows = audit(link, out, not a.no_probe, a.rescan, a.list, a.quiet)
    print("\n".join(warnings(hits)))
    print(f"report: {out}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
