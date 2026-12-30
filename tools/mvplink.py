"""MVP executable link: the first XBE built from src/ (not byte-identical; a base to iterate on).

usage: python tools/mvplink.py [--jobs N] [--relink] [--passes N] [--zero-data] [--out DIR]

  --out DIR     write everything below to DIR instead of build/mvp (parallel agents: build/mvp_<round>); every
                "build/mvp" below then means DIR. xcu_snapshot.bin falls back to build/mvp/xcu_snapshot.bin.

Pipeline (docs/research/mvp-link.md):
 1. Compile every src/**/*.cpp with the game flags (/GL; same compile step as tools/ltcgfull.py) into
    build/mvp/obj (--relink reuses them).
 2. Extract the code that has no source and no library from the XBE as relocatable COFF blobs, the way
    tools/delink.py does: RenderWare (0x1D7036-0x20F9AE, 0x24D594-0x24DAD2), the EA online SDK
    (0x210710-0x2276E9) and the XHV voice wrapper (0x241FE0-0x243215), plus the whole original .rdata
    (minus the IAT) and .data as data blobs (RenderWare/EA data, game vtables and initialised tables).
    Relocation sites are zeroed and point at symbols _f_<va> / _d_<va>, so the linker places everything anew.
    Pointers into the .CRT$XCU initialiser code (0x25757B-0x2CC200) are dropped (the table copy is inert; our
    own src initialisers run through the real CRT); low-confidence data relocations stay as raw bytes.
    Candidates that are data by context keep their raw bytes (VS microcode, Blobs.non_pointer_sites: packed
    16-bit pairs, push-buffer words, text, hashes, font textures); text-shaped entries of pointer tables are
    relocated (Blobs.text_rejected_pointers). blobs/kept_raw.csv lists the kept sites; audit the result with
    tools/mvpdatadiff.py.
 3. Link src + blobs + the XDK libraries the original lists (xapilib, libcmt, libcpmt, d3d8ltcg,
    xgraphicsltcg, dsound, xmv, xonlines, xvoice, xboxkrnl) as an Xbox executable, entry mainCRTStartup.
    Pass 1 runs with /FORCE:UNRESOLVED and /OPT:NOREF (so LTCG keeps decompiled functions nothing calls yet) only to
    learn the unresolved symbols and the src symbol map; then every
    unresolved symbol is closed, in this order:
      - alias (/ALTERNATENAME) to a real definition: blob symbol _f_/_d_<va> when the name's address is known
        (config/symbols.csv, declaration comments, C_vt_<va> class names), an XDK library symbol at that
        address (build/map/libhits.csv), or the src definition of a decompiled function at that address;
      - otherwise a trap stub (functions; build/mvp/traps.csv) or zero-filled storage (data; data_zero.csv).
    Later passes re-check (an alias whose target turned out missing becomes a trap) until the link has no
    unresolved symbols; the final pass runs without /FORCE.
    One original object stored twice (a src global inside another, or inside/at a blob-aliased extern, by sizeof;
    interior_aliases.csv) is made one: redirect_interiors rewrites the relocation sites of the duplicate
    (mvploop42; --no-interior-redirect turns it off).
 4. imagebld with the original certificate fields (tools/blobrelink.imagebld_args) -> build/mvp/default.xbe.
    The header can't take the original signature (the body differs), so tools/xbe_finalize.py is not applied.

Trap stubs: `push offset "<symbol>"; call _MvpTrap; int3`. MvpTrap (build/mvp/mvp_support.cpp, non-/GL) prints
"MVP trap: <symbol>" with OutputDebugStringA and breaks. Replace a trap by writing the function in src/.

  --relink      skip compiling src/ (reuse build/mvp/obj)
  --zero-data   don't alias unresolved data to the original .data/.rdata copies; zero-fill everything
  --passes N    maximum link passes (default 4)
Outputs: build/mvp/{default.exe,default.map,default.xbe (debug XOR keys, as imagebld writes it),
default.retail.xbe (same body, retail XOR keys like the original),traps.csv,data_zero.csv,aliases.csv,link*.log,summary.json}
"""
import argparse
import concurrent.futures
import csv
import glob
import json
import os
import re
import struct
import sys
import zlib

sys.path.insert(0, os.path.dirname(__file__))
import repo_paths  # noqa: E402
import xdk  # noqa: E402
import harness  # noqa: E402
import ltcgfull  # noqa: E402
from blobrelink import imagebld_args, kernel_ordinal_names  # noqa: E402
from coff import Coff  # noqa: E402
from xbe import Xbe  # noqa: E402

ROOT = xdk.ROOT
OUT = os.path.join(ROOT, "build", "mvp")          # --out DIR replaces it (main)
DEFAULT_OUT = OUT


def xcu_snapshot_path():
    """xcu_snapshot.bin of the output directory; falls back to build/mvp's copy (a fresh --out DIR has none), then to
    the main checkout's build/mvp (repo_paths.INPUT_ROOT: a junction-free worktree has no build/mvp of its own).
    esc655: a worktree link without it silently dropped the whole .CRT$XCU overlay (xcu_ptr/xcu_bytes), so every
    .data value the original's static initialisers write was left at its raw-file value: g_streakDefs[1..23].name
    0x4182A0+0x80k stayed NULL and FxInit17EE00's CTexDict::Find(NULL) faulted in _stricmp at boot (mvp_1111)."""
    import repo_paths
    for p in (os.path.join(OUT, "xcu_snapshot.bin"), os.path.join(DEFAULT_OUT, "xcu_snapshot.bin"),
              os.path.join(repo_paths.INPUT_ROOT, "build", "mvp", "xcu_snapshot.bin")):
        if os.path.exists(p):
            return p
    return os.path.join(DEFAULT_OUT, "xcu_snapshot.bin")


LIBS =["xapilib.lib", "libcmt.lib", "libcpmt.lib", "d3d8ltcg.lib", "xgraphicsltcg.lib", "dsound.lib", "xmv.lib",
        "xonlines.lib", "xvoice.lib", "xboxkrnl.lib"]
# libhits.csv names the plain library a function matched; the LTCG flavour we link defines the same symbols
LIB_EQUIV = {"d3d8.lib": "d3d8ltcg.lib", "xgraphics.lib": "xgraphicsltcg.lib", "xonline.lib": "xonlines.lib"}
# XDK library data the extracted code uses directly (D3D8.h inlines in RenderWare's Xbox driver). Original VA, size,
# library symbol; a blob reference to va+k becomes a relocation against the symbol with addend k. Evidence:
# D3DDevice_SetTextureStageStateNotInline 0x355610 (TextureState [ecx*4+0x35D498], DirtyFlags read-or-write
# [0x35FB50]), D3DDevice_BeginPush 0x351C20 (pDevice [0x35FB48]), docs/research/xbox-platform.md (RenderState).
LIB_DATA = [(0x35FB48, 4, "_D3D__pDevice"), (0x35FB50, 4, "_D3D__DirtyFlags"),
            (0x35FB58, 166 * 4, "_D3D__RenderState"), (0x35D498, 4 * 32 * 4, "_D3D__TextureState"),
            # Direct3D_SetPushBufferSize(0x200000, 0x80000) inlined into main 0x156400 (mov [0x360A00],0x200000;
            # mov [0x3609FC],0x80000): D3D::CDevice::m_PushBufferSize / m_PushSegmentSize (the KickOffSize argument)
            (0x360A00, 4, "?m_PushBufferSize@CDevice@D3D@@2KA"), (0x3609FC, 4, "?m_PushSegmentSize@CDevice@D3D@@2KA")]
# CRT entry points libmatch couldn't name (alternate entries and asm), identified by disassembly (mvp1 report)
MANUAL_LIB_NAMES = {0x24419D: "_malloc", 0x243A41: "_atoi", 0x245642: "_feof", 0x244E9C: "__CIpow",
                    0x243AD0: "_strchr", 0x245C30: "_strcat"}
INIT = (0x25757B, 0x2CC200)        # .CRT$XCU initialiser bodies (regenerated from src/)
# Data that holds no pointers although relocs.py lists candidates in it: [start, end) original VAs, evidence.
# Blobs.non_pointer_sites keeps every candidate inside raw (mvp_loop 39, tools/mvpdatadiff.py).
KEEP_RAW_RANGES = [
    # the three embedded font texture dictionaries of g_fontSlots 0x3E7B98 ({CFont*, CTexDict*, 0x10100 / 0x8100 /
    # 0x4100}); each runs up to the next font object (0x3D9CB8, 0x3E23B8, 0x3E7B98). DXT blocks (..., 0xFFFF0000,
    # 0x55555555) whose alpha words (0x00700200, 0x00200000, ...) were relocated: 24 sites, glyph pixels changed.
    # No relocs.csv candidate inside them points into the font area, and nothing points into their interior.
    (0x3C9BB8, 0x3C9BB8 + 0x10100, "font GlobalFont"), (0x3DA2B8, 0x3DA2B8 + 0x8100, "font 0x3DA2B8"),
    (0x3E3A98, 0x3E3A98 + 0x4100, "font 0x3E3A98"),
    # first dword of the struct 0x6FE2D publishes (mov [0x46889C], 0x38E8A8): {0x00200020, 0, 2.237f, ...}, after
    # {100.f, 600.f, 1.f, 3.f}; two shorts (32, 32), not RW's function 0x200020
    (0x38E8A8, 0x38E8AC, "shorts 32,32"),
    # 16-byte records {0, 0x8C445000, 0x67E64BD6, 0x00XXXXXX}: 0x005946B8 next to 0x006D5AB9 / 0x00FF6EBA (ids)
    (0x3A4EA8, 0x3A4EAC, "id record"),
    # {0xA2E4A2CF, 0xA2E5001A, 0x005BA2E8}: packed 16-bit words like its neighbours
    (0x3C6BE0, 0x3C6BE4, "packed shorts"),
]
GAME_DATA = (0x36B7C0, 0x76B940)    # original .rdata + .data


def plausible_data_ptr(tgt):
    """A low-confidence data dword (relocs.py: not a function/section start, not referenced by code) that
    is still very likely a pointer: 4-aligned into .rdata/.data, and not text (all three low bytes
    printable ASCII, e.g. 0x5C4324 "$C\\", or the UTF-16 shape 0x00XX00YY). Vtable pointers of statically
    initialised objects (g_saveFlow 0x3F9BA0 -> 0x3AAE28) and self-linked list heads are such dwords."""
    if not (GAME_DATA[0] <= tgt < GAME_DATA[1]) or tgt % 4:
        return False
    if not tgt & 0xFF00FF00:
        return False
    return not all(0x20 <= (tgt >> k) & 0xFF < 0x7F for k in (0, 8, 16))
GAME = (0x11000, 0x1CF05E)


def code_regions():
    """Code to carry over from the XBE: RenderWare, the EA online SDK, the XHV voice wrapper (text_regions.csv)."""
    out = []
    for r in csv.DictReader(open(os.path.join(ROOT, "config", "text_regions.csv"), encoding="utf-8")):
        lib = r["library"] or ""
        if r["kind"] in ("rw", "unknown") or lib.startswith("EA online"):
            a, b = int(r["start_va"], 16), int(r["end_va"], 16)
            if out and out[-1][1] == a:
                out[-1][1] = b
            else:
                out.append([a, b])
    return [tuple(r) for r in out]


# ------------------------------------------------------------------ blobs

