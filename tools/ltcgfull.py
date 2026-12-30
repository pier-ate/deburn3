"""Whole-program LTCG build of all decompiled game source, diffed against the original.

usage: python tools/ltcgfull.py [--show-diffs] [--jobs N] [--reuse | --relink] [--no-export]

Compiles every src/**/*.cpp with the game flags (no harness drivers, no stand-ins), links them all
into one image with /LTCG, and compares every `// FUNCTION:` annotated function with the original,
using the same comparison as tools/harness.py.

This is the early-warning view of the Phase 5 final link. A function that matches in its harness but
not here was matched against a synthetic context: its real callers or callees, which are already
decompiled, give it a different convention or inlining. Functions whose callers aren't decompiled yet
are expected to differ here (with no visible callers LTCG keeps standard conventions), so the match
count rises with coverage. Neither this nor the harness proves byte-identity; only the final full
link's SHA-1 does.

Unresolved references (undecompiled code) are allowed with /FORCE:UNRESOLVED, and duplicate
definitions (per-TU header-inline copies, temporary duplicates) with /FORCE:MULTIPLE. Unresolved references all
land on the image base, so they are wildcards in the address-mapping check. The link runs twice: the second
/EXPORTs every decompiled function the original takes the address of (vtable slots, callbacks), standing in for
vtables and tables that aren't decompiled yet. Causes of the remaining gap: docs/research/ltcgfull-gap.md.

    --reuse   re-compare the last build      --relink   relink the last objects (no compile)
    --no-export   skip the address-taken /EXPORTs (see export_names)
    --no-data-standins   don't define still-unresolved data in generated stand-in TUs (data_standins; esc14)
    --no-export-data     don't /EXPORT defined data (export_data: every global escapes except config/data_noescape.csv)
    --extra f.cpp ...    link extra experiment sources

esc686: the XDK libraries d3d8ltcg.lib, xgraphicsltcg.lib (both CIL, so D3D inlines expand in their callers as in the
final link) and xboxkrnl.lib are linked by default; $B3_LTCGFULL_LIBS overrides the list and B3_LTCGFULL_LIBS="" gives
the pre-esc686 plain link. With libraries, a native object (nativerefs.obj) takes the address of every library
function the game's native code references (config/ltcgfull_native_refs.txt, tools/nativerefs.py), which keeps
those functions' declared conventions as RenderWare does in the game; B3_LTCGFULL_NATIVE_REFS=0 turns that off, a
path uses another list. A json from a plain run and one from a library run are different baselines: compare
like with like.
esc693: the list also carries fastcall names (`@Name@N`) and library GLOBALS the native code references (bare
`_Name` rows: D3D__DirtyFlags, D3D__RenderState, D3D__TextureState); the native object takes their addresses too,
so they escape as in the game. B3_LTCGFULL_NATIVE_DATA=0 leaves the globals out (the esc692 behaviour for data).
esc694/esc695: main (0x156400) is /EXPORTed by default, standing in for the native CRT's call to it: with no
reference LTCG never makes it the stack-alignment provider it is in the game (NATIVE_CALLED in export_names).
B3_LTCGFULL_NATIVE_CALLED=0 turns that off (the pre-esc695 default; a different baseline).
t5: config/data_native.csv (name,address,note) lists globals defined in a NATIVE (non-/GL) object instead of a /GL
data stand-in (data_standins: datadefs.standin writes native_*.cpp, compiled without /GL, linked last; never exported).
LTCG then cannot see the definition, as in the game for a global only loaded by compiled code and written by native /
undecompiled code: g_progressionData 0x4D1FE8 gives 0x1E5C0 (g19). B3_LTCGFULL_NATIVE_DATA_DEFS=0 turns the file off.
f41d: B3_LTCGFULL_LIB_MEMBERS (default 1 since 2026-11-27, baseline build/ltcgfull_f42 3542; =0 is the old recipe,
another baseline) links the CIL-library members of
config/ltcgfull_lib_members.txt as explicit objects in front of the libraries (tools/libmembers.py), d3d8ltcg's
globals.obj last: the CIL module order that gives D3D::BlockOnTime 0x351770 the game's time-in-EAX convention
(+0x1C8DA0 +0x3BFB0 +0x3D500, 0 lost; final-link.md "f41d"). A member still pulled from a library is reported.
q21x: the header constants (core/consts) are in the source files; $B3_HEADER_CONSTS and the forced include of q1x are history
(tools/hdrlink.py). The json records "header_consts".
m9l: B3_LTCGFULL_LIBCMT (default 1; =0 is the recipe up to ltcgfull_i16, another baseline) links libcmt's sehprolg.obj
and xgraphicsltcg's swizzler.obj from the same list, defines B3_LINK_LIBCMT and references XGSwizzleRect /
XGUnswizzleRect natively, as RenderWare does: LoadWaterTextures 0x40820 418 -> MATCH. The json records "libcmt".

Object order on the link line (--order, default from $B3_LTCGFULL_ORDER, else rows):
    rows  (default since q23x) the order of config/xcu/link_order.csv, i.e. of the game's start-up functions, which the
          linker lays out object by object; a file that is part of several rows stands at its own one, files without
          a row (data only) last. It differs from addr where a file holds a function of an earlier row: entitymgr
          with 0x1A98C0 of row 518 stood in front of world/b3world and cost CMusicStream::Stop 0x155C00 and four callers
          their convention (i39on: 4,248 -> 4,254 with rows and one source fix, 0 lost).
    addr  (default from esc697 to i39on) each TU by its lowest `// FUNCTION:` address, TUs without one last, ties by path.
          LTCG's decisions follow the order: stack-alignment pads and providers (esc696:
          0x1633F0, 0x174960), which member of a call cycle gets the custom convention (esc697: CMusicStream::Stop
          0x155C00), register tie-breaks (esc593: 0x5F4A0, 0xB4B10).
    path  the pre-esc697 default: sorted source paths (src/ai/.. first). Kept for comparing with older baselines.
    file:<path>  (esc698, opt-in, experiments) address order with the moves of an order file applied in file order.
          One directive per line, TU names = paths under src/ without `.cpp`, `#` starts a comment:
              frontend/online/C_vt_003AC084 before frontend/screens/posteventpage
              audio/musicstream after assets/main
              audio/musicstream last            (or: first)
          Example and the open case it is for: config/ltcgfull_order.txt. Not a model of the game's link: esc698
          found no evidence against address order (LTCG's alignment pass walks the call graph preorder from the roots
          in link order; the first visit decides), so a function that needs a move is a source problem first.
A json from an addr run and one from a path run are different baselines (esc696: +7 -2 on one tree); the summary
line and ltcgfull.json's "order" key say which one a run used. tools/escblame.py relink uses ordered_sources() too.
"""
import argparse
import concurrent.futures
import csv
import glob
import json
import os
import re
import shlex
import shutil
import sys

