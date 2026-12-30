"""Phase 5 hybrid final link: the game rebuilt in the shape the real build must have, measured against the original.

usage: python tools/finallink.py [--jobs N] [--relink] [--no-order] [--no-init-blob] [--passes N] [--out DIR]
                                 [--obj-root DIR] [--data-at-orig [--data-redirect]] [--blob-libs]
       then: python tools/finaldiff.py            (the comparison report; docs/research/final-link.md)

Unlike tools/mvplink.py (a bootable MVP: traps for missing code, B3_MVP drafts, runtime data fixes), this link has
everything at its place and nothing the real build wouldn't have:
 1. Game code: every src/**/*.cpp compiled with the game flags and /GL, WITHOUT /DB3_MVP (MVP-only drafts stay out).
    Every game function (aligned starts in 0x11000-0x1CF05E, config/function_starts_vtable_agent.csv, minus
    config/not_functions.txt) that src doesn't define is carried over from the XBE as a delinked code blob
    (mvplink.Blobs, the tools/delink.py mechanism: relocation sites zeroed, relocations against _f_<va>/_d_<va>), one
    COMDAT section per function, so that
 2. an /ORDER file can lay out .text in the original's function order: src functions by decorated name and blob
    functions by _f_<va> interleave (the linker orders LTCG-generated COMDATs and object COMDATs alike; experiment
    build/finallink/exp). The .CRT$XCU initialiser bodies (0x257580-0x2CC200) are one more blob; RenderWare, the EA
    SDK and XHV are blobs as in mvplink; .rdata/.data are whole data blobs (minus the IAT).
 3. XDK libraries in the order of the original's library records (XAPILIB, XMV, DSOUND, XBOXKRNL, XONLINES, XVOICE,
    LIBCMT, LIBCPMT, LIBC, D3D8LTCG, XGRAPHCL), d3d8ltcg/xgraphicsltcg inside /LTCG.
 4. Unresolved names close as in mvplink (mvplink.resolve: alias to blob/lib/src symbols); what is left becomes a
    trap stub or zero-filled data (counted: the real build can have none).
 5. /LTCG /OPT:REF link, imagebld (the original certificate fields), retail XOR keys (default.retail.xbe), and an
    attempt at tools/xbe_finalize.py (q32x: copies a short list of header fields and refuses when any other byte of the file differs).
Blob code calls src functions with the original's custom conventions; LTCG chooses our functions' conventions from
the src callers it sees. That boundary is measured (tools/finaldiff.py), not solved.

  --relink    reuse build/finallink/obj        --no-order   no /ORDER file (the linker's natural order)
  --own-rw    (rwl) the complete files of src/renderware in the place of their part of b3rw.lib (tools/rwlink.py; with --own-data --blob-libs)
  (q4x) With --blob-libs the EA SDK comes from src/eaonline (its 26 objects as b3ea.lib, in the blob's place), a first
              object names one symbol of every XDK library file in the game's load order (config/library_order.txt,
              written by tools/libplace.py --write), and ten library files whose version we do not have (QFE 7 of
              xonlines, QFE 4 of xvoice) are blobs named qfe_*. --no-libraries / --no-ea / --no-lib-order / --no-qfe
              switch these off; --blob-game links the libraries without any src/ object (about 1 min);
              tools/libplace.py --link DIR compares the libraries of the result with the XBE.
  --snapshot DIR   (p2x) link the objects of a FINISHED tools/ltcgfull.py run instead of compiling: its link.rsp's own
              object order (root-order object, data stand-ins, native data definitions), its explicit CIL-library
              members, and its /EXPORT list and native references as address references from a discardable native
              object. This is ltcgfull's present recipe, so a function that matches there keeps its code here.
              Implies --relink. The snapshot is only read. Always give --out too.
Outputs (build/finallink/): default.exe/.map, default.xbe, default.retail.xbe, order.txt, src_va.csv,
blob_funcs.csv, traps.csv/aliases.csv (mvplink.write_tables), link_pass*.log, summary.json.
"""
import argparse
import bisect
import concurrent.futures
import csv
import glob
import itertools
import json
import os
import pickle
import re
import shlex
import shutil
import struct
import subprocess
import sys
import zlib

sys.path.insert(0, os.path.dirname(__file__))
import repo_paths  # noqa: E402
import srcsets  # noqa: E402
import xdk  # noqa: E402
import harness  # noqa: E402
import hdrlink  # noqa: E402
import libmatch  # noqa: E402
import libtables  # noqa: E402
import ltcgfull  # noqa: E402
import mvplink  # noqa: E402
from blobrelink import imagebld_args  # noqa: E402
from coff import Coff  # noqa: E402
from xbe import Xbe  # noqa: E402

ROOT = xdk.ROOT
OUT = os.path.join(ROOT, "build", "finallink")
GAME = mvplink.GAME
INIT_CODE = (0x257580, 0x2CC200)     # .CRT$XCU dynamic initialiser bodies (text_regions.csv "init")
# game functions the compiler generates (no source): tu_split.csv TU 0 is the vector constructor iterator
SECOND_SWEEP = "__imp__XcBlockCryptCBC@28"      # (q12x) first kernel import of the linker's second sweep over the libraries
COMPILER_GENERATED = {0x11000: "??_H@YGXPAXIHP6EPAX0@Z@Z"}
# library record order of the original XBE (x.libs); taken as its link order
LIBS = ["xapilib.lib", "xmv.lib", "dsound.lib", "xboxkrnl.lib", "xonlines.lib", "xvoice.lib", "libcmt.lib",
        "libcpmt.lib", "libc.lib", "d3d8ltcg.lib", "xgraphicsltcg.lib"]
# --blob-libs (esc63): the carried-over RenderWare, EA online SDK and XHV code as libraries, each inserted into LIBS
# before the named XDK library. The original's .text tail (text_regions.csv) reads xgraphicsltcg (LTCG), xapilib,
# dsound, xboxkrnl stubs, RW (0x1D7040), xonlines, EA (0x210710), xvoice, XHV (0x241FE0), libcmt, libc, and a second
# sweep xapilib, xboxkrnl stubs, RW (0x24D5A0), xvoice
# (the RW code after the CRT, 0x24D5A0, is referenced only by RW code at 0x1D7040...: the original pulled it in the
# second sweep, so it was in an RW library listed before the one that references it; b3rw2 ahead of b3rw does that)
BLOB_LIBS = [("b3rw.lib", [(0x1D7036, 0x20F9AE)], "xonlines.lib"),
             ("b3ea.lib", [(0x210710, 0x2276E9)], "xvoice.lib"),
             ("b3xhv.lib", [(0x241FE0, 0x243215)], "libcmt.lib"),
             ("b3rw2.lib", [(0x24D594, 0x24DAD2)], "b3rw.lib")]
# (q26x) --own-data: the data of these libraries, cut out of the original like their code; all other library data comes from the real library files.
# (0x36EEE8-0x36F7E4, the texts of the online errors, comes from src/eaonline/xlusermessages.cpp and lobbymessages.cpp: q27x)
# (pb2) RenderWare's .bss begins at 0x41AA34: the 4 bytes in front of it are a static of dsound.lib's x86.obj (g_bSupportMMX), which our link has too.
LIB_BLOB_DATA = [("b3rw.lib", ".rdata", 0x36C38C, 0x36EDD8), ("b3rw.lib", ".data", 0x3C0810, 0x3C441C), ("b3rw.lib", ".bss", 0x41AA34, 0x41CC7C),
                 ("b3xhv.lib", ".rdata", 0x373FF8, 0x374010), ("b3xhv.lib", ".data", 0x3C60C0, 0x3C60F8), ("b3xhv.lib", ".bss", 0x41D28C, 0x41D29C),
                 ("b3rw2.lib", ".rdata", 0x374CDC, 0x374DD8), ("b3rw2.lib", ".data", 0x3C6F54, 0x3C6F58), ("b3rw2.lib", ".bss", 0x4205E0, 0x420630)]
# float literals inside RenderWare's part that XVOICE has too: COMDATs, the first library's copy stays, so they need the literal's own name
LIB_BLOB_LITERALS = [0x36C418, 0x36D0D8, 0x36D6B8, 0x36E830, 0x36E844]
# The game's own data (LTCG's), still needed from the original for what no object of ours has. It lies in discardable sections, which imagebld drops:
# tools/placerun.py takes from there only what is missing. (name, output section, first, end, zero-fill)
GAME_DATA_COPY = [("gcopy_rdata", "B3COPY", 0x3830E0, 0x3B2354, False), ("gcopy_data", "B3COPY", 0x3C7DC0, 0x41A7AC, False),
                  ("gcopy_bss", "B3ZERO", 0x420AD8, 0x76B93C, True)]
DATA_SECTIONS = [(".rdata", 0x40000040), (".data", 0xC0000040), ("DOLBY", 0x40000040), ("XON_RD", 0x40000040), (".data1", 0xC0000040)]


def own_data_regions(x):
    """(q26x) the blob regions of --own-data in place of the three data regions"""
    chars = {".rdata": Coff.RDATA, ".data": Coff.DATA, ".bss": Coff.BSS}
    out = []
    for lib, sec, lo, hi in LIB_BLOB_DATA:
        for v in [v for v in LIB_BLOB_LITERALS if lo <= v < hi] + [hi]:
            if lo < v:
                out.append(dict(name=f"libd_{lo:06x}", sec=sec, start=lo, end=v, chars=chars[sec], align=4))
                if sec == ".bss":
                    out[-1].update(bss=True, raw_end=lo)
            if v < hi:
                label = "__real@%08x" % struct.unpack("<I", x.read_va(v, 4))[0]
                out.append(dict(name=f"libd_{v:06x}", sec=sec, start=v, end=v + 4, chars=chars[sec], align=4, comdat=2, label=label))
            lo = v + 4
    for name, sec, lo, hi, zero in GAME_DATA_COPY:
        out.append(dict(name=name, sec=sec, start=lo, end=hi, chars=0x42000080 if zero else 0x42000040, align=16))
        if zero:
            out[-1].update(bss=True, raw_end=lo)
    return out


def game_functions():
    """Sorted [(va, end)] of the original's game functions: 16-byte aligned starts (the vetted start list, else
    Ghidra's), each running to the next start (int3 padding and jump tables included)."""
    nfp = os.path.join(ROOT, "config", "not_functions.txt")
    nf = {int(l.split()[0], 16) for l in open(nfp, encoding="utf-8") if l.strip() and not l.startswith("#")} \
        if os.path.exists(nfp) else set()
    starts = {v for v in harness.original_function_starts()
              if GAME[0] <= v < GAME[1] and v % 16 == 0 and v not in nf}
    # (p2x) and what src/ annotates: 11 starts the list lacks (0x4B4D0, 0x94DD0, 0xA4BC0, 0xCF510, 0xCFC70, 0xF2570,
    # 0xF9850, 0xFD7D0, 0xFE100, 0x18E860, 0x1BE740) stood in no /ORDER line and made the function in front too long
    starts = sorted(starts | annotated_starts())
    return list(zip(starts, starts[1:] + [GAME[1]]))


_ANNOTATED = None


def annotated_starts():
    """(p2x) The game addresses with a `// FUNCTION:` annotation in src/ (read once per process)."""
    global _ANNOTATED
    if _ANNOTATED is None:
        srcs = [s for s in glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True)
                if not os.path.basename(s).startswith("_")]
        vas = {int(v, 16) for v, _n in harness.find_targets(srcs)}
        _ANNOTATED = {v for v in vas if GAME[0] <= v < GAME[1] and v % 16 == 0}
    return _ANNOTATED


def custom_convention(vas, extra=()):
    """(p2x) The functions of `vas` that take an argument in a register no standard convention uses: the test of
    ltcgfull.export_names (esc595). No data word can point at them; a dword that looks like it is a coincidence.
    extra: more registers that count (EDX for calls from the initialiser bodies: those are LTCG code too)."""
    import convprobe
    img, out = convprobe.xbe_image(), set()
    for va in vas:
        c = convprobe.analyse(img, va)
        regs = set(c["reg_in"]) & ({"eax", "ebx", "esi", "edi", "ebp"} | set(extra)) if c else set()
        if regs and all((c["why"].get(r) or (0, 1))[1] is None for r in regs):
            out.add(va)
    return out


def vtable_targets():
    out = set()
    for line in open(os.path.join(ROOT, "config", "vtable_slots.csv")).read().splitlines()[1:]:
        f = line.split(",")
        if len(f) >= 3 and f[2].startswith("0x"):
            out.add(int(f[2], 16))
    return out


def tu_of():
    rows = [(int(r["start_va"], 16), int(r["end_va"], 16), r["provisional_path"])
            for r in csv.DictReader(open(os.path.join(ROOT, "config", "tu_split.csv"), encoding="utf-8"))]
    rows.sort()
    starts = [r[0] for r in rows]

    def f(va):
        i = bisect.bisect_right(starts, va) - 1
        return rows[i][2] if i >= 0 and va < rows[i][1] else ""
    return f