class Blobs:
    def __init__(self, x, hits=None):
        self.x = x
        self.hits = hits or {}
        self.funcs = {int(r["va"], 16) for r in csv.DictReader(open(repo_paths.build_map("functions.csv")))}
        n = 0
        while struct.unpack_from("<I", x.read_va(x.kthunk + 4 * n, 4))[0]:
            n += 1
        self.iat = (x.kthunk, x.kthunk + 4 * (n + 1))
        self.thunks = struct.unpack(f"<{n}I", x.read_va(x.kthunk, 4 * n))
        self.ords = kernel_ordinal_names()
        rd = next(s for s in x.sections if s["name"] == ".rdata")
        da = next(s for s in x.sections if s["name"] == ".data")
        self.regions = [dict(name=f"code_{a:06x}", sec=".text", start=a, end=b, chars=Coff.CODE, align=16)
                        for a, b in code_regions()]
        self.regions.append(dict(name="rdata", sec=".rdata", start=self.iat[1], end=rd["va"] + rd["vsize"],
                                 chars=Coff.RDATA, align=32, raw_end=rd["va"] + rd["rsize"]))
        self.regions.append(dict(name="data", sec=".data", start=da["va"], end=da["va"] + da["vsize"],
                                 chars=Coff.DATA, align=32, raw_end=da["va"] + da["rsize"]))
        self.relocs = [(int(r["site_va"], 16), r["type"], int(r["target_va"], 16), r["kind"], r["confidence"])
                       for r in csv.DictReader(open(repo_paths.build_map("relocs.csv")))]
        self.externals = {}     # symbol -> target va (referenced by blobs, defined elsewhere)
        self.stats = dict(dropped_init=0, kept_low=0, baked_header=0)

    def bitop_imm_sites(self):
        """Code relocation sites that are the imm32 of test/and/or/xor in the extracted code: flag masks that
        happen to fall inside the image (RW audio 0x20DBDD `test eax, 0x200000`, which relocs.py rates high
        confidence because 0x200000 is a function start). A pointer is never a bit mask, so they keep their raw
        bytes. Instruction boundaries come from a linear sweep from the containing function start."""
        import bisect
        import capstone
        md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
        md.detail = True
        funcs = sorted(self.funcs)
        out, by = set(), {}
        for site, typ, tgt, kind, conf in self.relocs:
            r = self.region_of(site)
            # a jump-table entry is data inside .text: the linear sweep decodes the table itself (0x2080D0
            # `2E 80 20 00` = `and byte ptr cs:[eax], 0`) and took its first entry for a bit mask (mvp_loop 6)
            if r is None or r["sec"] != ".text" and not r.get("code") or kind == "jumptable":    # code: finallink's (q4x)
                continue
            i = bisect.bisect_right(funcs, site) - 1
            f = funcs[i] if i >= 0 else site
            if not 0 <= site - f <= 0x4000:
                continue
            by.setdefault(f, set()).add(site)
        # (q25x) one sweep per function instead of one per site: the same answer, minutes less with every game function as a blob
        for f, sites in by.items():
            for ins in md.disasm(self.x.read_va(f, max(sites) - f + 16), f):
                site = ins.address + ins.size - 4
                if site > ins.address and site in sites and ins.mnemonic in ("test", "and", "or", "xor") \
                        and ins.operands[-1].type == capstone.x86.X86_OP_IMM:
                    out.add(site)
        return out

    def region_of(self, va, end_ok=False):
        for r in self.regions:
            if r["start"] <= va < r["end"] or (end_ok and va == r["end"]):
                return r
        return None

    def vs_microcode_sites(self):
        """Dwords of NV2A vertex-shader programs in .rdata/.data (the CreateVertexShader input: header
        0x2078 | count << 16, then `count` 16-byte instructions whose first dword is 0). Microcode words often
        fall inside the image (relocs.py: 0x3EA370 = 0x002C8000, `mov oPos.z, c100.x` of the water mask VS
        0x3EA338, a .CRT$XCU address, so the slot was zeroed and the mask drew at z = 0 over all scenery;
        0x3E7F88 = 0x0054EA00 promoted as a .data pointer). Instructions are never pointers: keep them raw."""
        out = set()
        for s in self.x.sections:
            if s["name"] not in (".rdata", ".data"):
                continue
            blob = self.x.read_va(s["va"], s["rsize"])
            for off in range(0, len(blob) - 4, 4):
                w = struct.unpack_from("<I", blob, off)[0]
                cnt = w >> 16
                if w & 0xFFFF != 0x2078 or not 3 <= cnt <= 136 or off + 4 + cnt * 16 > len(blob):
                    continue
                ins = [struct.unpack_from("<4I", blob, off + 4 + i * 16) for i in range(cnt)]
                if all(i[0] == 0 and any(i[1:]) for i in ins):
                    out.update(range(s["va"] + off, s["va"] + off + 4 + cnt * 16, 4))
        return out

    def non_pointer_sites(self):
        """Data relocation candidates that are integers by context, {site: reason}; they keep their raw bytes
        (mvp_loop 39, found with tools/mvpdatadiff.py). relocs.py rates a data dword as a pointer when its value
        lies in the image, so packed integers, text, push-buffer words and texture bits get relocated or (a
        .CRT$XCU value) zeroed. Rules, data blobs only; "raw" = a neighbour that won't be relocated either:
          pairs      both 16-bit halves < 0x400 (0x00200020, 0x002A002A), and >= 2 raw non-zero neighbours within
                     4 dwords with that shape and a non-zero high half, or >= 3 equal dwords in a row; no relocated
                     non-pair neighbour; not a self/near pointer (list heads 0x3C03A0). RW size tables 0x374368,
                     0x3C20C0, the WMA bitrate records 0x375F08 (0x000300A0 = SetPartMode's address), shorts
                     0x37E05C, zeroed 0x3753B4/0x37E420/0x3C2104.
          push       an NV2A method header (count 1..16, subchannel 0, method < 0x2000) with >= 2 raw such
                     neighbours (+-2 dwords) of the same high half: 0x0004xxxx at 0x3A8280 (0x00040310 =
                     BuildTexProjMatrix's address). Library vtables (0x36C0F0, odd addresses) don't qualify.
          magnitude  >= 2 raw neighbours (+-2 dwords) between the image end and 0xFFFFFF: the 1e6..9e7 table
                     0x3A03C8 (0x004C4B40 = 5000000).
          text       a data target whose bytes and both neighbours' are ASCII/UTF-16 ("\\0fr\\0" 0x00726600 at
                     0x392C94); never a code target (0x0024335F "_3$" in a vtable).
          hash       a misaligned target in .data's zero-fill tail (0x006E3455 at 0x39E0F0/0x3A06C0, hash pairs).
          resource   KEEP_RAW_RANGES (embedded font textures, single integer fields)."""
        u = lambda va: struct.unpack_from("<I", self.x.read_va(va, 4))[0] if self.region_of(va) and \
            len(self.x.read_va(va, 4)) == 4 else None
        moving = {s for s, typ, t, kind, conf in self.relocs
                  if conf == "high" or (kind == "data" and plausible_data_ptr(t))}
        da = next(s for s in self.x.sections if s["name"] == ".data")
        pair = lambda w: w and not w & 0xFC00FC00
        # NV2A push-buffer method header: count (bits 18..28) 1..16, subchannel 0, method dword-aligned below 0x2000
        push = lambda w: w is not None and not w & 0xE000E003 and 1 <= (w >> 18) <= 16
        img_end = max(s["va"] + s["vsize"] for s in self.x.sections)
        textb = lambda w: w is not None and all(b == 0 or 0x20 <= b < 0x7F for b in w.to_bytes(4, "little")) \
            and sum(0x20 <= b < 0x7F for b in w.to_bytes(4, "little")) >= 2
        out = {}
        for site, typ, o, kind, conf in self.relocs:
            r = self.region_of(site)
            if r is None or r["sec"] == ".text":
                continue
            if any(a <= site < b for a, b, _ in KEEP_RAW_RANGES):
                out[site] = "resource"
                continue
            if site % 4 or u(site) != o:
                continue
            nb = {k: u(site + 4 * k) for k in (-4, -3, -2, -1, 1, 2, 3, 4)}
            raw = lambda k: nb[k] is not None and site + 4 * k not in moving
            if pair(o) and abs(o - site) > 0x100:
                p = sum(1 for k, w in nb.items() if w != o and raw(k) and pair(w) and w >> 16)
                q = sum(1 for k, w in nb.items() if w and not pair(w) and site + 4 * k in moving)
                run = 1                          # equal dwords in a row through the site (window +-4)
                for step in (1, -1):
                    k = step
                    while abs(k) <= 4 and nb[k] == o:
                        run += 1
                        k += step
                if q == 0 and (p >= 2 or run >= 3):
                    out[site] = "pairs"
                    continue
            near = [k for k in (-2, -1, 1, 2) if raw(k) and nb[k]]
            if push(o) and sum(1 for k in near if push(nb[k]) and nb[k] >> 16 == o >> 16) >= 2:
                out[site] = "push"
            elif sum(1 for k in near if img_end <= nb[k] < 0x1000000) >= 2:
                out[site] = "magnitude"
            elif textb(o) and not self.is_code(o) and textb(nb[-1]) and textb(nb[1]):
                out[site] = "text"
            elif o % 4 and da["va"] + da["rsize"] <= o < da["va"] + da["vsize"]:
                out[site] = "hash"
        # second pass: a pair-shaped value next to >= 2 pair-shaped dwords the first pass kept raw (0x374568 =
        # 0x00200000 before 0x00200020 x4). Counting every pair-shaped neighbour instead would take real pointer
        # lists whose targets happen to end below 0x400 (0x3F7294: 0x003B02FC, 0x003B02EC, ...)
        for site, typ, o, kind, conf in self.relocs:
            if site in out or site % 4 or not pair(o) or abs(o - site) <= 0x100 or not self.region_of(site) \
                    or self.region_of(site)["sec"] == ".text" or u(site) != o:
                continue
            ks = (-4, -3, -2, -1, 1, 2, 3, 4)
            if sum(1 for k in ks if out.get(site + 4 * k) == "pairs") >= 2 and \
                    not any(site + 4 * k in moving and site + 4 * k not in out for k in ks):
                out[site] = "pairs"
        return out

    def text_rejected_pointers(self):
        """Low-confidence data candidates that plausible_data_ptr turned down as text but that sit in a pointer
        table, {site: target}; they get relocated (mvp_loop 39). .data targets have a printable third byte
        (0x3C '<'), so with two printable low bytes a real pointer looks like text: the RW table 0x3C5C18 holds
        0x003C4E70 "pN<" and 0x003C504C "LP<" between relocated 0x003C4EE4 / 0x003C4FD4, and those slots kept
        the original's addresses. Promoted when no adjacent dword is text (a non-pointer with >= 2 printable
        bytes) and a dword within +-2 is pointer-shaped too (4-aligned into .rdata/.data, not UTF-16 0x00XX00YY)."""
        rd = lambda va: struct.unpack_from("<I", self.x.read_va(va, 4))[0] \
            if self.region_of(va) and len(self.x.read_va(va, 4)) == 4 else None
        ptr = lambda w: w is not None and GAME_DATA[0] <= w < GAME_DATA[1] and not w % 4 and w & 0xFF00FF00
        def text(w):
            bs = w.to_bytes(4, "little") if w is not None else b""
            return bool(bs) and all(c == 0 or 0x20 <= c < 0x7F for c in bs) and sum(0x20 <= c < 0x7F for c in bs) >= 2
        da = next(s for s in self.x.sections if s["name"] == ".data")
        bss = (da["va"] + da["rsize"], da["va"] + da["vsize"])
        out = {}
        for site, typ, t, kind, conf in self.relocs:
            r = self.region_of(site)
            if conf != "low" or kind != "data" or r is None or r["sec"] == ".text" or site % 4 \
                    or not ptr(t) or plausible_data_ptr(t) or rd(site) != t:
                continue
            if bss[0] <= t < bss[1]:        # drive strings "D:\" 0x005C3A44 / "t:\" at 0x3B12E4 aim there
                continue
            if abs(t - site) <= 0x400:
                # a pointer into its own structure (0x3C49B8 -> 0x3C4948, 0x3F7C9C -> 0x3F7C68): text would need
                # its two low bytes followed by the site's own third byte
                out[site] = t
                continue
            nb = {k: rd(site + 4 * k) for k in (-2, -1, 1, 2)}
            if any(text(nb[k]) and not ptr(nb[k]) for k in (-1, 1)):
                continue
            if any(ptr(w) for w in nb.values()):
                out[site] = t
        return out

    def section_of(self, va):
        return next((s["name"] for s in self.x.sections if s["va"] <= va < s["va"] + s["vsize"]), None)

    def is_code(self, va):
        return any(s["va"] <= va < s["va"] + s["vsize"] and s["name"] not in (".rdata", ".data", ".data1", "DOLBY",
                   "XON_RD") and not s["name"].startswith("$") for s in self.x.sections)

    def sym(self, t):
        if self.iat[0] <= t < self.iat[1] - 4 and (t - self.iat[0]) % 4 == 0:
            return "__imp_" + self.ords[self.thunks[(t - self.iat[0]) // 4] & 0xFFFF]
        # XDK sections hold code and data (D3D's state arrays sit in section D3D): only .text targets that aren't known
        # function starts are guessed to be code (alternate entries such as __CIpow)
        code = t in self.funcs or (self.section_of(t) == ".text" and not self.region_of(t))
        return f"_f_{t:08x}" if code else f"_d_{t:08x}"

    def stringish(self, site):
        """A data reloc site whose dword is the tail of a C string: relocs.py rates the bytes of "tracks" + backslash
        at 0x3AE170 (0x005C736B at 0x3AE174) a high-confidence pointer into .data."""
        b = self.x.read_va(site - 2, 6)
        pr = lambda c: 0x20 <= c < 0x7F
        if not b or len(b) < 6:
            return False
        w = b[2:6]
        return pr(b[0]) and pr(b[1]) and all(pr(c) or c == 0 for c in w) and sum(map(pr, w)) >= 2 and             all(c == 0 for c in w[w.index(0):]) if 0 in w else False

    def xcu_store_sites(self):
        """Bytes of .data that the dropped .CRT$XCU bodies store to by absolute address (mov/movss/... [imm], x).
        Their values come from xcu_snapshot.bin (the original's .data at _main, tools/xemurun.py --snapshot)."""
        from capstone import Cs, CS_ARCH_X86, CS_MODE_32
        from capstone.x86 import X86_OP_MEM
        da = next(s for s in self.x.sections if s["name"] == ".data")
        md = Cs(CS_ARCH_X86, CS_MODE_32)
        md.detail = True
        sites = set()
        code = self.x.read_va(INIT[0], INIT[1] - INIT[0])
        for ins in md.disasm(code, INIT[0]):
            if not ins.operands or ins.mnemonic.startswith(("cmp", "test", "push", "call", "jmp")):
                continue
            op = ins.operands[0]
            if op.type == X86_OP_MEM and op.mem.base == 0 and op.mem.index == 0 and                     da["va"] <= op.mem.disp < da["va"] + da["vsize"]:
                sites.update(range(op.mem.disp, op.mem.disp + op.size))
        return sites

    def xcu_overlay(self, rels, defs, path):
        """MVP: put the values the dropped static initialisers stored (absolute stores only) into the .data blob.
        Pointer values become relocations; the rest are copied raw. Returns {va: bytes} for the raw part."""
        snap = open(path, "rb").read()
        da = next(s for s in self.x.sections if s["name"] == ".data")
        r = self.region_of(da["va"])
        sites = self.xcu_store_sites()
        relsites = {site for site, *_ in rels[id(r)]}
        raw = {}
        for va in sorted(sites):
            if va in raw or va - da["va"] >= len(snap):
                continue
            if va % 4 == 0 and all(va + k in sites for k in range(4)) and va not in relsites:
                v = struct.unpack_from("<I", snap, va - da["va"])[0]
                rt = self.region_of(v, end_ok=True)
                if v >= 0x11000 and (rt is not None or v in self.funcs) and not (INIT[0] <= v < INIT[1]):
                    name = self.sym(v)
                    if rt is not None:
                        defs[id(rt)][name] = v
                    else:
                        self.externals[name] = v
                    rels[id(r)].append((va, "DIR32", name, 0))
                    self.stats["xcu_ptr"] = self.stats.get("xcu_ptr", 0) + 1
                    for k in range(4):
                        raw[va + k] = None
                    continue
            if va not in relsites:
                raw[va] = snap[va - da["va"]]
        self.stats["xcu_bytes"] = sum(1 for b in raw.values() if b is not None)
        return {va: b for va, b in raw.items() if b is not None}

    def build(self, extra_defs=()):
        """Write one COFF per region. extra_defs: VAs that must be defined as _f_/_d_ symbols (alias targets)."""
        x = self.x
        first_va = min(s["va"] for s in x.sections)
        defs = {id(r): {} for r in self.regions}
        rels = {id(r): [] for r in self.regions}
        self.externals, self.ext_from = {}, {}
        self.stats = dict(dropped_init=0, kept_low=0, baked_header=0, kept_lib_section=0, lib_data=0)
        bitops = self.bitop_imm_sites()
        vsops = self.vs_microcode_sites()
        nonptr = self.non_pointer_sites()
        textptrs = self.text_rejected_pointers()
        kept_raw = []
        for site, typ, tgt, kind, conf in self.relocs:
            rs = self.region_of(site)
            if rs is None:
                continue
            if site in bitops:
                self.stats["kept_bitop_imm"] = self.stats.get("kept_bitop_imm", 0) + 1
                continue
            if site in vsops:
                self.stats["kept_vs_microcode"] = self.stats.get("kept_vs_microcode", 0) + 1
                kept_raw.append((site, tgt, conf, "vs_microcode"))
                continue
            if site in nonptr:
                key = "kept_" + nonptr[site]
                self.stats[key] = self.stats.get(key, 0) + 1
                kept_raw.append((site, tgt, conf, nonptr[site]))
                continue
            isdata = rs["sec"] != ".text" and not rs.get("code")       # (q4x) code of a library section (finallink.py)
            if isdata and tgt not in self.funcs and self.stringish(site):
                self.stats["kept_string"] = self.stats.get("kept_string", 0) + 1
                continue
            libd = next(((v, n) for v, sz, n in LIB_DATA if v <= tgt < v + sz), None)
            if libd:
                rels[id(rs)].append((site, typ, libd[1], tgt - libd[0]))
                self.stats["lib_data"] += 1
                continue
            if conf == "low" and site in textptrs:
                conf = "promoted"                # a pointer table entry that looks like text (0x3C5C20 0x003C4E70)
                self.stats["promoted_text"] = self.stats.get("promoted_text", 0) + 1
            if conf == "low" and kind == "data" and plausible_data_ptr(tgt):
                conf = "promoted"                # e.g. the vtable pointers of statically built objects (g_saveFlow)
                self.stats["promoted_low"] = self.stats.get("promoted_low", 0) + 1
            if conf == "low" and (kind == "data" or self.region_of(tgt, end_ok=True) is None):
                self.stats["kept_low"] += 1      # likely an integer that looks like an address (0x40005, 0x2D2D2D)
                continue
            if tgt < first_va:
                self.stats["baked_header"] += 1
                continue
            if INIT[0] <= tgt < INIT[1]:
                rels[id(rs)].append((site, None, None, 0))     # zero the slot, no relocation
                self.stats["dropped_init"] += 1
                continue
            name = self.sym(tgt)
            # a region's end address can be an end-of-table pointer (DIR32) but, as a call/jmp target (REL32) or a
            # known library function, it is the next function: the original's 0x214F01 `call 0x20F9AE`
            # (XNetGetEthernetLinkStatus, right after the RW region) landed in the RW blob's int3 padding.
            rt = self.region_of(tgt, end_ok=typ != "REL32" and tgt not in self.hits)
            if rt is None and isdata and not name.startswith("__imp_") and tgt not in self.hits                     and self.section_of(tgt) not in (".text", ".rdata", ".data"):
                # a data dword pointing into an XDK library section that isn't a known symbol start: mostly text or
                # integers that look like addresses (0x2D2D2D "---"), else stale copies of library data; keep raw
                self.stats["kept_lib_section"] += 1
                continue
            if rt is not None:
                defs[id(rt)][name] = tgt
            elif not name.startswith("__imp_"):
                self.externals[name] = tgt
                self.ext_from.setdefault(name, set()).add("code" if rs["sec"] == ".text" else rs["name"])
            rels[id(rs)].append((site, typ, name, 0))
        xcu_raw = {}
        snap = xcu_snapshot_path()
        if os.path.exists(snap):
            xcu_raw = self.xcu_overlay(rels, defs, snap)
        for va in extra_defs:
            rt = self.region_of(va)
            if rt is not None:
                defs[id(rt)][self.sym(va)] = va
        for name, va in getattr(self, "extra_names", {}).items():     # tools/finallink.py (p2x); empty for the MVP
            defs[id(self.region_of(va))][name] = va
        objs = []
        for r in self.regions:
            base = r["start"] - r["start"] % r["align"]
            raw_end = min(r.get("raw_end", r["end"]), r["end"])
            data = bytearray(r["start"] - base) + (bytearray(x.read_va(r["start"], raw_end - r["start"]))
                                                   if raw_end > r["start"] else bytearray())
            data += bytes(r["end"] - base - len(data))
            for va, b in xcu_raw.items():
                if r["start"] <= va < r["end"]:
                    data[va - base] = b
            c = Coff()
            # comdat: tools/finallink.py makes each undecompiled game function a COMDAT so /ORDER can place it
            idx = c.section(r["sec"], b"", r["chars"] & ~0x00F00000 | Coff.align_flag(r["align"]),
                            comdat=r.get("comdat", 0))
            rename = getattr(self, "rename", None) or {}    # tools/finallink.py --blob-libs; empty for the MVP
            for site, typ, name, addend in rels[id(r)]:
                struct.pack_into("<I", data, site - base, addend)    # i386 COFF addends are in place
                if name:
                    c.reloc(idx, site - base, rename.get(name, name), Coff.DIR32 if typ == "DIR32" else Coff.REL32)
            c.sections[idx - 1]["data"] = bytes(data)
            c.sections[idx - 1]["size"] = len(data)
            if r.get("fold"):        # tools/finallink.py (q12x): /OPT:ICF compares the section's checksum
                c.sections[idx - 1]["checksum"] = zlib.crc32(bytes(data), 0xFFFFFFFF) ^ 0xFFFFFFFF
            if r.get("bss"):         # tools/finallink.py: the zero-fill tail of .data as uninitialised data
                assert not any(data) and not rels[id(r)], f"bss region {r['name']} holds bytes or relocations"
                c.sections[idx - 1]["data"] = None
            items = sorted(defs[id(r)].items())
            if r.get("comdat"):      # the COMDAT symbol (the region's start) must be the section's first external
                items.sort(key=lambda kv: kv[1] != r["start"])
                if r.get("label"):   # tools/finallink.py (q20x): a library literal's own name
                    items.insert(0, (r["label"], r["start"]))
            for name, va in items:
                c.symbol(name, idx, va - base)
            p = os.path.join(OUT, "blobs", f"{r['name']}.obj")
            os.makedirs(os.path.dirname(p), exist_ok=True)
            c.write(p)
            objs.append(p)
        # relocation candidates kept raw by context (VS microcode, non_pointer_sites); tools/mvpdatadiff.py reads it
        with open(os.path.join(OUT, "blobs", "kept_raw.csv"), "w", newline="", encoding="utf-8") as f:
            w = csv.writer(f)
            w.writerow(["site_va", "value", "confidence", "reason"])
            for site, tgt, conf, why in sorted(kept_raw):
                w.writerow([f"0x{site:08X}", f"0x{tgt:08X}", conf, why])
        return objs


# ------------------------------------------------------------------ names

def classify(sym):
    """'func' or 'data' from the decorated name."""
    if sym.startswith(("??_7", "??_8", "??_R", "??_C")):
        return "data"
    if sym.startswith("?"):
        m = re.match(r"\?{1,2}[^@]*(?:@[^@]+)*@@([0-9A-Z_$])", sym)
        if m and m.group(1) in "01234":
            return "data"
        return "func"
    if re.search(r"@\d+$", sym):
        return "func"
    return "cdata"   # undecorated C name: data or cdecl function


def qualified(sym):
    """Best-effort 'A::B::name' from a decorated name (no templates)."""
    if sym.startswith("_"):
        return re.sub(r"@\d+$", "", sym[1:].lstrip("@"))
    m = re.match(r"\?(\?[0-1_]?[0-9A-Z]?)?([^?@][^@]*)?((?:@[^@?]+)*)@@", sym)
    if not m:
        return None
    special, name, scopes = m.group(1), m.group(2), [s for s in m.group(3).split("@") if s]
    if special in ("?0", "?1") and name:     # ctor / dtor: ??0Class@@
        cls = [name] + scopes
        return "::".join(reversed(cls)) + "::" + ("~" if special == "?1" else "") + name
    if special:
        return None
    return "::".join(list(reversed(scopes)) + [name])


def ident(sym):
    q = qualified(sym)
    return q.split("::")[-1] if q else None


_RENAMED_VT = None


def renamed_vtable_va(sym):
    """VA of ??_7<Class>@@6B@ for a class renamed from C_vt_<va> (config/class_renames.csv, esc233), else None."""
    global _RENAMED_VT
    if _RENAMED_VT is None:
        _RENAMED_VT = {}
        path = os.path.join(ROOT, "config", "class_renames.csv")
        if os.path.exists(path):
            for r in csv.DictReader(open(path, encoding="utf-8")):
                mv = re.fullmatch(r"C_vt_([0-9A-F]{6,8})", r["old"])
                if mv and r["kind"] == "class":
                    _RENAMED_VT[r["new"]] = int(mv.group(1), 16)
    mv = re.match(r"\?\?_7(\w+)@@", sym)
    return _RENAMED_VT.get(mv.group(1)) if mv else None


def load_name_maps():
    funcs, datas = {}, {}
    for r in csv.DictReader(open(os.path.join(ROOT, "config", "symbols.csv"), encoding="utf-8")):
        try:
            va = int(r["address"], 16)
        except ValueError:
            continue
        (datas if r["kind"] == "data" else funcs).setdefault(r["name"], va)
    for name, va in decl_function_addresses().items():
        funcs.setdefault(name, va)
    # globals src declares at a library-data address (datadefs only maps .rdata/.data/.bss), e.g.
    # `extern int g_heapSize360A00; // 0x00360A00` in src/assets/main.cpp -> LIB_DATA
    rx = re.compile(r"^(?:extern\s+)[^;{}()]*?([A-Za-z_][A-Za-z0-9_]*)\s*(?:\[[^]]*\])?\s*;\s*//\s*(?:0x)?0*([0-9A-Fa-f]{6})\b")
    for f in glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True) + \
            glob.glob(os.path.join(ROOT, "include", "**", "*.h"), recursive=True):
        for line in open(f, encoding="utf-8", errors="replace"):
            m = rx.match(line)
            if m and any(v <= int(m.group(2), 16) < v + sz for v, sz, _ in LIB_DATA):
                datas.setdefault(m.group(1), int(m.group(2), 16))
    import datadefs
    try:
        datas.update(datadefs.data_address_map())
    except Exception as e:   # noqa: BLE001 - the map is a best-effort helper
        print("  datadefs.data_address_map failed:", e)
    return funcs, datas


def lib_public_symbols():
    """Every public symbol of the linked XDK libraries (first linker member of each archive)."""
    out = set()
    for lib in LIBS:
        d = open(os.path.join(xdk.XDK, "xbox", "lib", lib), "rb").read()
        assert d[:7] == b"!<arch>"
        size = int(d[8 + 48:8 + 58])
        m = d[8 + 60:8 + 60 + size]
        n = struct.unpack_from(">I", m)[0]
        out.update(x.decode("latin-1") for x in m[4 + 4 * n:].split(b"\0")[:n])
    return out


def decl_function_addresses():
    """{free function name: va} from declarations carrying an address comment, e.g.
    `BuddyApiRefT *BuddyApiCreate(const char *product, const char *version);   // 0x212F60` (include/ and src/).
    Names declared at several addresses are dropped."""
    seen = {}
    pat = re.compile(r"^[A-Za-z_][^;/{}=]*?\b([A-Za-z_][A-Za-z0-9_]*)\s*\([^;{}]*\)\s*;\s*//\s*(?:FUNCTION:?\s*)?(?:0x)?0*([0-9A-Fa-f]{5,6})\b")
    # class members: `    void Init();   // 0x00015A60 (...)` inside `struct CGameObjStartup {` -> CGameObjStartup::Init
    mpat = re.compile(r"^\s+(?:virtual\s+|static\s+|inline\s+)*[A-Za-z_][^;/{}=]*?\b(~?[A-Za-z_][A-Za-z0-9_]*)\s*\([^;{}]*\)"
                      r"\s*(?:const\s*)?(?:=\s*0\s*)?;\s*//\s*(?:FUNCTION:?\s*)?(?:0x)?0*([0-9A-Fa-f]{5,6})\b")
    opener = re.compile(r"^(?:struct|class)\s+(?:__declspec\([^)]*\)\s*)?([A-Za-z_][A-Za-z0-9_]*)\b[^;]*$")
    for f in glob.glob(os.path.join(ROOT, "include", "**", "*.h"), recursive=True) +             glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True):
        depth, cls, pending, ext_c = 0, None, None, 0
        held = ""       # a declaration whose parameter list continues on the next line(s)
        for line in open(f, encoding="utf-8", errors="replace"):
            # join multi-line declarations: `void Draw2DPoly(..., int count,` + `const CVec2 *uvs);   // 0x001C7710`
            # (mvp_loop7: the address on the last line was missed, so the function became a trap)
            if held:
                line = held + " " + line.lstrip()
                held = ""
            code = line.split("//")[0]
            if depth <= 1 and code.count("(") > code.count(")") and ";" not in code and "{" not in code \
                    and re.match(r"^\s*[A-Za-z_]", code) and len(code) < 2000:
                held = line.split("//")[0].rstrip()
                continue
            if re.match(r'\s*extern\s+"C"\s*\{\s*$', code):    # `extern "C" {` blocks stay top level (rwcore.h)
                ext_c += 1
                continue
            if depth == 0 and ext_c and re.match(r"\s*\}\s*$", code):
                ext_c -= 1
                continue
            if depth == 0:
                m = pat.match(line)    # top-level free function
                if m:
                    seen.setdefault(m.group(1), set()).add(int(m.group(2), 16))
                mo = opener.match(code)
                if mo:
                    pending = mo.group(1)
            elif depth == 1 and cls:
                m = mpat.match(line)
                if m:
                    seen.setdefault(f"{cls}::{m.group(1)}", set()).add(int(m.group(2), 16))
            for ch in code:
                if ch == "{":
                    depth += 1
                    if depth == 1:
                        cls, pending = pending, None
                elif ch == "}":
                    depth = max(0, depth - 1)
                    if depth == 0:
                        cls = None
    # library code too (D3D_SetVSConstNotInlineFast 0x34F9A0): resolve() aliases those through libhits when the
    # declared convention agrees with the library symbol's
    return {k: next(iter(v)) for k, v in seen.items() if len(v) == 1 and 0x11000 <= next(iter(v)) < GAME_DATA[0]}