sys.path.insert(0, os.path.dirname(__file__))
import constalias  # noqa: E402
import fontart  # noqa: E402
import harness  # noqa: E402
import hdrlink  # noqa: E402  (q1x: $B3_HEADER_CONSTS)
import libmembers  # noqa: E402
import repo_paths  # noqa: E402
import srcsets  # noqa: E402
import xdk  # noqa: E402
from xbe import Xbe  # noqa: E402

ROOT = xdk.ROOT
FLAGS = "/O2 /Ob1 /G6 /GF /Gy /arch:SSE /GL"
# $B3_LTCGFULL_OUT: a private output directory (esc593: two agents running ltcgfull at once in build/ltcgfull
# deleted each other's objects: LNK1181, C1083 "Invalid argument"); ebxhunt.py and fullgap.py read it too.
# esc686: XDK libraries of the whole-program link ($B3_LTCGFULL_LIBS overrides; "" = none, the pre-esc686 link)
DEFAULT_LIBS = "d3d8ltcg.lib xgraphicsltcg.lib xboxkrnl.lib"
# (m9l) Library functions that never get a native reference, whatever the list says: false pointers. The only dword equal
# to XGBytesPerPixelFromFormat's address is its row in the XTL id table (.XTLID 0x77815C), and both game callers pass the
# format in EAX (with the reference LoadWaterTextures 0x40820 scores 50). XGSwizzleRect and XGUnswizzleRect stood here
# until m9l: they crashed the link (LNK1000), which only needed libcmt's sehprolg.obj (tools/libmembers.py).
NATIVE_REF_FALSE = {"XGBytesPerPixelFromFormat"}
# what a link without sehprolg.obj (B3_LTCGFULL_LIBCMT=0) must leave out as well
NATIVE_REF_NEEDS_LIBCMT = {"XGSwizzleRect", "XGUnswizzleRect"}
OUT = os.path.abspath(os.environ.get("B3_LTCGFULL_OUT") or os.path.join(ROOT, "build", "ltcgfull"))


def _obj_path(src):
    rel = os.path.relpath(src, os.path.join(ROOT, "src"))
    if rel.startswith(".."):
        rel = "extra/" + os.path.basename(src)
    return os.path.join(OUT, "obj", os.path.splitext(rel)[0].replace(os.sep, "__").replace("/", "__") + ".obj")


EXTRA_DEFINES = ((["-DB3_WHOLE_PROGRAM"] if os.environ.get("B3_LTCGFULL_WHOLE") != "0" else [])
                 + (["-DB3_LINK_LIBCMT"] if os.environ.get("B3_LTCGFULL_LIBS", DEFAULT_LIBS).split()
                    and libmembers.libcmt_enabled() else [])
                 + os.environ.get("B3_LTCGFULL_DEFINES", "").split())     # mvplink adds /DB3_MVP (src/ switches for the MVP boot build)
# (g8) B3_WHOLE_PROGRAM: defined only here (the harness never defines it) = bodies the harness cannot link next to the
# real libraries but the whole-program link can: DrawSparkList 0x44170 (sparkpool.cpp: `#if defined(B3_MVP) ||
# defined(B3_FINAL_DRAFTS) || defined(B3_WHOLE_PROGRAM)`). $B3_LTCGFULL_WHOLE=0 = the old link without it (baseline
# 3449 before g8). (m9l) B3_LINK_LIBCMT: libcmt's sehprolg.obj is on the line, so LoadWaterTextures 0x40820 may call
# XGSwizzleRect; $B3_LTCGFULL_LIBCMT=0 = the link without both (LNK1000 otherwise). $B3_LTCGFULL_DEFINES = extra
# compiler flags for experiments; write them with `-D`, not `/D` (Git Bash rewrites an env value starting with `/`
# into a path: three g8 runs silently defined nothing).


_NOGL_CONST = re.compile(r"^\s*extern\s+const\s+(?:float|double)\s+(g_k[0-9A-Fa-f]+)\s*=(.*)$", re.M)     # name, rest of the line
_HARNESS_INC = re.compile(r'^[ \t]*#include[ \t]+"([^"/\\]+\.cpp)".*$', re.M)
OPAQUE_SUFFIX = "__opaque"


def _with_includes(path, depth=3):
    """(q19x) Text of a harness file with the .cpp files of its own folder that it includes (tools/filesplit.py leaves a cut file's
    harness as two-line files `#include "<old tu>.rdata.nogl.cpp"`)."""
    with open(path, encoding="utf-8", errors="replace") as f:
        text = f.read()

    def sub(m):
        p = os.path.join(os.path.dirname(path), m.group(1))
        return _with_includes(p, depth - 1) if depth and os.path.exists(p) else m.group(0)
    return _HARNESS_INC.sub(sub, text)


def opaque_consts(src):
    """esc598: the .rdata constants `src`'s own harness defines in a non-/GL `*.nogl.cpp` file (harness/<tu>.*.nogl.cpp,
    the files tools/progress.py gives harness.py for this TU), since q19x only those whose line says `link-opaque`
    (docs/research/ltcg-matching.md "q19x"). There the game reads the value through memory where
    other TUs fold it (race/crashcamera FlowEntryScore 0x164200 loads g_k38994C once and reuses the register; cameratuning
    0x1631E0 compares against FLT_MAX from memory), so ltcgfull compiles this TU with each such name renamed to
    `<name>__opaque` (/D): an unresolved, opaque object for this TU only, while every other TU sees the valued
    definition (datadefs.const_initialiser). $LTCGFULL_NO_OPAQUE=1 turns it off."""
    if os.environ.get("LTCGFULL_NO_OPAQUE"):
        return []
    rel = os.path.relpath(src, os.path.join(ROOT, "src"))
    if rel.startswith(".."):
        return []
    names, valued = set(), set()
    for f in glob.glob(os.path.join(ROOT, "harness", os.path.splitext(rel)[0]) + ".*.cpp"):
        text = _with_includes(f)
        if ".nogl." in os.path.basename(f):
            # (q19x) only the constants whose line says `link-opaque`: the game's program has no constant LTCG cannot read, so a
            # function that needs one here has another source form. LTCGFULL_OPAQUE_ALL=1 = the old rule, every constant of the file
            names.update(n for n, rest in _NOGL_CONST.findall(text)
                         if "link-opaque" in rest or os.environ.get("LTCGFULL_OPAQUE_ALL"))
        else:
            valued.update(n for n, _ in _NOGL_CONST.findall(text))
    if os.environ.get("LTCGFULL_OPAQUE_STRICT"):
        # experiment (esc598 model B): every constant the TU reads that no /GL file of its harness defines (the
        # harness then links support.lib's non-/GL pool stub, harness.pool_stubs: opaque)
        with open(src, encoding="utf-8", errors="replace") as f:
            used = set(re.findall(r"\bg_k[0-9A-Fa-f]{6,8}\b", constalias.expand(f.read())))     # kDegToRad -> g_k3A1248
        names |= used - valued
    return sorted(names)