class FinalBlobs(mvplink.Blobs):
    """mvplink's blobs plus one COMDAT region per undecompiled game function and the initialiser bodies."""

    def __init__(self, x, hits, game_ranges, init_blob=True, data_at_orig=False, init_cut=0, libs=None, qfe=False, plan=None, own_data=False, own_rw=None):
        super().__init__(x, hits)
        if libs:
            # (q4x) the EA SDK's code comes from src/eaonline; data pointers inside data the libraries and the EA objects
            # bring themselves stay raw (the blob's copy of that data is read by nobody, and as references they would load
            # library files before their turn)
            skip = libs.own_data
            if libs.ea_objs:
                self.regions = [r for r in self.regions if not EA_RANGES[0][0] <= r["start"] < EA_RANGES[0][1]]
                skip = sorted(skip + EA_RANGES[1:])
            starts = [a for a, _b in skip]
            inside = lambda s: any(skip[i][0] <= s < skip[i][1] for i in
                                   range(max(0, bisect.bisect_right(starts, s) - 3), bisect.bisect_right(starts, s)))
            # (q26x) .. but for the data of the files of another version, which are cut out of the original: g_PresenceURLs 0x3C44C0 is two pointers
            cut_out = [(p[1], p[2]) for q in libs.qfe if qfe for p in q.get("data", ())]
            self.relocs = [r for r in self.relocs if not (r[0] >= 0x36B7C0 and inside(r[0])) or any(a <= r[0] < b for a, b in cut_out)]
            folds = folded_functions(self.relocs)
            if own_rw:                          # (rwl) those of our objects are repeated in the object
                own_rw.repeat_folds([f[0] for f in folds])
            for lo, hi, nxt in folds:
                r = next((r for r in self.regions if r["start"] <= lo and nxt < r["end"] and r["sec"] == ".text"), None)
                if r is None:                   # not in a part cut out of the original: the library itself brings it
                    continue
                self.regions += [dict(r, name=f"code_{lo:06x}", start=lo, end=hi, comdat=2, fold=True), dict(r, name=f"code_{nxt:06x}", start=nxt)]
                r["end"] = lo
            for r in self.regions:              # (q20x) 0x24D594 is int3 padding behind the import jumps: with it the part began 0x10 late
                if r["start"] == 0x24D594:
                    r.update(start=0x24D5A0, name="code_24d5a0")
                elif r["start"] == 0x1D7036:    # (q25x) the same behind the first six: RenderWare's first function is 0x1D7040, and a
                    r.update(start=0x1D7040, name="code_1d7040")     # 16-aligned section with 6 bytes of lead went to the next boundary, +0x10
            for q in libs.qfe if qfe else ():
                q["regions"], q["blob_names"] = [], []
                for s, lo, hi, flags in q["parts"]:
                    r = dict(name=f"qfe_{os.path.splitext(q['member'])[0]}_{lo:06x}", sec=s, start=lo, end=hi, align=1,
                             chars=flags, code=bool(flags & 0x20))
                    self.regions.append(r)
                    q["regions"].append(r["name"])
                for s, lo, hi, flags, label in q["shared"]:        # (q20x) COMDAT literals under their own names: the later file's copy is dropped
                    self.regions.append(dict(name=f"qfe_{os.path.splitext(q['member'])[0]}_{lo:06x}", sec=s, start=lo, end=hi, align=4,
                                             chars=flags, comdat=2, label=label))
                    q["regions"].append(self.regions[-1]["name"])
                for s, lo, hi, flags, al in q.get("data", ()):     # (q26x) --own-data
                    self.regions.append(dict(name=f"qfe_{os.path.splitext(q['member'])[0]}_{lo:06x}", sec=s, start=lo, end=hi, align=al, chars=flags))
                    if s == ".bss":
                        self.regions[-1].update(bss=True, raw_end=lo)
                    q["regions"].append(self.regions[-1]["name"])
        self.regions += [dict(name=f"g_{a:06x}", sec=".text", start=a, end=b, chars=Coff.CODE, align=16, comdat=2)
                         for a, b in game_ranges]
        if plan:                # (q1x) --own-inits: only the start-up functions our objects do not produce
            self.regions += hdrlink.init_regions(plan, Coff.CODE)
            self.relocs = [r for r in self.relocs if hdrlink.keep_reloc(plan, r)]
        elif init_blob:
            # LTCG puts dynamic initialisers in .text$yc, which sorts after every .text contribution (the src ones
            # land there in our map): the original's bodies at the end of .text are that group
            self.regions.append(dict(name="xcu_init", sec=".text$yc", start=INIT_CODE[0], end=INIT_CODE[1] - init_cut,
                                     chars=Coff.CODE, align=16))
        # .data's zero-fill tail (the original's .bss, after its raw size) as an uninitialised section, so it is
        # not stored in the file
        da = next(r for r in self.regions if r["name"] == "data")
        cut = (da["raw_end"] + 31) & ~31
        if cut < da["end"]:
            self.regions.append(dict(name="bss", sec=".bss", start=cut, end=da["end"], chars=Coff.BSS, align=32,
                                     bss=True, raw_end=cut))
            da["end"] = cut
        if own_data:            # (q26x)
            self.regions = [r for r in self.regions if r["name"] not in ("rdata", "data", "bss")] + own_data_regions(x)
        elif data_at_orig:
            # --data-at-orig (esc61): the original .rdata, .data and its zero-fill tail as one contiguous run right
            # after the kernel thunk table (.idata$5). All three are plain `.rdata` contributions: in that group the
            # non-LTCG objects come in command-line order (the three blob objects are consecutive and precede
            # mvp_support and the libraries) and LTCG's data comes after all of them, so nothing lands inside the
            # run. (`.idata$x/y/z` groups don't work: only .idata$5 is merged into .rdata; the rest becomes an
            # .idata section that imagebld drops.) Every original data address is then at its original offset from
            # the thunk table; a .text$ya pad (main) moves the whole run to the original VA. Not a runnable layout:
            # .data lands in the read-only section, and the libraries'/LTCG's own data follows the run.
            for r in self.regions:
                if r["name"] == "rdata":
                    r.update(align=16)     # 0x36BA10: 16-aligned, directly after the 0x250-byte IAT
                # the same characteristics as .rdata too: a writable `.rdata` contribution becomes a second PE
                # section of that name, placed after .data. Alignment 16 for all three: the group starts at its
                # largest contribution alignment, and 32 would put it at 0x260 instead of right after the IAT
                # (0x36B7C0 + 0x250); 0x3B2360 and the bss cut are 16-aligned anyway.
                elif r["name"] == "data":
                    r.update(sec=".rdata", chars=Coff.RDATA, align=16)
                elif r["name"] == "bss":
                    r.update(sec=".rdata", chars=Coff.RDATA, align=16, bss=False)   # raw zeros: contiguous run
        if own_rw:              # (rwl) RenderWare's copy without the parts our own objects bring
            self.regions = own_rw.cut(self.regions)
            self.relocs = [r for r in self.relocs if not own_rw.no_address(r[2])]
        self._sorted = sorted(self.regions, key=lambda r: r["start"])
        self._starts = [r["start"] for r in self._sorted]
        self._reach = list(itertools.accumulate((r["end"] for r in self._sorted), max))
        self._ends = {r["end"]: r for r in self._sorted}
        self._game_starts = {va for va, _ in game_functions()}
        # (q26x) relocs.csv has 121 "certain" addresses of game code in library code that are none: member offsets (`lea eax, [ebx + 0x21BF4]` in
        # storul.obj), flag masks and D3D methods, and 0x1DD403 inside the jump-table entry 0x1DD400. No library names the middle of a game
        # function, and nothing behind the initialisers (XMV .. XPP) names the game at all
        library = lambda s: GAME[1] <= s < INIT_CODE[0] or INIT_CODE[1] <= s < 0x36B7C0
        self.relocs = [r for r in self.relocs if not (r[1] == "DIR32" and library(r[0]) and GAME[0] <= r[2] < GAME[1]
                                                      and (r[2] not in self._game_starts or r[0] >= INIT_CODE[1]))]
        for q in libs.qfe if libs and qfe else ():
            q["blob_names"] = [self.sym(p[1]) for p in q["parts"] + q["shared"] + q.get("data", [])]
        self.drop_false_references(init_blob)

    def drop_false_references(self, init_blob):
        """(p2x) A blob's reference to a src function is a native reference: LTCG then keeps the function's declared
        convention. Two kinds of it do not exist in the game and are left out (the bytes stay as they are, counted in
        `dropped_refs`): a data dword that equals the address of a function with register arguments (0x300A0 in .rdata,
        0x60EE0 in .data: coincidences, as in ltcgfull.export_names), and the calls of the initialiser blob to functions
        with register arguments (constructors, 0x4D990, ..: in the game both sides are LTCG code)."""
        init = lambda s: init_blob and INIT_CODE[0] <= s < INIT_CODE[1]
        data = lambda s: 0x36B7C0 <= s < 0x76B940
        src = annotated_starts()
        cand = {t for s, _t, t, _k, _c in self.relocs if t in src and data(s)} - vtable_targets()
        icand = {t for s, _t, t, _k, _c in self.relocs if t in src and init(s)}
        bad, ibad = custom_convention(cand), custom_convention(icand, ("edx",))
        keep, self.dropped_refs = [], []
        for r in self.relocs:
            s, t = r[0], r[2]
            (self.dropped_refs if (t in bad and data(s)) or (t in ibad and init(s)) else keep).append(r)
        self.relocs = keep

    def build(self, extra_defs=()):
        """(q29x) mvplink's objects, and in the object of each of folded_functions() its copies"""
        objs = super().build(extra_defs)
        for r in self.regions:
            if r.get("fold"):
                more = [n for n, va in (getattr(self, "extra_names", None) or {}).items() if va == r["start"]]
                fold_object(os.path.join(mvplink.OUT, "blobs", r["name"] + ".obj"), [self.sym(r["start"])] + more,
                            bytes(self.x.read_va(r["start"], r["end"] - r["start"])))
        return objs

    def region_of(self, va, end_ok=False):
        i = bisect.bisect_right(self._starts, va) - 1
        # (q26x) a part can lie inside another one: localtalker.obj's constants 0x3A8088-0x3A8300 in the middle of the copy of the game's .rdata
        while i >= 0 and self._reach[i] > va:
            if va < self._sorted[i]["end"]:
                return self._sorted[i]
            i -= 1
        # esc63: a game function's start is never the end of the blob before it. The end_ok label (an end-of-table
        # pointer) at the next function's start shadowed the src definition: a vtable slot 0x159A80 / 0x18CA70 bound
        # to the end of blob g_159750 / g_18c940, the src function went unreferenced and /OPT:REF dropped it
        if va in self._game_starts:
            return None
        return self._ends.get(va) if end_ok else None


def compiler_helper(name, own):
    """(q29x) A name of ours for one of the compiler's own functions, with the same calling convention: `ConstructArray` (netsession.cpp) for the vector
    constructor iterator ??_H 0x11000. mvplink.decorated_conv() cannot read `??_H@YG..`, which has no `@@`, so the call in 0xFC3D0 went to a trap byte"""
    a, b = re.match(r"\?\w+@@(Y[AGI])", name), re.match(r"\?\?_[A-Z]@(Y[AGI])", own)
    return bool(a and b and a.group(1) == b.group(1))


def code_elsewhere(d, x, names):
    """(q29x) linkicf.shifts() on a finished link: one function too many or too few in front puts everything behind it at a wrong address
    (finallink_i43own: 0x10 from 0x1F30E0 on). names = {address: name}, ours and the libraries'; RenderWare's parts bring theirs. Runs of two or more"""
    import linkicf
    starts = {}
    for n, rva in pe_section_rvas(os.path.join(d, "default.exe")):
        starts.setdefault(n, 0x400000 + rva)
    syms = harness.map_symbols(os.path.join(d, "default.map"))
    all_ = {int(m.group(1), 16): s for s in syms for m in [re.fullmatch(r"_f_([0-9a-f]{8})", s)] if m}
    all_.update({va: s for va, s in names.items() if va < 0x36B7C0})
    return [r for r in linkicf.shifts(syms, starts, {s["name"]: (s["va"], s["vsize"]) for s in x.sections}, all_) if r[3] > 1]


def pe_section_rvas(exe):
    """[(name, rva)] of a PE image's sections."""
    d = open(exe, "rb").read()
    pe = struct.unpack_from("<I", d, 0x3C)[0]
    nsec = struct.unpack_from("<H", d, pe + 6)[0]
    opt = struct.unpack_from("<H", d, pe + 20)[0]
    out = []
    for i in range(nsec):
        o = pe + 24 + opt + i * 40
        out.append((d[o:o + 8].rstrip(b"\0").decode(), struct.unpack_from("<I", d, o + 12)[0]))
    return out


def order_name(sym):
    """/ORDER entries: the linker prefixes '_' to names (LNK4037 '__fc' for an entry '_fc'), so C names lose theirs."""
    return sym[1:] if sym.startswith("_") else sym


def src_va_map(objs, mapf):
    """decompiled va -> decorated name in our link (as mvplink main)."""
    syms = harness.map_symbols(mapf)
    objof = ltcgfull.map_objects(mapf)
    out, ambiguous = {}, []
    for src, _ in objs:
        hints = annotation_hints(src)
        for va_s, name in harness.find_targets([src]) + disabled_targets(src):
            cand = ltcgfull._pick(syms, objof, name, src)
            if not cand and "::" in name and "(" not in name:
                parts = name.split("::")
                cand = ltcgfull._pick(syms, objof, "?" + parts[-1] + "@" + "@".join(reversed(parts[:-1])) + "@@", src)
            if not cand and hints.get(va_s):
                # esc64: `// FUNCTION: 0x... NONMATCHING` makes find_targets take the status word as the symbol
                # (and `?Sym@@(NONMATCHING: ...` glues it on): the src definition was never mapped, the function
                # stayed a blob whose calls forced standard conventions on its callees (0x6E370 -> SetState 0x146E0)
                cand = ltcgfull._pick(syms, objof, hints[va_s], src)
            if len(cand) > 1:
                # a function-local class's members contain the function's name (`??0__unnamed@?2??GatherWalls@...`,
                # `??0Probe@?CC@??Func_11D460@@...`): keep the symbols that start with the substring
                n = hints.get(va_s) or name
                own = [c for c in cand if c.startswith(n) or c.startswith("?" + n + "@")]
                cand = own if len(own) == 1 else cand
            if len(cand) > 1:
                # overloads (Setup 0xF0EA0: CFeListPos * vs short *): the candidate naming the most class types of
                # the definition's parameter list, if that is one candidate
                types = set(re.findall(r"\b([A-Z]\w+)\s*[*&]", param_text(src, va_s)))
                score = {c: sum(1 for t in types if t + "@@" in c) for c in cand}
                best = [c for c in cand if score[c] == max(score.values())]
                cand = best if types and len(best) == 1 else cand
            if len(cand) > 1:
                # esc65: overloads that differ only in builtin types (SetItem 0xEF600 (int, int, float) vs its
                # forceinline (int, bool, float) sibling, which has no annotation): match the mangled parameter codes
                codes = builtin_param_codes(param_text(src, va_s))
                if codes:
                    best = [c for c in cand if c.endswith(codes + "@Z") or (codes == "X" and c.endswith("XZ"))]
                    cand = best if len(best) == 1 else cand
            if len(cand) == 1:
                out.setdefault(int(va_s, 16), cand[0])
            elif len(cand) > 1:
                ambiguous.append((int(va_s, 16), cand))
    # overloads (SetItem 0xEF600 vs its sibling): drop the candidates another address already claimed
    for _ in range(2):
        claimed = set(out.values())
        for va, cand in ambiguous:
            left = [c for c in cand if c not in claimed]
            if va not in out and len(left) == 1:
                out[va] = left[0]
    return out


def param_text(src, va_s):
    """The parameter list (up to the first ')') of the definition following `FUNCTION: va_s` in src, or ''."""
    text = open(src, encoding="utf-8", errors="replace").read()
    for m in list(harness.FUNC_RE.finditer(text)) + list(DISABLED_RE.finditer(text)):
        if m.group(1) == va_s:
            rest = text[m.end(4):]
            return rest[:rest.find(")")] if ")" in rest else ""
    return ""


