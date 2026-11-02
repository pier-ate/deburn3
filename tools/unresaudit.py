"""Unresolved symbols in the harness links, per src TU (esc350).

Harness drivers often link with `// HARNESS-LINK: /FORCE:UNRESOLVED`. An unresolved callee then becomes a call to
the image base (0x10000000) that LTCG compiles as an opaque external call, with whatever convention the caller
guessed: register params of the real callee arrive on the stack, its clobbers are unknown, and the caller's code is
silently distorted. esc348: surfaces' SetCarMatrix stayed unresolved because one harness file declared
`struct CVtCar;` and the driver defined it with `class CVtCar` (different decoration); fixing it took 0x114730
from 192 to 159.

This tool relinks the LAST harness objects of each TU (build/harness/src__<tu>/caseN.obj, exactly as many as the
TU's current file set has: stale caseN.obj from older, larger file sets stay in the build dir and would hide real
unresolved symbols, esc335). Nothing is recompiled; run tools/progress.py first so the objects are current (a TU
whose objects are older than its files is flagged STALE). Two scratch links per TU, in build/unresaudit/<tu>/:
  A  /OPT:NOREF /FORCE:UNRESOLVED: the unresolved list and every symbol the file set defines (map publics+statics);
  B  the harness's own flags (/OPT:REF, HARNESS-LINK /d2 etc.) with each unresolved symbol given its own stub
     address (/ALTERNATENAME:sym=_unres_N, stubs from a non-/GL object), so each reference in the built code can be
     attributed to the function that contains it after LTCG inlining.

Classes (column `class`):
  MANGLE   a defined symbol in the file set has the same qualified name but a different decoration; `detail` names
           what differs (class/struct, const, callconv, linkage C/C++, types) and `defined` gives the definition.
           Fix: make the declarations agree (the src/include declaration is authoritative).
  MISSING  nothing in the file set defines it. `hint` lists other TUs whose harness file sets define it (src = that
           TU's own source defines it). Fix: a game-shaped stand-in (esc330/333/335: distinct sink globals, library
           code in .nogl.cpp, leaves stay leaves), one at a time, keeping what scores.
  kind     CODE / DATA (from the decoration; for C names from how the code uses it).
  live     yes = referenced in the built code after LTCG (it can distort codegen); no = only in the IL (inlined away
           or dead), harmless.
Referencing functions: `nonmatching` / `matching` = the TU's annotated targets (status from build/progress.json),
`other` = stand-ins, drivers, HarnessEntry (an unresolved callee of a stand-in also distorts its callers' view).

usage: python tools/unresaudit.py [tu-substr ...] [--jobs 6] [--live] [--va 0x..]
  -> build/reports/unresaudit.tsv (one row per TU x symbol) and a summary on stdout.
"""
import argparse
import concurrent.futures
import ctypes
import glob
import json
import os
import re
import struct
import sys

import capstone

sys.path.insert(0, os.path.dirname(__file__))
import harness  # noqa: E402
import progress  # noqa: E402
import xdk  # noqa: E402

ROOT = xdk.ROOT
OUT = os.path.join(ROOT, "build", "unresaudit")
REPORT = os.path.join(ROOT, "build", "reports", "unresaudit.tsv")
NSTUB = 1024
_UNRES = re.compile(r'unresolved external symbol (?:"([^"]+)" \((\S+)\)|(\S+))')
_MAPLINE = re.compile(r"\s*([0-9a-f]{4}):([0-9a-f]{8})\s+(\S+)\s+([0-9a-f]{8})\s+(f?)\s*(i?)\s+(\S+)\s*$")


def undecorate(sym):
    """MSVC undecorated form via dbghelp (C names returned as is)."""
    if not sym.startswith("?"):
        return sym
    try:
        buf = ctypes.create_string_buffer(2048)
        n = ctypes.windll.dbghelp.UnDecorateSymbolName(sym.encode(), buf, 2048, 0)
        return buf.value[:n].decode(errors="replace") if n else sym
    except (AttributeError, OSError):
        return sym