def compile_native(src):
    """(t5) compile_one without /GL: a NATIVE object (config/data_native.csv definitions)."""
    return compile_one(src, gl=False)


MARK = "// WHOLE-PROGRAM: "


def tu_mark(src):
    """(b7x) The word behind MARK in a src file's first line, or None. `native`: the file (constants only) is compiled without /GL,
    because LTCG must not see the values (0x380D0 and 0xC6720 lose their match when g_k386EF4 is visible)."""
    try:
        with open(src, encoding="utf-8", errors="replace") as f:
            l = f.readline()
    except OSError:
        return None
    return l[len(MARK):].split()[0] if l.startswith(MARK) else None


def compile_one(src, gl=True):
    gl = gl and tu_mark(src) != "native"
    obj = _obj_path(src)
    os.makedirs(os.path.dirname(obj), exist_ok=True)
    renames = [f"/D{k}={k}{OPAQUE_SUFFIX}" for k in opaque_consts(src)]
    flags = shlex.split(FLAGS) if gl else [f for f in shlex.split(FLAGS) if f != "/GL"]
    generated = []
    with open(src, "rb") as f:
        if b'"render/fontart.h"' in f.read():       # (pa1) the game's fonts, from the original file: never in the repository
            generated = [f"/I{fontart.write()}", "/DB3_FONT_ART"]
    r = xdk.run("cl", ["/nologo", "/c", *flags, "/D_XBOX", "/DNDEBUG", *EXTRA_DEFINES, *renames, *hdrlink.cl_flags(src),
                       f"/I{os.path.join(ROOT, 'include')}", *generated, src, f"/Fo{obj}"], capture_output=True, text=True)
    return src, obj, (r.stdout + r.stderr) if r.returncode else None


DEFAULT_ORDER = os.environ.get("B3_LTCGFULL_ORDER") or "rows"     # q23x: the game's file order (was addr since esc697)
ROWS = os.path.join(ROOT, "config", "xcu", "link_order.csv")


def source_rows(path=None):
    """(q23x) {"src/..cpp": its row in the game's link order}: the row it is the file of, else the first one it is part of"""
    own, part = {}, {}
    with open(path or ROWS, encoding="utf-8") as f:
        for r in csv.DictReader(f):
            if r["row"].isdigit():
                for p in r["present"].split():
                    part.setdefault(p, int(r["row"]))
                # (q25x) or the row's own file exists while its functions still stand in another one (header constants only)
                if r["src"] and (r["src"] in r["present"].split() or os.path.exists(os.path.join(ROOT, r["src"]))):
                    own.setdefault(r["src"], int(r["row"]))
            m = re.match(r"start-up segment \d+, behind row (\d+)", r["note"] or "")        # (q25x) a file without a row
            if m and r["src"]:
                own.setdefault(r["src"], int(m.group(1)) + 0.5)
    return {**part, **own}


def ordered_sources(order=None):
    """src/**/*.cpp in link-line order: 'rows' = the game's order of files (config/xcu/link_order.csv), 'addr' = by each TU's
    lowest FUNCTION address, 'path' = sorted paths. (never a variants.py/permuter scratch copy `_variant_*`: its definitions
    would duplicate the TU's)"""
    order = order or DEFAULT_ORDER
    if order not in ("rows", "addr", "path") and not order.startswith("file:"):
        sys.exit(f"ltcgfull: unknown object order {order!r} (rows | addr | path | file:<order file>)")
    srcs = sorted(s for s in glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True)
                  if not os.path.basename(s).startswith("_variant_"))
    # ea1: non-/GL library TUs (src/eaonline/, tools/srcsets.py) are not part of the whole-program link yet
    srcs = srcsets.whole_program(srcs)
    if order != "path":
        def _lowest(s):
            vas = [int(v, 16) for v, _n in harness.find_targets([s])]
            return (min(vas) if vas else 1 << 32, s)
        srcs.sort(key=_lowest)
    if order == "rows":                             # (stable: files of one row stay in address order)
        rows = source_rows()
        srcs.sort(key=lambda s: rows.get(os.path.relpath(s, ROOT).replace("\\", "/"), 1 << 32))
    if order.startswith("file:"):
        srcs = apply_order_file(srcs, order[5:])
    return srcs