def decorated_conv(name):
    """Calling convention of a decorated symbol: 'c' cdecl, 's' stdcall, 'f' fastcall, 't' thiscall, None unknown.
    C names: `@x@N` fastcall, `_x@N` stdcall, `_x` cdecl."""
    if name.startswith("@"):
        return "f"
    if not name.startswith("?"):
        return "s" if re.search(r"@\d+$", name) else "c"
    k = name.find("@@")
    rest = name[k + 2:] if k >= 0 else ""
    if not rest:
        return None
    if rest[0] in "YZ" or rest[0] in "CDKLST":
        c = rest[1:2]
    elif rest[0] in "ABEFIJMNQRUV":
        c = rest[2:3]
    else:
        return None
    return {"A": "c", "G": "s", "I": "f", "E": "t"}.get(c)


def libhits():
    """{va: decorated library symbol} for XDK code the extracted blobs or src/ reference.
    Sources, best first: build/d3dnames.csv (D3D, scored), Ghidra's XbSymbolDatabase names in
    build/map/functions.csv (resolved to the one decorated public symbol of that name in the linked libraries),
    then build/map/libhits.csv byte matches that are unambiguous among the linked libraries (thunks with identical
    bytes, e.g. the IDirectSound_* wrappers, match several names and are skipped)."""
    pub = lib_public_symbols()
    out = {va: n for va, n in MANUAL_LIB_NAMES.items() if n in pub}
    by_plain = {}
    for p in pub:
        m = re.match(r"_([A-Za-z_][A-Za-z0-9_]*)(?:@\d+)?$", p)
        if m:
            by_plain.setdefault(m.group(1), set()).add(p)
    p = os.path.join(ROOT, "build", "d3dnames.csv")
    if os.path.exists(p):
        for r in csv.DictReader(open(p)):
            if r["confidence"] == "high" and r["symbol"] in pub:
                out.setdefault(int(r["va"], 16), r["symbol"])
    for r in csv.DictReader(open(repo_paths.build_map("functions.csv"))):
        va, name = int(r["va"], 16), r["name"]
        if va < GAME[1] or not name or name.startswith(("FUN_", "LAB_", "thunk_")):
            continue
        cand = by_plain.get(name, set())
        if len(cand) == 1:
            out.setdefault(va, next(iter(cand)))
    cands = {}
    for r in csv.DictReader(open(repo_paths.build_map("libhits.csv"))):
        lib = LIB_EQUIV.get(r["lib"], r["lib"])
        if lib in LIBS and r["symbol"] in pub:
            cands.setdefault(int(r["address"], 16), set()).add(r["symbol"])
    for va, c in cands.items():
        if len(c) == 1:
            out.setdefault(va, next(iter(c)))
    return out