def qualname(sym):
    """Qualified-name key independent of the decoration: ?f@B@A@@... -> A::B::f, _f / _f@8 / @f@8 -> f."""
    if sym.startswith("?"):
        if sym.startswith("??"):
            m = re.match(r"\?(\?\w|\?_\w)([^@]*(?:@[^@]+)*)@@", sym)
            return ("?" + m.group(1) + "::" + m.group(2)) if m else sym
        m = re.match(r"\?([^@]+(?:@[^@]+)*)@@", sym)
        if not m:
            return sym
        return "::".join(reversed(m.group(1).split("@")))
    m = re.match(r"[_@]?([A-Za-z_$][\w$]*?)(?:@\d+)?$", sym)
    return m.group(1) if m else sym


def kind_of(sym):
    if sym.startswith("?"):
        m = re.match(r"\?[^@]+(?:@[^@]+)*@@(.)", sym)
        return "DATA" if m and m.group(1) in "0123456789" else "CODE"
    return "CODE" if sym.startswith("@") or re.search(r"@\d+$", sym) else "?"


def mangle_detail(want, have):
    """What differs between two undecorated names."""
    a, b = undecorate(want), undecorate(have)
    out = []
    if not want.startswith("?") or not have.startswith("?"):
        return "linkage(C/C++)"
    ta, tb = re.findall(r"\w+|\S", a), re.findall(r"\w+|\S", b)
    sa, sb = set(ta), set(tb)
    if {"class", "struct", "union"} & (sa ^ sb):
        out.append("class/struct")
    if "const" in (sa ^ sb) or ta.count("const") != tb.count("const"):
        out.append("const")
    if "volatile" in (sa ^ sb):
        out.append("volatile")
    cc = {"__cdecl", "__stdcall", "__fastcall", "__thiscall"}
    if (cc & sa) != (cc & sb):
        out.append("callconv")
    if ("static" in sa) != ("static" in sb) or ("virtual" in sa) != ("virtual" in sb):
        out.append("static/virtual")
    rest = [t for t in ta if t not in ("class", "struct", "union", "const")]
    rest2 = [t for t in tb if t not in ("class", "struct", "union", "const")]
    if rest != rest2 and not out:
        out.append("types")
    return ",".join(out) or "types"


def read_map(mapf):
    """[(name, addr, is_func, obj)] from a link map (publics and statics)."""
    out = []
    if not os.path.exists(mapf):
        return out
    for line in open(mapf, errors="replace"):
        m = _MAPLINE.match(line)
        if m and m.group(1) != "0000":
            out.append((m.group(3), int(m.group(4), 16), m.group(5) == "f", m.group(7)))
    return out


def link(args, rsp):
    with open(rsp, "w") as f:
        f.write("\n".join(f'"{a}"' for a in args) + "\n")
    return xdk.run("link", [f"@{rsp}"], capture_output=True, text=True)


def stub_obj():
    os.makedirs(OUT, exist_ok=True)
    o = os.path.join(OUT, "stubs.obj")
    if os.path.exists(o):
        return o
    c = os.path.join(OUT, "stubs.c")
    with open(c, "w") as f:
        for i in range(NSTUB):
            f.write(f"char unres_{i}[16] = {{1}};\n")
    r = xdk.run("cl", ["/nologo", "/c", "/O1", c, f"/Fo{o}"], capture_output=True, text=True)
    if r.returncode:
        sys.exit(r.stdout + r.stderr)
    return o


def sections(dll):
    d = open(dll, "rb").read()
    pe = struct.unpack_from("<I", d, 0x3C)[0]
    nsec = struct.unpack_from("<H", d, pe + 6)[0]
    opt = struct.unpack_from("<H", d, pe + 20)[0]
    base = struct.unpack_from("<I", d, pe + 24 + 28)[0]
    sh = pe + 24 + opt
    out = []
    for i in range(nsec):
        name = d[sh + i * 40:sh + i * 40 + 8].rstrip(b"\0").decode()
        vsz, va, rsz, raw = struct.unpack_from("<4I", d, sh + i * 40 + 8)
        out.append((name, base + va, d[raw:raw + min(rsz, vsz) if vsz else rsz]))
    return out