def apply_order_file(srcs, path):
    """(esc698) Apply an order file's moves to the address-ordered source list: `<tu> before|after <tu>`,
    `<tu> first|last`; TU = path under src/ without .cpp. Unknown TUs and malformed lines are errors."""
    if not os.path.isabs(path):
        path = os.path.join(ROOT, path)
    rel = lambda s: os.path.relpath(s, os.path.join(ROOT, "src")).replace("\\", "/")[:-4]
    names = [rel(s) for s in srcs]
    by_name = dict(zip(names, srcs))
    for n, line in enumerate(open(path), 1):
        p = line.split("#", 1)[0].split()
        if not p:
            continue
        ok = (len(p) == 3 and p[1] in ("before", "after")) or (len(p) == 2 and p[1] in ("first", "last"))
        if not ok or any(t not in by_name for t in p[::2]):
            sys.exit(f"ltcgfull: {path}:{n}: bad order directive {line.strip()!r}")
        names.remove(p[0])
        if p[1] == "first":
            names.insert(0, p[0])
        elif p[1] == "last":
            names.append(p[0])
        else:
            names.insert(names.index(p[2]) + (p[1] == "after"), p[0])
    return [by_name[t] for t in names]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--show-diffs", action="store_true")
    ap.add_argument("--jobs", type=int, default=os.cpu_count() or 4)
    ap.add_argument("--reuse", action="store_true", help="skip compile and link; re-compare the last build")
    ap.add_argument("--relink", action="store_true", help="skip compile; relink the last objects and compare")
    ap.add_argument("--prepare", action="store_true",
                    help="everything tools/finallink.py --snapshot needs and no more: the last link's response file is written but that "
                         "link is not made, and nothing is compared (tools/fullbuild.py; --relink does the rest later)")
    ap.add_argument("--no-export", dest="export", action="store_false",
                    help="don't /EXPORT the decompiled functions the original takes the address of (see export_names)")
    ap.add_argument("--no-export-data", dest="export_data", action="store_false",
                    help="don't /EXPORT the defined data symbols whose address the original takes (see export_data)")
    ap.add_argument("--no-data-standins", dest="data_standins", action="store_false",
                    help="don't define the still-undefined data symbols in generated stand-in TUs (see data_standins)")
    ap.add_argument("--no-cpp-standins", dest="cpp_standins", action="store_false",
                    help="data stand-ins only for header-declared globals (the pre-esc491 behaviour)")
    ap.add_argument("--extra", nargs="*", default=[], help="extra .cpp files linked in (experiments; not compared)")
    ap.add_argument("--order", default=DEFAULT_ORDER, metavar="rows|addr|path|file:F",
                    help="(esc698: file:<order file> = addr plus that file's moves, see the docstring) "
                         "object order on the link line: rows (default since q23x; $B3_LTCGFULL_ORDER overrides) = the "
                         "game's own order of files (config/xcu/link_order.csv), addr = by each TU's lowest FUNCTION "
                         "address, or path = sorted source paths (the older baselines). LTCG's alignment, call-cycle "
                         "convention and register tie-break decisions follow the input order (esc593, esc696, esc697)")
    a = ap.parse_args()
    srcs = ordered_sources(a.order)
    print(f"  object order: {a.order}")
    objs, failed, extra_objs = [], [], []
    if a.reuse or a.relink:
        objs = [(s, _obj_path(s)) for s in srcs if os.path.exists(_obj_path(s))]
    else:
        with concurrent.futures.ThreadPoolExecutor(a.jobs) as ex:
            for src, obj, err in ex.map(compile_one, srcs):
                if err:
                    failed.append((src, err.strip().splitlines()[-1]))
                else:
                    objs.append((src, obj))
        for src, err in failed:
            print(f"  compile error, skipped: {os.path.relpath(src, ROOT)}: {err}")
    for e in a.extra:
        _, obj, err = compile_one(os.path.abspath(e))
        if err:
            sys.exit(f"extra {e}: {err}")
        extra_objs.append((None, obj))
    if not a.reuse:
        link(objs + extra_objs, [])
        shutil.copy(os.path.join(OUT, "link.log"), os.path.join(OUT, "link1.log"))
        if a.data_standins:
            extra_objs += data_standins(a.jobs, a.cpp_standins)
        if a.export:
            exports = export_names(objs)
            print(f"  relinking with {len(exports)} address-taken decompiled functions exported", end="")
            if a.export_data:
                data = export_data()
                print(f", {len(data)} address-taken data symbols exported", end="")
                exports += data
            print()
            # (f42o) $B3_LTCGFULL_ROOT_ORDER (opt-in): the functions of config/ltcgfull_root_order.txt are called
            # from a generated first object, so LTCG's alignment walk visits them before our address-ordered roots
            root = root_order_obj([s for s, _ in objs], OUT)
            # (second on the line, as relink.apply_root_order: in front of everything it flipped 0x1B64E0, f42o_r1)
            pairs = objs[:1] + ([(None, root)] if root else []) + objs[1:] + extra_objs
            # (i9t, q23x) symbol pads decide the load-order ties (tools/linkpad.py, chosen by tools/tiepads.py)
            import linkpad
            pads = linkpad.settings()
            if pads:
                print(f"  symbol pads: {linkpad.text(pads)}", flush=True)
                src_of = {o: s for s, o in pairs}
                pairs = [(src_of.get(o), o) for o in linkpad.apply_pads(
                    [o for _s, o in pairs], linkpad.build_all(OUT, pads, shlex.split(FLAGS), xdk.run))]
            link(pairs, exports, a.prepare)
    if a.prepare:
        print(f"prepared: {len(objs)} source objects, {len(failed)} files failed to compile; {os.path.join(OUT, 'link.rsp')}")
        sys.exit(1 if failed else 0)
    compare_all(a, objs, failed)


def root_order_obj(srcs, out_dir, mapf=None):
    """(f42o, tools/rootorder.py) The root-order object for $B3_LTCGFULL_ROOT_ORDER, or None when the switch is off:
    the listed addresses are resolved to decorated names through the FUNCTION annotations of `srcs` and the map of
    a finished link (default OUT/game.map), then rootorder.build() writes and compiles out_dir/rootorder.cpp."""
    import rootorder
    path = rootorder.setting()
    if not path:
        return None
    want = rootorder.read_list(path)
    mapf = mapf or os.path.join(OUT, "game.map")
    syms, objof, found = harness.map_symbols(mapf), map_objects(mapf), {}
    for src in srcs:
        for va_s, name in harness.find_targets([src]):
            if int(va_s, 16) in want:
                cand = _pick(syms, objof, name, src)
                if len(cand) == 1:
                    found[int(va_s, 16)] = cand[0]
    obj, skipped = rootorder.build(out_dir, [found[v] for v in want if v in found], shlex.split(FLAGS), xdk.run)
    missing = [f"{v:#x}" for v in want if v not in found] + [f"{s} ({why})" for s, why in skipped]
    print(f"  root order ({os.path.relpath(path, ROOT)}): {len(found) - len(skipped)} of {len(want)} functions called "
          f"from the first object" + (f"; not declared: {', '.join(missing)}" if missing else ""), flush=True)
    return obj


NATIVE_CALLED = {0x156400}      # main (esc694, see export_names)