# ------------------------------------------------------------------ link

SUPPORT_CPP = r'''// generated by tools/mvplink.py: runtime support for the MVP link (not part of src/)
extern "C" void __stdcall OutputDebugStringA(const char *);
extern "C" void __cdecl MvpTrap(const char *name)
{
    OutputDebugStringA("MVP trap: ");
    OutputDebugStringA(name);
    OutputDebugStringA("\n");
    for (;;)
        __debugbreak();
}
'''


def support_obj():
    src = os.path.join(OUT, "mvp_support.cpp")
    obj = os.path.join(OUT, "mvp_support.obj")
    open(src, "w").write(SUPPORT_CPP)
    r = xdk.run("cl", ["/nologo", "/c", "/O2", "/D_XBOX", src, f"/Fo{obj}"], capture_output=True, text=True)
    if r.returncode:
        sys.exit(r.stdout + r.stderr)
    return obj


def known_sizes():
    """mvploop81: {global name: sizeof} from build/map/sizeof_cache.json (the size probes; the largest size if a name
    appears in several files). Used to bound the generated initialisers' stores."""
    out = {}
    try:
        import mvpsizecheck
        for e in mvpsizecheck.load_size_cache().values():
            for n, sz in e.get("sizes", {}).items():
                out[n] = max(sz, out.get(n, 0))
    except Exception as e:   # noqa: BLE001 - a bound only; callers fall back to the gap
        print("  no sizeof cache:", e)
    return out


def xcu_src_init_obj(blobs, syms, objof, datas, src_obj_names):
    """MVP: a generated static initialiser (.CRT$XCY, after the src initialisers) that stores the values the dropped
    .CRT$XCU bodies left in globals that src *defines* (datadefs .bss definitions such as `float g_fe_56FD58;`, whose
    original value 640.0 came from XCU 0x2A2340). xcu_overlay only covers the .data blob copies. Values come from
    xcu_snapshot.bin; address-like values (possible pointers into the original image or heap) are skipped."""
    snap_p = xcu_snapshot_path()
    if not os.path.exists(snap_p):
        return None, {}
    snap = open(snap_p, "rb").read()
    da = next(s for s in blobs.x.sections if s["name"] == ".data")
    sites = blobs.xcu_store_sites()
    bounds = sorted(set(datas.values()))
    ours = sorted(set(syms.values()))
    import bisect
    # mvploop81: the gap to the next PUBLIC symbol also covers file statics, which the map does not list. LTCG put
    # hud/buttonprompt's s_buttonUV (constructed by its own XCU entry) right after g_feGlyphUv[4] (0x40 bytes, gap 0x70);
    # this initialiser then wrote the original's bytes past g_feGlyphUv over it, and the A button icon left of
    # IMPACT TIME sampled uv (30,610)-(27,31): an empty icon. Bound each global by its sizeof as well
    # (build/map/sizeof_cache.json, filled by the size probes, plus the decorated scalar types).
    known_size = known_sizes()
    try:
        import mvpsizecheck
    except Exception:   # noqa: BLE001
        mvpsizecheck = None
    code, rels, stats = bytearray(), [], dict(globals=0, dwords=0, bytes=0, skipped_ptr=0, size_bounded=0)
    seen = set()
    for sym, _ in sorted(syms.items()):
        if objof.get(sym) not in src_obj_names or classify(sym) not in ("data", "cdata"):
            continue
        name = ident(sym)
        va = datas.get(name) if name else None
        if va is None or va in seen:
            continue
        seen.add(va)
        i = bisect.bisect_right(bounds, va)
        end = min(bounds[i] if i < len(bounds) else va + 0x1000, va + 0x1000)
        # our object's size: up to the next public symbol of our map (the original's gap to the next known
        # global is often bigger: undeclared neighbours that XCU also stores to, e.g. g_fe_56FD58 +4/+8)
        j = bisect.bisect_right(ours, syms[sym])
        end = min(end, va + (ours[j] - syms[sym] if j < len(ours) else 4))
        size = known_size.get(name) or (mvpsizecheck.decor_size(sym) if mvpsizecheck else None)
        if size and va + size < end:
            end = va + size
            stats["size_bounded"] += 1
        # .bss globals (past .data's raw bytes) are zero at load, so any non-zero snapshot byte there was written
        # before _main, by the XCU bodies, even where xcu_store_sites can't see the store (mvp_loop7: g_fe_570848
        # = 400.0, the help bar's y, stayed 0 and the bar drew off the top of the screen)
        bss0 = da["va"] + da["rsize"]
        hit = sorted(v for v in range(va, end) if 0 <= v - da["va"] < len(snap) and
                     (v in sites or (v >= bss0 and snap[v - da["va"]])))
        if not hit:
            continue
        stats["globals"] += 1
        done = set()
        for v in hit:
            if v in done:
                continue
            if v % 4 == 0 and all(v + k in sites or v + k >= bss0 for k in range(4)):
                val = struct.unpack_from("<I", snap, v - da["va"])[0]
                done.update(range(v, v + 4))
                if 0x10000 <= val < 0x04000000 or (val >> 28) in (0x8, 0xD):
                    stats["skipped_ptr"] += 1
                    continue
                rels.append((len(code) + 2, sym))
                code += b"\xC7\x05" + struct.pack("<II", v - va, val)
                stats["dwords"] += 1
            else:
                done.add(v)
                rels.append((len(code) + 2, sym))
                code += b"\xC6\x05" + struct.pack("<I", v - va) + snap[v - da["va"]:v - da["va"] + 1]
                stats["bytes"] += 1
    if not code:
        return None, stats
    code += b"\xC3"
    c = Coff()
    ti = c.section(".text", bytes(code), Coff.CODE)
    for off, sym in rels:
        c.reloc(ti, off, sym, Coff.DIR32)
    c.symbol("_MvpXcuSrcInit", ti, 0)
    xi = c.section(".CRT$XCY", b"\0\0\0\0", Coff.DATA)    # the CRT's .CRT$XC* flags (RDATA lands outside ___xc_a..___xc_z)
    c.reloc(xi, 0, "_MvpXcuSrcInit", Coff.DIR32)
    p = os.path.join(OUT, "mvp_xcusrc.obj")
    c.write(p)
    return p, stats


def pe_reader(path):
    """read_va(va, n) over a linked PE (the pass-1 default.exe); bytes past a section's raw data read as zero."""
    d = open(path, "rb").read()
    pe = struct.unpack_from("<I", d, 0x3C)[0]
    nsec, opt = struct.unpack_from("<H", d, pe + 6)[0], struct.unpack_from("<H", d, pe + 20)[0]
    base = struct.unpack_from("<I", d, pe + 24 + 28)[0]
    secs = []
    for k in range(nsec):
        o = pe + 24 + opt + 40 * k
        vsize, rva, rsize, raw = struct.unpack_from("<IIII", d, o + 8)
        secs.append((base + rva, max(vsize, rsize), rsize, raw))

    def read_va(va, n):
        for sva, vs, rs, raw in secs:
            if sva <= va < sva + vs:
                out = bytearray(n)
                k = min(n, max(0, sva + rs - va))
                out[:k] = d[raw + va - sva:raw + va - sva + k]
                return bytes(out)
        return None
    return read_va


