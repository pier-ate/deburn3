"""nativerefs: (esc686) XDK CIL-library functions that the game's NATIVE code references.

d3d8ltcg.lib and xgraphicsltcg.lib are LTCG intermediate code: in the final link their functions get custom
register conventions like the game's own, EXCEPT the ones that non-LTCG code calls or takes the address of
(RenderWare 0x1D7030-0x20F9AE, the CRT, the other XDK sections, tables in .rdata/.data): those keep the
declared stdcall form. A whole-program link of src/ with the CIL libraries but without RenderWare
(tools/ltcgfull.py, $B3_LTCGFULL_LIBS) customises them all, e.g. D3DDevice_SetStreamSource 0x34EDB0 took its
stream number in EAX and every game caller lost a `push 0` (0x39140, 0x3A740, 0x3C790: esc686).

This tool lists the library functions (config/symbols.csv rows inside the XBE's D3D / XGRPH sections that
carry their decorated name) with at least one native reference in orig/default.xbe:
  call   an E8/E9 rel32 from code outside the game's LTCG regions and outside D3D/XGRPH,
  ptr    a 32-bit absolute pointer anywhere outside the game's LTCG code and outside D3D/XGRPH.
ltcgfull.py reads the written list and exports those names, which pins their conventions.

(esc693) The same holds for library DATA: RenderWare's inline D3D state setters reference D3D__DirtyFlags (99
times), D3D__RenderState and D3D__TextureState directly, so in the game those globals escape and a load of them is
not hoisted above a store through the device pointer (BeginShapeParticles 0x43020). symbols.csv `data` rows in
D3D / XGRPH whose notes start with the decorated C name are listed as `name  # data 0xVA ptrs=N` when the native
code references them; ltcgfull.py's native object takes their addresses too. D3D__pDevice has no native
reference and must stay unlisted (referencing it lost 0x32810, 0x3C810, 0x40660).

(m9l) A function with no call and one pointer is doubtful and written as a comment. All five such rows of the first
list were false: XGBytesPerPixelFromFormat 0x3613E0 and D3DResource_GetType 0x34C8F0 (only their .XTLID rows; the
bodies take EAX / ECX), SwapFlip 0x350DB0 (unaligned bytes in .data; takes ESI), SetRenderState_DoNotCullUncompressed
0x355000 (unaligned bytes in .data), CommonSetTextureBumpEnv 0x355700 (bytes in WMADEC; takes EAX / EDX).

usage: python tools/nativerefs.py [--out config/ltcgfull_native_refs.txt] [--check]
  --check   exit 1 if the file on disk differs from a fresh scan (nothing written)
Output rows: `decorated_name  # 0xVA calls=N ptrs=M`. ~10 s, no compile."""
import argparse
import csv
import os
import re
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import repo_paths
from xbe import Xbe

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DEFAULT_OUT = os.path.join(ROOT, "config", "ltcgfull_native_refs.txt")
# the game's own LTCG code and its dynamic initialisers; RenderWare between them is native code
GAME_LTCG = [(0x11000, 0x1CF05E), (0x257580, 0x2CC200)]
LIB_SECTIONS = ("D3D", "XGRPH")
CODE_SECTIONS = (".text", "XMV", "DSOUND", "WMADEC", "XONLINE", "XNET", "XPP", "DOLBY")
# (m9l) .XTLID is a table of (address, id) pairs of the XDK functions in the image, written by the tools: no reference
SKIP_SECTIONS = LIB_SECTIONS + ("$$XTIMAGE", "$$XSIMAGE", ".XTLID")


def library_functions(xb):
    """{va: decorated name} of the symbols.csv func rows inside the CIL libraries' sections."""
    spans = [(s["va"], s["va"] + s["vsize"]) for s in xb.sections if s["name"] in LIB_SECTIONS]
    out = {}
    for row in csv.reader(open(os.path.join(ROOT, "config", "symbols.csv"), encoding="utf-8", errors="replace")):
        if len(row) < 7 or not row[0].startswith("0x") or row[2] != "func":
            continue
        va = int(row[0], 16)
        deco = row[6].split()[0] if row[6].split() else ""
        # (esc693) `@Name@N` = fastcall (D3DDevice_SetRenderState_Simple 0x355360: 7 RenderWare calls)
        if any(lo <= va < hi for lo, hi in spans) and deco[:1] in ("_", "?", "@"):
            out[va] = deco
    return out


DATA_EXTENT_CAP = 0x400