BUILTIN_CODES = {"bool": "_N", "char": "D", "signed char": "C", "unsigned char": "E", "short": "F",
                 "unsigned short": "G", "int": "H", "unsigned int": "I", "unsigned": "I", "long": "J",
                 "unsigned long": "K", "float": "M", "double": "N", "__int64": "_J", "unsigned __int64": "_K"}


def builtin_param_codes(params):
    """The MSVC parameter codes of a parameter list made only of builtin types ('int item, bool on, float x' ->
    'H_NM'; 'void' -> 'X'), or None when any parameter is a pointer, reference, class or typedef, and for ''
    (param_text's 'not found' too)."""
    params = params.strip().lstrip("(").strip()
    if params == "void":
        return "X"
    if not params:
        return None
    out = []
    for p in params.split(","):
        words = [w for w in re.sub(r"=.*", "", p).split() if w != "const"]
        if len(words) < 2 or any(c in p for c in "*&[<:"):
            return None
        code = BUILTIN_CODES.get(" ".join(words[:-1]))
        if not code:
            return None
        out.append(code)
    return "".join(out)


DISABLED_RE = re.compile(harness.FUNC_RE.pattern.replace(r"//\s*FUNCTION:", r"//\s*DISABLED-FUNCTION:", 1))


def disabled_targets(src):
    """[(va, symbol substring)] of `// DISABLED-FUNCTION:` annotations (drafts kept out of the harness; built here
    under B3_FINAL_DRAFTS, e.g. 0x5EC40, 0x1BCA20). Not mapped when the definition is not compiled."""
    out = []
    for va, sym, _, decl in DISABLED_RE.findall(open(src, encoding="utf-8", errors="replace").read()):
        sym = sym or harness.symbol_hint(decl)
        if sym:
            out.append((va, sym))
    return out


def annotation_hints(src):
    """{va string: symbol substring} for annotations whose symbol field is a status word or has one glued on:
    the part before '(' if it is a symbol, else the symbol derived from the definition line (harness.symbol_hint)."""
    text = open(src, encoding="utf-8", errors="replace").read()
    out = {}
    for m in harness.FUNC_RE.finditer(text):
        va, sym, _, decl = m.groups()
        sym = sym or ""
        head = sym.split("(")[0]
        if head and not head.upper().startswith("NONMATCHING"):
            if head != sym:
                out[va] = head
            continue
        if decl.lstrip().startswith("#"):
            # a guard between the annotation and the definition (0xCA090: `#ifdef B3_MVP // ... (void, int b)`):
            # the definition is the first later line that is not a comment, blank or preprocessor line
            for line in text[m.end(4):].splitlines()[1:40]:
                s = line.strip()
                if s and not s.startswith(("//", "#")) and "(" in s:
                    decl = s[:s.index("(") + 1]
                    break
        try:
            hint = harness.symbol_hint(decl)
        except ValueError:
            hint = None
        if hint and re.fullmatch(r"\?[A-Za-z_]\w*(@[A-Za-z_]\w*)*@@", hint):
            out[va] = hint
    return out


def blob_libraries(objs, libs_=None):
    """--blob-libs: pack the RenderWare/EA/XHV code blob objects (code_<va>.obj) into BLOB_LIBS archives.
    Returns (objects left on the command line, the library list with the archives inserted).
    libs_ (q4x, a Libraries): the EA SDK's compiled objects are b3ea.lib, the qfe_* objects go into the patched copies."""
    left, members = [], {name: [] for name, _r, _b in BLOB_LIBS}
    if libs_:
        members["b3ea.lib"] = list(libs_.ea_objs)
        for name, own in getattr(libs_, "rw_members", {}).items():          # (rwl) --own-rw
            members[name] += own
        qfe = {os.path.basename(o)[:-4]: o for o in objs if os.path.basename(o).startswith("qfe_")}
        objs = [o for o in objs if o not in qfe.values()]
    for o in objs:
        m = re.match(r"(?:code|libd)_([0-9a-f]{6})\.obj$", os.path.basename(o))      # (members keep the order of the regions; libd_: q26x)
        lib = m and next((name for name, rs, _b in BLOB_LIBS if any(a <= int(m.group(1), 16) < b for a, b in
                                                                    rs + [(lo, hi) for n, _s, lo, hi in LIB_BLOB_DATA if n == name])), None)
        (members[lib].append(o) if lib else left.append(o))
    libs = list(LIBS)
    for name, _rs, before in BLOB_LIBS:
        if not members[name]:
            continue
        p = os.path.join(OUT, name)
        if os.path.exists(p):
            os.remove(p)
        r = xdk.run("lib", ["/nologo", f"/OUT:{p}", *members[name]], capture_output=True, text=True)
        if r.returncode:
            sys.exit(f"lib {name} failed: {(r.stdout + r.stderr)[-1500:]}")
        libs.insert([os.path.basename(l) for l in libs].index(before), p)
    if libs_ and qfe:
        libs = libs_.swap(libs, qfe)
    return left, libs


def coff_externs(path):
    """(p2x) Names of the undefined external symbols of an i386 COFF object."""
    d = open(path, "rb").read()
    symptr, nsym = struct.unpack_from("<II", d, 8)
    strtab, out, i = symptr + 18 * nsym, [], 0
    while i < nsym:
        o = symptr + 18 * i
        value, sec, _typ, cls, naux = struct.unpack_from("<IhHBB", d, o + 8)
        if cls == 2 and sec == 0 and value == 0:
            if d[o:o + 4] == b"\0\0\0\0":
                s = strtab + struct.unpack_from("<I", d, o + 4)[0]
                out.append(d[s:d.index(b"\0", s)].decode("latin-1"))
            else:
                out.append(d[o:o + 8].rstrip(b"\0").decode("latin-1"))
        i += 1 + naux
    return out


# (p6x) Library functions some native object references although the image shows no such call. The four SetTextureState_*
# keep their stdcall form in the game (0x3553F0, 0x355500, 0x355570, 0x3555C0) and are called only by D3D's own CIL code:
# RenderWare was compiled with D3D8.h, whose inline D3DDevice_SetTextureStageState (line 1948 on) names them.
# XVoiceCreateMediaObjectEx (0x369C87) is called at 0x24F931 / 0x24F958 by localtalker.obj of the XVOICE QFE 4 the game was
# linked with; the QFE 1 in our XDK does not call it, and 0x551 bytes of XPP were missing.
LIBRARY_REFS = ["_D3DDevice_SetTextureState_TexCoordIndex@8", "_D3DDevice_SetTextureState_BumpEnv@12",
                "_D3DDevice_SetTextureState_BorderColor@8", "_D3DDevice_SetTextureState_ColorKeyColor@8",
                "_XVoiceCreateMediaObjectEx@28"]
# (p6x) The library sections in the order of the original image: the linker creates sections in the order it meets them,
# so empty ones in the first object fix it (ours had XNET in front of XONLINE).
LIBRARY_SECTIONS = [".text", "XMV", "DSOUND", "WMADEC", "XONLINE", "XNET", "D3D", "XGRPH", "XPP"]
# (q32x) Link.Exe fills the bytes in front of a contribution with int3, but for the ones behind an EMPTY contribution of small alignment, which stay 0
# (build/agent_q32x/padexp.py). In a section whose code is LTCG's the empty one of the first object ends up behind the code: four bytes 0x35BD74 in
# front of D3D_RD were 0 where the game has int3. With D3D_RD's own alignment the int3 bytes belong to the code (d3dexp.py: 1, 2, 4 -> 0; 8 -> int3)
SECTION_ALIGN = {"D3D": 8}

# (q12x) Further names that belong behind a row: crt0.obj has no name of its own (four files define __amsg_exit; the first is the one), bitmapa.obj no row
SAME_FILE_NAME = {("libcmt.lib", "crt0.obj"): ["__amsg_exit"],
                  ("xapilib.lib", "xapiterm.obj"): ["@RtlFindFirstSetRightMember@4"],
                  # (q24x) xapiatls.obj has no code, but an empty .text section with alignment 2. Not named it was loaded last, behind xapidlla.obj
                  # (0x1D6AAC, 37 bytes), and moved dsapi.obj from the odd 0x1D6AD1 on: +1, then +16 from RenderWare's first block. (q26x) Its place
                  # shows in the game: support.obj ends at the odd 0x1D3E49, one int3 follows, xapi0dat.obj (alignment 1) begins at 0x1D3E4A. Behind
                  # contsig.obj, as q24x had it, everything from xapi0dat.obj to xapiterm.obj (0x1D3E4A-0x1D68B7) stood one byte too low.
                  ("xapilib.lib", "support.obj"): ["__tls_array"],
                  # (q29x) matherr.obj's three bytes (0x24B2C3) stand between crt0msg.obj and ungetc.obj. Its row names __matherr_flag, a COMMON of
                  # 87cdisp.obj, fpexcept.obj and 87except.obj too: with the first of them loaded the name is satisfied and brings no file, and
                  # matherr.obj came for __matherr behind validate.obj: 0x24B2C3-0x24D2D7 was 3 bytes low
                  ("libcmt.lib", "crt0msg.obj"): ["__matherr"],
                  # (q32x) psdpca.obj needs psdp32fa6w7as.obj, psdppxm6ca.obj and psdp16sa6as.obj, in that order. Nothing of the second is used, but
                  # its empty .text (alignment 4) stands at 0x23E1E8: the linker does not fill the 8 bytes behind an empty contribution with int3
                  ("xvoice.lib", "psdp32fa6w7as.obj"): ["_DotProd_64f"],
                  ("xvoice.lib", "hawk2.obj"): ["_b3_vecdtor"],         # (pa2) vecdtor_object()
                  ("libcmt.lib", "setmode.obj"): ["?_Xlen@_String_base@std@@QBEXXZ"]}
# (q29x) Behind setmode.obj the game has five files of the SINGLE-threaded library: hooks.obj's terminate() is libc.lib's 0x34 bytes (0x24D1CF), not
# libcmt.lib's 0x3C. The order ehprolog, hooks, lowhelpr, unhandld, validate is the one in which the linker meets them from the C++ frame handler
# (trnsctrl.obj, frame.obj: dropped again) once __CxxFrameHandler and __EH_prolog are asked for by a file behind libcmt.lib, as the files of
# libcpmt.lib do. Named in library_order.obj they came from libcmt.lib. So their rows are left out.
# (q32x) That file of libcpmt.lib is string.obj (std::string's errors): of the 76 it is the only one behind which the five come in this order without
# iostream / locale objects, which have start-up functions (build/agent_q32x/cpsim.py). And it leaves a trace: it throws, so throw.obj comes too, whose
# only variable, a pointer to __CxxUnhandledExceptionFilter, stands at 0x3C6F3C in front of frame.obj's own one at 0x3C6F40. A std::string in a function
# the linker dropped is enough. With it the header's list of libraries has LIBCPMT between LIBCMT and LIBC, as the game's (0x1082C).
CXX_RUNTIME = {("libcmt.lib", "ehprolog.obj"), ("libc.lib", "hooks.obj"), ("libc.lib", "lowhelpr.obj"), ("libc.lib", "unhandld.obj"), ("libc.lib", "validate.obj")}


# (q32x) Every library file has a record (name, 1.0.5849, QFE number and approval) in .XBLD$V, from which imagebld makes the header's list. The game was
# linked with XONLINES QFE 7 (approval 1) and XVOICE QFE 4 (approval 2), our XDK has QFE 1 of both: the copies of the two libraries that hold the
# other version's files (Libraries.swap) get its number too. The numbers are read off the original's header (0x1080A, 0x1081A).
LIBRARY_QFE = {"xonlines.lib": (b"XONLINES", 0x2001, 0x2007), "xvoice.lib": (b"XVOICE\0\0", 0x4001, 0x4004)}


# (pa1) What the game's .data says about voice library files of the other version whose code we do not have:
# - localtalker.obj is linked as the game's bytes, and those refer only to what is left of the program. The file itself asks for the voice commands
#   (_FnxVoiceRecognize ..) too. Nothing of their code is left, but the data of the files behind them is: SearchGraph.obj 0x3C7070, avgfilter_dual.obj
#   0x3C70C4, melcep_Int.obj 0x3C70F8, nnet_dual.obj 0x374ED8. So the copy gets the undefined names of our version of the file (add_undefined).
# - wmsencrom.obj's tables (0x1400 bytes of .data, 0x11DC8 of .rdata) and wmsclc.obj's names for debugging (0xB8 of .data) are not in the game, although
#   the files that need them were loaded. The same goes for wmslspqnt.obj's list of tables (0xC8 of .data, 0xC04 of .rdata), which alone refers to
#   wmsencrom.obj's and kept them. (pa2) Nor are the two tables of com_wmsfft.obj (0x80 of .rdata). We mark these sections as COMDATs, so /OPT:REF
#   drops them (drop_unread).
QFE_NEEDS = {"localtalker.obj"}
QFE_WITHOUT = {"xvoice.lib": {"wmsencrom.obj": (".data", ".rdata"), "wmslspqnt.obj": (".data", ".rdata"), "wmsclc.obj": (".data",), "com_wmsfft.obj": (".rdata",)}}


def add_undefined(path, names):
    """undefined external names behind an object's symbols: the linker looks for their files, as for any name the file uses"""
    d = open(path, "rb").read()
    table, n = struct.unpack_from("<II", d, 8)
    end = table + 18 * n
    strings = bytearray(d[end:])
    if len(strings) < 4:
        strings = bytearray(struct.pack("<I", 4))
    more = b""
    for s in names:
        more += struct.pack("<IIIhHBB", 0, len(strings), 0, 0, 0x20, 2, 0)
        strings += s.encode("latin-1") + b"\0"
    struct.pack_into("<I", strings, 0, len(strings))
    with open(path, "wb") as f:
        f.write(d[:12] + struct.pack("<I", n + len(names)) + d[16:end] + more + strings)


def drop_unread(d, sections):
    """an object's bytes with these sections as COMDATs (one definition each): the linker leaves out the ones nothing refers to"""
    d, hit = bytearray(d), set()
    count, table, n, opt = struct.unpack_from("<H", d, 2)[0], *struct.unpack_from("<IIH", d, 8)
    for i in range(count):
        o = 20 + opt + 40 * i
        if bytes(d[o:o + 8]).rstrip(b"\0").decode("latin-1") in sections and not struct.unpack_from("<I", d, o + 36)[0] & 0x1000:
            struct.pack_into("<I", d, o + 36, struct.unpack_from("<I", d, o + 36)[0] | 0x1000)
            hit.add(i + 1)
    i = 0
    while i < n:
        o = table + 18 * i
        sec, cls, aux = struct.unpack_from("<h", d, o + 12)[0], d[o + 16], d[o + 17]
        if sec in hit and cls == 3 and aux:             # the section's own symbol: the kind of COMDAT stands in its second record
            d[o + 18 + 14] = 1
            hit.discard(sec)
        i += 1 + aux
    assert not hit, "a section without a symbol of its own"
    return bytes(d)


