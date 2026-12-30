#!/usr/bin/env python3
"""(esc682) Generate the initialisers of const tables from the XBE's .rdata, never by hand transcription.

The game folds elements of some const tables to immediates (`g_carIds[0]` in GetCarId 0x158AA0), so the table
must be a const array WITH its initialiser in the owning TU; a table defined nowhere stays unresolved in the
whole-program link (0x158AA0, 0x74640 differed there only by that; esc681 rule 6).

Each TABLES row writes one `.inc` file of initialiser lines, included by the owning TU:

    extern const CgsID g_carIds[NUM_CARS] = {
    #include "carids.inc"
    };

(q3x) RECORDS are the struct tables (one format letter per field, `fields()`), taken from the image after the game's start-up code
ran (xcuvals.game(), needs `unicorn`); PATHS the arrays of map paths that two of them point at (src/core/uipaths.inc).

  python tools/gentables.py            # (re)write every .inc
  python tools/gentables.py --check    # exit 1 if a tracked .inc differs from the XBE
"""
import argparse
import os
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import xbedata  # noqa: E402
from xbe import Xbe  # noqa: E402

import repo_paths  # noqa: E402

XBE = repo_paths.orig("default.xbe")

# (symbol, va, element count, element kind, output file relative to the repo)
TABLES = [
    ("g_carIds", 0x39FC90, 67, "u64", "src/camera/carids.inc"),
    ("g_crashEventIds", 0x39D870, 100, "u64", "src/assets/vehicleids.inc"),
    ("g_beginnerEvents", 0x39E828, 3, "u64", "src/assets/bonusevents.inc"),   # g2: 0x1585A0 folds [0]
    # g7: int tables that were `extern` only (read through an unresolved zero stand-in in ltcgfull:
    # 0xBFCB0 / 0x71000 `[eax*4 + 0x10000000]`)
    ("g_vehicleCategory", 0x39FEA8, 67, "i32", "src/camera/vehiclecategory.inc"),
    ("g_carEarnedTextIds", 0x3A03F8, 67, "i32", "src/camera/carearnedtextids.inc"),
    ("g_carEarnedTitleIds", 0x3A0508, 67, "i32", "src/camera/carearnedtitleids.inc"),
    # h8p: the same for IsCarEarned 0x1CBC0 (matched in its harness, 4 rows off in the whole-program link)
    ("g_carUnlockKind", 0x3A01D8, 67, "i32", "src/camera/carclass.inc"),
    ("g_carUnlockArg", 0x3A02E8, 67, "i32", "src/camera/carrank.inc"),
    ("g_carUnlockEvents", 0x3A0620, 26, "u64", "src/camera/carunlockevents.inc"),
    ("g_trafficIds", 0x3A06F0, 40, "u64", "src/camera/trafficids.inc"),
    # h8d: the car names' text ids (four users, defined nowhere)
    ("g_carTextIds", 0x39FFB8, 67, "i32", "src/camera/cartextids.inc"),
    # p4x: the EA online SDK's tables (src/eaonline, native code)
    ("s_aEaCharMap", 0x370558, 256, "u8", "src/eaonline/eacharmap.inc"),    # the two users have equal copies
    ("s_auArc4Crc", 0x370658, 256, "u32", "src/eaonline/arc4crc.inc"),
    ("s_aSslModOtg", 0x370C70, 128, "u8", "src/eaonline/sslmodotg.inc"),
    ("s_aSslModOtg3", 0x370CF0, 128, "u8", "src/eaonline/sslmodotg3.inc"),
    ("s_aSslModRsa", 0x370D70, 125, "u8", "src/eaonline/sslmodrsa.inc"),
]
# q7x: the career, course and track tables, each in the file of its row (docs/research/header-constants.md batch 3). `/N` = N values a line
# without their index (parallel tables that are read by the same index as a table of ids).
TABLES += [
    ("g_crashEventRegion", 0x39DB90, 100, "i32/20", "src/assets/crasheventregion.inc"),
    ("g_events", 0x39DF38, 73, "u64", "src/assets/events.inc"),
    ("g_eventKinds", 0x39E180, 73, "i32/20", "src/assets/eventkinds.inc"),
    ("g_eventSelectable", 0x39E2A8, 73, "i8/20", "src/assets/eventselectable.inc"),
    ("g_eventRank", 0x39E2F8, 73, "i8/20", "src/assets/eventrank.inc"),
    ("g_trackVariants", 0x39EBC0, 36, "u64", "src/camera/trackvariants.inc"),
    ("g_trackVariantNameIds", 0x39ECE0, 36, "i32/12", "src/camera/trackvariantnameids.inc"),
    ("g_trackNameIds", 0x39EE00, 36, "i32/12", "src/camera/tracknameids.inc"),
    ("g_hudCarText", 0x3A00C8, 67, "i32/12", "src/camera/cartagids.inc"),
]
KINDS = {"u64": ("<Q", 8, "0x%016Xui64"), "u32": ("<I", 4, "0x%08X"), "i32": ("<i", 4, "%d"), "u8": ("<B", 1, "0x%02X"), "i8": ("<b", 1, "%d")}