def export_names(objs):
    """Map symbols of decompiled functions whose address the original takes: vtable slots (config/vtable_slots.csv)
    and function pointers elsewhere in the image (callbacks, handler tables; see address_taken).
    In the game they are address-taken, so LTCG keeps them standard (thiscall/cdecl/stdcall, args on the stack). Here
    a class's vtable only exists once its constructor is decompiled, and a callback table once its owner is; without
    them LTCG sees an uncalled, non-address-taken function and gives it a custom register convention (esc12: e.g.
    OnMessage's first argument moves from [esp+4] to ECX). Exporting the symbol makes it externally visible, which
    keeps the standard convention, as the vtable or table would."""
    syms = harness.map_symbols(os.path.join(OUT, "game.map"))
    objof = map_objects(os.path.join(OUT, "game.map"))
    targets = [(src, int(va_s, 16), name) for src, _ in objs for va_s, name in harness.find_targets([src])]
    taken = address_taken({va for _, va, _ in targets})
    if not os.environ.get("LTCGFULL_EXPORT_CUSTOM"):
        # esc595: a function the game itself gives a custom register convention (an argument or `this` in
        # EAX/EBX/ESI/EDI/EBP, or in an XMM register) can not have its address taken: the dword that matched is a
        # coincidence (CGameOptions::Apply 0x20800, this=EAX, exported -> ECX in ltcgfull).
        import convprobe
        img = convprobe.xbe_image()
        custom = set()
        vslots = set()      # vtable slots are real address uses: never filtered
        for line in open(os.path.join(ROOT, "config", "vtable_slots.csv")).read().splitlines()[1:]:
            f = line.split(",")
            if len(f) >= 3 and f[2].startswith("0x"):
                vslots.add(int(f[2], 16))
        for va in taken - vslots:
            c = convprobe.analyse(img, va)
            regs = set(c["reg_in"]) & {"eax", "ebx", "esi", "edi", "ebp"} if c else set()
            # only plain reads (why = (site, None)); a register convprobe ties to a later site is not proof
            # (the LobbyPlayerCallback 0xFD490 callback reads as ebx/esi/edi that way)
            if regs and all((c["why"].get(r) or (0, 1))[1] is None for r in regs):
                custom.add(va)
        taken -= custom
    # esc694: game functions the game's NATIVE code calls directly (no dword in the image, so address_taken() misses
    # them). main 0x156400 is called by the CRT's mainCRTStartup. With no reference at all LTCG treated it as
    # called-aligned (zero callers, all of them aligned), so it never realigned (`and esp,-8`) as the provider it is
    # in the game (R7b), and CB3Game::Update 0x165F0 / UpdateCurrent / RenderCurrent below it lost their aligned
    # entry. esc694 measured +8 (0x156400, 0x165F0, 0x17060, 0x171A0, 0x2EB50, 0x32CA0, 0x63590, 0x188CF0) and two
    # functions exposed. esc695: DEFAULT ON. CRenderTarget::Create 0x1C8C10 is fixed (its three calls go through an
    # inline helper: one call site on the pre-inlining call graph, so it realigns itself as in the game).
    # EntityMgr_Release 0x1AA990 (world/entitymgr.cpp, low priority) still gains a `push ecx` pad: it pads for
    # CEnvironment::ResetLighting's CONV_ALIGN_NEED (docs/research/batches/esc695.md).
    # $B3_LTCGFULL_NATIVE_CALLED=0 gives the pre-esc695 link (main unreferenced); a json from that link and one
    # from the default are different baselines.
    if os.environ.get("B3_LTCGFULL_NATIVE_CALLED", "1") != "0":
        taken |= NATIVE_CALLED
    out = []
    for src, va, name in targets:
        if va in taken:
            cand = _pick(syms, objof, name, src)
            if len(cand) == 1:
                out.append(cand[0])
    return sorted(set(out))


def data_standins(jobs, cpp=True):
    """Compile tools/datadefs.py's stand-in TUs: a definition of every data symbol the first link left unresolved
    (one TU per declaring header), dllexport'ed when its address escapes in the original. An undefined external
    behaves like a non-escaping global and changes store scheduling (R-ltcgfull-2, esc14: +4 in gamemodes). These
    stand in for data TUs not written yet; they are not part of src/. esc491: with cpp (default) also the globals
    declared only in src .cpp files, one TU per declaring .cpp built from its declarations (standin_cpp_*.cpp).
    esc652: unsized `extern T x[]` arrays get a bounded definition too, and a TU that fails (header or .cpp) is
    retried with the header defining a forward-declared type, then without the failing definitions (9 header TUs
    used to fail whole: +23 -0 in the full link)."""
    import datadefs
    d = os.path.join(OUT, "standins")
    n, e = datadefs.standin(d, os.path.join(OUT, "link1.log"), cpp=cpp)
    srcs = sorted(glob.glob(os.path.join(d, "standin_*.cpp")))
    out, bad = [], []
    with concurrent.futures.ThreadPoolExecutor(jobs) as ex:
        for src, obj, err in ex.map(compile_one, srcs):
            if err:     # esc652: header TUs too (a forward-declared type dropped all 9 headers' definitions)
                src, obj, err = _retry_standin(src, err)
            (bad if err else out).append(src if err else (None, obj))
    print(f"  data stand-ins: {n} definitions ({e} escaping) in {len(out)} TUs; {len(bad)} headers don't compile alone:"
          f" {', '.join(os.path.basename(b) for b in bad)}")
    # (t5) config/data_native.csv: the listed globals are defined in NATIVE (non-/GL) objects, not in a /GL stand-in
    # (datadefs.standin wrote native_*.cpp instead of their stand-ins): LTCG cannot see the definition, as in the game
    # where nothing in the compiled code stores the pointer (g_progressionData 0x4D1FE8: 0x1E5C0).
    nat = sorted(glob.glob(os.path.join(d, "native_*.cpp")))
    nout = []
    with concurrent.futures.ThreadPoolExecutor(jobs) as ex:
        for src, obj, err in ex.map(compile_native, nat):
            if err:
                print(f"  native data definition failed, skipped: {os.path.basename(src)}: {err.strip()[-600:]}")
            else:
                nout.append((None, obj))
    if nat:
        print(f"  native data definitions (config/data_native.csv, no /GL): {len(nout)} of {len(nat)} TUs")
    return out + nout