def set_qfe(path, name, old, new):
    """the build record of every file of a library with another QFE number; -> how many"""
    d = open(path, "rb").read()
    a, b = (name + struct.pack("<4H", 1, 0, 5849, v) for v in (old, new))
    n = d.count(a)
    with open(path, "wb") as f:
        f.write(d.replace(a, b))
    return n


# (q32x, steers only) The four names of the two byte-order functions stand in the map in the order of the linker's table of names, sorted by address with
# an unstable sort: which of two names of one address comes first depends on all names of the program (build/agent_q32x/mapexp.py), and imagebld takes
# the map's order for the rows of .XTLID. The original's rows 237 / 238 say _ntohs, _htons, and _htonl stands in front of _ntohl (seen in
# finallink_q32, whose table of names had both pairs the other way round); DSOUND's two names of 0x300274 likewise, stereo first. [(first, second)]
MAP_TIES = [("_ntohs@4", "_htons@4"), ("_htonl@4", "_ntohl@4"), ("_DirectSoundDefaultMixBins_Stereo", "_DirectSoundDefaultMixBins_Mono")]
PE_NAME = "Burnout3_External"       # (q32x) the original's PE file (the header's debug path, 0x108DF)


def imagebld_map(path):
    """A copy of a linker's map for imagebld, called like the PE file and with its name in the first line (imagebld makes no .XTLID when that is another
    name), with the names of MAP_TIES in the original's order. -> (path, whether two lines were exchanged)"""
    with open(path, errors="replace") as f:
        lines = f.readlines()
    at = {}
    for i, l in enumerate(lines):
        w = l.split()
        if len(w) > 3 and re.fullmatch(r"[0-9a-f]{4}:[0-9a-f]{8}", w[0]) and any(w[1] in t for t in MAP_TIES):
            at[w[1]] = i
    swapped = False
    for a, b in MAP_TIES:
        if a in at and b in at and at[a] > at[b] and lines[at[a]].split()[0] == lines[at[b]].split()[0]:
            lines[at[a]], lines[at[b]], swapped = lines[at[b]], lines[at[a]], True
    lines[0] = f" {PE_NAME}\n"
    p = os.path.join(os.path.dirname(path), PE_NAME + ".map")
    with open(p, "w") as f:
        f.writelines(lines)
    return p, swapped


# (q29x) The byte-order functions 0x33A271 and 0x33A280 have four names each in sock.obj: the public htons / ntohs, htonl / ntohl and HTONS, NTOHS, ..
# of the file's own. The original's .XTLID table, which imagebld makes from the linker's map, lists htonl, htons, ntohl and ntohs, so the program uses
# all four; the call sites do not tell which. The EA SDK's reads of a sockaddr are ntohl / ntohs (protoaries.cpp); the others get the opposite.
BYTE_ORDER = {0x33A271: "_htons@4", 0x33A280: "_htonl@4"}
EA_NAMES = {"_XdkNtohl@4": "_ntohl@4", "_XdkNtohs@4": "_ntohs@4"}
# (q12x) The compiler's vector destructor iterator stands alone between the EA SDK and XVOICE in the game (0x2276E9): a C++ file of theirs, of which
# nothing else was linked, came in front of xvoice.lib's. vecdtor_object() lets the compiler write it again.
# (pa2) The file is one of xvoice.lib itself (of the other version): its two doubles 0x3710F0 (0.005 and 1 / 30000, which networkqueue.obj, loaded in the
# second round, reads) stand behind hawk2.obj's class table 0x3710D4 and in front of nciscmr3200.obj's texts. So hawk2.obj is the first file taken from
# xvoice.lib (libplace.BY_HAND), then comes this one. Which file it is, is not known; networkqueue.obj has the same function and the same two numbers.
VECDTOR = "??_I@YGXPAXIHP6EX0@Z@Z"
VECDTOR_LITERALS = ("__real@3f747ae147ae147b", "__real@3f0179ec9cbd821e")


def vecdtor_object(out):
    src, obj = os.path.join(out, "vecdtor.cpp"), os.path.join(out, "vecdtor.obj")
    with open(src, "w") as f:
        f.write('struct SVecDtor { ~SVecDtor(); int x; };\nextern "C" void b3_vecdtor(SVecDtor *p) { delete[] p; }\n'
                'extern "C" double b3_literals(double x) { return x * (1.0 / 30000.0) + 0.005; }\n'          # the order the game has
                # (pb2) 16 zero bytes stand between hawk2.obj's and nellymem.obj's (0x41D248-0x41D258). networkqueue.obj, the file with the same function
                # and numbers, has 16: two times
                "__int64 b3_queue_times[2];\n")
    r = xdk.run("cl", ["/nologo", "/c", "/O1", "/G6", "/Gy", "/Zl", src, "/Fo" + obj], capture_output=True, text=True)
    if r.returncode or any(n.encode() not in open(obj, "rb").read() for n in (VECDTOR, *VECDTOR_LITERALS)):
        sys.exit("vecdtor.obj: " + r.stdout[-800:])
    return obj


def folded_functions(relocs):
    """(q12x, q29x) Functions of the extracted RenderWare code into which the game's linker folded functions of the game: (start, end, next function).
    As a COMDAT section of its own with the compiler's checksum such a function can fold here too. They are the ones without relocations that a class
    table of the game names: 0x1E8760 `return 1` (15 slots of the mode tables) and 0x1F30D0 `return 4` (slot 9 of CXNetLink's 0x3AC7CC and five more).
    Our functions of the same bytes must fold into RenderWare's, which stands between other RenderWare code: when one of ours is kept instead,
    everything behind the gap stands 0x10 low (finallink_i43own: 830,599 bytes)."""
    with open(repo_paths.build_map("functions.csv")) as f:
        size = {int(r["va"], 16): int(r["size"]) for r in csv.DictReader(f)}
    starts, sites = sorted(size), sorted(r[0] for r in relocs)
    out = []
    for t in sorted({r[2] for r in relocs if VTABLES[0] <= r[0] < VTABLES[1] and GAME[1] <= r[2] < INIT_CODE[0] and r[2] in size}):
        k = bisect.bisect_left(sites, t)
        if not (k < len(sites) and sites[k] < t + size[t]):
            out.append((t, t + size[t], starts[bisect.bisect_right(starts, t)]))
    return out


VTABLES = (0x3A8304, 0x3B1684)              # the game's class tables (block S of final-link.md "p9x")
# (q29x, steers only) Which of n equal functions the linker keeps is an accident of its sort (linkicf.py). So RenderWare's stands in its object this many
# times more: any of them gives the same image, the others leave no byte, and one of ours comes first only seldom (then icf_number() finds a pad)
FOLD_COPIES = 48


def fold_object(path, names, data):
    """(q29x) A function without relocations as a COMDAT section with the compiler's checksum, and FOLD_COPIES equal ones behind it. The linker folds
    into a COMDAT something refers to only, so the discarded .idref section names them all."""
    c = Coff()
    refs = [names[0]] + [f"_fold{k}{names[0]}" for k in range(FOLD_COPIES)]
    for n in refs:
        i = c.section(".text", data, Coff.CODE, comdat=2)
        c.sections[-1]["checksum"] = zlib.crc32(data, 0xFFFFFFFF) ^ 0xFFFFFFFF
        c.symbol(n, i, 0)
        for m in names[1:] if n == names[0] else ():
            c.symbol(m, i, 0)
    ri = c.section(".idref", bytes(4 * len(refs)), 0x40 | 0x40000000 | 0x02000000)
    for k, n in enumerate(refs):
        c.reloc(ri, 4 * k, n)
    c.write(path)


# (q26x, q29x, steers only) How many unreferenced COMDATs more than ours the linker saw, so that its sort keeps the copies of equal functions the game
# has (tools/linkicf.py CHOICES): {section: [(number, size), ..]}. The lists of XONLINE and XNET hold library objects only, so their numbers stay; the
# list of .text has all our functions in it, and its numbers are for the last link of q38x: a link checks the places of the choices in its own map
# and works the numbers out again when one is wrong (icf_wrong, icf_number)
LIBRARY_PADS = {".text": [(36, 1), (26, 0x1000), (51, 0x30)], "XONLINE": [(14, 1), (14, 0x400)], "XNET": [(6, 1)]}


def native_behind(path, out):
    """(q26x, steers only) A source file compiled without /GL (`// WHOLE-PROGRAM: native`, core/pooldata.cpp) brings its constants as plain .rdata / .data
    of a command-line object: g_k386EF4 stood in front of all libraries' data and moved it by 4. The game has them among the compiler's own data. A copy
    of the object with the sections called .rdata$z / .data$z stands behind all that; tools/placerun.py puts them at their addresses."""
    d = bytearray(open(path, "rb").read())
    machine, sections = struct.unpack_from("<HH", d, 0)
    if machine != 0x14C:
        return path
    hit = False
    for i in range(sections):
        o = 20 + struct.unpack_from("<H", d, 16)[0] + 40 * i
        n = bytes(d[o:o + 8]).rstrip(b"\0")
        if n in (b".rdata", b".data"):
            d[o:o + 8], hit = (n + b"$z").ljust(8, b"\0"), True
    if not hit:
        return path
    os.makedirs(out, exist_ok=True)
    p = os.path.join(out, os.path.basename(path))
    open(p, "wb").write(d)
    return p


def library_modules(cil, libcmt):
    """(q12x) The CIL library members of a snapshot in the order the final link needs.
    1. sehprolg.obj is libcmt's (config/ltcgfull_lib_members.txt has it because ltcgfull links no libcmt). In the game it stands among
       libcmt's files, 0x244784; as an object of the command line it stood in front of xapilib and moved the whole library part by 0x50.
    2. D3D's data: the game has globals.obj's (D3D__TextureState 0x35D498 .. D3D__IndexData) behind vshader.obj's and in front of dxgcreate.obj's,
       mpintr.obj's and pushres.obj's (m_PushSegmentSize 0x3609FC, g_VideoOffset 0x360A00, g_pFixup). So globals.obj stands between math.obj and
       dxgcreate.obj; the xgraphics files go in front of it, since one behind it turns D3D::BlockOnTime's convention (final-link.md "f41d")."""
    base = lambda o: os.path.basename(o.replace("\\", "/")).rsplit("__", 1)[-1].lower()
    if libcmt:
        cil = [o for o in cil if base(o) != "sehprolg.obj"]
    names = [base(o) for o in cil]
    if "globals.obj" in names and "dxgcreate.obj" in names:
        front = [o for o in cil if base(o) in ("header.obj", "xgmath.obj", "swizzler.obj", "globals.obj")]
        rest = [o for o in cil if o not in front]
        at = [base(o) for o in rest].index("dxgcreate.obj")
        cil = rest[:at] + front + rest[at:]
    return cil


EA_RANGES = [(0x210710, 0x2276E9), (0x36EEE8, 0x3710D4), (0x3C5DA0, 0x3C5ED0), (0x41CD30, 0x41D160)]     # ealink.RANGES