def library_data(xb):
    """(esc693) {va: (decorated C name, extent)} of the symbols.csv `data` rows inside the CIL libraries' sections
    whose notes start with the decorated name (`_D3D__DirtyFlags`). The extent runs to the next symbols.csv row,
    at most DATA_EXTENT_CAP bytes (arrays are referenced at element addresses)."""
    spans = [(s["va"], s["va"] + s["vsize"]) for s in xb.sections if s["name"] in LIB_SECTIONS]
    rows = []
    for row in csv.reader(open(os.path.join(ROOT, "config", "symbols.csv"), encoding="utf-8", errors="replace")):
        if len(row) >= 7 and row[0].startswith("0x") and any(lo <= int(row[0], 16) < hi for lo, hi in spans):
            rows.append((int(row[0], 16), row))
    rows.sort(key=lambda r: r[0])
    out = {}
    for i, (va, row) in enumerate(rows):
        deco = row[6].split()[0] if row[6].split() else ""
        if row[2] == "data" and re.fullmatch(r"_[A-Za-z]\w*", deco):
            nxt = rows[i + 1][0] if i + 1 < len(rows) else va + DATA_EXTENT_CAP
            out[va] = (deco, max(4, min(nxt - va, DATA_EXTENT_CAP)))
    return out


def scan_data(xb, data_syms):
    """{va: ptrs} native 32-bit absolute references into each data symbol's extent (same regions as scan())."""
    refs = {}
    spans = sorted((va, va + ext) for va, (_n, ext) in data_syms.items())
    if not spans:
        return refs
    lo_all, hi_all = spans[0][0], max(h for _l, h in spans)
    for s in xb.sections:
        if s["name"] in SKIP_SECTIONS:
            continue
        data = xb.d[s["raw"]:s["raw"] + s["rsize"]]
        skip = [(lo - s["va"], hi - s["va"]) for lo, hi in GAME_LTCG] if s["name"] == ".text" else []
        for o in range(len(data) - 3):
            v = struct.unpack_from("<I", data, o)[0]
            if not lo_all <= v < hi_all or any(lo <= o < hi for lo, hi in skip):
                continue
            for lo, hi in spans:
                if lo <= v < hi:
                    refs[lo] = refs.get(lo, 0) + 1
    return refs


def scan(xb, funcs):
    """{va: [calls, ptrs]} native references per library function."""
    refs = {}
    for s in xb.sections:
        if s["name"] in SKIP_SECTIONS:
            continue
        data = xb.d[s["raw"]:s["raw"] + s["rsize"]]
        code = s["name"] in CODE_SECTIONS
        skip = [(lo - s["va"], hi - s["va"]) for lo, hi in GAME_LTCG] if s["name"] == ".text" else []
        for o in range(len(data) - 3):
            if any(lo <= o < hi for lo, hi in skip):
                continue
            v = struct.unpack_from("<I", data, o)[0]
            # (m9l) outside code a pointer is aligned; bytes that only look like an address (SwapFlip at .data
            # 0x3CA2CD, SetRenderState_DoNotCullUncompressed at 0x3C7223) usually are not
            if v in funcs and (code or (s["va"] + o) % 4 == 0):
                refs.setdefault(v, [0, 0])[1] += 1
            if code and o and data[o - 1] in (0xE8, 0xE9):
                t = (s["va"] + o + 4 + v) & 0xFFFFFFFF
                if t in funcs:
                    refs.setdefault(t, [0, 0])[0] += 1
    return refs


def unnamed_targets(xb, funcs):
    """(esc693) {va: calls} native E8/E9 call targets inside the CIL libraries that library_functions() does not
    know: a symbols.csv row without its decorated name (or no row) cannot be pinned. esc693 found
    D3DResource_Release 0x34C8A0 (13 calls) and D3DDevice_SetTransform 0x34D410 (5) this way."""
    spans = [(s["va"], s["va"] + s["vsize"]) for s in xb.sections if s["name"] in LIB_SECTIONS]
    out = {}
    for s in xb.sections:
        if s["name"] not in CODE_SECTIONS:
            continue
        data = xb.d[s["raw"]:s["raw"] + s["rsize"]]
        skip = [(lo - s["va"], hi - s["va"]) for lo, hi in GAME_LTCG] if s["name"] == ".text" else []
        for o in range(1, len(data) - 3):
            if data[o - 1] not in (0xE8, 0xE9) or any(lo <= o < hi for lo, hi in skip):
                continue
            t = (s["va"] + o + 4 + struct.unpack_from("<I", data, o)[0]) & 0xFFFFFFFF
            if t not in funcs and any(lo <= t < hi for lo, hi in spans):
                out[t] = out.get(t, 0) + 1
    return out