def data_init_obj(blobs, syms, objof, datas, src_obj_names):
    """mvploop16: src-DEFINED globals with a known original address in the original .data raw bytes whose initial
    bytes in our pass-1 image are all zero while the original's are not (the decompiled definition has no initialiser
    yet: g_boostRate, g_fovMin, g_unitX, g_rumbleCfg ... 58 of them, all silently zero). A generated .CRT$XCY
    initialiser copies the original bytes in; dwords at an original relocation site become DIR32 relocations
    (blobs.sym(target), resolved like blob references). -> (obj path or None, stats, set of target VAs to define)."""
    read = pe_reader(os.path.join(OUT, "default.exe"))
    da = next(s for s in blobs.x.sections if s["name"] == ".data")
    raw_end = da["va"] + da["rsize"]
    relsite = {r[0]: r[2] for r in blobs.relocs}
    rev = {}   # original VA -> our src-defined symbol (a pointer to another src global must point at OUR copy)
    for s in syms:
        if objof.get(s) in src_obj_names and classify(s) in ("data", "cdata") and ident(s) in datas:
            rev.setdefault(datas[ident(s)], s)
    bounds = sorted(set(datas.values()))
    ours = sorted(set(syms.values()))
    import bisect
    known_size = known_sizes()
    code, rels, targets = bytearray(), [], set()
    stats = dict(globals=0, dwords=0, ptrs=0, names=[])
    seen = set()
    for sym, our_va in sorted(syms.items()):
        if objof.get(sym) not in src_obj_names or classify(sym) not in ("data", "cdata") or sym.startswith("??_"):
            continue
        name = ident(sym)
        va = datas.get(name) if name else None
        if va is None or va in seen or not (GAME_DATA[0] <= va < raw_end):
            continue
        seen.add(va)
        i = bisect.bisect_right(bounds, va)
        j = bisect.bisect_right(ours, our_va)
        n = min((bounds[i] - va) if i < len(bounds) else 4, (ours[j] - our_va) if j < len(ours) else 4,
                raw_end - va, 0x800)
        # a scalar's decoration gives its size: never copy the original's neighbours into our padding
        # (g_saveLoadResult `3HA` is an int; the next 48 original bytes belong to the save-flow object)
        sc = re.search(r"@@3(_?[A-Z])[AB]$", sym)
        if sc:
            n = min(n, {"H": 4, "I": 4, "J": 4, "K": 4, "M": 4, "N": 8, "_J": 8, "_K": 8}.get(sc.group(1), 0))
        # mvploop81: and by sizeof (the gap also covers unlisted file statics, zero in the image until their own
        # XCU constructor runs, e.g. g_unitX n=48 for a 16-byte CVec4)
        if known_size.get(name):
            n = min(n, known_size[name])
        n &= ~3
        mine = read(our_va, n) if n > 0 else None
        if not mine or any(mine):
            continue
        orig = blobs.x.read_va(va, n)
        if not any(orig):
            continue
        stats["globals"] += 1
        stats["names"].append(f"{name}@0x{va:X}+{n:#x}")
        for off in range(0, len(orig) - 3, 4):
            val = struct.unpack_from("<I", orig, off)[0]
            if va + off in relsite:
                tgt = relsite[va + off]
                if tgt in rev:
                    tsym = rev[tgt]
                else:
                    tsym = blobs.sym(tgt)
                    if blobs.region_of(tgt):
                        targets.add(tgt)
                rels.append((len(code) + 2, sym, None))          # dst: our global + off
                rels.append((len(code) + 6, tsym, None))         # value: the target's address
                code += b"\xC7\x05" + struct.pack("<II", off, 0)
                stats["ptrs"] += 1
            elif val:
                rels.append((len(code) + 2, sym, None))
                code += b"\xC7\x05" + struct.pack("<II", off, val)
                stats["dwords"] += 1
    if not code:
        return None, stats, targets
    code += b"\xC3"
    c = Coff()
    ti = c.section(".text", bytes(code), Coff.CODE)
    for off, s, _ in rels:
        c.reloc(ti, off, s, Coff.DIR32)
    c.symbol("_MvpSrcDataInit", ti, 0)
    xi = c.section(".CRT$XCY", b"\0\0\0\0", Coff.DATA)
    c.reloc(xi, 0, "_MvpSrcDataInit", Coff.DIR32)
    p = os.path.join(OUT, "mvp_srcdata.obj")
    c.write(p)
    return p, stats, targets


def stubs_obj(traps, zeros):
    """Trap stubs (code) and zero-filled data definitions in one generated COFF."""
    c = Coff()
    code, strs, rel_s, rel_c = bytearray(), bytearray(), [], []
    soffs = []
    for name in traps:
        soffs.append(len(strs))
        strs += name.encode() + b"\0"
    for i, name in enumerate(traps):
        off = len(code)
        code += b"\x68\0\0\0\0\xE8\0\0\0\0\xCC" + b"\xCC" * 5          # push str; call MvpTrap; int3
        rel_s.append((off + 1, i))
        rel_c.append(off + 6)
    # (q24x) without stubs the section is empty, but its alignment still counts: in the final link it stood between the last LTCG function and
    # the first library one (0x1CF537) and moved all the libraries by 9 to 16 bytes
    ti = c.section(".text", bytes(code), Coff.CODE if traps else Coff.CODE & ~0x00F00000 | Coff.align_flag(1))
    # writable (mvploop44): xemurun --count-silenced turns the first dword of a silenced trap's name into its hit
    # counter; in .rdata the guest's `inc` faulted (#PF err 3)
    # (pa1) none without traps: its one byte stood in front of the libraries' .data and moved all of it by 4
    si = c.section(".data", bytes(strs), Coff.DATA) if traps else None
    for i, name in enumerate(traps):
        c.symbol(f"__mvpstr{i}", si, soffs[i])
    for off, i in rel_s:
        c.reloc(ti, off, f"__mvpstr{i}", Coff.DIR32)
    for off in rel_c:
        c.reloc(ti, off, "_MvpTrap", Coff.REL32)
    for i, name in enumerate(traps):
        c.symbol(name, ti, 16 * i)
    bss_off, bss_syms = 0, []
    for name, size in zeros:
        bss_syms.append((name, bss_off))
        bss_off += (size + 15) & ~15
    if zeros:
        bi = c.section(".bss", None, Coff.BSS & ~0x00F00000 | Coff.align_flag(16), size=bss_off)
        for name, off in bss_syms:
            c.symbol(name, bi, off)
    p = os.path.join(OUT, "mvp_stubs.obj")
    c.write(p)
    return p


# (p6x) The entry point option. With /ENTRY on the command line and /OPT:REF, the linker drops every function the entry
# does not reach BEFORE it hands the program to c2; with the default entry of /SUBSYSTEM:XBOX (the same mainCRTStartup)
# it drops them afterwards, and their calls still count for inlining and register conventions, as in the game.
# tools/finallink.py therefore clears this list; the MVP link keeps the option it was tuned with.
ENTRY = ["/ENTRY:mainCRTStartup"]