def audit_tu(src):
    rel, files = progress.tu_files(src)
    tu = os.path.splitext(rel)[0].replace(os.sep, "/")
    hdir = os.path.join(ROOT, "build", "harness", "src__" + tu.replace("/", "__"))
    objs = [os.path.join(hdir, "case.obj" if i == 0 else f"case{i}.obj") for i in range(len(files))]
    support = os.path.join(hdir, "support.lib")
    res = {"tu": tu, "rows": [], "defs": [], "error": None, "stale": False}
    if not all(os.path.exists(o) for o in objs + [support]):
        res["error"] = "no harness objects (run tools/progress.py)"
        return res
    res["stale"] = any(os.path.getmtime(f) > os.path.getmtime(o) for f, o in zip(files, objs))
    wd = os.path.join(OUT, tu.replace("/", "__"))
    os.makedirs(wd, exist_ok=True)
    try:
        extra = [f for f in harness.link_flags(files) if not f.upper().startswith("/FORCE")]
    except OSError:
        extra = []
    base = ["/nologo", "/DLL", "/NOENTRY", "/NODEFAULTLIB", "/LTCG", "/FORCE:UNRESOLVED"]
    # A: NOREF -> definitions + unresolved list
    ra = link(base + ["/OPT:NOREF", f"/MAP:{wd}/a.map", f"/OUT:{wd}/a.dll", *objs, support], os.path.join(wd, "a.rsp"))
    text = ra.stdout + ra.stderr
    if not os.path.exists(os.path.join(wd, "a.map")) or "fatal error" in text:
        res["error"] = "link A failed: " + " ".join(re.findall(r"fatal error \w+: [^\r\n]*", text))[:300]
        return res
    defs = read_map(os.path.join(wd, "a.map"))
    res["defs"] = [(n, obj) for n, _, _, obj in defs]
    unres = {}
    for m in _UNRES.finditer(text):
        dec = m.group(2) or m.group(3)
        unres.setdefault(dec, m.group(1) or dec)
    if not unres:
        return res
    order = sorted(unres)[:NSTUB]
    alt = [f"/ALTERNATENAME:{s}=_unres_{i}" for i, s in enumerate(order)]
    rb = link(base + ["/OPT:REF", f"/MAP:{wd}/b.map", f"/OUT:{wd}/b.dll", *extra, *alt, *objs, support, stub_obj()],
              os.path.join(wd, "b.rsp"))
    mb = read_map(os.path.join(wd, "b.map"))
    stubaddr = {}
    for n, a, _, _ in mb:
        m = re.match(r"_unres_(\d+)$", n)
        if m and int(m.group(1)) < len(order):
            stubaddr[a] = order[int(m.group(1))]
    still = {m.group(2) or m.group(3) for m in _UNRES.finditer(rb.stdout + rb.stderr)}
    refs = {s: set() for s in order}
    if os.path.exists(os.path.join(wd, "b.dll")) and stubaddr:
        funcs = sorted((a, n) for n, a, f, _ in mb if f)
        secs = sections(os.path.join(wd, "b.dll"))
        md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
        md.detail = True
        for name, va, data in secs:
            if name == ".text":
                starts = [a for a, _ in funcs]
                for k, (fa, fn) in enumerate(funcs):
                    end = starts[k + 1] if k + 1 < len(starts) else va + len(data)
                    if not va <= fa < va + len(data):
                        continue
                    for ins in md.disasm(data[fa - va:end - va], fa):
                        for op in ins.operands:
                            v = op.imm if op.type == capstone.x86.X86_OP_IMM else (
                                op.mem.disp & 0xFFFFFFFF if op.type == capstone.x86.X86_OP_MEM else None)
                            if v is not None:
                                for sa in (v, ):
                                    for st in range(sa - 15, sa + 1):
                                        if st in stubaddr:
                                            refs[stubaddr[st]].add(fn)
            elif name in (".rdata", ".data"):
                for off in range(0, len(data) - 3, 4):
                    v = struct.unpack_from("<I", data, off)[0]
                    if v in stubaddr:
                        refs[stubaddr[v]].add(f"<{name}+{off:#x}>")
    # targets of this TU and their status
    led = json.load(open(progress.LEDGER)).get("files", {}).get(rel, {}).get("results", {}) \
        if os.path.exists(progress.LEDGER) else {}
    tsyms = {}
    names_b = [n for n, _, _, _ in mb]
    for va, sub in harness.find_targets(files):
        cand = [n for n in names_b if sub in n]
        if len(cand) > 1 and sub in names_b:
            cand = [sub]
        if len(cand) == 1:
            tsyms[cand[0]] = (int(va, 16), led.get(f"{int(va, 16):#010x}", "?"))
    defq = {}
    for n, _, _, obj in defs:
        defq.setdefault(qualname(n), []).append(n)
    for s in order:
        q = qualname(s)
        other = [d for d in defq.get(q, []) if d != s]
        if not other and not s.startswith("?"):
            other = [d for d in defs_by_short(defq, q) if d != s]
        cls = "MANGLE" if other else "MISSING"
        k = kind_of(s)
        fns = refs[s]
        if k == "?":
            k = "CODE" if any(not f.startswith("<") for f in fns) else "DATA"
        nm, mt, ot = [], [], []
        for f in sorted(fns):
            if f in tsyms:
                va, st = tsyms[f]
                (mt if st == "MATCH" else nm).append(f"{va:#x}")
            else:
                ot.append(f)
        res["rows"].append({
            "tu": tu, "symbol": s, "undecorated": unres[s], "kind": k, "class": cls,
            "detail": mangle_detail(s, other[0]) if other else "",
            "defined": other[0] if other else "",
            "live": "yes" if fns else ("?" if s in still else "no"),
            "nonmatching": nm, "matching": mt, "other": ot})
    return res


