"""Unfaithful harness contexts behind final-link differences: esc227's four script checks as one tool (esc229).

usage: python tools/linkctx.py [--dir build/finallink_esc227] [--va 0x17AEC0 ...] [--all-differs] [--top 30]
                               [--out build/reports/linkctx.tsv]

Needs a final link with finaldiff output (DIR/finaldiff_funcs.csv, default.map, default.exe, default.retail.xbe,
src_va.csv). By default it looks at every function whose harness result is MATCH but whose final-link state is
`differs` (finalclass.py's A/B set); --all-differs takes every differing src function, --va a given list.

Kinds (final-link.md "esc227: B0 roots" and "esc229"):
  1+ COMDAT callee: our link keeps a scratch register (ECX/EDX, XMM1-7) live across `call X` (read after the call
     before any write, on the fall-through path up to the next call/jmp/ret) where the original's copy of the same
     function does not, for the same callee name. The game treats X as an out-of-line COMDAT (a header inline it
     never expands: callers assume EAX/ECX/EDX and every XMM clobbered); ours is a plain function whose real,
     smaller clobber set the link uses. Aggregated per callee: several flagged callers + a src definition that is
     not `inline` = move the body into a header as `inline __declspec(noinline)`, HEADER_INLINE in the src TU.
  1- the reverse: the original keeps a register across `call X` and ours does not (X is plain in the game but
     opaque/COMDAT/clobbering in our link, or X's convention differs).
  2  link-only escape: a global listed in a `void *volatile name[] = {...}` array in the function's TU harness
     files is named in the function's source, and no src file escapes it (`g_linkEscape*` arrays or any `&g_x`
     outside comments). Fix: `__declspec(selectany) void *volatile g_linkEscapeX[] = { &g_x };` in a src TU.
  3+ inline in harness, call in link: our copy calls X more often than the original; X's plain name is defined
     `inline` in some harness file (`inline`/`__forceinline` before the name) -> use a forceinline twin in src.
  3- the reverse: the original calls X more often than ours (src expands a function the game calls).
  5  callee swap: ours calls X n more times and the game calls Y n more times (a 3+ and a 3- of equal size):
     a different function in the same place (the harness masks addresses, so it can't see this): an out-of-line
     forwarder or wrapper the link kept (esc229: CSoundPlayer::Play -> PlayVoice 0x1CD8D0, 21 callers), a
     twin/alias of another name, or a wrong callee in src. `(TRAP)`: X has no definition in this link (a B3_MVP-only
     forwarder name such as CHudSprite::SetText or HudFlush): the caller should call the real function's name.
  4  pinned plain member: a PIN_METHOD / `= &C::M` member pointer in the TU's harness names a src function whose
     address is in no dword of the original XBE (not a vtable slot or pointer anywhere): the game may have it as
     a dead-base virtual (esc56), or the pin is unfaithful; listed when the function or one of its callers differs.
Output: TSV (kind, va, name, tu, detail) to --out; a summary per kind and the most-flagged callees are printed.
"""
import argparse
import bisect
import collections
import csv
import glob
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repo_paths  # noqa: E402
import capstone  # noqa: E402
from capstone import x86 as X  # noqa: E402
import constalias  # noqa: E402
import harness  # noqa: E402
import finallink  # noqa: E402
import finaldiff  # noqa: E402
from xbe import Xbe  # noqa: E402

ROOT = finaldiff.ROOT
MD = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
MD.detail = True
FUNC_RE = re.compile(r"^//\s*FUNCTION:\s*0x([0-9a-fA-F]+)", re.M)
ESC_RE = re.compile(r"void\s*\*\s*volatile\s+(\w+)\s*\[\s*\]\s*=\s*\{([^}]*)\}", re.S)
PIN_RE = re.compile(r"PIN_METHOD\(\s*(\w+)\s*,\s*(\w+)\s*,|=\s*&\s*(\w+)::(\w+)\s*;")
COMMENT_RE = re.compile(r"//[^\n]*|/\*.*?\*/", re.S)


def norm_reg(name):
    """Full register name: al/ax/eax -> eax, xmm kept; others unchanged."""
    m = {"al": "eax", "ah": "eax", "ax": "eax", "cl": "ecx", "ch": "ecx", "cx": "ecx",
         "dl": "edx", "dh": "edx", "dx": "edx"}
    return m.get(name, name)


TRACK = {"ecx", "edx"} | {f"xmm{i}" for i in range(1, 8)}


def disasm(img, va, end):
    """Detailed instructions of one function (extent from harness.func_insns)."""
    ins = harness.func_insns(img.read_va(va, end - va + 0x40), va, end)
    return ins