def link(objs, aliases, force, tag, extra_args=()):
    """extra_args: more linker options (tools/finallink.py adds /ORDER); the MVP link passes none."""
    exe, mapf = os.path.join(OUT, "default.exe"), os.path.join(OUT, "default.map")
    if os.path.exists(exe):
        os.remove(exe)
    rsp = os.path.join(OUT, f"link_{tag}.rsp")
    with open(rsp, "w") as f:
        f.write("\n".join(f'"{o}"' for o in objs) + "\n" + "\n".join(LIBS) + "\n")
        for a, b in sorted(aliases.items()):
            f.write(f"/ALTERNATENAME:{a}={b}\n")
    args = ["/nologo", "/MACHINE:I386", "/SUBSYSTEM:XBOX", "/NODEFAULTLIB", *ENTRY, "/LTCG",
            "/OPT:REF", "/FIXED:NO", *extra_args, f"/MAP:{mapf}", f"/OUT:{exe}", f"@{rsp}"]
    if force:
        # diagnostic pass: /OPT:NOREF keeps the decompiled functions nothing references yet in the map, so that
        # src_va knows them (a declaration under another name, e.g. CGameObjStartup::Init -> CRaceObj::Init
        # 0x15A60, can then be aliased to them instead of becoming a trap)
        args.insert(-3, "/FORCE:UNRESOLVED")
        args[args.index("/OPT:REF")] = "/OPT:NOREF"
    r = xdk.run("link", args, capture_output=True, text=True)
    log = r.stdout + r.stderr
    open(os.path.join(OUT, f"link_{tag}.log"), "w").write(log)
    # the linker prints `"demangled" (decorated)` for C++ names and the bare name for C names
    sym = r'(?:"[^"]*" \((\S+?)\)|(\S+))'
    unresolved = {a or b for a, b in re.findall(r"LNK20(?:01|19): unresolved external symbol " + sym, log)}
    dups = {a or b for a, b in re.findall(r"LNK2005: " + sym + " already defined", log)}
    return r.returncode, log, unresolved, dups, os.path.exists(exe)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--jobs", type=int, default=os.cpu_count() or 4)
    ap.add_argument("--relink", action="store_true")
    ap.add_argument("--zero-data", action="store_true")
    ap.add_argument("--passes", type=int, default=4)
    ap.add_argument("--no-interior-redirect", dest="interior_redirect", action="store_false",
                    help="don't rewrite references to the interior_aliases.csv rows (redirect_interiors, mvploop42)")
    ap.add_argument("--blob-interior-redirect", dest="blob_interior_redirect", action="store_true",
                    help="(default) rewrite references into the blob copy of src-defined globals (mvploop74)")
    ap.set_defaults(blob_interior_redirect=True)
    ap.add_argument("--no-blob-interior-redirect", dest="blob_interior_redirect", action="store_false",
                    help="don't rewrite references into the blob copy of src-defined globals "
                         "(redirect_blob_interiors, mvploop74)")
    ap.add_argument("--out", default=None,
                    help="output directory (default build/mvp). Parallel agents each use their own, e.g. build/mvp_20, "
                         "so their links don't overwrite each other's objects/maps/xbe. xcu_snapshot.bin is read from "
                         "build/mvp when the directory has none.")
    a = ap.parse_args()
    global OUT
    if a.out:
        OUT = os.path.abspath(a.out if os.path.isabs(a.out) else os.path.join(ROOT, a.out))
    os.makedirs(OUT, exist_ok=True)
    if not os.path.exists(xcu_snapshot_path()) and not os.environ.get("B3_MVP_NO_XCU_SNAPSHOT"):
        # esc655: without it the image boots with the raw-file .data (no static-initialiser values) and faults
        raise SystemExit(f"mvplink: {xcu_snapshot_path()} not found (the original's .data at _main, made with "
                         "tools/xemurun.py --snapshot; see mvplink's docstring). Copy build/mvp/xcu_snapshot.bin "
                         "from the main checkout, or set B3_MVP_NO_XCU_SNAPSHOT=1 to link without it.")
    ltcgfull.OUT = OUT       # compile_one/_obj_path write under build/mvp/obj
    ltcgfull.EXTRA_DEFINES = ["/DB3_MVP"]     # src/ switches for this build (e.g. g_race left to the .data blob)
    # esc655: no esc598 `g_kXXXX=g_kXXXX__opaque` renames here. They are an ltcgfull comparison device; in the MVP
    # the renamed constants resolve to nothing and became zero-filled data (data_zero_report: 25 g_k*__opaque rows
    # since esc598, e.g. g_k3A1248 = pi/180 read as 0.0 by the TUs with a .nogl harness file).
    os.environ["LTCGFULL_NO_OPAQUE"] = "1"
    # Per-agent test switches (round 45): a define like B3_MVP_AI46 builds drafts still under test without
    # exposing them to the other agents' links from the same tree; the switch is removed once they work.
    # Git Bash rewrites a "/DNAME" value into a path, silently losing the define (rounds 45, 47): prefer
    # B3_MVP_DEFINES="B3_MVP_AI46 ..." (bare names), and refuse a mangled EXTRA_DEFINES token.
    extra = os.environ.get("B3_MVP_EXTRA_DEFINES", "").split()
    bad = [t for t in extra if not t.startswith(("-", "/"))]
    if bad:
        raise SystemExit(f"B3_MVP_EXTRA_DEFINES token(s) {bad} are not -D/-/ flags (Git Bash path conversion?); "
                         "use B3_MVP_DEFINES=\"NAME ...\"")
    ltcgfull.EXTRA_DEFINES += extra + ["-D" + n for n in os.environ.get("B3_MVP_DEFINES", "").split()]
    # (files starting with '_' are scratch variants other tools drop into src/, e.g. _variant_*.cpp)
    srcs = sorted(s for s in glob.glob(os.path.join(ROOT, "src", "**", "*.cpp"), recursive=True)
                  if not os.path.basename(s).startswith("_"))
    # ea1: src/eaonline/ (non-/GL EA online SDK, tools/srcsets.py) stays out: the MVP keeps the EA code blob
    import srcsets
    srcs = srcsets.whole_program(srcs)
    objs, failed = [], []
    if a.relink:
        objs = [(s, ltcgfull._obj_path(s)) for s in srcs if os.path.exists(ltcgfull._obj_path(s))]
    else:
        with concurrent.futures.ThreadPoolExecutor(a.jobs) as ex:
            for src, obj, err in ex.map(ltcgfull.compile_one, srcs):
                (failed.append((src, err.strip().splitlines()[-1])) if err else objs.append((src, obj)))
    for s, e in failed:
        print(f"  compile error, skipped: {os.path.relpath(s, ROOT)}: {e}")
    print(f"compiled: {len(objs)} objects, {len(failed)} failures")

    x = Xbe(repo_paths.orig("default.xbe"))
    hits = libhits()
    blobs = Blobs(x, hits)
    blob_objs = blobs.build()
    print(f"blobs: {len(blob_objs)} regions; {len(blobs.externals)} external targets; {blobs.stats}")
    sup = support_obj()
    fnames, dnames = load_name_maps()
    src_objs = [o for _, o in objs]

    # pass 1: diagnostic link (/FORCE:UNRESOLVED) for the unresolved list and the src symbol map
    rc, log, unres, dups, ok = link(src_objs + blob_objs + [sup], {}, True, "pass1")
    print(f"pass 1: rc={rc} unresolved={len(unres)} duplicates={len(dups)} image={'yes' if ok else 'no'}")
    if not ok:
        print("\n".join(l for l in log.splitlines() if "error" in l)[:4000])
        sys.exit("pass 1 produced no image")
    syms = harness.map_symbols(os.path.join(OUT, "default.map"))
    objof = ltcgfull.map_objects(os.path.join(OUT, "default.map"))
    import shutil     # mvploop74: keep the pass-1 (/OPT:NOREF) map; the final link overwrites default.map
    shutil.copyfile(os.path.join(OUT, "default.map"), os.path.join(OUT, "default_pass1.map"))
    src_va = {}   # decompiled function va -> decorated name in our link
    for src, _ in objs:
        for va_s, name in harness.find_targets([src]):
            cand = ltcgfull._pick(syms, objof, name, src)
            if not cand and "::" in name and "(" not in name:
                # mvploop74: a `Class::Method` annotation is no substring of the decorated name; try the decorated
                # fragment ?Method@Class@@ (CVehicle::Func_11A490, slot 4 of C_vt_003B1120, was a trap)
                parts = name.split("::")
                cand = ltcgfull._pick(syms, objof, "?" + parts[-1] + "@" + "@".join(reversed(parts[:-1])) + "@@", src)
            if len(cand) == 1:
                src_va.setdefault(int(va_s, 16), cand[0])

    xcu_obj, xcu_stats = xcu_src_init_obj(blobs, syms, objof, dnames,
                                          {os.path.basename(o) for o in src_objs})
    print(f"xcu src-global initialiser: {xcu_stats}")
    if xcu_obj:
        sup = [sup, xcu_obj]
    else:
        sup = [sup]
    init_obj, init_stats, init_targets = data_init_obj(blobs, syms, objof, dnames,
                                                       {os.path.basename(o) for o in src_objs})
    print(f"src-defined globals zero in our image but not in the original (copied in by .CRT$XCY): "
          f"{init_stats['globals']} globals, {init_stats['dwords']} dwords, {init_stats['ptrs']} pointers")
    if init_obj:
        sup.append(init_obj)
    aliases, traps, zeros, why = {}, {}, {}, {}
    bad_alias = set()
    for p in range(2, a.passes + 2):
        extra = set()
        dead = unres & set(aliases.values())     # alias targets (forced in by /INCLUDE) that don't exist
        for s in [k for k, v in aliases.items() if v in dead]:
            bad_alias.add(s)
            del aliases[s]
            unres = unres | {s}
        for s in sorted(unres - dead):
            if s in aliases:              # an alias target was itself missing: fall back
                bad_alias.add(s)
                del aliases[s]
            target, va, how = resolve(s, blobs, fnames, dnames, hits, src_va, a.zero_data, bad_alias)
            if target:
                aliases[s] = target
                why[s] = how
                if target.startswith(("_f_", "_d_")):
                    extra.add(int(target[3:], 16))
            elif how == "trap":
                traps[s] = va
            else:
                zeros[s] = va
        blob_objs = blobs.build(extra | set(init_targets) |
                                {int(t[3:], 16) for t in aliases.values() if t.startswith(("_f_", "_d_"))})
        stub = stubs_obj(sorted(traps), [(n, zero_size(n)) for n in sorted(zeros)])
        final = not unres or p == a.passes + 1
        rc, log, unres, dups, ok = link(src_objs + blob_objs + sup + [stub], aliases, False, f"pass{p}")
        print(f"pass {p}: rc={rc} unresolved={len(unres)} duplicates={len(dups)} aliases={len(aliases)} "
              f"traps={len(traps)} zero-data={len(zeros)} image={'yes' if ok else 'no'}")
        if ok and rc == 0 and not unres:
            break
        if final:
            break
    write_tables(traps, zeros, aliases, why, blobs.ext_from)
    inner, inner_rej = interior_pairs(aliases, why, syms, objof, dnames, objs)
    print(f"interior aliases (one original object stored twice; interior_aliases.csv): {len(inner)} "
          f"({len(inner_rej)} candidates rejected by sizeof: interior_aliases_rejected.csv)")
    errs = [l for l in log.splitlines() if " error " in l or "fatal error" in l]
    summary = dict(objects=len(objs), compile_failures=len(failed), aliases=len(aliases), traps=len(traps),
                   zero_data=len(zeros), link_rc=rc, unresolved=len(unres), duplicates=sorted(dups)[:50],
                   errors=errs[:50], blob_stats=blobs.stats,
                   alias_kinds={k: sum(1 for v in why.values() if v == k) for k in set(why.values())})
    if not (ok and rc == 0):
        json.dump(summary, open(os.path.join(OUT, "summary.json"), "w"), indent=1)
        print("\n".join(errs[:40]))
        sys.exit("link failed; see build/mvp/link_pass*.log")
    if a.interior_redirect:
        n_sites, n_wins, skipped = redirect_interiors(inner)
        summary["interior_redirects"] = dict(windows=n_wins, sites=n_sites, skipped=len(skipped))
        print(f"interior redirects: {n_wins} windows, {n_sites} relocation sites rewritten, {len(skipped)} skipped "
              f"(interior_redirects.csv)")
    if a.blob_interior_redirect:
        n_sites, n_wins, bnotes, n_ends = redirect_blob_interiors(inner, {os.path.basename(o) for _, o in objs},
                                                                  dnames, blobs)
        summary["blob_interior_redirects"] = dict(windows=n_wins, sites=n_sites, notes=len(bnotes), end_ptrs=n_ends)
        print(f"blob interior redirects: {n_sites} relocation sites into the blob copy of {n_wins} src-defined "
              f"globals rewritten, {n_ends} end-pointer sites left, {len(bnotes)} notes (blob_interior_redirects.csv)")
    xbe_out = os.path.join(OUT, "default.xbe")
    args = [s for s in imagebld_args(x, os.path.join(OUT, "default.exe"), xbe_out, OUT) if not s.startswith("/INSERTFILE")]
    r = xdk.run("imagebld", args, capture_output=True, text=True)
    open(os.path.join(OUT, "imagebld.log"), "w").write(r.stdout + r.stderr)
    summary["imagebld_rc"] = r.returncode
    json.dump(summary, open(os.path.join(OUT, "summary.json"), "w"), indent=1)
    print((r.stdout + r.stderr).strip()[-2000:])
    if r.returncode:
        sys.exit("imagebld failed")
    retail_keys(xbe_out, os.path.join(OUT, "default.retail.xbe"))
    cats = {}
    for n, va in traps.items():
        k = "src" if n not in blobs.ext_from else "blob"
        cats[k] = cats.get(k, 0) + 1
    summary["traps_by_referrer"] = cats
    json.dump(summary, open(os.path.join(OUT, "summary.json"), "w"), indent=1)
    print(f"stubbed: {len(traps)} trap functions ({cats}), {len(zeros)} zero-filled data; "
          f"aliased: {summary['alias_kinds']}")
    print(f"{xbe_out}: {os.path.getsize(xbe_out)} bytes; aliases {len(aliases)}, traps {len(traps)}, "
          f"zero-data {len(zeros)}")
    try:
        zero_report(zeros, x, Xbe(xbe_out), {os.path.basename(o) for o in src_objs}, dnames,
                    {n.split("@")[0] for n in init_stats["names"]})
    except Exception as e:   # noqa: BLE001 - diagnostics only
        print("  zero_report failed:", e)
    # mvploop60: src-defined globals the original reads with aligned SSE that our link misaligns (#GP risk);
    # OUT/align_audit.txt. Diagnostics only: never fails the link.
    try:
        import mvpaligncheck
        hits, rows = mvpaligncheck.audit(OUT, quiet=True)
        print(f"align audit: {len(hits)} misaligned SSE-accessed src globals, "
              f"{sum(1 for r in rows if r['cls'] == 'misaligned16')} misaligned16 without SSE evidence "
              f"({os.path.join(OUT, 'align_audit.txt')})")
        for w in mvpaligncheck.warnings(hits):
            print(w)
    except Exception as e:   # noqa: BLE001 - diagnostics only
        print("  WARNING: align audit failed:", e)
    # mvploop62: src-defined globals smaller than what the code accesses through their address (a datadefs `char`
    # placeholder read as 4 floats); OUT/size_audit.txt. Fast variant (cached sizeof, no probe). Never fails the link.
    try:
        import mvpsizecheck
        hits, rows = mvpsizecheck.audit(OUT, probe=False, quiet=True)
        print(f"size audit: {len(hits)} undersized src globals, "
              + ", ".join(f"{c} {sum(1 for r in rows if r['cls'] == c)}" for c in ("weak", "MISSING-INIT"))
              + f" ({os.path.join(OUT, 'size_audit.txt')})")
        for w in mvpsizecheck.warnings(hits):
            print(w)
    except Exception as e:   # noqa: BLE001 - diagnostics only
        print("  WARNING: size audit failed:", e)


ZERO_OK = {
    # zero-filled on purpose / proven harmless (mvploop16): add `name: reason` after checking a global
    "g_trafficLights": "only `this` of CTrafficLights::QueueCars 0x19E860, which drops it (ret 4)",
}


def zero_report(zeros, xo, xn, src_obj_names, dnames, covered=frozenset()):
    """mvploop16: print and write build/mvp/data_zero_report.txt, every global that falls back to zero-fill:
    (A) extern globals no src TU defines and with no usable address (data_zero.csv), with where they are declared
        and any address found in the comment on the declaration line or the line above;
    (B) src-DEFINED globals with a known original address in .data's raw bytes whose initial bytes in our image are
        all zero while the original's are not (a missing initialiser: the global silently starts as zero).
    Round 15 lost 17 globals (g_engineLayerCfg: null engine sounds, #PF in the first race frame) to a parser that only
    read `// 0x00XXXXXX` on one-declarator lines."""
    import datadefs
    decls = datadefs.declarations()
    lines = ["# mvplink zero-fill report (A: unresolved externs zero-filled; B: src-defined, zero but original "
             "is not)", ""]
    a_rows = []
    for s in sorted(zeros):
        idn = ident(s) or s.lstrip("_")
        where, hint = [], ""
        for d in decls.get(idn, []):
            where.append(f"{d['file']}:{d['line']}")
            try:
                src = open(os.path.join(ROOT, d["file"]), encoding="utf-8", errors="replace").read().splitlines()
                ctx = " ".join(src[max(0, d["line"] - 3):d["line"]])
                h = re.findall(r"\b0x0*([0-9A-Fa-f]{6})\b", ctx)
                if h and not hint:
                    hint = "comment mentions 0x" + ",0x".join(h)
            except OSError:
                pass
        va = zeros[s]
        tag = "OK: " + ZERO_OK[idn] if idn in ZERO_OK else ("ZERO" if va is None else "ZERO (blob data ref)")
        a_rows.append(f"A {s:45s} {('0x%08X' % va) if va is not None else '-':10s} {tag:8s} "
                      f"{' '.join(where[:2]) or '(no declaration found)'} {hint}")
    lines += a_rows + [""]
    # B: src-defined data in our image vs the original
    syms = harness.map_symbols(os.path.join(OUT, "default.map"))
    objof = ltcgfull.map_objects(os.path.join(OUT, "default.map"))
    da = next(s for s in xo.sections if s["name"] == ".data")
    raw_end = da["va"] + da["rsize"]
    ours = sorted(syms.values())
    read_pe = pe_reader(os.path.join(OUT, "default.exe"))
    import bisect
    report_sizes = known_sizes()
    try:
        from mvpsizecheck import decor_size as mvpsizecheck_decor
    except Exception:   # noqa: BLE001 - a report bound only
        mvpsizecheck_decor = None
    b_rows = []
    for sym, our_va in sorted(syms.items()):
        if objof.get(sym) not in src_obj_names or classify(sym) not in ("data", "cdata"):
            continue
        idn = ident(sym)
        va = dnames.get(idn) if idn else None
        if va is None or not (GAME_DATA[0] <= va < raw_end):
            continue
        j = bisect.bisect_right(ours, our_va)
        n = min(64, (ours[j] - our_va) if j < len(ours) else 4, raw_end - va)
        # mvploop82: bound the report by sizeof too, as data_init_obj does (the report showed g_unitX n=48 and
        # g_axisPosY n=64, and g_saveLoadResult (an int whose original value is 0) as STILL ZERO with n=52, all
        # from the gap to our next public symbol; the initialiser itself copied 16/16/nothing)
        sz = report_sizes.get(idn) or (mvpsizecheck_decor(sym) if mvpsizecheck_decor else None)
        if sz:
            n = min(n, sz)
        if n <= 0:
            continue
        # map VAs are the PE's (imagebld rebases into the XBE), so read our bytes from default.exe, not the XBE
        mine, orig = read_pe(our_va, n), xo.read_va(va, n)
        if mine and not any(mine) and any(orig):
            fix = "copied in at init (mvp_srcdata.obj)" if idn in covered else "STILL ZERO"
            b_rows.append(f"B {sym:45s} 0x{va:08X} our 0x{our_va:08X} n={n} {fix} orig={orig[:16].hex()}")
    lines += b_rows
    open(os.path.join(OUT, "data_zero_report.txt"), "w").write("\n".join(lines) + "\n")
    print(f"zero-fill report: {len(a_rows)} unresolved externs zero-filled, {len(b_rows)} src-defined globals zero "
          f"where the original is not (build/mvp/data_zero_report.txt)")
    for r in a_rows + b_rows:
        print("  " + r[:200])