def defs_by_short(defq, q):
    out = []
    for k, v in defq.items():
        if k == q or k.endswith("::" + q):
            out += v
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("tus", nargs="*", help="TU path substrings (default: every src TU)")
    ap.add_argument("--jobs", type=int, default=6)
    ap.add_argument("--live", action="store_true", help="print only symbols referenced in the built code")
    ap.add_argument("--va", help="only rows whose referencing functions include this VA")
    args = ap.parse_args()
    srcs = sorted(glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True))
    if args.tus:
        srcs = [s for s in srcs if any(t.replace("\\", "/") in s.replace("\\", "/") for t in args.tus)]
    stub_obj()
    with concurrent.futures.ThreadPoolExecutor(args.jobs) as ex:
        results = list(ex.map(audit_tu, srcs))
    # where else is each symbol defined (other TUs' file sets; obj case.obj = that TU's src)
    where, srcq = {}, {}
    for r in results:
        for n, obj in r["defs"]:
            where.setdefault(n, set()).add(r["tu"] + (" (src)" if obj == "case.obj" else ""))
            if obj == "case.obj":
                srcq.setdefault(qualname(n), set()).add((n, r["tu"]))
    # game VA of every src-defined symbol (FUNCTION annotations), for the game_conv column
    srcva = {}
    for r in results:
        if not r["defs"]:
            continue
        names = [n for n, obj in r["defs"] if obj == "case.obj"]
        for va, sub in harness.find_targets([os.path.join(ROOT, "src", r["tu"] + ".cpp")]):
            cand = [n for n in names if sub in n]
            if len(cand) > 1 and sub in names:
                cand = [sub]
            if len(cand) == 1:
                srcva[cand[0]] = int(va, 16)
    img = None
    rows = []
    for r in results:
        for row in r["rows"]:
            row["game_conv"] = ""
            va = srcva.get(row["symbol"]) or srcva.get(row["defined"])
            if va and row["kind"] == "CODE":
                try:
                    import convprobe
                    img = img or convprobe.xbe_image()
                    c = convprobe.analyse(img, va)
                    leaf = not any(i.mnemonic == "call" for i in img.func(va))
                    # an unresolved callee is compiled as an opaque cdecl call: harmless only when the game's
                    # callee also takes everything on the stack and is not a leaf
                    row["game_conv"] = f"{va:#x} " + (convprobe.fmt_conv(c) if c else "?") + (" LEAF" if leaf else "")
                except Exception as e:  # noqa: BLE001 (diagnostic column only)
                    row["game_conv"] = f"{va:#x} ? ({type(e).__name__})"
            hint = sorted(where.get(row["symbol"], ()), key=lambda t: (not t.endswith("(src)"), t))
            row["hint"] = ", ".join(hint[:3]) + (f" +{len(hint) - 3}" if len(hint) > 3 else "")
            if row["class"] == "MISSING" and not any(h.endswith("(src)") for h in hint):
                # MANGLE-X: no src TU defines this decoration, but one defines the same qualified name with another
                # (the authoritative src declaration disagrees with this TU's; overloads can look the same: check)
                alt = sorted(srcq.get(qualname(row["symbol"]), ()))
                if alt:
                    row["class"], row["defined"] = "MANGLE-X", alt[0][0]
                    row["detail"] = mangle_detail(row["symbol"], alt[0][0])
                    row["hint"] = f"{alt[0][1]} (src)" + (f" +{len(alt) - 1}" if len(alt) > 1 else "")
            row["stale"] = "STALE" if r["stale"] else ""
            rows.append(row)
    if args.va:
        rows = [x for x in rows if f"{int(args.va, 16):#x}" in x["nonmatching"] + x["matching"]]
    os.makedirs(os.path.dirname(REPORT), exist_ok=True)
    cols = ["tu", "class", "kind", "live", "symbol", "undecorated", "detail", "defined", "nonmatching", "matching",
            "other", "game_conv", "hint", "stale"]
    lines = ["\t".join(" ".join(x[c]) if isinstance(x[c], list) else str(x[c]) for c in cols) for x in rows]
    if args.tus and os.path.exists(REPORT):
        # a filtered run replaces only the audited TUs' rows of the tree-wide report
        done = {r["tu"] for r in results}
        old = open(REPORT, encoding="utf-8").read().splitlines()[1:]
        lines = sorted([l for l in old if l.split("\t", 1)[0] not in done] + lines)
    with open(REPORT, "w", encoding="utf-8") as f:
        f.write("\t".join(cols) + "\n")
        f.write("".join(l + "\n" for l in lines))
    show = [x for x in rows if not args.live or x["live"] == "yes"]
    tot = {}
    for x in rows:
        key = (x["class"], x["kind"], x["live"])
        tot[key] = tot.get(key, 0) + 1
    for x in show:
        if x["live"] == "yes" or not args.live:
            print(f'{x["tu"]:40} {x["class"]:7} {x["kind"]:4} live={x["live"]:3} {x["undecorated"][:90]}'
                  + (f'  [{x["detail"]}]' if x["detail"] else "")
                  + (f'  NM:{" ".join(x["nonmatching"])}' if x["nonmatching"] else ""))
    for r in results:
        if r["error"]:
            print(f'{r["tu"]:40} ERROR {r["error"]}')
    print("totals (class kind live: n):", ", ".join(f"{c} {k} {l}: {n}" for (c, k, l), n in sorted(tot.items())))
    print(f"{len(rows)} rows in {sum(1 for r in results if r['rows'])} of {len(results)} TUs; "
          f"{sum(1 for r in results if r['stale'])} stale TUs -> {os.path.relpath(REPORT, ROOT)}")


if __name__ == "__main__":
    main()