class Libraries:
    """(q4x) What tools/libplace.py knows about the library part of the original image, made into link inputs:
    names    address -> public library symbol, for the references of the blobs and of src/;
    order    one object that names a symbol of every library object file in the order the game's linker loaded them
             (config/library_order.txt). The linker keeps undefined names in the order it meets them and searches each
             library for them in that order, so this first object decides the layout. The names stand in a COMDAT section
             nobody refers to: /OPT:REF drops it, it keeps nothing alive;
    swap     copies of xonlines.lib and xvoice.lib in which the object files of another version (QFE 7 and 4 in the XBE, QFE 1
             in our XDK) are the game's own bytes: blobs, listed in summary.json as `qfe_blobs`;
    ea       (names, objects) of the EA online SDK compiled from src/eaonline, as b3ea.lib in place of its blob."""

    def __init__(self, x, qfe=True):
        import libplace
        self.pl, self.rows = libplace.placement(x)
        self.names = libplace.public_names(self.pl)
        self.own_data = libplace.data_owned(self.rows)
        self.qfe = libplace.qfe_parts(self.pl, self.rows) if qfe else []
        self.ea_home, self.ea_objs, self.ea_alias = {}, [], {}

    def data_parts(self):
        """(q26x) --own-data: the object files of another version bring their .rdata, .data and .bss from the original too: logon.obj 0x3C4488,
        presence.obj 0x3C44C0, kerberos.obj 0x3C5C58, messaging.obj 0x3C5C68, msasn1.obj 0x3C5D88 .. (before, their code read the copy of the
        game's data). Not what lies among the compiler's own data: localtalker.obj has the tables of the D3D header like every file that includes it,
        and libplace finds them at 0x3A8088-0x3A8300, where D3D's own objects have theirs (0x3506D4, 0x353206, 0x35539D and 0x355684 read them).
        Sets q["data"] = [(section, start, end, flags, alignment)]."""
        ours = lambda va: any(lo <= va < hi for _n, _s, lo, hi, _z in GAME_DATA_COPY)
        for q in self.qfe:
            o = next(o for o in self.pl.objs if (o.lib, o.member) == (q["lib"], q["member"]))
            q["data"] = sorted({(r["section"], r["va"], r["va"] + r["size"], o.sections[r["k"]]["chars"] & ~0x00F01000,
                                 1 << max((o.sections[r["k"]]["chars"] >> 20 & 15) - 1, 0))
                                for r in self.rows if (r["lib"], r["member"]) == (q["lib"], q["member"]) and r["va"] is not None
                                and r["section"] in (".rdata", ".data", ".bss") and not ours(r["va"])})

    def inner_names(self, blobs):
        """(q26x) [(start, size, name)] of library data that extracted code reads behind its first byte (logon.obj copies the 9-byte key 0x772B08 with
        two loads), for mvplink.LIB_DATA: name + offset, where only the name of the start is known"""
        out = set()
        for s, _y, t, _k, _c in blobs.relocs:
            if t < 0x36B7C0 or t in self.names or blobs.region_of(t) or not blobs.region_of(s):
                continue
            # equal ones only: com_wmsrom.obj's tables are of another version, and _JumpTable + 0x3694 stood for the voice chat mode 0x374DE0
            r = next((r for r in self.rows if r["va"] is not None and r["state"] == "equal" and r["va"] < t < r["va"] + r["size"]
                      and r["va"] in self.names), None)
            if r:               # from the last name in front of it to the next one: no other object with a name lies inside
                base = max(v for v in self.names if r["va"] <= v < t)
                end = min((v for v in self.names if t < v < r["va"] + r["size"]), default=r["va"] + r["size"])
                out.add((base, end - base, self.names[base]))
        return sorted(out)

    def game_targets(self):
        """(q26x) {name an object file of our libraries uses and does not define: what the same instruction names in the game}. For a function of the
        object files of another version that has no code of its own there: 0x24DDB3 calls ~CLocalTalker, which the game folded into 0x24FC8C. The other
        names of that kind the link reports (CXo's in logon.obj, messaging.obj) are used only by functions neither program keeps."""
        objs, votes = {(o.lib, o.member): o for o in self.pl.objs}, {}
        for r in self.rows:
            if r["va"] is None or r["state"] != "equal":
                continue
            o = objs[(r["lib"], r["member"])]
            for site, si, typ in o.sections[r["k"]]["relocs"]:
                q = o.syms[si]
                b = self.pl.bytes_at(r["va"] + site, 4) if q and q[2] == 0 and typ in (6, 0x14) else None
                if b and len(b) == 4:
                    t = struct.unpack("<I", b)[0] + (r["va"] + site + 4 if typ == 0x14 else 0) - struct.unpack_from("<I", o.sections[r["k"]]["body"], site)[0]
                    votes.setdefault(q[0], []).append(t & 0xFFFFFFFF)
        return {n: max(set(v), key=v.count) for n, v in votes.items()}

    def compile_ea(self, out):
        import ealink
        import earaw
        d = os.path.join(out, "ea")
        os.makedirs(d, exist_ok=True)
        objs = ealink.compile_all(d)
        c, bad = earaw.run(objs=objs, emit=lambda s: None)
        if bad:
            print(f"  earaw: {bad} rows (python tools/earaw.py)")
        files = sorted(earaw.sources(), key=earaw.link_key)
        self.ea_objs = [objs[os.path.basename(f)[:-4]] for f in files]
        parsed = {p: earaw.Obj(p) for p in self.ea_objs}
        public = {n: p for p, o in parsed.items() for n, _v, sn, _t, cl in o.sym.values() if sn > 0 and cl == 2}
        undefined = {n for o in parsed.values() for n, _v, sn, _t, cl in o.sym.values() if sn == 0 and cl == 2} - set(public)
        home = {}
        for f in files:                     # an annotation may name `Fn` where the object has `_Fn`
            o = parsed[objs[os.path.basename(f)[:-4]]]
            for va, n in earaw.annotations(f):
                h = o.find(n)
                home[next((k for k, v in o.by.items() if v is h), n)] = va
        home.update({n: a for u in c.used.values() for n, a in u.items() if not n.startswith("$")})
        self.ea_home = {a: n for n, a in home.items() if n in public and any(p <= a < q for p, q in EA_RANGES)}
        self.ea_order = [min((a, n) for a, n in self.ea_home.items() if public[n] == p)[1] for p in self.ea_objs]
        # the game addresses of what these objects take from elsewhere, by the relocation fields of the game's code
        self.ea_uses = {n: next(iter(c.where[n])) for n in undefined if n in c.where and not n.startswith("__imp_")}
        return d

    def data_names(self, blobs):
        """(q12x) {blob label: library name} of the library data that the extracted code (RenderWare, XHV) reads. The data blob has a copy of
        it, so the reference stayed inside the blobs and the library file was not loaded: `__xhv_voicechat_mode` 0x374DE0, read by
        the XHV wrapper at 0x242563 and 0x24258B, is the only thing that leads to CVoiceChatMode and all it needs (28 KB in .text, DSOUND)."""
        starts = [a for a, _b in self.own_data]

        def owned(t):
            i = bisect.bisect_right(starts, t)
            return any(self.own_data[k][0] <= t < self.own_data[k][1] for k in range(max(0, i - 3), i))
        code = [(a, b) for _n, rs, _b in BLOB_LIBS for a, b in rs]
        return {blobs.sym(t): self.names[t] for s, _y, t, _k, _c in blobs.relocs
                if t in self.names and owned(t) and any(a <= s < b for a, b in code) and not self.names[t].startswith(("??_C@", "__real@"))}

    def order_object(self, path, more=(), first=()):
        """more (q12x): names the rows do not know, put behind them (labels of the RenderWare blob's parts); first (q26x): put in front of them
        (labels of the libraries' data parts: the online texts come before the EA objects of b3ea.lib)"""
        names = list(first)
        import libplace
        for line in open(libplace.ORDER, encoding="utf-8"):
            f = line.split()
            if not f or f[0].startswith("#"):
                continue
            lib, member, sym, rnd = f[:4]
            if lib == "xvoice.lib" and self.ea_objs:
                names += [n for n in self.ea_order if n not in names]       # b3ea.lib stands in front of xvoice.lib
            q = next((q for q in self.qfe if (q["lib"], q["member"]) == (lib, member)), None)
            if (lib, member) in CXX_RUNTIME:        # (q29x)
                continue
            if q and rnd == "1":
                names += [n for n in q["blob_names"]]
            elif rnd == "1":
                names += ([sym] if sym != "-" else []) + SAME_FILE_NAME.get((lib, member), [])
        names += more
        c = Coff()
        i = c.section(".b3order", bytes(4 * len(names)), 0x40 | 0x40000000 | 0x02000000, comdat=2)
        c.symbol("_b3_library_order", i, 0)
        for k, n in enumerate(names):
            c.reloc(i, 4 * k, n)
        c.write(path)
        return len(names)

    def swap(self, libs, blob_objs):
        """the library list with the patched copies; blob_objs: the paths of the QFE regions' objects by region name"""
        out = []
        for lib in libs:
            mine = [q for q in self.qfe if q["lib"] == os.path.basename(lib)]
            if not mine:
                out.append(lib)
                continue
            # (q20x) under the library's own name: the map names it, and imagebld makes the .XTLID table (API number, address) from the map's
            # functions by library name; as b3_xonlines.lib and b3_xvoice.lib 91 of the game's 292 rows were missing
            os.makedirs(os.path.join(OUT, "libs"), exist_ok=True)
            src, p = repo_paths.sdk("xdk5849", "XDK", "xbox", "lib", lib), os.path.join(OUT, "libs", lib)
            r = xdk.run("lib", ["/nologo", "/LIST", src], capture_output=True, text=True)
            cut, tables = QFE_WITHOUT.get(lib, {}), libtables.TABLES.get(lib, {})
            base = lambda m: m.replace("\\", "/").split("/")[-1]
            gone = [m for m in r.stdout.split() if base(m) in cut or base(m) in tables or any(base(m).lower() == q["member"].lower() for q in mine)]
            tmp, changed = p + ".tmp.lib", []
            with open(src, "rb") as f:
                for m, body in libmatch.archive_members(f.read()):
                    if base(m) in cut or base(m) in tables:                  # (pa1, pa2)
                        changed.append(os.path.join(OUT, "libs", base(m)))
                        with open(changed[-1], "wb") as g:
                            g.write(drop_unread(body, cut[base(m)]) if base(m) in cut else libtables.rebuilt(self.pl, lib, base(m), body))
            assert len(changed) == len(cut) + len(tables), f"{lib}: {sorted([*cut, *tables])}"
            if lib == "xvoice.lib":
                changed.append(vecdtor_object(OUT))
            for q in mine:
                if q["member"] in QFE_NEEDS:            # (pa1)
                    o = next(o for o in self.pl.objs if (o.lib, o.member) == (q["lib"], q["member"]))
                    add_undefined(blob_objs[q["regions"][0]], sorted({s[0] for s in o.syms if s and s[2] == 0 and s[1] == 0 and s[4] == 2 and s[0] in self.pl.defs}))
            for args in (["/nologo", f"/OUT:{tmp}", src, *[f"/REMOVE:{m}" for m in gone]],
                         ["/nologo", f"/OUT:{p}", tmp, *changed, *[blob_objs[n] for q in mine for n in q["regions"]]]):
                r = xdk.run("lib", args, capture_output=True, text=True)
                if r.returncode:
                    sys.exit(f"lib {lib} failed: {(r.stdout + r.stderr)[-1500:]}")
            os.remove(tmp)
            if lib in LIBRARY_QFE and not set_qfe(p, *LIBRARY_QFE[lib]):          # (q32x)
                sys.exit(f"{lib}: no build record {LIBRARY_QFE[lib]}")
            out.append(p)
        return out


EXPORT_DIRECTIVE = re.compile(rb'[-/]EXPORT:"?([?\w@$]+)"?,DATA', re.I)


def exported_by(path):
    """(p6x) Data an object exports through its own linker directives (`#pragma comment(linker, "/EXPORT:..,DATA")` of the
    data stand-ins). /SUBSYSTEM:XBOX ignores exports, so the snapshot's link sees these names escape and ours did not."""
    out = [n.decode("latin-1") for n in EXPORT_DIRECTIVE.findall(open(path, "rb").read())]
    return [n if n.startswith("?") else "_" + n for n in out]


def read_snapshot(snap):
    """(p2x) A finished ltcgfull run's link.rsp -> (object paths in link order, CIL-library member objects, names the
    link must treat as referenced by native code: the /EXPORT list, the objects' own export directives (p6x), and
    nativerefs.obj / nativepins.obj)."""
    objs, members, refs, seen_support = [], [], [], False
    for line in open(os.path.join(snap, "link.rsp")):
        u = line.strip().strip('"')
        base = os.path.basename(u.replace("\\", "/")).lower()
        if not u:
            continue
        if u.startswith("/EXPORT:"):
            n = u[8:].split(",")[0]
            refs.append(n if n.startswith("?") else "_" + n)
        elif u.startswith("/"):
            print(f"  snapshot: linker option not carried over: {u}")
        elif base == "support.lib":
            seen_support = True         # the CRT stubs: libcmt is linked here
        elif base in ("nativerefs.obj", "nativepins.obj"):
            refs += coff_externs(u)
        elif base.endswith(".obj"):
            (members if seen_support else objs).append(u)
    missing = [o for o in objs + members if not os.path.exists(o)]
    if missing:
        sys.exit(f"snapshot {snap}: {len(missing)} objects are gone, e.g. {missing[0]}")
    for o in objs:
        refs += exported_by(o)
    return objs, members, list(dict.fromkeys(refs))


def build_xbe(x, out):
    """default.exe -> default.xbe and default.retail.xbe in out; -> imagebld's result"""
    xbe_out = os.path.join(out, "default.xbe")
    # (q32x) under the original's file name, which the header holds twice
    exe = os.path.join(out, PE_NAME + ".exe")
    shutil.copyfile(os.path.join(out, "default.exe"), exe)
    args = [s for s in imagebld_args(x, exe, xbe_out, out) if not s.startswith("/INSERTFILE")]
    mapf, swapped = imagebld_map(os.path.join(out, "default.map"))
    if swapped:
        print("  the map for imagebld: " + ", ".join(f"{a} in front of {b}" for a, b in MAP_TIES) + " (steers only)", flush=True)
    r = xdk.run("imagebld", args + [f"/MAP:{mapf}"], capture_output=True, text=True)
    os.remove(exe)
    os.remove(mapf)
    open(os.path.join(out, "imagebld.log"), "w").write(r.stdout + r.stderr)
    if not r.returncode:
        mvplink.retail_keys(xbe_out, os.path.join(out, "default.retail.xbe"))
    return r


def read_steers(path):
    """What an earlier link of ours found out, as a first guess for this one (--steers), or {}:
    late    {name: how it was resolved} of the names that only the second pass reports as unresolved;
    bad     names whose first answer did not work;
    folded  [function, second name of the same code] pairs for the /ORDER file;
    icf     {section: [[number, size], ..]} of unreferenced COMDATs that make the linker keep the game's copy of equal functions;
    pad     bytes behind .text.
    A guess only saves links: every step still checks its result and does the old work when the guess does not hold."""
    if not path or not os.path.exists(path):
        return {}
    with open(path, encoding="utf-8") as f:
        return json.load(f)