def sizeof_probe(names_by_file, tag):
    """mvploop42: {name: sizeof(name)} for globals visible at the end of a file (the src TU that defines them, or
    the header/TU that declares them). Compiles `#include "<file>"` + `MvpSize<sizeof(name)> v;` (an undefined
    template) with /Zs and the link's defines, and reads N from each C2079 'uses undefined struct MvpSize<N>'.
    Names whose probe fails (the file doesn't compile alone, the name is ambiguous) are left out."""
    d = os.path.join(OUT, "sizeof")
    os.makedirs(d, exist_ok=True)
    jobs = []
    for f, names in sorted(names_by_file.items()):
        names = sorted(set(names))
        for k in range(0, len(names), 80):            # cl stops after 100 errors
            jobs.append((len(jobs), f, names[k:k + 80]))

    def one(job):
        k, f, names = job
        p = os.path.join(d, f"{tag}_{k}.cpp")
        with open(p, "w") as fh:
            fh.write(f'#include "{f}"\ntemplate<unsigned N> struct MvpSize;\n')
            fh.write("".join(f"MvpSize<sizeof({n})> __mvpsz_{i};\n" for i, n in enumerate(names)))
        r = xdk.run("cl", ["/nologo", "/c", "/Zs", "/D_XBOX", "/DNDEBUG", *ltcgfull.EXTRA_DEFINES,
                           f"/I{os.path.join(ROOT, 'include')}", p], capture_output=True, text=True)
        pat = r"'__mvpsz_(\d+)' uses undefined struct 'MvpSize<N>'\s*with\s*\[\s*N=(\d+)"
        return {names[int(i)]: int(n) for i, n in re.findall(pat, r.stdout + r.stderr)}
    out = {}
    with concurrent.futures.ThreadPoolExecutor(8) as ex:
        for got in ex.map(one, jobs):
            out.update(got)
    try:        # mvploop62: share the sizes with tools/mvpsizecheck.py (build/map/sizeof_cache.json)
        import mvpsizecheck
        mvpsizecheck.save_size_cache({f: {n: out[n] for n in ns if n in out} for f, ns in names_by_file.items()})
    except Exception as e:   # noqa: BLE001 - a cache only
        print("  sizeof cache not saved:", e)
    return out


def interior_pairs(aliases, why, syms, objof, datas, objs):
    """mvploop11/42: one original object that our link stores twice. Three shapes, all found from the original
    addresses (datadefs / symbols.csv) of the data symbols in OUR pass-1 map:
      fwd-blob  a blob-data alias (extern -> .data/.bss blob copy) whose address lies inside a src-DEFINED global
                (g_feLobbyCursor 0x55609E = g_widgetMgr+0x616E, mvploop11);
      fwd-src   a src-defined global inside another src-defined global (hud/hudmanager's g_hudBarColour 0x54FA00 =
                g_hud+0x100, mvploop35);
      reverse   a src-defined global inside a blob-data alias (g_debugDisplay5A7F9C 0x5A7F9C = g_debugColour[3]).
    Code that names the interior symbol and code that uses the container then see two objects (a write through
    one name is never seen through the other). A row is REAL when the offset is below sizeof(container) of OUR
    source (sizeof_probe); the old test (the gap to the next symbol of our map) listed 298 rows, 291 of them
    false (g_fovMin, a float, "spanned" 0x3788 bytes of unnamed data). Real rows are redirected after the link
    (redirect_interiors). interior_aliases.csv lists the real rows, interior_aliases_rejected.csv the rest with
    the reason. A src type larger than the original object makes a false REAL row (g_feGlyphOrigins was [6][8]
    for the original's [5][8] and swallowed g_feGlyphSize): check the original's layout before trusting a row."""
    import bisect
    import datadefs
    src_of_obj = {os.path.basename(o): s for s, o in objs}
    ours = sorted(set(syms.values()))
    srcdef = {}    # name -> (decorated, original va, our gap, defining src)
    for sym, addr in syms.items():
        src = src_of_obj.get(objof.get(sym))
        if src is None or classify(sym) not in ("data", "cdata"):
            continue
        name = ident(sym)
        va = datas.get(name) if name else None
        if va is None or name in srcdef:
            continue
        j = bisect.bisect_right(ours, addr)
        srcdef[name] = (sym, va, ours[j] - addr if j < len(ours) else 4, src)
    blobd = sorted((int(t[3:], 16), s) for s, t in aliases.items()
                   if why.get(s) == "blob-data" and t.startswith("_d_"))
    cands = []     # (shape, interior decorated, interior va, interior name, container decorated, container va, cname)
    by_lo = sorted((v[1], n) for n, v in srcdef.items())
    starts = [lo for lo, _ in by_lo]
    interiors = [("fwd-blob", s, va, ident(s)) for va, s in blobd] + \
                [("fwd-src", v[0], v[1], n) for n, v in srcdef.items()]
    for shape, isym, iva, iname in interiors:
        i = bisect.bisect_right(starts, iva) - 1
        while i >= 0 and by_lo[i][0] > iva - 0x100000:
            lo, cname = by_lo[i]
            # same address counts too (two names, one object); for two src names only one direction
            if (lo < iva or lo == iva and (shape == "fwd-blob" or iname > cname)) \
                    and iva < lo + max(srcdef[cname][2], 1) and cname != iname:
                cands.append((shape, isym, iva, iname, srcdef[cname][0], lo, cname))
            i -= 1
    bkeys = [va for va, _ in blobd]
    for n, (sym, va, _, _) in srcdef.items():     # reverse: the 16 nearest blob-data externs below it
        i = bisect.bisect_left(bkeys, va) - 1
        for k in range(i, max(i - 16, -1), -1):
            cva, csym = blobd[k]
            if va - cva < 0x200000:
                cands.append(("reverse", sym, va, n, csym, cva, ident(csym)))
    # sizes: src-defined names through their TU, blob externs through their declaring file
    decls = datadefs.declarations()
    byf = {}
    for c in cands:
        for name, dsym in ((c[3], c[1]), (c[6], c[4])):
            if name in srcdef:
                byf.setdefault(srcdef[name][3], set()).add(name)
            elif name and decls.get(name):
                byf.setdefault(os.path.join(ROOT, decls[name][0]["file"]), set()).add(name)
    sizes = sizeof_probe(byf, "ia")
    real, rejected = [], []
    for shape, isym, iva, iname, csym, cva, cname in sorted(set(cands), key=lambda c: (c[2], c[5])):
        off, csize, isize = iva - cva, sizes.get(cname), sizes.get(iname)
        row = dict(symbol=isym if shape == "fwd-blob" else "src:" + iname, va=iva, inside=cname, offset=off,
                   shape=shape, isym=isym, csym=csym, cva=cva, csize=csize, isize=isize)
        if csize is None:
            row["reason"] = "container size unknown (probe failed)"
            (rejected if shape == "reverse" else real).append(row)
        elif off >= csize:
            row["reason"] = f"outside: sizeof({cname}) = {csize:#x}"
            if shape != "reverse":                 # reverse candidates are a wide net; keep only the hits
                rejected.append(row)
        else:
            row["reason"] = "inside"
            real.append(row)
    cols = ["symbol", "va", "inside", "offset", "shape", "csize", "isize", "reason"]
    for fn, rows in (("interior_aliases.csv", real), ("interior_aliases_rejected.csv", rejected)):
        with open(os.path.join(OUT, fn), "w") as f:
            f.write(",".join(cols) + "\n")
            for r in rows:
                f.write(",".join(hex(r[c]) if isinstance(r[c], int) and c != "reason" else str(r[c]) for c in cols)
                        + "\n")
    return real, rejected


def redirect_interiors(rows):
    """mvploop42: make each REAL interior_pairs row one object in the linked PE. Every HIGHLOW base-relocation
    site of default.exe (code and blob data alike) whose value lies in the interior's storage is rewritten to the
    container's storage + offset; the duplicate storage stays in the image, unreferenced. Run on the final link,
    before imagebld (which rebases through the same relocations). Windows (our VAs):
      fwd-blob  [d(iva), d(iva) + min(sizeof extern | rest of container)) -> container + off
      fwd-src / reverse  [interior, interior + sizeof(interior)) -> container (src or its _d_<cva> blob copy) + off
    Rows with an unknown size are not redirected. Writes interior_redirects.csv."""
    exe = os.path.join(OUT, "default.exe")
    m = harness.map_symbols(os.path.join(OUT, "default.map"))
    wins, notes = [], []
    for r in rows:
        if r["csize"] is None:
            notes.append((r, "skipped: container size unknown"))
            continue
        rest = r["csize"] - r["offset"]
        isize = min(r["isize"] or rest, rest)
        src_sym = f"_d_{r['va']:08x}" if r["shape"] == "fwd-blob" else r["isym"]
        dst_sym = f"_d_{r['cva']:08x}" if r["shape"] == "reverse" else r["csym"]
        lo, dst = m.get(src_sym), m.get(dst_sym)
        if lo is None or dst is None:
            notes.append((r, f"skipped: {src_sym if lo is None else dst_sym} not in the image"))
            continue
        wins.append([lo, lo + isize, dst + r["offset"], r, 0])
    wins.sort(key=lambda w: w[0])
    for a, b in zip(wins, wins[1:]):
        if b[0] < a[1]:
            sys.exit(f"redirect_interiors: overlapping windows {a[3]['symbol']} / {b[3]['symbol']}")
    d = bytearray(open(exe, "rb").read())
    pe = struct.unpack_from("<I", d, 0x3C)[0]
    nsec, opt = struct.unpack_from("<H", d, pe + 6)[0], struct.unpack_from("<H", d, pe + 20)[0]
    base = struct.unpack_from("<I", d, pe + 24 + 28)[0]
    rel_rva, rel_size = struct.unpack_from("<II", d, pe + 24 + 96 + 5 * 8)
    secs = [struct.unpack_from("<IIII", d, pe + 24 + opt + 40 * k + 8) for k in range(nsec)]

    def foff(rva):
        for vsize, srva, rsize, raw in secs:
            if srva <= rva < srva + min(vsize, rsize):
                return raw + rva - srva
        return None
    import bisect
    los = [w[0] for w in wins]
    p, end, total = foff(rel_rva), foff(rel_rva) + rel_size, 0
    while p < end:
        page, bsize = struct.unpack_from("<II", d, p)
        if bsize < 8:
            break
        for k in range(8, bsize, 2):
            e = struct.unpack_from("<H", d, p + k)[0]
            if e >> 12 != 3:
                continue
            fo = foff(page + (e & 0xFFF))
            v = struct.unpack_from("<I", d, fo)[0]
            i = bisect.bisect_right(los, v) - 1
            if i >= 0 and v < wins[i][1]:
                struct.pack_into("<I", d, fo, wins[i][2] + v - wins[i][0])
                wins[i][4] += 1
                total += 1
        p += bsize
    open(exe, "wb").write(d)
    with open(os.path.join(OUT, "interior_redirects.csv"), "w") as f:
        f.write("symbol,va,inside,offset,shape,from_lo,from_hi,to,sites\n")
        for lo, hi, dst, r, n in wins:
            f.write(f"{r['symbol']},{r['va']:#x},{r['inside']},{r['offset']:#x},{r['shape']},{lo:#x},{hi:#x},"
                    f"{dst:#x},{n}\n")
        for r, why_ in notes:
            f.write(f"{r['symbol']},{r['va']:#x},{r['inside']},{r['offset']:#x},{r['shape']},,,,{why_}\n")
    del base
    return total, len(wins), notes


