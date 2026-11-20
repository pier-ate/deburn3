"""Alignment audit of the MVP link (tools/mvplink.py): src-defined globals that the original keeps 16- (or 8-)
byte aligned but our link does not.

usage: python tools/mvpaligncheck.py [--link DIR] [--out FILE] [--list N] [--quiet] [--rescan]

Why (docs/research/mvp-link.md, Rounds 35, 57 and 60): the original code reads some globals with aligned SSE
instructions (movaps through a CVec4 cast, addps xmm, m128, ...). Those fault with #GP when the address is not
16-byte aligned. The blobs (mvplink) keep the original's address mod 32, so blob-carried data is safe; but every
global our src DEFINES is placed by our linker, at its type's natural alignment (4 for a float array). LTCG drops
__declspec(align(16)) on a /GL variable's definition; it is kept on the type (docs/RULES.md, round 57).

What it does:
1. Our src-defined data symbols: every symbol of the link map (DIR/default.map) that comes from a src object and
   is data (mvplink.classify), whose name has an original address (mvplink.load_name_maps: config/symbols.csv,
   datadefs, address comments). Size = min(gap to the next known original data address, gap to the next symbol
   of our map, 64 KB).
2. Our run-time VA: map VA translated through the section tables (PE section -> XBE section of the same name);
   imagebld relays the sections out, so the map VA and the run-time VA can differ (by a multiple of 16 in
   practice, but the tool checks).
3. Evidence: one capstone pass over the original's code (function starts from harness.original_function_starts,
   each disassembled to the next start) collects every instruction with an `xmmword ptr` memory operand that
   requires alignment (all legacy-SSE m128 forms except movups/movupd/movdqu/lddqu). The referenced address is
   the displacement when it lies in .rdata/.data/.bss, or, for [reg+disp] with a small disp, the immediate of the
   last `mov reg, imm32` / `lea reg, [imm32]` within the 12 preceding instructions of the same function (a
   cheap base tracker; it misses pointers loaded from memory). Cached in build/map/sse_refs.json (keyed by the
   original XBE's size and mtime).
4. A global is a HIT when an aligned-SSE reference falls inside it and our VA - original VA is not 0 mod 16 (so the
   accessed address is misaligned in our image). It is listed as "misaligned16" when the original address is
   16-aligned and ours isn't (no SSE evidence: likely harmless), "misaligned8" for 8 / not 8.

Output: --out (default DIR/align_audit.txt, and build/reports/align_audit.txt when DIR is the default) with HITs
first (each with up to 4 referencing instructions), then the other lists. The exit code is always 0; mvplink
calls audit() after a link and prints a WARNING line per HIT (it never fails the link).
Read-only on the link.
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
UNALIGNED_OK = {"movups", "movupd", "movdqu", "lddqu"}
DATA_LO, DATA_HI = 0x36B7C0, 0x780000      # original .rdata .. end of .data/.bss (bss included)
RX_MEM = re.compile(r"xmmword ptr \[([^\]]+)\]")
RX_SETBASE = re.compile(r"^(?:mov|lea) (e[a-ds][xip]|e[sd]i), (?:dword ptr )?\[?(0x[0-9a-f]+)\]?$")


# HIT-arg rows checked by hand and found harmless: name -> reason (mvploop60). The escape heuristic ties an
# address to the next call and to ANY register-based aligned-SSE access in the callee, so verify each new row.
ARG_OK = {
    "g_carArrowSize": "CFeSprite::SetImage 0x1C19A0 gets it in ECX (size) and copies it with dword moves; its "
                      "movaps [edx] reads the colour argument [ebp+0x10]",
    "g_fe_56D810": "0xECB60's only aligned access is a store into the widget (movaps [eax+0x10], xmm0 computed)",
    "g_fxTable60DFD0": "0x187E40 / 0x188600 read the table with movss only; the movaps are on the CVec4 arguments",
    "g_envSunKeys": "0x189C40 reads the keys (EAX/ECX) with dword moves and movss; its movaps [eax] at 0x189D0B is "
                    "on a stack local (lea eax, [esp+0x18])",
}


def _sections_pe(path):
    d = open(path, "rb").read()
    pe = struct.unpack_from("<I", d, 0x3C)[0]
    nsec, opt = struct.unpack_from("<H", d, pe + 6)[0], struct.unpack_from("<H", d, pe + 20)[0]
    base = struct.unpack_from("<I", d, pe + 24 + 28)[0]
    out = []
    for k in range(nsec):
        o = pe + 24 + opt + 40 * k
        name = d[o:o + 8].rstrip(b"\0").decode("latin1")
        vsize, rva = struct.unpack_from("<II", d, o + 8)
        out.append((name, base + rva, vsize, struct.unpack_from("<I", d, o + 36)[0]))
    return out


RX_ESCAPE = re.compile(r"^(?:push (0x[0-9a-f]+)|mov e[a-ds][xip], (0x[0-9a-f]+)|mov e[sd]i, (0x[0-9a-f]+)|"
                       r"lea e\w\w, \[(0x[0-9a-f]+)\])$")


def scan_code(blob, base, starts, lo, hi):
    """One capstone pass over code bytes `blob` at VA `base`, function by function (sorted `starts`).
    Returns (refs, escapes, regsse):
      refs    [(data va, insn va, text)]: aligned-SSE accesses resolved to an address in [lo, hi)
      escapes [(data va, insn va, callee or 0)]: the address of a datum as an immediate (push imm32, mov reg,
              imm32, lea reg, [imm32]) followed by a direct call within 10 instructions (callee VA)
      regsse  {function start: n}: aligned-SSE accesses through a register base the tracker could not resolve
              (arguments, loaded pointers): a callee that receives an escaped address may use it this way."""
    import capstone
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    refs, escapes, regsse = [], [], {}
    end_all = base + len(blob)
    for i, s in enumerate(starts):
        e = starts[i + 1] if i + 1 < len(starts) else end_all
        if e - s > 0x20000:
            e = s + 0x20000
        hist, pend = [], []
        for addr, size, mn, ops in md.disasm_lite(blob[s - base:e - base], s):
            ins = f"{mn} {ops}"
            me = RX_ESCAPE.match(ins)
            if me:
                v = int(next(g for g in me.groups() if g), 16)
                if lo <= v < hi:
                    pend.append([v, addr, 10])
            if mn == "call" and pend:
                tgt = int(ops, 16) if re.fullmatch(r"0x[0-9a-f]+", ops) else 0
                escapes.extend((v, a, tgt) for v, a, _ in pend)
                pend = []
            for p in pend:
                p[2] -= 1
            pend = [p for p in pend if p[2] > 0]
            if "xmmword ptr" in ops and mn not in UNALIGNED_OK:
                m = RX_MEM.search(ops)
                tgt = None
                if m:
                    parts = [p.strip() for p in m.group(1).replace("- ", "+ -").split("+")]
                    disp = 0
                    regs = []
                    for p in parts:
                        if re.fullmatch(r"-?0x[0-9a-f]+|-?\d+", p):
                            disp += int(p, 0)
                        else:
                            regs.append(p)
                    if lo <= disp < hi:
                        tgt = disp
                    elif len(regs) == 1 and "*" not in regs[0] and 0 <= disp < 0x10000:
                        for hmn, hreg, himm in reversed(hist):
                            if hreg == regs[0]:
                                if himm is not None and lo <= himm < hi:
                                    tgt = himm + disp
                                break
                    if tgt is None and regs and not any(r in ("esp", "ebp") for r in regs):
                        regsse[s] = regsse.get(s, 0) + 1
                if tgt is not None:
                    refs.append((tgt, addr, ins))
            # base tracker: last write of each register (only mov/lea imm32 give a value)
            m2 = RX_SETBASE.match(ins)
            if m2 and mn == "mov" and "[" in ops:
                m2 = None     # mov reg, [imm]: a load, not an address
            if m2:
                hist.append((mn, m2.group(1), int(m2.group(2), 16)))
            else:
                dst = ops.split(",")[0].strip() if ops else ""
                if re.fullmatch(r"e[a-ds][xip]|e[sd]i", dst):
                    hist.append((mn, dst, None))
            if len(hist) > 12:
                hist.pop(0)
    return refs, escapes, regsse


def orig_scan(rescan=False):
    """scan_code over the original .text (function starts: harness.original_function_starts), cached in
    build/map/sse_refs.json keyed by the XBE's size and mtime."""
    from xbe import Xbe
    import harness
    xp = repo_paths.orig("default.xbe")
    key = f"v2:{os.path.getsize(xp)}:{int(os.path.getmtime(xp))}"
    cache = os.path.join(ROOT, "build", "map", "sse_refs.json")
    if not rescan and os.path.exists(cache):
        c = json.load(open(cache))
        if c.get("key") == key:
            return ([tuple(r) for r in c["refs"]], [tuple(r) for r in c["escapes"]],
                    {int(k): v for k, v in c["regsse"].items()})
    x = Xbe(xp)
    t = x.section(".text")
    starts = sorted(s for s in harness.original_function_starts() if t["va"] <= s < t["va"] + t["vsize"])
    refs, escapes, regsse = scan_code(x.read_va(t["va"], t["vsize"]), t["va"], starts, DATA_LO, DATA_HI)
    os.makedirs(os.path.dirname(cache), exist_ok=True)
    json.dump(dict(key=key, refs=refs, escapes=escapes, regsse=regsse), open(cache, "w"))
    return refs, escapes, regsse