def rw(i):
    try:
        r, w = i.regs_access()
    except capstone.CsError:
        return set(), set()
    rs = {norm_reg(i.reg_name(x)) for x in r}
    ws = {norm_reg(i.reg_name(x)) for x in w}
    ops = i.operands
    # zeroing idioms read nothing
    if i.mnemonic in ("xor", "sub", "pxor", "xorps", "xorpd") and len(ops) == 2 and \
            ops[0].type == X.X86_OP_REG and ops[1].type == X.X86_OP_REG and ops[0].reg == ops[1].reg:
        rs.discard(norm_reg(i.reg_name(ops[0].reg)))
    # a full-register move/load does not read its destination
    if i.mnemonic in ("mov", "movss", "movaps", "movups", "movd", "lea", "movzx", "movsx", "cvtsi2ss",
                      "cvttss2si", "movq", "movlps", "movhps", "movsd") and ops and ops[0].type == X.X86_OP_REG:
        d = norm_reg(i.reg_name(ops[0].reg))
        if not (i.mnemonic in ("movss", "movlps", "movhps", "movsd") and ops[1].type == X.X86_OP_REG):
            if not any(o.type == X.X86_OP_REG and norm_reg(i.reg_name(o.reg)) == d for o in ops[1:]) and \
                    not any(o.type == X.X86_OP_MEM and d in (norm_reg(i.reg_name(o.mem.base)) if o.mem.base else "",
                                                           norm_reg(i.reg_name(o.mem.index)) if o.mem.index else "")
                            for o in ops[1:]):
                rs.discard(d)
    return rs, ws


def call_target(i):
    if i.mnemonic == "call" and i.operands and i.operands[0].type == X.X86_OP_IMM:
        return i.operands[0].imm
    return None


def kept_across(insns):
    """[(callee address, set of tracked registers read after the call before any write)]."""
    out = []
    for k, i in enumerate(insns):
        t = call_target(i)
        if t is None:
            continue
        live, dead = set(), set()
        for j in insns[k + 1:]:
            if j.mnemonic in ("call", "ret", "jmp", "int3"):
                if j.mnemonic == "jmp" or j.mnemonic == "call":
                    r, _w = rw(j)   # arguments read by the jmp/call itself
                    live |= {x for x in r if x in TRACK and x not in dead}
                break
            r, w = rw(j)
            live |= {x for x in r if x in TRACK and x not in dead}
            dead |= w
        out.append((t, live))
    return out


def plain(sym):
    """Unqualified function name of a mangled or plain symbol."""
    if sym.startswith("?"):
        s = sym[1:]
        if s.startswith("?"):
            return s[:3]
        return s.split("@")[0]
    return sym.lstrip("_").split("@")[0]


def src_functions():
    """{va: (path, text of the function's annotation block up to the next annotation)}."""
    out = {}
    for p in glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True):
        t = open(p, encoding="utf-8", errors="replace").read()
        ms = list(FUNC_RE.finditer(t))
        for k, m in enumerate(ms):
            e = ms[k + 1].start() if k + 1 < len(ms) else len(t)
            out[int(m.group(1), 16)] = (os.path.relpath(p, ROOT).replace("\\", "/"), t[m.start():e])
    return out