def redirect_blob_interiors(inner, src_obj_names, datas, blobs):
    """mvploop74: generalises redirect_interiors to every reference into the BLOB COPY of a src-defined global.
    The .rdata/.data blobs carry the original sections whole, so the original storage of a global our src defines
    (g_app 0x4A4B90) is still in the image as a stale copy. Any reference that lands there (blob code/data whose
    original relocation pointed into the global, a src extern aliased to `_d_<va>` such as round 66's 0x4A52B3 =
    g_app+0x723, a data_init_obj pointer to an interior address) reads the copy, which nothing writes. Every
    HIGHLOW base-relocation site of default.exe whose value lies in [copy(va), copy(va) + sizeof) of a src-defined
    global is rewritten to our definition + offset. Sizes: decoration, build/map/sizeof_cache.json, else
    sizeof_probe; globals with no size are skipped. Skipped too: reverse-shape interiors (redirect_interiors
    points them AT the blob container), windows nested in another (fwd-src interiors: the container's window
    covers them) and partial overlaps (logged). A value equal to a window's end (an end-of-array pointer) is not
    rewritten but counted. Run after redirect_interiors, before imagebld. Writes blob_interior_redirects.csv
    (one row per rewritten site, plus the skipped globals). -> (sites, windows, notes, end_pointer_sites)"""
    import bisect
    import mvpsizecheck
    mapf = os.path.join(OUT, "default.map")
    m = harness.map_symbols(mapf)
    objof = ltcgfull.map_objects(mapf)
    bases = {}     # blob data region name -> our address - original address
    for name, addr in m.items():
        mm = re.match(r"_d_([0-9a-f]{8})$", name)
        if not mm:
            continue
        va = int(mm.group(1), 16)
        r = blobs.region_of(va)
        if r is not None and r["sec"] != ".text":
            bases.setdefault(r["name"], set()).add(addr - va)
    notes = [f"region {k}: inconsistent displacement {sorted(v)}" for k, v in bases.items() if len(v) != 1]
    bases = {k: next(iter(v)) for k, v in bases.items() if len(v) == 1}
    skip = {r["va"] for r in inner if r["shape"] == "reverse"}
    glist, seen = [], set()
    for sym, our in sorted(m.items(), key=lambda kv: (ident(kv[0]) or "", kv[0])):
        if objof.get(sym) not in src_obj_names or classify(sym) not in ("data", "cdata") or sym.startswith("??_"):
            continue
        name = ident(sym)
        va = datas.get(name) if name else None
        if va is None or va in seen:
            continue
        seen.add(va)
        if va in skip:
            notes.append(f"{name} {va:#x}: reverse interior (redirected to the blob container), skipped")
            continue
        r = blobs.region_of(va)
        if r is None or r["sec"] == ".text" or r["name"] not in bases:
            continue
        glist.append(dict(name=name, qual=qualified(sym) or name, sym=sym, va=va, our=our, region=r,
                          src=os.path.join(ROOT, "src", objof[sym][:-4].replace("__", os.sep) + ".cpp")))
    cache, need = mvpsizecheck.load_size_cache(), {}
    for g in glist:
        g["size"] = mvpsizecheck.decor_size(g["sym"])
        if g["size"] is not None:
            continue
        e = cache.get(os.path.relpath(g["src"], ROOT).replace("\\", "/"))
        if e and os.path.exists(g["src"]) and e["mtime"] == int(os.path.getmtime(g["src"])) and g["qual"] in e["sizes"]:
            g["size"] = e["sizes"][g["qual"]]
        elif os.path.exists(g["src"]):
            need.setdefault(g["src"], set()).add(g["qual"])
    if need:
        got = sizeof_probe(need, "bi")
        for g in glist:
            if g["size"] is None:
                g["size"] = got.get(g["qual"])
    wins = []
    for g in glist:
        if not g["size"]:
            notes.append(f"{g['name']} {g['va']:#x}: size unknown, skipped")
            continue
        size = min(g["size"], g["region"]["end"] - g["va"])
        if g["va"] % 16 == 0 and size >= 16 and g["our"] % 16:
            # a movaps through the other name would fault on our misaligned copy (g_splineBasis, mvploop74)
            notes.append(f"{g['name']} {g['va']:#x}: ours {g['our']:#x} is not 16-aligned like the original; "
                         "skipped (give it __declspec(align(16)))")
            continue
        lo = g["va"] + bases[g["region"]["name"]]
        wins.append([lo, lo + size, g["our"], g, 0, 0])
    wins.sort(key=lambda w: (w[0], -w[1]))
    kept = []
    for w in wins:
        if kept and w[0] < kept[-1][1]:
            k = kept[-1]
            notes.append(f"{w[3]['name']} {w[3]['va']:#x}: " + (f"nested in {k[3]['name']}, covered by its window"
                         if w[1] <= k[1] else f"partial overlap with {k[3]['name']} {k[3]['va']:#x}, skipped"))
            continue
        kept.append(w)
    wins = kept
    exe = os.path.join(OUT, "default.exe")
    d = bytearray(open(exe, "rb").read())
    pe = struct.unpack_from("<I", d, 0x3C)[0]
    nsec, opt = struct.unpack_from("<H", d, pe + 6)[0], struct.unpack_from("<H", d, pe + 20)[0]
    rel_rva, rel_size = struct.unpack_from("<II", d, pe + 24 + 96 + 5 * 8)
    secs = [struct.unpack_from("<IIII", d, pe + 24 + opt + 40 * k + 8) for k in range(nsec)]

    def foff(rva):
        for vsize, srva, rsize, raw in secs:
            if srva <= rva < srva + min(vsize, rsize):
                return raw + rva - srva
        return None
    los, his = [w[0] for w in wins], {w[1]: w for w in wins}
    ours = sorted((a, n) for n, a in m.items())
    oaddr = [a for a, _ in ours]
    imgbase = struct.unpack_from("<I", d, pe + 24 + 28)[0]
    rows, ends = [], 0
    p, end = foff(rel_rva), foff(rel_rva) + rel_size
    while p < end:
        page, bsize = struct.unpack_from("<II", d, p)
        if bsize < 8:
            break
        for k in range(8, bsize, 2):
            e = struct.unpack_from("<H", d, p + k)[0]
            if e >> 12 != 3:
                continue
            fo = foff(page + (e & 0xFFF))
            if fo is None:
                continue
            v = struct.unpack_from("<I", d, fo)[0]
            i = bisect.bisect_right(los, v) - 1
            if i >= 0 and v < wins[i][1]:
                w = wins[i]
                struct.pack_into("<I", d, fo, w[2] + v - w[0])
                w[4] += 1
                site = imgbase + page + (e & 0xFFF)
                j = bisect.bisect_right(oaddr, site) - 1
                rows.append((site, f"{ours[j][1]}+{site - ours[j][0]:#x}" if j >= 0 else "", v, w[2] + v - w[0],
                             w[3]["name"], v - w[0]))
            elif v in his:
                his[v][5] += 1
                ends += 1
        p += bsize
    open(exe, "wb").write(d)
    with open(os.path.join(OUT, "blob_interior_redirects.csv"), "w") as f:
        f.write("site,site_symbol,old,new,global,offset\n")
        for site, ss, old, new, gname, off in rows:
            f.write(f"{site:#x},{ss},{old:#x},{new:#x},{gname},{off:#x}\n")
        f.write("\n# windows with sites: global,orig_va,size,from_lo,to,sites,end_pointer_sites\n")
        for lo, hi, dst, g, n, ne in wins:
            if n or ne:
                f.write(f"# {g['name']},{g['va']:#x},{hi - lo:#x},{lo:#x},{dst:#x},{n},{ne}\n")
        for s in notes:
            f.write(f"# note: {s}\n")
    return len(rows), len(wins), notes, ends


def retail_keys(src, dst):
    """imagebld writes a debug-keyed XBE (entry ^ 0x94859D4B, kernel thunk ^ 0xEFB1F152). The original is retail-keyed
    (0xA8FC57AB / 0x5B6D40B6); write a copy re-keyed for retail (the RSA signature is invalid either way)."""
    d = bytearray(open(src, "rb").read())
    for off, dbg, ret in ((0x128, 0x94859D4B, 0xA8FC57AB), (0x158, 0xEFB1F152, 0x5B6D40B6)):
        struct.pack_into("<I", d, off, struct.unpack_from("<I", d, off)[0] ^ dbg ^ ret)
    open(dst, "wb").write(d)


def resolve(s, blobs, fnames, dnames, hits, src_va, zero_data, bad):
    """-> (alias target or None, va or None, how)."""
    m = re.match(r"_([fd])_([0-9a-f]{8})$", s)
    if m:                                         # a blob reference to code/data outside the blobs
        va = int(m.group(2), 16)
        if s not in bad:
            if va in hits:
                return hits[va], va, "libhits"
            if va in src_va:
                return src_va[va], va, "src"
        return None, va, "trap" if m.group(1) == "f" else "zero"
    kind = classify(s)
    q = qualified(s) or ""
    if kind == "func" or (kind == "cdata" and q in fnames):
        va = fnames.get(q)
        if va is None:                            # placeholder names carry their address: Func_63050, FUN_00063050
            mf = re.search(r"(?:^|::)(?:Func|FUN|Fn)_([0-9A-Fa-f]{5,8})$", q)
            if mf:
                va = int(mf.group(1), 16)
        if va is not None and s not in bad:
            if blobs.region_of(va):
                return blobs.sym(va) if blobs.sym(va).startswith("_f_") else f"_f_{va:08x}", va, "blob-func"
            if va in hits:
                if decorated_conv(s) != decorated_conv(hits[va]):
                    return None, va, "trap"          # e.g. a cdecl declaration of a fastcall D3D routine
                return hits[va], va, "libhits"
            if va in src_va and src_va[va] != s:
                # esc655: only between compatible conventions. `float Vec4LengthPlain(const CVec4 &)` (cdecl, a
                # stand-in name for the game's out-of-line CVec4::Length 0x13C10) was aliased to our
                # ?Length@CVec4@@QBEMXZ (thiscall: this in ECX): the callee read a stale ECX and FxTrailSparks
                # faulted on a misaligned movaps. A no-argument body (`...XXZ`, e.g. NullFunction) is safe either way.
                if (decorated_conv(s) != decorated_conv(src_va[va])
                        and not (s.endswith("XXZ") and src_va[va].endswith("XXZ"))):
                    return None, va, "trap"
                return src_va[va], va, "src-other-name"
        return None, va, "trap"
    # data
    idn = q.split("::")[-1] if q else None
    va = dnames.get(q) or dnames.get(idn)
    if va is None:
        mv = re.search(r"C_vt_([0-9A-F]{6,8})", s)
        if mv and s.startswith("??_7"):
            va = int(mv.group(1), 16)
    if va is None and s.startswith("??_7"):              # classes renamed from C_vt_<va> (esc233)
        va = renamed_vtable_va(s)
    if va is None:
        mv = re.match(r"_vtbl_([0-9A-Fa-f]{6,8})$", s)     # extern "C" vtbl_3A9044[] (src/game/gameobj.cpp)
        if mv:
            va = int(mv.group(1), 16)
    if va is None and idn:                       # placeholder names carry their address: g_3FA65C, g_vsDecl387558
        mv = re.match(r"g_[A-Za-z]*?([0-9A-F]{6})$", idn)
        if mv and GAME_DATA[0] <= int(mv.group(1), 16) < GAME_DATA[1]:
            va = int(mv.group(1), 16)
    libd = next((n for v, sz, n in LIB_DATA if v == va), None)
    if libd and s not in bad:
        return libd, va, "lib-data"
    if va is not None and not zero_data and s not in bad and blobs.region_of(va):
        return f"_d_{va:08x}", va, "blob-data"
    if kind == "cdata" and va is None:
        return None, None, "trap" if not s.startswith(("_g_", "_s_")) and re.match(r"_[A-Z]", s) else "zero"
    return None, va, "zero"


def zero_size(name):
    """Zero-fill size. symbols.csv has no sizes and declarations are often incomplete arrays, so every zero-filled
    symbol gets a conservative 16 KB (55 symbols ~ 0.9 MB of .bss; g_rwXbStageState alone is 34*4*4 bytes)."""
    return 0x4000


def write_tables(traps, zeros, aliases, why, ext_from):
    with open(os.path.join(OUT, "traps.csv"), "w", newline="") as f:
        w = csv.writer(f)
        w.writerow(["id", "symbol", "va", "referenced_from"])
        for i, n in enumerate(sorted(traps)):
            w.writerow([i, n, f"0x{traps[n]:08X}" if traps[n] is not None else "",
                        "+".join(sorted(ext_from.get(n, {"src"})))])
    with open(os.path.join(OUT, "data_zero.csv"), "w", newline="") as f:
        w = csv.writer(f)
        w.writerow(["symbol", "va", "size"])
        for n in sorted(zeros):
            w.writerow([n, f"0x{zeros[n]:08X}" if zeros[n] is not None else "", zero_size(n)])
    with open(os.path.join(OUT, "aliases.csv"), "w", newline="") as f:
        w = csv.writer(f)
        w.writerow(["symbol", "target", "how"])
        for n in sorted(aliases):
            w.writerow([n, aliases[n], why.get(n, "")])


if __name__ == "__main__":
    main()