def _retry_standin(src, err):
    """esc491: a .cpp stand-in TU whose definitions name an incomplete type (the .cpp only forward-declares it) or
    collide: drop the definitions the errors name (the lines after the generated context) and compile once more."""
    # esc652: a type the declaring header only forward-declares (C2079 "uses undefined struct 'CRandom'"): include
    # the header that defines it and compile once more before dropping anything
    undef = set(re.findall(r"uses undefined (?:struct|class) '(\w+)'", err))
    if undef and "// esc652 retry" not in open(src).read():
        heads = []
        for t in sorted(undef):
            pat = re.compile(r"^\s*(?:struct|class)\s+(?:__declspec\([^)]*\)\s*)?" + t + r"\b[^;]*$", re.M)
            for h in sorted(glob.glob(os.path.join(ROOT, "include", "**", "*.h"), recursive=True)):
                if pat.search(open(h, errors="replace").read()):
                    heads.append(os.path.relpath(h, os.path.join(ROOT, "include")).replace("\\", "/"))
                    break
        if heads:
            orig = open(src).read()
            text = orig.split("\n")
            k = max((i for i, l in enumerate(text) if l.startswith("#include")), default=0)
            text[k + 1:k + 1] = ["// esc652 retry"] + [f'#include "{h}"' for h in heads]
            open(src, "w").write("\n".join(text))
            s2, obj, err2 = compile_one(src)
            if not err2:
                return s2, obj, err2
            open(src, "w").write(orig)       # the extra header clashed: back to the drop path below
    names = set(re.findall(r"'(?:[^']*\s)?\**(\w+)(?:\[[^']*\])?'", err))
    text = open(src).read().rstrip("\n").split("\n")
    try:
        k = len(text) - 1 - text[::-1].index("")     # the blank line before the definitions
    except ValueError:
        return src, None, err
    head, defs = text[:k + 1], text[k + 1:]
    keep, skip_pragma = [], False
    for line in defs:
        if skip_pragma and line.startswith("#pragma comment(linker"):
            skip_pragma = False
            continue
        skip_pragma = False
        m = re.match(r"[^/]*?(\w+)\s*(\[[^\]]*\]\s*)*;", line)
        if m and m.group(1) in names:
            skip_pragma = True
            continue
        keep.append(line)
    if len(keep) == len(defs):
        return src, None, err
    open(src, "w").write("\n".join(head + keep))
    return compile_one(src)


def export_data():
    """Defined C++ data symbols whose address the original takes (esc14, R-ltcgfull-2). Whether a global's address
    escapes changes how LTCG schedules and aliases stores to it (0x27D50: g_race2E1F0/g_752D80 stores move around a
    push unless the globals escape). In the game the escape is code we haven't decompiled yet (a pointer passed or
    stored); an exported symbol is externally visible, which LTCG treats as escaping. Addresses come from the
    declarations' `// 0x00XXXXXX` comments (tools/datadefs.py data_address_map)."""
    import datadefs
    amap = datadefs.data_address_map()
    syms = {}
    for line in open(os.path.join(OUT, "game.map"), errors="replace"):
        m = re.match(r"\s*000[2-9]:[0-9a-f]{8}\s+(\?([A-Za-z_][A-Za-z0-9_]*)(?:@[^@\s]+)*@@3\S*)\s", line)
        if m and m.group(2) in amap:
            syms[m.group(1)] = amap[m.group(2)]
    # (q19x) the rows of config/data_export.csv, by address; before: every global but data_noescape.csv's and those in a b5x block
    taken = datadefs.exported_data(set(syms.values()))
    return sorted(f"{s},DATA" for s, va in syms.items() if va in taken)


def address_taken(vas, slots=True):
    """The subset of `vas` whose address the original image holds: a vtable slot, a 4-byte-aligned dword in a
    non-code section, or an imm32 operand of a decoded instruction in code of push or mov (push offset, mov reg/mem, offset;
    not add/lea, whose immediates are often struct offsets that happen to equal a function address)."""
    out = set()
    for line in (open(os.path.join(ROOT, "config", "vtable_slots.csv")).read().splitlines()[1:] if slots else []):
        f = line.split(",")
        if len(f) >= 3 and f[2].startswith("0x"):
            out.add(int(f[2], 16))
    x = Xbe(repo_paths.orig("default.xbe"))
    for sec in x.sections:
        b = x.d[sec["raw"]:sec["raw"] + sec["rsize"]]
        code = sec["flags"] & 4   # executable
        # (esc692) the XBE flags .rdata (0x6) and .data (0x7) executable too, so the "aligned dword in a non-code
        # section" test never ran and callback tables in .rdata were missed (g_2dTextDraw 0x3A7ADC: Draw2DTextShadowA
        # 0x1C2110 got a register convention). B3_LTCGFULL_DATAREFS=1 treats the data sections as data (opt-in: it
        # changes the export set, so it is another baseline until a full run shows gains with nothing lost).
        if os.environ.get("B3_LTCGFULL_DATAREFS") == "1" and sec["name"] in (".rdata", ".data", ".data1"):
            code = 0
        for va in vas - out:
            k, i = va.to_bytes(4, "little"), b.find(va.to_bytes(4, "little"))
            while i >= 0:
                if (not code and i % 4 == 0) or (code and _imm_at(b, sec["va"], i, va)):
                    out.add(va)
                    break
                i = b.find(k, i + 1)
    return out & vas


def _imm_at(b, sec_va, i, value):
    """Is b[i:i+4] the trailing imm32 operand (not a displacement) of an instruction starting at most 7 bytes earlier?"""
    for st in range(max(0, i - 7), i):
        for ins in harness.md.disasm(b[st:i + 4], sec_va + st, 1):
            if ins.address + ins.size == sec_va + i + 4 and ins.mnemonic in ("push", "mov") and any(
                    o.type == harness.capstone.x86.X86_OP_IMM and o.imm == value for o in ins.operands):
                return True
    return False


def _pick(syms, objof, name, src):
    cand = [s for s in syms if name in s]
    if len(cand) > 1 and name in syms:
        # wave i: a full decorated name that exists is the function itself; the others only contain it (the constructor of
        # an unnamed local struct, `??0__unnamed@?2??<name>@..`: 0x1AC430 and 0x1AB820 counted as "ambiguous")
        return [name]
    if len(cand) > 1:   # same name in several TUs (overloads, header inlines): prefer this TU's own copy
        mine = os.path.basename(_obj_path(src)).lower()     # (h12w) relink.py's replaced objects are lower case

        def is_own(o):
            o = o.lower() if o else o
            # relink.py renames a replaced / added object rep_<stem>__<obj> / add_<stem>__<obj> (f43a / f43b: a
            # name-only annotation went "ambiguous" once its TU was replaced)
            # (q25x) in add_<stem>__<obj> the second name is the object in FRONT of the added one, the first is its own
            return o == mine or (o is not None and (o.startswith("rep_") and o.endswith("__" + mine)
                                                    or o.startswith("add_" + mine[:-4].rpartition("__")[2] + "__")))
        own = [s for s in cand if is_own(objof.get(s))]
        cand = own or cand
    return cand