# (q3x) Tables of structs that start-up code fills (or completes), so the values come from the image AFTER the game's initialisers ran
# (tools/xcuvals.py). Fields: i int, f float, h short, B unsigned char, ? bool, x hex dword, s text, p a path array of PATHS;
# 3{x} = three in braces, a number in front repeats.
RECORDS = [
    # q22x: u = float * krUnitScale (core/consts/unitscale.h), which the compiler does not fold: the start-up function 0x25EE20 fills
    # everything behind the first one
    ("g_particleDefs", 0x4182A0, 24, "s?2i2f3{4{B}}?13f2?3i3f2u", "src/render/streakdefs.inc"),
    # q25x: likewise 0x261360, from the first record's +0x50 on
    ("g_trailSparkDefs", 0x418EA0, 6, "4{4{f}}4{f}u3f2is4f", "src/render/traildefs.inc"),
    # q7x: P = pointer and count of a path, `UI_PATH(array)` (include/assets/uipaths.h)
    ("g_crashEventPaths", 0x419B90, 100, "2h2iP", "src/assets/vehiclepaths.inc"),
    ("g_locationPaths", 0x41A360, 28, "P", "src/assets/eventpaths.inc"),
    # q7x: structs of the career and track tables (constant data; the image after start-up holds the same values)
    ("g_eventTexts", 0x39E348, 73, "3i", "src/assets/eventtexts.inc"),
    ("g_satNavPaths", 0x419A20, 46, "P", "src/assets/uipathlist.inc"),
    ("g_trackInfo", 0x39EF00, 36, "10i", "src/camera/trackinfo.inc"),
    ("g_trackPointTable", 0x39F5C0, 36, "2f", "src/camera/trackpoints.inc"),
    ("g_creditLines", 0x3EB150, 706, "2h", "src/frontend/widgets/menutextids.inc"),     # q31x
]
# The curves the two last tables point at: arrays of SUiItem (ten floats) that lie one behind the other. (first address, end, count, .inc)
PATHS = ((0x3ECA68, 0x3ED0F8), (0x3ED118, 0x3F70F0))
PATHS_INC = ("src/core/uipaths_first.inc", "src/core/uipaths.inc")      # q31x: one .inc per range; the pointers to the cups' events lie between
PATHS_DECL = "src/core/uipathdecls.inc"
SIZE = {"i": 4, "f": 4, "u": 4,"h": 2, "B": 1, "?": 1, "x": 4, "s": 4, "p": 4}
# (q31x) The vertex shader programs and pixel shader definitions of render/graphicsmgr.cpp, one behind the other. A program starts with
# 0x00NN2078, NN instructions of four dwords follow; everything else is a D3DPIXELSHADERDEF (60 dwords).
SHADERS = (0x3E7D58, 0x3EAD54)
SHADERS_INC = "src/render/shaderdata.inc"
# Their names, in the same order (g_vs<name>Code / g_ps<name>Def); `-` = use not known, named by its address.
SHADER_NAMES = ("vsCar vsCarSkinned psCarGlass psCarGlassReflection psCarOpaque psCarBlended psCarPassMask02 psCarPassMaskFC "
                "vsTrack vsTrackTint vsTrackTintFlag40 vsTrackCameraTint psTrack psTrackKind6 psTrackKind1 psTrackKind7 "
                "psTrackKind10 psTrackCameraTint vsTrackKind9 vsTrackKind8 psTrackKind8 psTrackKind8Flag18 psTrackKind8Flag80 vsUnused "
                "vsBlobShadow psBlobShadow psUnused vsSkyDome vsSkyDomeMode4 psSkyDome vsFlareB psFlareB vsFlareA psFlareA psComposite "
                "vsBloomBright vsBloomBlur vsComposite psBloomBright psBloomBlurV psBloomBlurH vsBlur psBlur vsWater psWater "
                "vsTrackAdditive psTrackAdditive vsShapeParticle psScreenBlur psScreenBlur2 psTrail vsTrail psTrackScreenSpace "
                "vsTrackScreenSpace").split()