def our_scan(exe, mapf, lo, hi):
    """scan_code over our linked PE's executable sections; function starts = every map symbol inside them."""
    d = open(exe, "rb").read()
    pe = struct.unpack_from("<I", d, 0x3C)[0]
    nsec, opt = struct.unpack_from("<H", d, pe + 6)[0], struct.unpack_from("<H", d, pe + 20)[0]
    base = struct.unpack_from("<I", d, pe + 24 + 28)[0]
    import harness
    allsyms = sorted(set(harness.map_symbols(mapf).values()))
    refs, escapes, regsse = [], [], {}
    for k in range(nsec):
        o = pe + 24 + opt + 40 * k
        vsize, rva, rsize, raw, = struct.unpack_from("<IIII", d, o + 8)
        ch = struct.unpack_from("<I", d, o + 36)[0]
        if not ch & 0x20000000:      # IMAGE_SCN_MEM_EXECUTE
            continue
        sva, n = base + rva, min(vsize, rsize)
        starts = [v for v in allsyms[bisect.bisect_left(allsyms, sva):bisect.bisect_left(allsyms, sva + n)]]
        if not starts or starts[0] != sva:
            starts.insert(0, sva)
        r, e, g = scan_code(d[raw:raw + n], sva, starts, lo, hi)
        refs += r
        escapes += e
        regsse.update(g)
    return refs, escapes, regsse