# (p6x, q4x) Functions a native object names although no call or pointer is left in the image: RenderWare was compiled with
# D3D8.h, whose inline D3DDevice_SetTextureStageState (line 1948 on) names these four. They keep stdcall in the game, and only
# D3D's own CIL code calls them. Relink of ltcgfull_i31 with them (and mphal.obj moved): 0 functions lost.
UNSEEN = [(0x3553F0, "_D3DDevice_SetTextureState_TexCoordIndex@8", "named by D3D8.h's inlines in RenderWare"),
          (0x355500, "_D3DDevice_SetTextureState_BumpEnv@12", "named by D3D8.h's inlines in RenderWare"),
          (0x355570, "_D3DDevice_SetTextureState_BorderColor@8", "named by D3D8.h's inlines in RenderWare"),
          (0x3555C0, "_D3DDevice_SetTextureState_ColorKeyColor@8", "named by D3D8.h's inlines in RenderWare")]


def doubtful(calls, ptrs):
    return calls == 0 and ptrs <= 1


def render(funcs, refs, data_syms=None, data_refs=None):
    lines = ["# (esc686) XDK CIL-library functions referenced by the game's native code (RenderWare, CRT, XDK",
             "# sections, data tables): tools/ltcgfull.py exports them so they keep the declared convention.",
             "# (esc693) `# data` rows: library globals the native code references (they escape, as in the game).",
             "# Generated by tools/nativerefs.py from orig/default.xbe + config/symbols.csv; do not edit by hand."]
    for va in sorted(refs):
        calls, ptrs = refs[va]
        row = f"{funcs[va]}  # {va:#x} calls={calls} ptrs={ptrs}"
        # (m9l) one dword and no call can be a coincidence: listed as a comment, so nothing pins the function.
        # Un-comment by hand only if its callers use the declared convention.
        lines.append(f"# doubtful: {row}" if doubtful(calls, ptrs) else row)
    lines += [f"{n}  # {va:#x} {why}" for va, n, why in UNSEEN]
    for va in sorted(data_refs or {}):
        lines.append(f"{data_syms[va][0]}  # data {va:#x} ptrs={data_refs[va]}")
    return "\n".join(lines) + "\n"


def read_names(path=DEFAULT_OUT):
    """The decorated names of a written list (what ltcgfull.py exports); [] if the file is missing."""
    if not os.path.exists(path):
        return []
    return [ln.split("#")[0].strip() for ln in open(path, encoding="utf-8") if ln.split("#")[0].strip()]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default=DEFAULT_OUT)
    ap.add_argument("--check", action="store_true")
    ap.add_argument("--unnamed", action="store_true",
                    help="list native call targets in D3D / XGRPH that have no decorated name in symbols.csv "
                         "(candidates to name; single-call rows can be mid-instruction noise); nothing written")
    a = ap.parse_args()
    xb = Xbe(repo_paths.orig("default.xbe"))
    funcs = library_functions(xb)
    if a.unnamed:
        rows = {int(r[0], 16): r for r in csv.reader(open(os.path.join(ROOT, "config", "symbols.csv"),
                                                          encoding="utf-8", errors="replace"))
                if len(r) >= 7 and r[0].startswith("0x")}
        for va, n in sorted(unnamed_targets(xb, funcs).items()):
            r = rows.get(va)
            print(f"{va:#x} calls={n} " + (f"{r[1]} [{r[3]}] notes: {r[6][:60]}" if r else "(no symbols.csv row)"))
        return
    refs = scan(xb, funcs)
    data_syms = library_data(xb)
    data_refs = scan_data(xb, data_syms)
    text = render(funcs, refs, data_syms, data_refs)
    print(f"{len(funcs)} library functions named in symbols.csv, {len(refs)} with native references; "
          f"{len(data_syms)} library globals, {len(data_refs)} with native references")
    if a.check:
        same = os.path.exists(a.out) and open(a.out, encoding="utf-8").read() == text
        print("up to date" if same else f"DIFFERS from {a.out}")
        sys.exit(0 if same else 1)
    open(a.out, "w", encoding="utf-8", newline="\n").write(text)
    print(f"wrote {a.out}")


if __name__ == "__main__":
    main()