def render_shaders(img):
    """The .inc with the definitions of all shaders, in the game's order."""
    out = ["// The vertex shader programs and pixel shader definitions CGraphicsManager::Construct creates its shaders from (.data: not const).",
           "// Generated by tools/gentables.py from the XBE; do not edit."]
    at, end = SHADERS
    names = iter(SHADER_NAMES)
    while at < end:
        head = struct.unpack_from("<I", img, at)[0]
        vertex = head & 0xFF00FFFF == 0x2078
        n = 1 + 4 * (head >> 16) if vertex else 60
        v = struct.unpack_from("<%dI" % n, img, at)
        name = next(names)
        assert name == "-" or name[:2] == ("vs" if vertex else "ps"), name
        name = "%s%06X" % ("vs" if vertex else "ps", at) if name == "-" else name + ("Code" if vertex else "Def")
        lead = "DWORD g_%s[%d] = {" % (name, n) if vertex else "D3DPIXELSHADERDEF g_%s = {" % name
        out.append("%-56s // 0x%08X" % (lead, at))
        out += ["    " + " ".join("0x%08X," % q for q in v[i:i + 9]) for i in range(0, n, 9)] + ["};"]
        at += 4 * n
        if at < end and at % 8:                            # objects of 64 bytes and more are aligned to 8
            small = struct.unpack_from("<I", img, at)[0]
            at += 0 if small & 0xFF00FFFF == 0x2078 and small >> 16 < 4 else 4
    assert at == end, hex(at)
    return "\n".join(out) + "\n"


def fields(fmt):
    """`3{x}2i` -> [(3, [(1, 'x')]), (2, 'i')]: a brace makes an array of its content."""
    def items(i):
        out = []
        while i < len(fmt) and fmt[i] != "}":
            j = i
            while fmt[j].isdigit():
                j += 1
            n = int(fmt[i:j] or 1)
            if fmt[j] == "{":
                sub, j = items(j + 1)
                out.append((n, sub))
            else:
                out.append((n, fmt[j]))
            i = j + 1
        return out, i
    return items(0)[0]


def ftext(v):
    """The shortest decimal that gives the float again."""
    for p in range(1, 10):
        s = "%.*g" % (p, v)
        if struct.pack("<f", float(s)) == struct.pack("<f", v):
            break
    if "e" in s and 1e-4 < abs(v) < 1e7:
        s = "%.1f" % v if v == int(v) else s
    return s + ("" if "." in s or "e" in s else ".0") + "f"


def path_name(a):
    return "g_uiItems%06X" % a


def record(img, at, fl):
    """(text of one struct at address `at`, address behind its last field). Fields are aligned to their size."""
    parts = []
    for n, k in fl:
        if isinstance(k, list):
            sub = []
            for _ in range(n):
                t, at = record(img, at, k)
                sub.append(t[2:-2] if len(k) == 1 and (k[0][0] == 1 or isinstance(k[0][1], list)) else t)    # no brace of its own
            parts.append("{ " + ", ".join(sub) + " }")
            continue
        if k == "P":                                       # q7x: a path array and its length (include/assets/uipaths.h)
            parts += ["UI_PATH(%s)" % path_name(struct.unpack_from("<I", img, at + 8 * i)[0]) for i in range(n)]
            at += 8 * n
            continue
        z = SIZE[k]
        for _ in range(n):
            at = (at + z - 1) // z * z
            b = img[at:at + z]
            at += z
            if k == "f":
                parts.append(ftext(struct.unpack("<f", b)[0]))
            elif k == "u":
                parts.append(ftext(struct.unpack("<f", b)[0]) + " * krUnitScale")
            elif k == "x":
                parts.append("0x%08X" % struct.unpack("<I", b)[0])
            elif k in "B?":
                assert k == "B" or b[0] < 2, hex(at - 1)
                parts.append(str(b[0]) if k == "B" else "true" if b[0] else "false")
            elif k in "ih":
                parts.append(str(struct.unpack("<" + k, b)[0]))
            else:
                p = struct.unpack("<I", b)[0]
                parts.append("0" if not p else path_name(p) if k == "p" else '"%s"' % img[p:img.index(b"\0", p)].decode("latin1"))
    return "{ " + ", ".join(parts) + " }", at


def render_records(sym, va, count, fmt, img):
    """(.inc text, address behind the table) of a struct table; img = the image, indexed by address."""
    out = [f"// {sym} 0x{va:08X}: {count} records. Generated by tools/gentables.py from the XBE (values after start-up); do not edit."]
    fl, at = fields(fmt), va
    for i in range(count):
        t, at = record(img, at, fl)
        at = (at + 3) // 4 * 4
        out.append(f"    {t},    // [{i}]")
    return "\n".join(out) + "\n", at