def audit(link, out=None, list_n=40, rescan=False, quiet=False, our_check=True):
    """Run the audit on a link directory; returns (hits, rows) and writes the report. Never raises on a missing
    input: returns ([], []) with a printed note."""
    import mvplink
    from xbe import Xbe
    import harness
    import ltcgfull
    mapf, exe, xbe = (os.path.join(link, f) for f in ("default.map", "default.exe", "default.xbe"))
    if not all(os.path.exists(p) for p in (mapf, exe)):
        print(f"  mvpaligncheck: {link} has no default.map/default.exe; skipped")
        return [], []
    syms = harness.map_symbols(mapf)
    objof = ltcgfull.map_objects(mapf)
    src_objs = {os.path.basename(p) for p in os.listdir(os.path.join(link, "obj"))} \
        if os.path.isdir(os.path.join(link, "obj")) else None
    _, datas = mvplink.load_name_maps()
    # PE -> XBE section translation
    pe_secs = _sections_pe(exe)
    xbe_secs = {s["name"]: s["va"] for s in Xbe(xbe).sections} if os.path.exists(xbe) else {}

    def runtime(va):
        for name, sva, vs, _ch in pe_secs:
            if sva <= va < sva + max(vs, 1):
                return va - sva + xbe_secs.get(name, sva), name
        return va, "?"
    bounds = sorted(set(datas.values()))
    ours = sorted(set(syms.values()))
    refs, escs, regsse = orig_scan(rescan)
    dlo = min((sva for name, sva, vs, ch in pe_secs if not ch & 0x20000000), default=0)
    dhi = max(sva + vs for name, sva, vs, ch in pe_secs)
    orefs, oescs, oregsse = our_scan(exe, mapf, dlo, dhi) if our_check else ([], [], {})
    refs.sort()
    escs.sort()
    orefs.sort()
    oescs.sort()

    def window(lst, a, b):
        return lst[bisect.bisect_left(lst, (a,)):bisect.bisect_left(lst, (b,))]
    rows = []
    seen = set()
    for sym, our_map in sorted(syms.items(), key=lambda kv: kv[1]):
        obj = objof.get(sym, "")
        if src_objs is not None and obj not in src_objs:
            continue
        if src_objs is None and (":" in obj or not obj.endswith(".obj") or obj.startswith(("mvp_", "blob"))):
            continue
        if mvplink.classify(sym) not in ("data", "cdata") or sym.startswith("??_"):
            continue
        name = mvplink.ident(sym)
        va = datas.get(name) if name else None
        if va is None or not DATA_LO <= va < DATA_HI or (va, sym) in seen:
            continue
        seen.add((va, sym))
        i = bisect.bisect_right(bounds, va)
        j = bisect.bisect_right(ours, our_map)
        n = min(bounds[i] - va if i < len(bounds) else 0x10000, ours[j] - our_map if j < len(ours) else 0x10000,
                0x10000)
        n = max(n, 4)
        ours_rt, sec = runtime(our_map)
        nn = min(n, ours[j] - our_map if j < len(ours) else n)
        # evidence lines: (where, insn va, offset in the global, text, bad?)
        ev = []
        for tgt, ia, txt in window(refs, va, va + n):
            ev.append(("orig", ia, tgt - va, txt, (ours_rt + tgt - va) % 16 != 0))
        for tgt, ia, txt in window(orefs, our_map, our_map + nn):
            ev.append(("ours", ia, tgt - our_map, txt, runtime(tgt)[0] % 16 != 0))
        for v, ia, callee in window(escs, va, va + n):
            if regsse.get(callee) and v % 16 == 0:
                ev.append(("orig-arg", ia, v - va, f"address passed to {callee:#x} ({regsse[callee]} aligned-SSE "
                           f"accesses through registers)", (ours_rt + v - va) % 16 != 0))
        for v, ia, callee in window(oescs, our_map, our_map + nn):
            if oregsse.get(callee) and runtime(v)[0] % 16 and (va + v - our_map) % 16 == 0:
                ev.append(("ours-arg", ia, v - our_map, f"address passed to {callee:#x} ({oregsse[callee]} "
                           f"aligned-SSE accesses through registers)", True))
        direct = [e for e in ev if e[0] in ("orig", "ours")]
        cls = ("HIT" if any(e[4] for e in direct) else
               "arg-ok" if any(e[4] for e in ev) and name in ARG_OK else
               "HIT-arg" if any(e[4] for e in ev) else
               "sse-ok" if direct else
               "misaligned16" if va % 16 == 0 and ours_rt % 16 else
               "misaligned8" if va % 8 == 0 and ours_rt % 8 else "")
        if cls:
            ev.sort(key=lambda e: (not e[4], e[0]))
            rows.append(dict(cls=cls, name=name, sym=sym, va=va, ours=ours_rt, map=our_map, sec=sec, size=n,
                             obj=obj, refs=ev))
    hits = [r for r in rows if r["cls"] in ("HIT", "HIT-arg")]
    order = ["HIT", "HIT-arg", "arg-ok", "misaligned16", "misaligned8", "sse-ok"]
    for r in rows:
        if r["cls"] == "arg-ok":
            r["obj"] += f"  [ARG_OK: {ARG_OK[r['name']]}]"
    lines = [f"mvpaligncheck {link}: aligned-SSE data references: original {len(refs)} (+{len(escs)} escaped "
             f"addresses), ours {len(orefs)}; "
             + ", ".join(f"{c} {sum(1 for r in rows if r['cls'] == c)}" for c in order),
             "HIT = an aligned-SSE access (original code, or our linked code) falls in the src-defined global at an "
             "address that is not 16-aligned in our image: #GP when it runs. HIT-arg = the global's address is "
             "passed to a function that does aligned-SSE accesses through registers (DrawScrapes 0x453F0 shape), "
             "16-aligned in the original, not in ours. sse-ok = SSE-accessed and aligned. misaligned16/8 = "
             "alignment lost, no SSE evidence found (check the type: a CVec4 member read through a pointer).", ""]
    for c in order:
        sub = [r for r in rows if r["cls"] == c]
        if not sub:
            continue
        lines.append(f"== {c}: {len(sub)}" + ("  (verified harmless by hand: ARG_OK in the tool)"
                                               if c == "arg-ok" else ""))
        for r in sub[:list_n if not c.startswith("HIT") else len(sub)]:
            lines.append(f"  {r['name']:<32} orig {r['va']:#010x} ours {r['ours']:#010x} (map {r['map']:#010x} "
                         f"{r['sec']}) size<={r['size']:#x} {r['obj']}")
            for where, ia, off, txt, bad in r["refs"][:5]:
                lines.append(f"      {'BAD ' if bad else '    '}{where:<8} {ia:#08x} +{off:#x}: {txt}")
            if len(r["refs"]) > 5:
                lines.append(f"      ... {len(r['refs']) - 5} more references")
        if len(sub) > list_n and not c.startswith("HIT"):
            lines.append(f"  ... {len(sub) - list_n} more")
        lines.append("")
    text = "\n".join(lines) + "\n"
    outs = [os.path.join(link, "align_audit.txt")] + ([out] if out else [])
    for p in outs:
        os.makedirs(os.path.dirname(p), exist_ok=True)
        open(p, "w", encoding="utf-8").write(text)
    if not quiet:
        print(lines[0])
    return hits, rows


def warnings(hits):
    """One WARNING line per hit (mvplink prints these after the link)."""
    return [f"WARNING: misaligned SSE global {r['name']} (orig {r['va']:#x}, ours {r['ours']:#x}, "
            f"{r['cls']}, {r['obj']}): give the TYPE __declspec(align(16)) (docs/RULES.md)" for r in hits]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--link", default=os.path.join(ROOT, "build", "mvp"), help="mvplink output directory")
    ap.add_argument("--out", default=None, help="report path (default LINK/align_audit.txt and "
                                                "build/reports/align_audit.txt)")
    ap.add_argument("--list", type=int, default=40, help="rows per non-HIT class")
    ap.add_argument("--rescan", action="store_true", help="rebuild build/map/sse_refs.json")
    ap.add_argument("--quiet", action="store_true")
    a = ap.parse_args()
    link = a.link if os.path.isabs(a.link) else os.path.join(ROOT, a.link)
    out = a.out or os.path.join(ROOT, "build", "reports", "align_audit.txt")
    hits, rows = audit(link, out, a.list, a.rescan, a.quiet)
    print("\n".join(warnings(hits)))
    print(f"report: {out}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