def link(objs, exports, rsp_only=False):
    """rsp_only: write link.rsp and the objects it names, without linking (--prepare)"""
    # Minimal CRT stubs (as in tools/harness.py), in a .lib so real definitions win.
    support = os.path.join(OUT, "support.lib")
    stub_c = os.path.join(OUT, "stubs.c")
    open(stub_c, "w").write("int _fltused = 0x9875;\nint __cdecl _purecall(void) { return 0; }\n"
                            "long __cdecl _ftol2(void) { return 0; }\nvoid __cdecl _chkstk(void) { }\n")
    stub_obj = os.path.join(OUT, "stubs.obj")
    xdk.run("cl", ["/nologo", "/c", "/O1", stub_c, f"/Fo{stub_obj}"], capture_output=True, text=True)
    xdk.run("lib", ["/nologo", f"/OUT:{support}", stub_obj], capture_output=True, text=True)

    dll, mapf = os.path.join(OUT, "game.dll"), os.path.join(OUT, "game.map")
    if os.path.exists(dll):
        os.remove(dll)
    rsp = os.path.join(OUT, "link.rsp")
    # $B3_LTCGFULL_LIBS (esc685): extra XDK libraries for the link, e.g. "d3d8ltcg.lib xgraphicsltcg.lib
    # xboxkrnl.lib" (the CIL libraries join LTCG as in the final link, so D3D inlines expand in their callers
    # instead of being opaque unresolved calls: RenderWater 0x3D9E0, CPackedTexture::Fixup 0x1C8E20).
    # esc686: the three libraries are the DEFAULT (the real final link has them; unset = default, set to "" = the
    # old plain link). With them linked, the library functions that the game's NATIVE code references
    # (RenderWare, CRT, data tables: config/ltcgfull_native_refs.txt from tools/nativerefs.py) are exported, which
    # keeps their declared conventions as in the game: without RenderWare in the link LTCG gave e.g.
    # D3DDevice_SetStreamSource 0x34EDB0 its stream number in EAX and 0x39140 / 0x3A740 / 0x3C790 lost their
    # match. $B3_LTCGFULL_NATIVE_REFS=0 turns the exports off.
    libs = os.environ.get("B3_LTCGFULL_LIBS", DEFAULT_LIBS).split()
    extra_libs = "".join(f'"{lib}"\n' for lib in libs)
    # (f41d) $B3_LTCGFULL_LIB_MEMBERS (default 1; =0 the old recipe, another baseline): the CIL libraries' members the game holds
    # (config/ltcgfull_lib_members.txt) are extracted and linked as explicit objects in front of their library.
    # Pulled from the library while references are resolved, the members give D3D::BlockOnTime 0x351770 the
    # declared stdcall instead of the game's time-in-EAX (its cycle with SetFence / MakeRequestedSpace is entered
    # elsewhere); as link inputs they reproduce the game's state in any order, without config's pin.
    if libs:
        if libmembers.enabled():
            extra_libs = "\n".join(libmembers.expand_lines(extra_libs.splitlines(), libmembers.extract())) + "\n"
    native =os.environ.get("B3_LTCGFULL_NATIVE_REFS", "1")     # "0" = off, "1" = the config list, else a list file
    if libs and native != "0":
        # A NATIVE object (no /GL) that takes the functions' addresses, as RenderWare's objects do in the game.
        # (/EXPORT of the library names ends in LNK1000 "Internal error during BuildImage".) Only the stdcall C
        # names `_Name@N` can be declared from C; the two C++ names of the list are skipped.
        import nativerefs
        listed = nativerefs.read_names() if native == "1" else nativerefs.read_names(native)
        # (esc693) `@Name@N` = fastcall functions; a bare `_Name` = a library GLOBAL the native code references
        # (D3D__DirtyFlags, D3D__RenderState, D3D__TextureState: RenderWare's inline state setters), which makes
        # it escape as in the game: +0x43020 +0x44470 +0x38200 +0x3B6B0. $B3_LTCGFULL_NATIVE_DATA=0 skips those.
        names = [("__stdcall",) + m.groups() for m in (re.fullmatch(r"_(\w+)@(\d+)", n) for n in listed) if m]
        names += [("__fastcall",) + m.groups() for m in (re.fullmatch(r"@(\w+)@(\d+)", n) for n in listed) if m]
        skip = NATIVE_REF_FALSE | (set() if libmembers.libcmt_enabled() else NATIVE_REF_NEEDS_LIBCMT)
        names = [n for n in names if n[1] not in skip]
        data = [n[1:] for n in listed if re.fullmatch(r"_[A-Za-z]\w*", n)]
        if os.environ.get("B3_LTCGFULL_NATIVE_DATA", "1") == "0":
            data = []
        if names or data:
            ref_c = os.path.join(OUT, "nativerefs.c")
            open(ref_c, "w").write(
                "".join(f"extern void {cc} {n}({', '.join(['int'] * (int(b) // 4)) or 'void'});\n"
                        for cc, n, b in names)
                + "".join(f"extern char {n}[];\n" for n in data)
                + "void *const b3_ltcgfull_native_refs[] = {\n"
                + "".join(f"    (void *){n},\n" for _, n, _b in names)
                + "".join(f"    (void *){n},\n" for n in data) + "};\n")
            ref_obj = os.path.join(OUT, "nativerefs.obj")
            rr = xdk.run("cl", ["/nologo", "/c", "/O1", ref_c, f"/Fo{ref_obj}"], capture_output=True, text=True)
            if not os.path.exists(ref_obj):
                sys.exit("nativerefs.c failed:\n" + rr.stdout + rr.stderr)
            extra_libs += f'"{ref_obj}"\n'
        # (w5d) C++-named library functions the list cannot declare from C (`?MakeRequestedSpace@D3D@@YGPCKKK@Z`): one
        # hand-written native C++ object, config/ltcgfull_native_pins.cpp, takes their addresses the same way.
        pins_src = os.path.join(ROOT, "config", "ltcgfull_native_pins.cpp")
        if os.path.exists(pins_src) and os.environ.get("B3_LTCGFULL_NATIVE_PINS", "1") != "0":
            pins_obj = os.path.join(OUT, "nativepins.obj")
            rr = xdk.run("cl", ["/nologo", "/c", "/O1", pins_src, f"/Fo{pins_obj}"], capture_output=True, text=True)
            if not os.path.exists(pins_obj):
                sys.exit("native pins failed:\n" + rr.stdout + rr.stderr)
            extra_libs += f'"{pins_obj}"\n'
    open(rsp, "w").write("\n".join(f'"{o}"' for _, o in objs) + f'\n"{support}"\n' + extra_libs
                         # (/EXPORT takes C names undecorated: the linker adds the leading underscore back)
                         + "".join(f"/EXPORT:{e[1:] if e.startswith('_') else e}\n" for e in exports))
    if rsp_only:
        return
    # (esc692) B3_LTCGFULL_ICF=1: identical-COMDAT folding, as the game's link did (twins written twice in the source
    # share one address there: FlowState130_PromptResult/2 0x6F0C0, FlowState164_6EBA0/Mode4 0x6EBA0, CMatrix::GetQuat /
    # GetQuatOf 0x11B10). (i8t) Default on: no two of the game's functions are identical (build/reports/i8t.txt);
    # B3_LTCGFULL_ICF=0 = the old link (needed to reproduce snapshots up to ltcgfull_i6, another baseline).
    icf = ["/OPT:ICF"] if os.environ.get("B3_LTCGFULL_ICF") != "0" else []
    # (w5d) $B3_LTCGFULL_LINKFLAGS: extra linker flags for experiments (`/d2:-inlT52`: the inliner's threshold)
    xflags = shlex.split(os.environ.get("B3_LTCGFULL_LINKFLAGS", ""))
    r = xdk.run("link", ["/nologo", "/DLL", "/NOENTRY", "/NODEFAULTLIB", "/OPT:NOREF", *icf, "/LTCG", *xflags,
                         "/FORCE:UNRESOLVED", "/FORCE:MULTIPLE", f"/MAP:{mapf}", f"/OUT:{dll}", f"@{rsp}"],
                capture_output=True, text=True)
    # the unresolved-symbol warnings (LNK2001/2019) list undecompiled callees and declaration/definition mismatches
    open(os.path.join(OUT, "link.log"), "w").write(r.stdout + r.stderr)
    if not os.path.exists(dll):
        sys.exit("link failed:\n" +(r.stdout + r.stderr)[-3000:])
    if libs and libmembers.enabled():
        late = libmembers.pulled(mapf)
        if late:    # a code member pulled from the library lands after globals.obj (final-link.md "f41d")
            print("warning: CIL members still pulled from the libraries (add them to "
                  "config/ltcgfull_lib_members.txt before globals.obj): " + " ".join(late), flush=True)