def render_paths(img):
    """The .inc with the definitions of the path arrays; their lengths stand in the two tables that point at them."""
    arrays = {}
    for base, n, size, off in ((0x419B90, 100, 20, 12), (0x41A360, 28, 8, 0)):
        for i in range(n):
            p, k = struct.unpack_from("<Ii", img, base + size * i + off)
            assert arrays.setdefault(p, k) == k, hex(p)
    head = ["// UI paths of g_crashEventPaths (one per vehicle) and g_locationPaths (one per event): Bezier segments (four points, then the part of",
            "// the path's time). Generated by tools/gentables.py from the XBE; do not edit."]
    outs = [head[:] for _ in PATHS]
    at = dict(PATHS)
    end = PATHS[0][0]
    for p in sorted(arrays):
        assert p == end or p in at, hex(p)                 # no gap: nothing in between is left out
        end = p + 40 * arrays[p]
        out = outs[p >= PATHS[1][0]]
        rows = [record(img, p + 40 * i, fields("10f"))[0] for i in range(arrays[p])]
        out.append(f"SUiItem {path_name(p)}[{arrays[p]}] = {{    // 0x{p:08X}")
        out += ["    " + r + "," for r in rows] + ["};"]
    assert end == PATHS[1][1]
    # q7x: declarations of all of them, for the two files whose tables point at them
    decl = ["// The path arrays of src/core/uipaths_first.inc and uipaths.inc. Generated by tools/gentables.py; do not edit."]
    decl += [f"extern SUiItem {path_name(p)}[{arrays[p]}];" for p in sorted(arrays)]
    return ["\n".join(o) + "\n" for o in outs], "\n".join(decl) + "\n"


def render(sym, va, count, kind, data):
    """The .inc text of one table (pure; tested)."""
    kind, _, line = kind.partition("/")
    fmt, size, cfmt = KINDS[kind]
    if line:                                               # q7x: `i32/12` = twelve values a line
        n = int(line)
        return "\n".join([f"// {sym} 0x{va:08X}: {count} x {kind}. Generated by tools/gentables.py from the XBE; do not edit."]
                         + ["    " + " ".join(cfmt % struct.unpack_from(fmt, data, i * size)[0] + "," for i in range(k, min(k + n, count)))
                            for k in range(0, count, n)]) + "\n"
    out = [f"// {sym} 0x{va:08X}: {count} x {kind}. Generated by tools/gentables.py from the XBE; do not edit."]
    if kind == "u8":                                       # 16 bytes per line
        for i in range(0, count, 16):
            out.append("    " + ", ".join(cfmt % v for v in data[i:min(i + 16, count)]) + ",")
        return "\n".join(out) + "\n"
    for i in range(count):
        (v,) = struct.unpack_from(fmt, data, i * size)
        out.append(f"    {cfmt % v},    // [{i}]")
    return "\n".join(out) + "\n"


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--check", action="store_true")
    a = ap.parse_args()
    x = Xbe(XBE)
    bad = 0
    import xcuvals                                         # the emulator (needs `unicorn`), ~5 s
    img = xcuvals.game()[0]
    jobs = [(rel, "%s: %d x %s from 0x%08X" % (sym, count, kind, va),
             render(sym, va, count, kind, xbedata.read(x, va, count * KINDS[kind.split("/")[0]][1])[0])) for sym, va, count, kind, rel in TABLES]
    jobs += [(rel, "%s: %d records from 0x%08X" % (sym, count, va), render_records(sym, va, count, fmt, img)[0])
             for sym, va, count, fmt, rel in RECORDS]
    paths, decl = render_paths(img)
    jobs += [(rel, "UI paths", text) for rel, text in zip(PATHS_INC, paths)] + [(PATHS_DECL, "UI path declarations", decl), (SHADERS_INC, "shaders", render_shaders(img))]
    for rel, what, text in jobs:
        path = os.path.join(ROOT, rel)
        old = open(path, encoding="utf-8").read() if os.path.exists(path) else None
        if a.check:
            ok = old == text
            bad += not ok
            print(f"{'ok  ' if ok else 'DIFF'} {rel}")
            continue
        if old != text:
            with open(path, "w", encoding="utf-8", newline="\n") as f:
                f.write(text)
        print(f"{rel}: {what}{'' if old != text else ' (unchanged)'}")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