def harness_files(tu):
    """The harness files progress.py links for src/<dir>/<stem>.cpp, plus harness headers they include."""
    d, stem = os.path.split(tu[len("src/"):-len(".cpp")])
    hd = os.path.join(ROOT, "harness", d)
    files = sorted(glob.glob(os.path.join(hd, stem + ".*.cpp")))
    extra = set()
    for f in files:
        for inc in re.findall(r'#include\s+"([^"]+)"', open(f, encoding="utf-8", errors="replace").read()):
            for base in (os.path.dirname(f), os.path.join(ROOT, "harness")):
                p = os.path.normpath(os.path.join(base, inc))
                if p.startswith(os.path.join(ROOT, "harness")) and os.path.exists(p) and p.endswith(".h"):
                    extra.add(p)
    return files + sorted(extra)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--dir", default=os.path.join(ROOT, "build", "finallink_esc227"))
    ap.add_argument("--va", nargs="+")
    ap.add_argument("--all-differs", action="store_true")
    ap.add_argument("--top", type=int, default=30)
    ap.add_argument("--out", default=os.path.join(ROOT, "build", "reports", "linkctx.tsv"))
    a = ap.parse_args()
    D = a.dir
    rows = list(csv.DictReader(open(os.path.join(D, "finaldiff_funcs.csv"))))
    state = {int(r["va"], 16): r for r in rows}
    if a.va:
        want = [int(v, 16) for v in a.va]
    else:
        want = [int(r["va"], 16) for r in rows if r["kind"] == "src" and r["state"] == "differs"
                and (a.all_differs or r["harness"] == "MATCH")]
    orig = Xbe(repo_paths.orig("default.xbe"))
    ours = Xbe(os.path.join(D, "default.retail.xbe"))
    sn = {s["name"]: s for s in ours.sections}
    _base, pesecs = finaldiff.pe_sections(os.path.join(D, "default.exe"))
    delta = sn[".text"]["va"] - dict(pesecs)[".text"]
    syms = finaldiff.read_map(os.path.join(D, "default.map"), delta)
    addr = {s: v for v, s, _f, _o in syms}
    name_at = collections.defaultdict(list)
    for v, s, f, _o in syms:
        if f:
            name_at[v].append(s)
    tlo, thi = sn[".text"]["va"], sn[".text"]["va"] + sn[".text"]["vsize"]
    fstarts = sorted({v for v, s, f, o in syms if f and tlo <= v < thi} | {thi})
    src_va = {int(r["va"], 16): r["symbol"] for r in csv.DictReader(open(os.path.join(D, "src_va.csv")))}
    ends = dict(finallink.game_functions())
    srcf = src_functions()
    orig_dw = b"".join(orig.d[s["raw"]:s["raw"] + s["rsize"]] for s in orig.sections)
    cg = {}
    cgp = os.path.join(ROOT, "build", "finalclass_cg.json")
    if os.path.exists(cgp):
        import json
        cg = {int(k): set(v) for k, v in json.load(open(cgp)).items()}

    alias = {r["symbol"]: r["target"] for r in csv.DictReader(open(os.path.join(D, "aliases.csv")))}
    traps = set()
    tp = os.path.join(D, "traps.csv")
    if os.path.exists(tp):
        for line in open(tp, encoding="utf-8", errors="replace"):
            f = line.strip().split(",")
            if len(f) > 1:
                traps.add(f[1])

    def oname(t):
        """The original callee as the name our link gives its address (aliases resolved), so both sides compare."""
        s = src_va.get(t) or f"_f_{t:08x}"
        seen = set()
        while s not in addr and s in alias and s not in seen:
            seen.add(s)
            s = alias[s]
        return nname(addr[s]) if s in addr else s

    def nname(t):
        n = name_at.get(t)
        if not n:
            return f"?{t:#x}"
        for s in n:      # prefer the name finaldiff knows (the original's symbol)
            if s in addr and s in src_va.values():
                return s
        return n[0]

    # ---- src escapes and harness inline definitions (kinds 2, 3)
    src_escaped = set()
    for p in glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True):
        t = COMMENT_RE.sub("", open(p, encoding="utf-8", errors="replace").read())
        src_escaped |= set(re.findall(r"&\s*(g_\w+)", constalias.expand(t)))
    hinline = collections.defaultdict(set)
    for p in glob.glob(os.path.join(ROOT, "harness", "**", "*.*"), recursive=True):
        if not p.endswith((".cpp", ".h")):
            continue
        t = COMMENT_RE.sub("", open(p, encoding="utf-8", errors="replace").read())
        for m in re.finditer(r"\b(?:inline|__forceinline)\b[^;{}()]*?\b(?:\w+::)?(\w+)\s*\(", t):
            hinline[m.group(1)].add(os.path.relpath(p, ROOT).replace("\\", "/"))
    hcache = {}

    def tu_harness(tu):
        if tu not in hcache:
            esc, pins = set(), set()
            for f in harness_files(tu):
                t = COMMENT_RE.sub("", open(f, encoding="utf-8", errors="replace").read())
                for m in ESC_RE.finditer(t):
                    for it in m.group(2).split(","):
                        ids = re.findall(r"[A-Za-z_]\w*", it.replace("void", ""))
                        if ids:
                            esc.add(ids[-1] if not it.strip().startswith("&") else ids[0])
                for m in PIN_RE.finditer(t):
                    pins.add((m.group(1) or m.group(3), m.group(2) or m.group(4)))
            hcache[tu] = (esc, pins)
        return hcache[tu]

    out = []
    k1 = collections.defaultdict(set)
    k1r = collections.defaultdict(set)
    k3 = collections.defaultdict(set)
    k5 = collections.defaultdict(set)
    for va in want:
        name = src_va.get(va)
        if not name or name not in addr or va not in ends:
            continue
        tu = srcf.get(va, ("?", ""))[0]
        n = addr[name]
        nend = fstarts[bisect.bisect_right(fstarts, n)]
        oi = harness.func_insns(harness.orig_code(orig, va, ends[va]), va, ends[va])
        ni = harness.func_insns(ours.read_va(n, nend - n + 0x40), n, nend)
        # kind 1
        ok = collections.defaultdict(set)
        for t, live in kept_across(oi):
            ok[oname(t)] |= live
        nk = collections.defaultdict(set)
        for t, live in kept_across(ni):
            nk[nname(t)] |= live
        for c in sorted(set(ok) | set(nk)):
            more, less = nk[c] - ok[c], ok[c] - nk[c]
            if more and c in ok:
                out.append(("1+", va, name, tu, f"{c} keeps {','.join(sorted(more))}"))
                k1[c].add(va)
            if less and c in nk:
                out.append(("1-", va, name, tu, f"{c} game keeps {','.join(sorted(less))}"))
                k1r[c].add(va)
        # kind 3
        oc = collections.Counter(oname(t) for t in map(call_target, oi) if t is not None)
        nc = collections.Counter(nname(t) for t in map(call_target, ni) if t is not None)
        more = sorted(c for c in nc if nc[c] > oc[c])
        less = sorted(c for c in oc if oc[c] > nc[c])
        for c in more:      # kind 5: a call to another function in the same place
            for d in less:
                if nc[c] - oc[c] == oc[d] - nc[d]:
                    out.append(("5", va, name, tu, f"ours calls {c}{' (TRAP)' if c in traps else ''} where the "
                                                    f"game calls {d} ({nc[c] - oc[c]}x)"))
                    k5[(c, d)].add(va)
                    break
        for c in sorted(set(oc) | set(nc)):
            if nc[c] > oc[c]:
                h = hinline.get(plain(c))
                out.append(("3+", va, name, tu, f"{c} ours {nc[c]} game {oc[c]}"
                            + (f"; harness inline in {','.join(sorted(h)[:3])}" if h else "")))
                if h:
                    k3[c].add(va)
            elif oc[c] > nc[c]:
                out.append(("3-", va, name, tu, f"{c} ours {nc[c]} game {oc[c]}"))
        # kinds 2 and 4 need the TU
        if tu == "?":
            continue
        esc, pins = tu_harness(tu)
        body = COMMENT_RE.sub("", srcf[va][1])
        for g in sorted(esc - src_escaped):
            if re.search(r"\b%s\b" % re.escape(g), body):
                out.append(("2", va, name, tu, f"{g} escaped in harness, not in src"))
        callees = cg.get(va, set()) | {va}
        for cls, m in sorted(pins):
            pre = f"?{m}@{cls}@@"
            for t in callees:
                s = src_va.get(t)
                if s and s.startswith(pre) and struct.pack("<I", t) not in orig_dw:
                    out.append(("4", va, name, tu, f"pinned {cls}::{m} {t:#x} not address-taken in the XBE"))
    os.makedirs(os.path.dirname(a.out), exist_ok=True)
    with open(a.out, "w", encoding="utf-8") as f:
        f.write("kind\tva\tname\ttu\tdetail\n")
        for k, va, nm, tu, det in out:
            f.write(f"{k}\t{va:#x}\t{nm}\t{tu}\t{det}\n")
    cnt = collections.Counter(k for k, *_ in out)
    fn = collections.defaultdict(set)
    for k, va, *_ in out:
        fn[k].add(va)
    print(f"{len(want)} functions checked ({D}); rows -> {os.path.relpath(a.out, ROOT)}")
    for k in ("1+", "1-", "2", "3+", "3-", "4", "5"):
        print(f"  kind {k:2}: {cnt[k]:4} rows, {len(fn[k]):4} functions")
    print("kind 5 callee swaps (ours -> game) by functions:")
    for (c, d), s in sorted(k5.items(), key=lambda kv: -len(kv[1]))[:a.top]:
        print(f"  {len(s):3} {c}{' (TRAP: no definition in this link)' if c in traps else ''} -> {d}  "
              f"[{' '.join(hex(v) for v in sorted(s)[:8])}]")
    print("kind 1+ callees by flagged callers (COMDAT candidates):")
    for c, s in sorted(k1.items(), key=lambda kv: -len(kv[1]))[:a.top]:
        print(f"  {len(s):3} {c}  [{' '.join(hex(v) for v in sorted(s)[:8])}]")
    print("kind 1- callees by flagged callers:")
    for c, s in sorted(k1r.items(), key=lambda kv: -len(kv[1]))[:a.top]:
        print(f"  {len(s):3} {c}  [{' '.join(hex(v) for v in sorted(s)[:8])}]")
    print("kind 3+ callees defined inline in a harness file:")
    for c, s in sorted(k3.items(), key=lambda kv: -len(kv[1]))[:a.top]:
        print(f"  {len(s):3} {c}  [{' '.join(hex(v) for v in sorted(s)[:8])}]")
    g2 = collections.Counter(det.split()[0] for k, va, nm, tu, det in out if k == "2")
    print("kind 2 globals by functions:", ", ".join(f"{g} {c}" for g, c in g2.most_common(a.top)))


if __name__ == "__main__":
    main()