def compare_all(a, objs, failed):
    dll, mapf = os.path.join(OUT, "game.dll"), os.path.join(OUT, "game.map")

    base, tva, text = harness.pe_text(dll)
    syms = harness.map_symbols(mapf)
    orig = Xbe(repo_paths.orig("default.xbe"))
    orig_starts = harness.original_function_starts()
    new_starts = sorted(set(syms.values()))
    orig_img = (orig.base, orig.base + orig.hdr["size_image"])
    new_img = (base, base + 0x1000000)
    # /FORCE:UNRESOLVED resolves every missing symbol to RVA 0, i.e. the image base (plus any field offset), so all
    # unresolved references share one address and used to fail the 1:1 mapping check (esc12: 239 false losses).
    unresolved = (base, base + 0x1000)
    objof = map_objects(mapf)

    per_file, total, matched = {}, 0, 0
    for src, _ in objs:
        rel = os.path.relpath(src, ROOT).replace(os.sep, "/")
        res = {}
        for va_s, name in harness.find_targets([src]):
            va = int(va_s, 16)
            cand = _pick(syms, objof, name, src)
            if len(cand) != 1:
                res[va_s] = "not emitted" if not cand else "ambiguous"
                continue
            sva = syms[cand[0]]
            o_end = next((f for f in orig_starts if f > va), None)
            n_end = next((v for v in new_starts if v > sva), None)
            o = harness.func_insns(harness.orig_code(orig, va, o_end), va, o_end)
            n = harness.func_insns(text[sva - tva:], sva, n_end)
            ok = harness.compare(o, n, orig_img, new_img, a.show_diffs, unresolved) if a.show_diffs \
                else _quiet_compare(o, n, orig_img, new_img, unresolved)
            res[va_s] = "MATCH" if ok else "differs"
        if res:
            per_file[rel] = res
            m = sum(v == "MATCH" for v in res.values())
            total += len(res)
            matched += m
            print(f"{rel:60} {m:4}/{len(res):<4} match in whole-program link")
    print(f"\nltcg-full: {matched}/{total} annotated functions match in the whole-program link "
          f"({len(failed)} files failed to compile)")
    order = getattr(a, "order", None)
    jpath = os.path.join(OUT, "ltcgfull.json")
    if getattr(a, "reuse", False) and os.path.exists(jpath):      # --reuse compares the last link: keep its order
        try:
            order = json.load(open(jpath)).get("order", order)
        except ValueError:
            pass
    import linkpad
    json.dump(dict(files=per_file, matched=matched, total=total, order=order, pad=linkpad.text(linkpad.settings()) or 0,
                   icf=os.environ.get("B3_LTCGFULL_ICF") != "0",     # relink.py follows the snapshot's setting
                   libcmt=libmembers.libcmt_enabled(), header_consts=hdrlink.enabled(),
                   root_order=os.environ.get("B3_LTCGFULL_ROOT_ORDER", "0")), open(jpath, "w"), indent=1)


def _quiet_compare(o, n, orig_img, new_img, unresolved):
    import contextlib
    import io
    with contextlib.redirect_stdout(io.StringIO()):
        return harness.compare(o, n, orig_img, new_img, False, unresolved)


def map_objects(mapf):
    """Map symbol -> object file name (the map's Lib:Object column)."""
    out = {}
    for line in open(mapf, errors="replace"):
        m = re.match(r"\s*[0-9a-f]{4}:[0-9a-f]{8}\s+(\S+)\s+[0-9a-f]{8}\s+(?:f\s+)?(?:i\s+)?(\S+)\s*$", line)
        if m:
            out[m.group(1)] = m.group(2)
    return out


if __name__ == "__main__":
    main()