def order_with_twins(order, folded):
    """the /ORDER names with the second names of folded functions right behind the function's own"""
    twins = {}
    for s, t in folded:
        twins.setdefault(s, []).append(t)
    return [n for s in order for n in [s, *twins.get(s, [])]]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--jobs", type=int, default=os.cpu_count() or 4)
    ap.add_argument("--steers", metavar="FILE", help="start from what an earlier link found out (read_steers); saves two or three of the links and the search "
                                                     "for the right copies of equal functions. What this link found is in OUT/steers.json")
    ap.add_argument("--relink", action="store_true")
    ap.add_argument("--no-order", action="store_true")
    ap.add_argument("--passes", type=int, default=4)
    ap.add_argument("--init-cut", type=lambda s: int(s, 0), default=0, metavar="BYTES",
                    help="(p2x) leave out the last BYTES of the initialiser blob: src's own initialisers stand in front "
                         "of it a second time, and with --data-at-orig .rdata must not start behind the original's "
                         "address. (p6x) only a first value: the pad step takes off more by itself when needed")
    ap.add_argument("--own-inits", action="store_true",
                    help="(q1x) carry over only the start-up functions our objects do not produce, in place of the whole "
                         "initialiser blob; for a snapshot built with B3_HEADER_CONSTS=1 (tools/hdrlink.py). --init-cut "
                         "then counts from the end of what is carried over")
    ap.add_argument("--no-init-blob", dest="init_blob", action="store_false",
                    help="don't carry the original .CRT$XCU initialiser bodies over (only src's initialisers remain; "
                         "pointers into the original bodies are zeroed, as in mvplink)")
    ap.add_argument("--out", default=None, help="output directory (default build/finallink; objects in "
                                                "build/finallink/obj unless --obj-root)")
    ap.add_argument("--obj-root", default=None, help="objects in DIR/obj instead of build/finallink/obj (a private "
                                                     "snapshot while other agents compile)")
    ap.add_argument("--data-at-orig", action="store_true",
                    help="measurement layout (esc61, final-link.md): the original .rdata+.data+.bss blob as one run "
                         "right after the thunk table, a .text$ya pad putting it at its original VA, and "
                         "--data-redirect's src data definitions; the image does not run")
    ap.add_argument("--data-redirect", action="store_true",
                    help="with --data-at-orig: the data blob also defines every src-defined global, vtable, string "
                         "and float literal at its original address (/FORCE:MULTIPLE; the blob definition wins)")
    ap.add_argument("--own-data", action="store_true",
                    help="(q26x) no copy of the original's data in front of ours: the library data from the library files, ours where LTCG puts it. The "
                         "game's data is linked into two discardable sections (imagebld drops them), from which tools/placerun.py takes what no object of "
                         "ours has; needs --blob-libs")
    ap.add_argument("--blob-libs", action="store_true",
                    help="esc63: link the RenderWare, EA SDK and XHV code blobs as libraries in the original's "
                         "library position (BLOB_LIBS) instead of as objects ahead of every library")
    ap.add_argument("--no-final-drafts", dest="final_drafts", action="store_false",
                    help="don't define B3_FINAL_DRAFTS (drafts kept out of the harness stay blobs, as before esc64)")
    ap.add_argument("--mvp-tus", default="", metavar="SUB,SUB",
                    help="esc64 measurement: compile the src files whose path contains one of these substrings with "
                         "-DB3_MVP, so their MVP-only drafts replace the blobs (also turns on those files' other "
                         "MVP-only code); use with a private --obj-root")
    ap.add_argument("--fill-missing", action="store_true",
                    help="(p6x) measuring aid: int3 bytes stand in for each game function the link does not emit, so "
                         "that the functions behind it are compared at their own addresses")
    ap.add_argument("--no-libraries", dest="libraries", action="store_false",
                    help="(q4x) without tools/libplace.py's knowledge: no EA objects, no library order, no QFE blobs")
    ap.add_argument("--no-lib-order", dest="lib_order", action="store_false",
                    help="(q4x) let the linker load the library files in its own order (config/library_order.txt not used)")
    ap.add_argument("--no-qfe", dest="qfe", action="store_false",
                    help="(q4x) our XDK's files also where the XBE has another version (QFE 7 of xonlines, 4 of xvoice)")
    ap.add_argument("--no-ea", dest="ea", action="store_false", help="(q4x) the EA SDK as its blob, not from src/eaonline")
    ap.add_argument("--own-rw", action="store_true", help="(rwl) RenderWare's complete files from src/renderware in the place of their part of its copy "
                    "(tools/rwlink.py; --list there names them); needs --own-data and --blob-libs")
    ap.add_argument("--blob-game", action="store_true",
                    help="(q4x) test bed for the libraries: no src/ object, every game function is a blob (about 1 min)")
    ap.add_argument("--verbose-lib", action="store_true", help="(q4x) /VERBOSE: link_*.log says what loads each file")
    ap.add_argument("--replace", action="append", default=[], metavar="NAME.obj=PATH",
                    help="(q12x) with --snapshot: this object in the place of the snapshot's object of that name")
    ap.add_argument("--pad", default="", metavar="N[,N@OBJ ..]", help="(q12x, q23x) with --snapshot: other symbol pads than the snapshot's (tools/linkpad.py)")
    ap.add_argument("--src-va", default=None, metavar="CSV", help="(q20x) with --snapshot: the src_va.csv of an earlier link of the same snapshot says "
                    "which functions our objects define; for a snapshot older than the source tree, whose files have been renamed since")
    ap.add_argument("--snapshot", default=None, metavar="DIR",
                    help="(p2x) link a finished ltcgfull run's objects, in its order and with its library members and "
                         "native references (see the docstring); implies --relink")
    a = ap.parse_args()
    global OUT
    ltcgfull.OUT = OUT          # objects: build/finallink/obj
    if a.obj_root:
        ltcgfull.OUT = os.path.abspath(a.obj_root)
    if a.snapshot:
        if not a.out or a.mvp_tus:
            ap.error("--snapshot needs --out and cannot be combined with --mvp-tus")
        a.relink = True
        ltcgfull.OUT = os.path.abspath(a.snapshot)
    if a.out:
        OUT = os.path.abspath(a.out if os.path.isabs(a.out) else os.path.join(ROOT, a.out))
    os.makedirs(OUT, exist_ok=True)
    # mvplink's helpers write under its OUT; DEFAULT_OUT too, so no MVP xcu_snapshot overlay is applied
    mvplink.OUT = mvplink.DEFAULT_OUT = OUT
    # (p2x) esc655 gave xcu_snapshot_path() a fallback to the main checkout's build/mvp, which brought the MVP overlay
    # back in here (and failed with --init-blob: INIT is (0, 0) below). The final link's data is the file's own.
    mvplink.xcu_snapshot_path = lambda: os.path.join(OUT, "no_xcu_snapshot.bin")
    mvplink.LIBS = LIBS
    mvplink.ENTRY = []          # (p6x) the subsystem's default entry, not /ENTRY: see mvplink.ENTRY
    if a.init_blob:
        mvplink.INIT = (0, 0)   # keep pointers to the initialiser bodies: they are carried over as a blob here
    # esc64: B3_FINAL_DRAFTS builds the NONMATCHING drafts that are kept out of the harness (B3_MVP / #if 0
    # guards) so they replace their original-code blobs: a blob's calls force the standard convention on its
    # callees and so cost every other caller of those callees (finalclass group A, 505 -> see final-link.md esc64)
    ltcgfull.EXTRA_DEFINES = ["-DB3_FINAL_DRAFTS"] if a.final_drafts else []
    srcs = sorted(s for s in glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True)
                  if not os.path.basename(s).startswith("_"))
    # ea1: src/eaonline/ (non-/GL EA online SDK, tools/srcsets.py) stays out: 0x210710-0x2276E9 is the b3ea blob
    srcs = srcsets.whole_program(srcs)
    if a.blob_game:
        if a.snapshot or not a.out:
            ap.error("--blob-game needs --out and has no --snapshot")
        srcs = []
    objs, failed = [], []
    if a.snapshot:                      # (q23x) by link.rsp: the snapshot may be a relink folder, whose other objects lie where its own snapshot has them
        import relink
        with open(os.path.join(ltcgfull.OUT, "link.rsp")) as f:
            objs = list(relink.source_objects(f.read().splitlines(), srcs, ROOT).items())
    elif a.relink:
        objs = [(s, ltcgfull._obj_path(s)) for s in srcs if os.path.exists(ltcgfull._obj_path(s))]
    else:
        mvp_tus = [t for t in (a.mvp_tus or "").split(",") if t]

        def compile_src(src):
            rel = os.path.relpath(src, ROOT).replace("\\", "/")
            if not any(t in rel for t in mvp_tus):
                return ltcgfull.compile_one(src)
            obj = ltcgfull._obj_path(src)
            os.makedirs(os.path.dirname(obj), exist_ok=True)
            r = xdk.run("cl", ["/nologo", "/c", *shlex.split(ltcgfull.FLAGS), "/D_XBOX", "/DNDEBUG", "-DB3_MVP",
                               *ltcgfull.EXTRA_DEFINES,
                               f"/I{os.path.join(ROOT, 'include')}", src, f"/Fo{obj}"], capture_output=True, text=True)
            return src, obj, (r.stdout + r.stderr) if r.returncode else None

        with concurrent.futures.ThreadPoolExecutor(a.jobs) as ex:
            for src, obj, err in ex.map(compile_src, srcs):
                (failed.append((src, err.strip().splitlines()[-1])) if err else objs.append((src, obj)))
    for s, e in failed:
        print(f"  compile error, skipped: {os.path.relpath(s, ROOT)}: {e}")
    print(f"compiled: {len(objs)} objects, {len(failed)} failures", flush=True)
    src_objs = [o for _, o in objs]

    x = Xbe(repo_paths.orig("default.xbe"))
    hits = mvplink.libhits()
    libs = None
    if a.libraries and a.blob_libs:
        libs = Libraries(x, a.qfe)
        if a.own_data:
            libs.data_parts()               # (q26x)
        hits.update({va: n for va, n in libs.names.items() if va not in mvplink.MANUAL_LIB_NAMES})
        # (q26x) D3D and XGRPH functions by their decorated names in config/symbols.csv. mvplink.libhits() has them from build/d3dnames.csv, which a
        # worktree lacks: RenderWare's calls of CreateSurface2 0x34FAF0, BeginPush 0x351C20 and Direct3DCreate8 0x35BB00 went to trap bytes
        import nativerefs
        for va, n in nativerefs.library_functions(x).items():
            hits.setdefault(va, n)
        if a.own_data:
            hits.update(BYTE_ORDER)         # (q29x)
        if a.ea:
            libs.compile_ea(OUT)
        print(f"libraries: {len(libs.names)} names placed, {len(libs.qfe)} object files of another version (blobs), "
              f"{len(libs.ea_objs)} EA objects", flush=True)
    own_rw = None
    if a.own_rw:                        # (rwl)
        if not (libs and a.own_data):
            ap.error("--own-rw needs --own-data and --blob-libs")
        import rwlink
        own_rw = rwlink.FinalPart(x, os.path.join(OUT, "rw"))
        hits.update({va: n for va, n in own_rw.at.items()})
        libs.ea_uses = dict(own_rw.uses, **getattr(libs, "ea_uses", {}))
        mvplink.LIB_DATA = mvplink.LIB_DATA + own_rw.data_names()
        print(f"RenderWare: {len(own_rw.files)} files of our own, {own_rw.summary()['code']} bytes of code and {own_rw.summary()['data']} of data", flush=True)
    fnames, dnames = mvplink.load_name_maps()
    fnames.setdefault("ConstructArray", 0x11000)     # (q26x) src's name for the compiler's vector constructor iterator ??_H (one call, 0xFC40B)
    gfuncs = game_functions()
    annotated = {int(v, 16) for s, _ in objs for v, _n in harness.find_targets([s])}
    known = {}
    if a.src_va:
        known = {int(r["va"], 16): r["symbol"] for r in csv.DictReader(open(a.src_va))}
        annotated |= set(known)
    # object order: game objects (src TUs and per-function blobs) by their lowest original address, i.e. the
    # tu_split.csv order; src files with no annotated function go after them
    src_key = {o: min((int(v, 16) for v, _n in harness.find_targets([s])), default=GAME[1]) for s, o in objs}
    src_objs = sorted(src_objs, key=lambda o: src_key[o])
    natrefs = []
    if a.snapshot:
        # ltcgfull's object order is part of its result (alignment walk, symbol-number ties): take it as it stands
        snap_objs, cil, refs = read_snapshot(ltcgfull.OUT)
        refs = list(dict.fromkeys(refs + LIBRARY_REFS))
        # (p6x) in the game D3D's lazy.obj and shadersnapshot.obj (0x357930) lie in front of mphal.obj (0x359D93)
        hal = [o for o in cil if o.endswith("__mphal.obj")]
        at = next((i for i, o in enumerate(cil) if o.endswith("__shadersnapshot.obj")), None)
        if hal and at is not None and cil.index(hal[0]) < at:
            cil.insert(at, cil.pop(cil.index(hal[0])))
        cil = library_modules(cil, bool(libs))
        for rep in a.replace:               # (q12x) try a source change without a new whole-program compile
            old, _, new = rep.partition("=")
            hit = [i for i, o in enumerate(snap_objs) if os.path.basename(o.replace("\\", "/")) == old]
            if len(hit) != 1 or not os.path.exists(new):
                ap.error(f"--replace {rep}: {len(hit)} objects of that name in the snapshot, or no file {new}")
            snap_objs[hit[0]] = os.path.abspath(new)
        if a.own_data:                      # (q26x)
            snap_objs = [native_behind(o, os.path.join(OUT, "native")) for o in snap_objs]
        if a.pad:                          # (q12x) replaced objects move the symbol numbers that decide load-order ties (tools/linkpad.py)
            import linkpad
            import shlex
            snap_objs = linkpad.apply_pads(snap_objs, linkpad.build_all(os.path.join(OUT, "pad"), linkpad.parse(a.pad),
                                                                        shlex.split(ltcgfull.FLAGS), xdk.run))
        norm = lambda p: os.path.normcase(os.path.abspath(p))
        ours = {norm(o): o for o in src_objs}
        src_objs = [ours.get(norm(o), o) for o in snap_objs]
        for i, o in enumerate(src_objs):
            src_key[o] = i
        src_objs += cil
        src_key.update({o: len(src_objs) + i for i, o in enumerate(cil)})
        nr = Coff()
        ni = nr.section(".idref", bytes(4 * len(refs)), 0x40 | 0x40000000 | 0x02000000)
        for i, s in enumerate(refs):
            nr.reloc(ni, 4 * i, s)
        natrefs = [os.path.join(OUT, "native_refs.obj")]
        nr.write(natrefs[0])
        print(f"snapshot: {len(snap_objs)} objects, {len(cil)} library members, {len(refs)} native references",
              flush=True)
    print(f"game functions: {len(gfuncs)}; annotated in compiled src: {len(annotated)}", flush=True)

    # pass 1: blobs for every function src doesn't annotate; learn which annotated ones our link really defines
    blobs = FinalBlobs(x, hits, [(va, end) for va, end in gfuncs if va not in annotated], a.init_blob,
                       a.data_at_orig, a.init_cut, libs, own_data=a.own_data, own_rw=own_rw)
    blob_objs = blobs.build({va for va, _ in gfuncs if va not in annotated}) + (libs.ea_objs if libs else []) + (own_rw.paths if own_rw else [])
    # ltcgfull links with /FORCE:MULTIPLE (one stand-in object defines g_fe_56C850 twice for LTCG); LNK4006 counts them
    multi = ["/FORCE:MULTIPLE"] if a.snapshot else []
    rc, log, unres, dups, ok = mvplink.link(src_objs + natrefs + blob_objs, {}, True, "pass1", multi)
    print(f"pass 1: rc={rc} unresolved={len(unres)} duplicates={len(dups)} image={'yes' if ok else 'no'}", flush=True)
    if not ok:
        sys.exit("pass 1 produced no image; see build/finallink/link_pass1.log")
    src_va = src_va_map(objs, os.path.join(OUT, "default.map"))
    p1syms = harness.map_symbols(os.path.join(OUT, "default.map"))
    src_va.update({va: n for va, n in known.items() if n in p1syms})
    for va, sym in COMPILER_GENERATED.items():
        if sym in p1syms and not a.blob_game:
            src_va[va] = sym       # (p2x) also over a source copy written for the harness (VectorConstructorIterator)
    if libs:
        src_va.update({va: n for va, n in libs.ea_home.items() if EA_RANGES[0][0] <= va < EA_RANGES[0][1]})
    blob_ranges = [(va, end) for va, end in gfuncs if va not in src_va]
    blob_vas = {va for va, _ in blob_ranges}
    print(f"src defines {sum(1 for va, _ in gfuncs if va in src_va)} game functions; blobs carry {len(blob_ranges)} "
          f"({len(annotated - set(src_va))} annotated but not defined in our link)", flush=True)
    # esc64: why each annotated function is still a blob (guarded out, inlined into every caller, ambiguous name)
    p1objof = ltcgfull.map_objects(os.path.join(OUT, "default.map"))
    with open(os.path.join(OUT, "unmapped.csv"), "w", newline="") as f:
        w = csv.writer(f)
        w.writerow(["va", "annotation_symbol", "candidates", "tu"])
        for s, _o in objs:
            hints = annotation_hints(s)
            for va_s, name in harness.find_targets([s]):
                va = int(va_s, 16)
                if va in src_va or not GAME[0] <= va < GAME[1]:
                    continue
                cand = ltcgfull._pick(p1syms, p1objof, hints.get(va_s) or name, s)
                w.writerow([f"0x{va:08X}", hints.get(va_s) or name, " ".join(cand[:4]) or "-",
                            os.path.relpath(s, ROOT).replace("\\", "/")])
    with open(os.path.join(OUT, "src_va.csv"), "w", newline="") as f:
        w = csv.writer(f)
        w.writerow(["va", "symbol"])
        for va in sorted(src_va):
            w.writerow([f"0x{va:08X}", src_va[va]])
    tu = tu_of()
    with open(os.path.join(OUT, "blob_funcs.csv"), "w", newline="") as f:
        w = csv.writer(f)
        w.writerow(["va", "end", "tu"])
        for va, end in blob_ranges:
            w.writerow([f"0x{va:08X}", f"0x{end:08X}", tu(va)])

    # /ORDER: every game function in original address order
    order = []
    for va, _ in gfuncs:
        order.append(src_va[va] if va in src_va else f"_f_{va:08x}")
    orderf = os.path.join(OUT, "order.txt")
    steers = read_steers(a.steers)
    in_order = set(order)
    ordered = order_with_twins(order, [(s, t) for s, t in steers.get("folded", []) if t not in in_order])      # as written to the file
    with open(orderf, "w") as f:
        f.write("\n".join(order_name(s) for s in ordered) + "\n")
    # (p6x) /OPT:ICF as a switch of its own: it also folds equal read-only data COMDATs, the one /OPT:REF implies only
    # functions. The game has one copy of the inverse DCT's constants (0x2D46E0), XMV was 0x88 bytes too long without it
    extra_args = multi + ["/OPT:ICF"] + ([] if a.no_order else [f"/ORDER:@{orderf}"]) + \
        (["/VERBOSE"] if a.verbose_lib else [])

    plan = hdrlink.init_plan(os.path.join(OUT, "default.exe"), os.path.join(OUT, "default.map"), src_objs, a.init_cut) \
        if a.own_inits else None        # (q1x)
    blobs = FinalBlobs(x, hits, blob_ranges, a.init_blob, a.data_at_orig, a.init_cut, libs, True, plan, a.own_data, own_rw)
    if own_rw:                              # (rwl) which of several equal functions has to stay
        import linkicf
        linkicf.CHOICES += own_rw.choices()
    if a.own_data and libs:                 # (q26x)
        mvplink.LIB_DATA = mvplink.LIB_DATA + libs.inner_names(blobs)
    # the kernel thunk table keeps first-reference order: one discardable object referencing every __imp_ in the
    # original order, linked first, reproduces it (tools/delink.py, phase3-relink.md)
    # (q12x) the game took them in two sweeps over the libraries: its jumps `jmp [thunk]` stand in two runs, six behind the first XAPILIB / DSOUND
    # part (0x1D7012) and those from XcBlockCryptCBC on behind the second (0x24D564). So the second half of the table is named by an object that
    # only a library behind xboxkrnl.lib gives, and the linker looks for it in xboxkrnl.lib again after the last library
    names = ["__imp_" + blobs.ords[t & 0xFFFF] for t in blobs.thunks]
    cut = names.index(SECOND_SWEEP) if a.blob_libs and SECOND_SWEEP in names else len(names)
    imp = Coff()
    si = imp.section(".idref", bytes(4 * (cut + 1)), 0x40 | 0x40000000 | 0x02000000)
    for i, n in enumerate(names[:cut]):
        imp.reloc(si, 4 * i, n)
    second = None
    if cut < len(names):
        imp.reloc(si, 4 * cut, "_b3_second_sweep")
        c = Coff()
        i2 = c.section(".idref", bytes(4 * (len(names) - cut)), 0x40 | 0x40000000 | 0x02000000)
        c.symbol("_b3_second_sweep", i2, 0)
        for i, n in enumerate(names[cut:]):
            c.reloc(i2, 4 * i, n)
        c.write(os.path.join(OUT, "imports2.obj"))
        second = os.path.join(OUT, "b3krnl2.lib")
        r = xdk.run("lib", ["/nologo", f"/OUT:{second}", os.path.join(OUT, "imports2.obj")], capture_output=True, text=True)
        if r.returncode:
            sys.exit(f"lib b3krnl2.lib failed: {(r.stdout + r.stderr)[-1500:]}")
    for n in LIBRARY_SECTIONS:
        imp.section(n, b"", Coff.CODE & ~0x00F00000 | Coff.align_flag(SECTION_ALIGN.get(n, 1)))
    if a.own_data:              # (q26x) likewise the data sections, so that the discardable copy stands behind all of them
        for n, flags in DATA_SECTIONS:
            imp.section(n, b"", flags | Coff.align_flag(1))
    imports = os.path.join(OUT, "imports.obj")
    imp.write(imports)
    first, qfe_names, qfe_starts = [imports], {}, set()
    if libs:
        if a.lib_order:
            first.append(os.path.join(OUT, "library_order.obj"))
            rw = [r["start"] for r in blobs.regions if any(a <= r["start"] < b for n, rs, _x in BLOB_LIBS if n == "b3rw.lib" for a, b in rs)]
            qfe_starts |= set(rw)       # (q12x) RenderWare is cut into several objects: name them in order too
            # (q26x) --own-data: their data parts. Not those of RenderWare's second part (0x374CDC): it comes with its code, in the second round
            second_rw = [(lo, hi) for n, _s, lo, hi in LIB_BLOB_DATA if n == "b3rw2.lib"]
            libd = [r["start"] for r in blobs.regions if r["name"].startswith("libd_") and not any(a <= r["start"] < b for a, b in second_rw)]
            qfe_starts |= set(libd)
            more, front = [blobs.sym(v) for v in sorted(rw)], [blobs.sym(v) for v in libd]
            if own_rw:                  # (rwl) copies and our objects in turn
                front = own_rw.order(blobs.regions, blobs.sym) + [n for n in front if n not in own_rw.names(blobs.regions, blobs.sym, False)]
                more, libs.rw_members = [], own_rw.members(blobs.regions, blobs.sym)
                qfe_starts |= {r["start"] for r in blobs.regions if own_rw.mine(r["start"])}
            print(f"library order: {libs.order_object(first[-1], more, front)} names", flush=True)
        seen = {}
        for q in libs.qfe:
            qfe_starts |= {p[1] for p in q["parts"] + q["shared"] + q.get("data", [])}
            for n, va in q["names"].items():
                if not n.startswith(("??_C@", "__real@")) and len(libs.pl.defs[n]) == 1 and blobs.region_of(va):
                    qfe_names[n] = seen[va] = va
    def pad_obj(size, comdats):
        """textpad.obj: `size` int3 bytes behind all of .text, and unreferenced COMDATs {section: [(number, size), ..]} (steers only, LIBRARY_PADS)"""
        pc = Coff()
        pc.section(".text$ya", b"\xcc" * size, Coff.CODE & ~0x00F00000 | Coff.align_flag(16))
        for g, spec in comdats.items():
            flags, i = Coff.CODE if g == ".text" else Coff.CODE & ~0x00F00000 | Coff.align_flag(1), 0
            for n, bytes_ in spec:
                for _ in range(n):
                    pc.symbol(f"_icfpad_{g.strip('.')}_{i}", pc.section(g, b"\xc3" * bytes_, flags, comdat=2), 0)
                    i += 1
        p = os.path.join(OUT, "textpad.obj")
        pc.write(p)
        return p
    aliases, traps, zeros, why, bad = {}, {}, {}, {}, set(steers.get("bad", []))
    library_uses = libs.game_targets() if a.own_data and libs else {}
    # (--steers) the names the second pass would report, asked for at once; one that is resolved in another way than last time (it has been renamed or
    # is gone) waits until the linker names it. With them that pass may be the last, so it gets the pads of the earlier link too
    guess = {s: how for s, how in steers.get("late", {}).items() if s not in unres}
    first_unres, late = set(unres), set()
    unres = unres | set(guess)
    icf_pads = {g: [tuple(q) for q in spec] for g, spec in steers["icf"].items()} if steers.get("icf") else dict(LIBRARY_PADS)
    pad = steers.get("pad", 0) if a.own_data and libs else 0
    guessed = [pad_obj(pad, icf_pads)] if steers and a.own_data and libs else []
    rc = None
    for p in range(2, a.passes + 2):
        extra = set()
        dead = unres & set(aliases.values())
        for s in [k for k, v in aliases.items() if v in dead]:
            bad.add(s)
            del aliases[s]
            unres = unres | {s}
        for s in sorted(unres - dead):
            m = re.match(r"_[fd]_([0-9a-f]{8})$", s)
            if m and blobs.region_of(int(m.group(1), 16)):
                extra.add(int(m.group(1), 16))     # unresolved only in an earlier pass: a blob defines it now
                continue
            if s in aliases:
                bad.add(s)
                del aliases[s]
            # (p2x) `g_kXXXXXX__opaque` (ltcgfull.opaque_consts) is the game's constant at XXXXXX
            plain = s.replace(ltcgfull.OPAQUE_SUFFIX, "")
            use = libs.ea_uses.get(s) if libs and s not in bad else None
            if use is not None:             # (q4x) what the EA objects take from elsewhere: the address says it, not the name
                # (q26x) code of a blob first: NetTick is the `jmp GetTickCount` at 0x243210 (equal to one of XHV's functions and folded into it), and
                # libhits() calls that address GetTickCount too, so the calls went to 0x1D2238 directly
                code = use < 0x36B7C0 and blobs.region_of(use) and blobs.sym(use)
                target, va = (a.own_data and EA_NAMES.get(s)) or code or hits.get(use) or src_va.get(use) or (blobs.region_of(use) and blobs.sym(use)), use
                how = "ea" if target else "trap"
                if target == s:
                    target, how = None, "trap"
            else:
                target, va, how = mvplink.resolve(plain, blobs, fnames, dnames, hits, src_va, False, bad)
                if how == "trap" and s in library_uses:     # (q26x)
                    use = library_uses[s]
                    t = (blobs.region_of(use) and blobs.sym(use)) or hits.get(use)
                    if t and t != s:
                        target, va, how = t, use, "library-use"
                elif how == "trap" and va in src_va and compiler_helper(s, src_va[va]) and s not in bad:            # (q29x)
                    target, how = src_va[va], "src-other-name"
            if p == 2 and s in guess and guess[s] != (how if target or how == "trap" else "zero"):
                continue
            if target:
                aliases[s], why[s] = target, how
                if target.startswith(("_f_", "_d_")):
                    extra.add(int(target[3:], 16))
            elif how == "trap":
                traps[s] = va
            else:
                zeros[s] = va
        if a.blob_libs:
            # blob references to XDK library code/data by the library's own name instead of an /ALTERNATENAME:
            # the linker resolves an alias only after a whole library sweep, so a member reached through one is
            # pulled in the next sweep (xvoice's codec, which EA's and the data blob's _f_ names reach, landed after
            # libcmt instead of between EA and XHV)
            blobs.rename = {s: t for s, t in aliases.items() if why.get(s) in ("libhits", "lib-data")
                            or (why.get(s) == "src" and t not in aliases)}
        # (p2x) a src name of blob code or data (_g_rwXbStageTexture 0x75DB70, _RwCameraSetViewWindow) is defined by the
        # blob object itself, as RenderWare's own object will define it, not through an /ALTERNATENAME (to LTCG a name no
        # object defines: final-link.md "b5x"). Measured neutral on c60933818: the same functions differ either way.
        if libs:
            blobs.rename = dict(getattr(blobs, "rename", None) or {}, **libs.data_names(blobs))
        if a.own_data:          # (q26x) a literal that another object has too is dropped here, and with it our label: name it as everybody does
            blobs.rename = dict(getattr(blobs, "rename", None) or {},
                                **{blobs.sym(r["start"]): r["label"] for r in blobs.regions if r["name"].startswith("libd_") and r.get("label")})
        blobs.extra_names = {s: int(t[3:], 16) for s, t in aliases.items() if why.get(s) in ("blob-func", "blob-data")
                             and re.match(r"_[fd]_[0-9a-f]{8}$", t) and blobs.region_of(int(t[3:], 16))}
        blobs.extra_names.update(qfe_names)
        link_aliases = {s: t for s, t in aliases.items() if s not in blobs.extra_names}
        blob_objs = blobs.build(extra | blob_vas | qfe_starts | {int(t[3:], 16) for t in aliases.values()
                                                                 if t.startswith(("_f_", "_d_"))})
        # (p2x) one int3 run for all traps, a byte each (finaldata.py tells vtables apart by their slots' addresses): the
        # image never runs, and 275 bodies of 16 bytes moved all that follows
        stub = mvplink.stubs_obj([], [(n, mvplink.zero_size(n)) for n in sorted(zeros)])
        sup = []
        if traps:
            tc = Coff()
            # (p6x) in .text it stood between the game and XAPILIB. (q25x) Now that every start-up function is ours, .text is as long as the
            # game's and has no room for them (0x60 bytes in .text$yb moved .rdata and with it all data): at the end of our own .rdata
            ti = tc.section(".rdata$zzz", b"\xcc" * (len(traps) + 15 & ~15), Coff.RDATA)
            for i, n in enumerate(sorted(traps)):
                tc.symbol(n, ti, i)
            sup = [os.path.join(OUT, "mvp_traps.obj")]
            tc.write(sup[0])
        # the initialiser blob last: in the original the bodies follow RenderWare and the CRT
        init = [o for o in blob_objs if o.endswith("xcu_init.obj")]
        gblob = [o for o in blob_objs if os.path.basename(o).startswith("g_")]
        rest = [o for o in blob_objs if o not in init and o not in gblob]
        if a.blob_libs:
            rest, mvplink.LIBS = blob_libraries(rest, libs)
            if second:
                mvplink.LIBS.insert(mvplink.LIBS.index("xboxkrnl.lib") + 1, second)
        key = dict(src_key)
        key.update({o: int(os.path.basename(o)[2:8], 16) for o in gblob})
        game_objs = sorted(src_objs + gblob, key=lambda o: key[o])
        rest = natrefs + rest
        if a.data_at_orig:
            # (p2x) the data run stands directly behind the IAT: src's native objects (`// WHOLE-PROGRAM: native`
            # constants, config/data_native.csv) are plain .rdata contributions too and came in front of it
            run = [o for b in ("rdata", "data", "bss") for o in rest if os.path.basename(o) == b + ".obj"]
            game_objs = run + game_objs
            rest = [o for o in rest if o not in run]
        rc, log, unres, dups, ok = mvplink.link(first + game_objs + rest + init + sup + [stub] + guessed, link_aliases, False,
                                                f"pass{p}",
                                                extra_args)
        late |= unres - first_unres
        print(f"pass {p}: rc={rc} unresolved={len(unres)} duplicates={len(dups)} aliases={len(aliases)} "
              f"traps={len(traps)} zero-data={len(zeros)} image={'yes' if ok else 'no'}", flush=True)
        if (ok and rc == 0 and not unres) or p == a.passes + 1:
            break
    last_link = f"link_pass{p}.rsp"
    # (q29x) with the last known numbers from the first complete link on: where they still hold, no list and no further link is needed
    textpad = [pad_obj(pad, icf_pads)] if a.own_data and libs else []
    folded = []
    if ok and rc == 0 and not a.no_order:
        # (p2x) identical-code folding may keep the copy /ORDER does not name (a second name of the same function:
        # FlowStepDEnter for FlowStepD 0x6C720): list the other names of the address right behind the function's own
        syms = harness.map_symbols(os.path.join(OUT, "default.map"))
        at = {}
        for s, v in syms.items():
            at.setdefault(v, []).append(s)
        inorder, names = set(order), []
        for s in order:
            twins = [t for t in sorted(at.get(syms.get(s), [])) if t not in inorder and not t.startswith("_f_")]
            names += [s] + twins
            inorder |= set(twins)
            folded += [(s, t) for t in twins]
        gone = []
        if a.fill_missing:
            # (p6x) int3 bytes in the place of each game function the link did not emit, so that what follows keeps its
            # address. Plain bytes and not the original's code: a blob's calls would pin its callees' conventions
            ends, fc = dict(gfuncs), Coff()
            gone = [va for va in sorted(src_va) if va in ends and src_va[va] not in syms]
            for va in gone:
                body = b"\xcc" * (ends[va] - va - 4) + struct.pack("<I", va)        # unique, or ICF folds two of a size
                fc.symbol(f"_fill_{va:08x}", fc.section(".text", body, Coff.CODE, comdat=2), 0)
                names.insert(names.index(src_va[va]), f"_fill_{va:08x}")
            fi = fc.section(".idref", bytes(4 * len(gone)), 0x40 | 0x40000000 | 0x02000000)
            for i, va in enumerate(gone):
                fc.reloc(fi, 4 * i, f"_fill_{va:08x}")
            sup.append(os.path.join(OUT, "fillers.obj"))
            fc.write(sup[-1])
            print(f"fillers: {len(gone)} functions the link did not emit: {' '.join(hex(v) for v in gone)}", flush=True)
        if guessed and names == ordered and not gone:
            print(f"order: the earlier link's {len(folded)} second names of folded functions still hold", flush=True)
        elif folded or a.fill_missing:
            last_link = "link_folded.rsp"
            with open(orderf, "w") as f:
                f.write("\n".join(order_name(s) for s in names) + "\n")
            rc, log, unres, dups, ok = mvplink.link(first + game_objs + rest + init + sup + [stub] + textpad, link_aliases,
                                                    False, "folded", extra_args)
            print(f"order: {len(folded)} second names of folded functions added; rc={rc}", flush=True)
    if (a.data_at_orig or a.own_data) and ok and rc == 0:
        # pad .text (a .text$ya group: after every .text contribution, before the initialiser bodies) until the
        # .rdata section, i.e. the thunk table and the data run behind it, starts at the original's VA
        rd_orig = next(s["va"] for s in x.sections if s["name"] == ".rdata")
        icf_pads, icf_tries = icf_pads if a.own_data else {}, [1, 2, 3, 4, 6, 9, 14, 23]         # (q25x)
        icf_open = bool(libs and libs.ea_objs)

        def icf_wrong():
            """(q27x, q29x) the sets of equal library functions of which another copy stayed than the game's: _BuddyRosterName (0x211310) folded into
            xvoice's equal function puts everything from 0x211320 on 0x10 too low"""
            import linkicf
            starts = {}
            for n_, rva_ in pe_section_rvas(os.path.join(OUT, "default.exe")):
                starts.setdefault(n_, 0x400000 + rva_)
            return linkicf.misplaced(harness.map_symbols(os.path.join(OUT, "default.map")), starts, {s["name"]: s["va"] for s in x.sections})

        def icf_number():
            """(q27x) the COMDATs with which the linker's sort keeps the copies the game has, from the lists of the link itself (4 minutes)"""
            import earaw
            import linkicf
            res = linkicf.lists(os.path.join(OUT, last_link), os.path.join(OUT, "icf.exe"),
                                ["/nologo", "/MACHINE:I386", "/SUBSYSTEM:XBOX", "/NODEFAULTLIB", *mvplink.ENTRY, "/LTCG", "/OPT:REF", "/FIXED:NO", *extra_args])
            linkicf.write_lists(res, os.path.join(OUT, "icf.tsv"))
            obj = next(o for o in libs.ea_objs if os.path.basename(o) == "buddyapi.obj")
            n, wrong = linkicf.pads(res, {"buddyapi.obj": earaw.Obj(obj).by["_BuddyRosterName"][1]}, first=icf_pads)
            print(f"  equal functions: {n} (number, size) unreferenced COMDATs give the game's copies" +
                  (", but for " + ", ".join(wrong) if wrong else ""), flush=True)
            return n if a.own_data else {".text": n[".text"]}
        for k in range(4 + len(icf_tries)):
            if icf_open and icf_wrong():
                print("  another copy of equal functions than the game's: " + ", ".join(icf_wrong()), flush=True)
                icf_open, icf_pads, pad = False, icf_number(), 0
                rc, log, unres, dups, ok = mvplink.link(first + game_objs + rest + init + sup + [stub, pad_obj(pad, icf_pads)],
                                                        link_aliases, False, f"pad{k}", extra_args)
                if not (ok and rc == 0):
                    break
            secs = {}
            for n_, rva_ in pe_section_rvas(os.path.join(OUT, "default.exe")):
                secs.setdefault(n_, rva_)
            rd_ours = GAME[0] + secs[".rdata"] - secs[".text"]
            print(f"pad {k}: .rdata at {rd_ours:#x} (original {rd_orig:#x}), .text$ya pad {pad:#x}", flush=True)
            if rd_ours == rd_orig:
                break
            cut = 0
            if pad + rd_orig - rd_ours < 0:
                region = next((r for r in blobs.regions if r["name"] == "xcu_init"), None)
                if region is None or not traps:
                    # (q25x) no blob of start-up code left to shorten. The usual rest is one byte: /OPT:ICF keeps the `ret` of libcmt's
                    # __fpclear (0x244DA4) where the game keeps ~DLBufferList's (0x24FC8C), and alignment makes 0x10 of it. The choice depends
                    # on the number of all COMDATs (final-link.md "q20x"), so try a few unreferenced ones, which /OPT:REF drops again.
                    if not icf_tries:
                        print("  .rdata is already past the original's address: no pad can fix it", flush=True)
                        break
                    icf_pads, pad = dict(icf_pads, **{".text": [(icf_tries.pop(0), 1)]}), 0
                    print(f"  .rdata is past the original's address: {icf_pads} unreferenced COMDATs", flush=True)
                    rc, log, unres, dups, ok = mvplink.link(first + game_objs + rest + init + sup + [stub, pad_obj(pad, icf_pads)],
                                                            link_aliases, False, f"pad{k}", extra_args)
                    if not (ok and rc == 0):
                        break
                    continue
                # (p6x) shorten the initialiser blob by the missing bytes instead of asking for another run; the pad takes
                # up the rounding, and the initialiser table's entries for the bodies cut off go to a trap byte
                cut = (rd_ours - rd_orig - pad + 0xFF) & ~0xFF
                a.init_cut += cut
                region["end"] -= cut
                link_aliases.update({f"_f_{r[2]:08x}": sorted(traps)[0] for r in blobs.relocs
                                     if region["end"] <= r[2] < region["end"] + cut})
                blobs.relocs = [r for r in blobs.relocs if not region["end"] - 4 < r[0] < region["end"] + cut]
                blobs.build(extra | blob_vas | qfe_starts |
                            {int(t[3:], 16) for t in aliases.values() if t.startswith(("_f_", "_d_"))})
                print(f"  .rdata is past the original's address: init-cut is now {a.init_cut:#x}", flush=True)
            pad += rd_orig - rd_ours + cut
            padobj = pad_obj(pad, icf_pads)
            rc, log, unres, dups, ok = mvplink.link(first + game_objs + rest + init + sup + [stub, padobj],
                                                    link_aliases, False, f"pad{k}", extra_args)
            if not (ok and rc == 0):
                break
        if ok and rc == 0:
            runs = code_elsewhere(OUT, x, {**(libs.names if libs else {}), **src_va})
            print(f"code at another place than the game's: {sum(r[3] for r in runs)} names in {len(runs)} runs of two or more" +
                  "".join(f"; {a:#x}-{b:#x} {d:+#x} ({n})" for a, b, d, n in runs[:12]), flush=True)
    if ok and rc == 0:
        found = {s: "trap" if s in traps else "zero" if s in zeros else why.get(s) for s in sorted(late | set(guess))}
        with open(os.path.join(OUT, "steers.json"), "w", encoding="utf-8", newline="\n") as f:
            json.dump(dict(late={s: how for s, how in found.items() if how}, bad=sorted(bad), folded=folded,
                           icf=icf_pads, pad=pad), f, indent=0)
            f.write("\n")
    redir = None
    if a.own_data and ok and rc == 0:           # (q26x) our data at the game's addresses, no second copy in the image
        import finaldata
        import placerun
        shutil.copyfile(os.path.join(OUT, "default.exe"), os.path.join(OUT, finaldata.UNPLACED))
        args = dict(src_obj_names={os.path.basename(o) for o in src_objs}, datas=dict(dnames), src_va=src_va,
                    unnamed=list(hdrlink.data_pairs(OUT, plan)) if plan else [], ea_home=libs.ea_home if libs else {}, lib_names=libs.names if libs else None)
        if own_rw:                              # (rwl)
            args["own_sections"] = own_rw.sections()
        with open(os.path.join(OUT, finaldata.ARGS), "wb") as f:
            pickle.dump(dict(args, regions=blobs.regions), f)
        redir = placerun.place(OUT, x, args, finaldata.Regions(blobs.regions))
        placerun.show(redir)
    elif a.data_redirect and ok and rc == 0:
        import finaldata
        # (q12x) the link as it is and what the step needs, so that `python tools/finaldata.py DIR` can repeat it without a link
        shutil.copyfile(os.path.join(OUT, "default.exe"), os.path.join(OUT, finaldata.UNPLACED))
        args = dict(src_obj_names={os.path.basename(o) for o in src_objs}, datas=dict(dnames), src_va=src_va,
                    unnamed=list(hdrlink.data_pairs(OUT, plan)) if plan else [])        # (q1x)
        with open(os.path.join(OUT, finaldata.ARGS), "wb") as f:
            pickle.dump(dict(args, regions=blobs.regions), f)
        redir = finaldata.redirect(OUT, x, blobs, **args)
        print("data redirect: " + json.dumps(redir), flush=True)
        import redirvalues
        print("constants the step sent to a place with another value, put back: %d reads" % redirvalues.repair(OUT), flush=True)      # (q23x)
    mvplink.write_tables(traps, zeros, aliases, why, blobs.ext_from)
    errs = [l for l in log.splitlines() if " error " in l or "fatal error" in l]
    warn4037 = sum(1 for l in log.splitlines() if "LNK4037" in l)
    summary = dict(objects=len(objs), compile_failures=len(failed), game_functions=len(gfuncs),
                   src_functions=len(gfuncs) - len(blob_ranges), blob_functions=len(blob_ranges),
                   annotated_not_defined=sorted(f"0x{v:08X}" for v in annotated - set(src_va)),
                   aliases=len(aliases), traps=len(traps), zero_data=len(zeros), link_rc=rc,
                   unresolved=len(unres), duplicates=sorted(dups)[:50], errors=errs[:50], blob_stats=blobs.stats,
                   order=not a.no_order, order_missing_lnk4037=warn4037, snapshot=a.snapshot,
                   folded_second_names=folded,
                   dropped_blob_references=[f"{s:#x} -> {t:#x}" for s, _y, t, _k, _c in blobs.dropped_refs],
                   multiply_defined_lnk4006=sum(1 for l in log.splitlines() if "LNK4006" in l),
                   data_at_orig=a.data_at_orig, data_redirect=redir, text_pad=pad, init_cut=a.init_cut, blob_libs=a.blob_libs,
                   libs=[os.path.basename(l) for l in mvplink.LIBS],
                   qfe_blobs={f"{q['lib']}:{q['member']}": [f"{p[0]} {p[1]:#x}-{p[2]:#x}" for p in q["parts"] + q.get("data", [])]
                              for q in (libs.qfe if libs else [])}, ea_objects=len(libs.ea_objs) if libs else 0,
                   alias_kinds={k: sum(1 for v in why.values() if v == k) for k in set(why.values())})
    if own_rw:                                  # (rwl) imagestatus.py and xbe_finalize.py count by it
        summary["own_rw"] = own_rw.summary()
    json.dump(summary, open(os.path.join(OUT, "summary.json"), "w"), indent=1)
    if not (ok and rc == 0):
        print("\n".join(errs[:40]))
        sys.exit("link failed; see build/finallink/link_pass*.log")
    xbe_out = os.path.join(OUT, "default.xbe")
    r = build_xbe(x, OUT)
    summary["imagebld_rc"] = r.returncode
    if r.returncode:
        json.dump(summary, open(os.path.join(OUT, "summary.json"), "w"), indent=1)
        sys.exit("imagebld failed: " + (r.stdout + r.stderr)[-2000:])
    r = subprocess.run([sys.executable, os.path.join(os.path.dirname(os.path.abspath(__file__)), "xbe_finalize.py"), xbe_out,
                        os.path.join(OUT, "default.final.xbe")], cwd=ROOT, capture_output=True, text=True)
    print(r.stdout + r.stderr, flush=True)          # (q32x) what the header takes from the original, and why it was refused
    summary["finalize"] = dict(rc=r.returncode, out=(r.stdout + r.stderr).strip().splitlines()[:80])
    json.dump(summary, open(os.path.join(OUT, "summary.json"), "w"), indent=1)
    print(f"{xbe_out}: {os.path.getsize(xbe_out)} bytes; traps {len(traps)}, zero-data {len(zeros)}, "
          f"LNK4037 (order entries not found) {warn4037}; xbe_finalize rc={r.returncode}")


if __name__ == "__main__":
    main()
