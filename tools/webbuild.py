"""deburn3 web build: the whole game for wasm32 with Emscripten (docs/research/pc-port-web.md).

usage: python tools/webbuild.py [--jobs 10] [--link] [--force] [--O 2] [filter-substr ..]
       --link: link build/web/deburn3.js + deburn3.wasm (generating the Xbox-address data symbols, the code-pointer
       table and the data traps for the wasm objects first)
       --force: recompile everything (default: a TU is rebuilt when its source, a header it read (clang -MD) or
       the flags changed)

Inputs it shares with the native build (tools/portbuild.py), imported rather than copied:
- the source lists: every src/ TU (portbuild.tus) and port/ source (portbuild.port_sources) minus WEB_EXCLUDE;
- the build-copy transforms: `extern inline`, the no-asm configuration (tools/portnoasm.py) and the addressed
  globals (portbuild.transformed), into build/web/xsrc/;
- the generated data of the native `portbuild.py --data` build in build/port/data/ (data definitions, relocation sites;
  run that first; the .CRT$XCU initialisers are evaluated at start-up by port/platform/xcueval.cpp since xcu1): their C++ sources are compiled again for wasm. The two MSVC-only
  files (portdata_abs.asm, portcode.asm) are regenerated for wasm by tools/webdata.py.
Override order for a src/ TU: port/web/src/<path>, then port/src/<path>, then src/<path>. Web-only port code is in
port/web/ (platform layer on POSIX / Emscripten, shim headers in port/web/include/ first on the include path).

Toolchain: Emscripten in $B3_EMSDK (default D:/Tools/emsdk); clang is run directly with `emcc --cflags`.
"""
import concurrent.futures
import glob
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import portbuild  # noqa: E402
import portnoasm  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
WEB = os.path.join(ROOT, "build", "web")
# (wb4) $B3_WEB_OUT: another output folder (a debug / instrumented build beside the normal one; it still reads
# build/port/data); $B3_WEB_SRC_CFLAGS: extra clang flags for the src/ TUs only (e.g. -finstrument-functions)
if os.environ.get("B3_WEB_OUT"):
    WEB = os.path.abspath(os.environ["B3_WEB_OUT"])
OBJ = os.path.join(WEB, "obj")
XSRC = os.path.join(WEB, "xsrc")
GEN = os.path.join(WEB, "gen")
# (wb6) the folder the --browser link writes the page to (deburn3.js / .wasm, index.html, serve.py): --site DIR or
# $B3_WEB_SITE, default <WEB>/site. A user's running server on build/web/site is never touched by a link elsewhere.
SITE = os.path.abspath(os.environ["B3_WEB_SITE"]) if os.environ.get("B3_WEB_SITE") else os.path.join(WEB, "site")
EMSDK = os.environ.get("B3_EMSDK", "D:/Tools/emsdk")

# port/ sources the web build leaves out (relative to port/), with the reason; web replacements live in port/web/
WEB_EXCLUDE = {
    "gfx/vulkan/vk_backend.cpp": "Vulkan; the web build has the headless backend (port/web/gfx/nogpu.cpp)",
    "gfx/shadercache.cpp": "DXC (HLSL -> SPIR-V) for the Vulkan backend; not used headless",
    "online/nat.cpp": "libjuice (juice.dll); no UDP in browsers (port/web/online/webonline.cpp)",
    "platform/crash.cpp": "SEH / Win32 crash report (port/web/platform/crash.cpp)",
    "xbeleaves/leafcheck.cpp": "x86 diagnostics that run the XBE's own bytes (port/web/platform/leafcheck.cpp)",
    "platform/sseemu.cpp": "x86 fault handler for misaligned legacy SSE (no such faults on wasm)",
    "platform/contiguous.cpp": "two views of one section (port/web/platform/contiguous.cpp: one region, identity)",
}
# (port/audio/wma.cpp and port/platform/xmv.cpp are built: their FFmpeg DLL "fails to load" through
# port/web/include/delayimp.h, so music is silent and movies black, as natively without b3wma.dll / b3xmv.dll)

# Exact-text substitutions in the web build's copies of src/ and include/ files (applied after the no-asm transform;
# line count kept). Only where clang rejects an MSVC extension the game relies on, or the WebAssembly ABI lays a class
# out differently (tools/weblayout.py). src/ and include/ themselves are never edited.
WEB_SUBST = {
    # MSVC's __m128 is a union with m128_f32[]; on WebAssembly __m128 is a vector type, indexed directly
    "src/cg1/movie/movie_005.cpp": [("    return v.m128_f32[i];", "    return v[i];")],
    # the address of a member of a returned temporary (MSVC accepts it; the temporary's storage lives to the end of
    # the statement there): a named local with the same lifetime as the pointer's use
    "src/physics/physics_002.cpp": [
        ("            const CVec4 *pp = &PartMatrix(3).row[3];",
         "            CMatrix pm_ = PartMatrix(3); const CVec4 *pp = &pm_.row[3];"),
        ("            const CVec4 *pp = &PartMatrix(2).row[3];",
         "            CMatrix pm_ = PartMatrix(2); const CVec4 *pp = &pm_.row[3];"),
        # (wb4) PF_ROWS keeps a pointer to the rows of Func_129640's returned temporary past the end of its
        # full-expression and copies from it afterwards (src bug: -Wdangling, tools/webscan.py --warn). MSVC leaves
        # the temporary's stack slot alone; clang reused it, so the debris parts' hinge rotations came out as the
        # identity (race state from 11.5 s). The source is copied out inside its own full-expression, before the
        # destination is formed (as before)
        ("g_k3A7950);\n#define PF_ROWS(dst, src) { const CVec4 *s_ = (const CVec4 *)(src); CVec4 *d_ = (CVec4 *)(dst);",
         "g_k3A7950);\n#define PF_ROWS(dst, src) { CVec4 t_[4]; memcpy(t_, (const void *)(src), 64); const CVec4 *s_ = t_; "
         "CVec4 *d_ = (CVec4 *)(dst);"),
        ("#define PF_VROWS(dst, src) { const CVec4 *s_ = (const CVec4 *)(src); CVec4 *d_ = (CVec4 *)(dst);",
         "#define PF_VROWS(dst, src) { CVec4 t_[4]; memcpy(t_, (const void *)(src), 64); const CVec4 *s_ = t_; "
         "CVec4 *d_ = (CVec4 *)(dst);"),
        ("#ifndef PF_ROWS\n#define PF_ROWS(dst, src) { const CVec4 *s_ = (const CVec4 *)(src); CVec4 *d_ = (CVec4 *)(dst);",
         "#ifndef PF_ROWS\n#define PF_ROWS(dst, src) { CVec4 t_[4]; memcpy(t_, (const void *)(src), 64); const CVec4 *s_ = t_; "
         "CVec4 *d_ = (CVec4 *)(dst);")],
    # the contiguous-memory aliases (port/web/include/port/contiguous.h): a physical address is the linear address
    "src/render/graphicsmgr.cpp": [("    tile.pMemory = (void *)(surface->Data | 0x80000000);",
                                    "    tile.pMemory = (void *)(surface->Data);")],
    "src/render/water.cpp": [("        locked.pBits = (void *)((DWORD)locked.pBits | 0xF0000000);",
                              "        locked.pBits = (void *)((DWORD)locked.pBits);")],
    # the stack arguments read as one block through a parameter's address (x86 passes them consecutively on the
    # stack; WebAssembly parameters are locals): tools/webparamaddr.py lists the candidates
    "src/frontend/widgets/C_vt_003AB5A8.cpp": [
        ("    const CFeIdPair *page = (const CFeIdPair *)&type;",
         "    CFeIdPair page_ = {type, index}; const CFeIdPair *page = &page_;")],
    "src/frontend/screens/C_vt_003ABEE4.cpp": [
        ("    const int *args = reinterpret_cast<const int *>(&out + 1);",
         "    int args_[16]; { va_list ap_; va_start(ap_, out); for (int k_ = 0; k_ < 16; k_++) args_[k_] = "
         "va_arg(ap_, int); va_end(ap_); } const int *args = args_;")],
    # (wb4) a negative float converted to unsigned char (undefined in C): x86 truncates to 32 bits and keeps the low
    # byte (pedal 1.0 * -31 -> 225, `analog -= 225` adds 31); clang for WebAssembly gave 0, so every snapshot-packed
    # throttle read back 0 (the race diverged at step 272). The int conversion first is what VS 2022 x86 does.
    "src/vehicle/vehicle_013.cpp": [
        ("    out->analog -= (unsigned char)(pedal * -31.0f);\n    out->buttons = extra << 5;\n"
         "    out->buttons += buttons & 0x1F;\n}",
         "    out->analog -= (unsigned char)(int)(pedal * -31.0f);\n    out->buttons = extra << 5;\n"
         "    out->buttons += buttons & 0x1F;\n}"),
        ("    out->analog -= (unsigned char)(pedal * -31.0f);\n    out->buttons = extra << 5;\n"
         "    out->buttons += buttons & 0x1F;\n    out->value",
         "    out->analog -= (unsigned char)(int)(pedal * -31.0f);\n    out->buttons = extra << 5;\n"
         "    out->buttons += buttons & 0x1F;\n    out->value")],
    # (wb4) FeTextRectsA copies the previous strip end, slot n - 1, also when no glyph was laid out yet (n == 0: the text
    # starts with an invisible glyph, burning_lap's caption): x86 reads the 8 bytes before g_2dCorners / g_2dUVs (the
    # neighbouring globals, at the same Xbox addresses here). The unsigned n - 1 made a 0xFFFFFFF8 address operand,
    # which WebAssembly traps on (out of bounds) instead of wrapping; the address computed as an integer (wrapping,
    # nothing folded into the load's offset) reads base - 8 as x86 does
    "src/cg1/render2d/render2d_005.cpp": [
        ("        g_2dCorners[n] = g_2dCorners[n - 1];\n        g_2dUVs[n] = g_2dUVs[n - 1];",
         "        g_2dCorners[n] = *(CVec2 *)((size_t)&g_2dCorners[n] - 8);\n"
         "        g_2dUVs[n] = *(CVec2 *)((size_t)&g_2dUVs[n] - 8);")],
    # (wb10) a pointer to a returned temporary kept past its full-expression (`const CMatrix *t = &F(..);`, an MSVC
    # extension written for the matching build: the game reads the rows through EAX). The temporary dies at the `;`;
    # MSVC leaves its stack slot alone, clang does not (the AI's off-screen mover CB3AICar::Func_170B30 read a NaN
    # rotation, so every AI car far from the player turned NaN and vanished for the rest of the race:
    # pc-port-web.md "Opponents vanish when left far behind (wb10)"). Each becomes a named local copy with the
    # pointer's own scope. tools/webscan.py --warn lists them (-Waddress-of-temporary; the other 14 sites pass the
    # address as a call argument, which the full-expression covers)
    "src/ai/C_vt_003B1204.cpp": [
        ("            const CMatrix *t = &CMatrix::Rotation(g_vecUp, side > 0.0f ? 0.0f - ang : ang);",
         "            const CMatrix t_ = CMatrix::Rotation(g_vecUp, side > 0.0f ? 0.0f - ang : ang); "
         "const CMatrix *t = &t_;")],
    "src/net/C_vt_003AC6E8.cpp": [
        ("        const CMatrix *rt = &CMatrix::Rotation(axis, angle * t);",
         "        const CMatrix rt_ = CMatrix::Rotation(axis, angle * t); const CMatrix *rt = &rt_;")],
    "src/vehicle/playercarrumble.cpp": [
        ("        const CMatrix *m = &((CQuatPos *)((char *)&g_playerFlows[car->m_racer->m_27D0] + 0x270))->ToMatrix();",
         "        const CMatrix m_ = ((CQuatPos *)((char *)&g_playerFlows[car->m_racer->m_27D0] + 0x270))->ToMatrix(); "
         "const CMatrix *m = &m_;"),
        ("        const CMatrix *um = &uq.ToMatrix();",
         "        const CMatrix um_ = uq.ToMatrix(); const CMatrix *um = &um_;"),
        ("            const CVec4 *turned = &TransformDirection(rot, vel);",
         "            const CVec4 turned_ = TransformDirection(rot, vel); const CVec4 *turned = &turned_;")],
    "src/camera/C_vt_003A93BC.cpp": [
        ("        const CMatrix *lookMatrix = &CamLookAt(&camMatrix, (CVec4 *)m_targetRaw, &g_camUp);",
         "        const CMatrix lookMatrix_ = CamLookAt(&camMatrix, (CVec4 *)m_targetRaw, &g_camUp); "
         "const CMatrix *lookMatrix = &lookMatrix_;")],
    "src/camera/players.cpp": [
        ("    const CMatrix *qm = &qp->ToMatrix();",
         "    const CMatrix qm_ = qp->ToMatrix(); const CMatrix *qm = &qm_;"),
        ("    const CMatrix *rt = &CMatrix::Rotation(axis, degrees);",
         "    const CMatrix rt_ = CMatrix::Rotation(axis, degrees); const CMatrix *rt = &rt_;")],
    # a string literal passed as `void *` (MSVC converts it; clang only to char *)
    "src/eaonline/buddyclient.cpp": [
        ('BuddyXboxGetName(pClient->pXbox, pClient->iTitleId, "", 0x64, pClient->aXboxName);',
         'BuddyXboxGetName(pClient->pXbox, pClient->iTitleId, (void *)"", 0x64, pClient->aXboxName);')],
}
# Itanium tail-padding reuse (tools/weblayout.py): (file, member declaration text, base alignment) -> the member gets
# alignas(base alignment), which places it at sizeof(base) as MSVC does
WEB_LAYOUT = [
    ("include/hud/awardswidget.h", "    char  pad20[0x50 - 0x20];", 4),                      # CBlankWidget
    ("include/app/boottask.h", "    char     pad1c4[0x1D0 - 0x1C4];", 4),                 # CBootTask
    ("include/audio/vehicleaudiomgr.h", "    char m_data[0xC8 - 0x60];", 4),               # CVehicleSoundBank
    ("include/audio/vehicleaudiomgr.h", "    char m_pad60[0xC8 - 0x60];", 4),              # CVehicleSoundSlot
    ("src/race/race_003.cpp", "    char             m_pad08[4];", 4),                    # CFlowReplayShot
    ("src/race/race_003.cpp", "    char         m_pad08[0x150 - 8];", 4),                # CFlowTimerState
    ("src/race/race_003.cpp", "    char  m_pad08[0x14 - 8];", 4),                        # CFlowIndexState
    ("src/frontend/screens/screens_030.cpp", "    int  count;                                 // +0x40", 16),  # SBoardIconCtx
    # MSVC rounds a class's own vfptr up to the class alignment (16 with CVec4 members): the first field at +0x10
    ("include/ai/aidriver.h", "    char    m_pad10[0x18FA - 0x10];", 16),                   # CB3AICar
    ("include/camera/C_vt_003A93D0.h", "    char    m_pad10[0x40 - 0x10];", 16),             # C_vt_003A93D0
    ("include/vehicle/vehiclemodel.h", "    char    m_pad10[0x40 - 0x10];", 16),             # CB3PlayerCar
]


INLINE_DEF_RE = re.compile(r"^([ \t]*)inline([ \t]+)", re.M)
MEMBER_DEF_RE = re.compile(r"(?:__declspec\([^()]*\)\s*)*[^;{}()\n]*?\b[A-Za-z_]\w*(?:<[^<>]*>)?::~?[A-Za-z_]\w*\s*\(")
NOINLINE_RE = re.compile(r"__declspec\(\s*noinline\s*\)")


_DEBUG_SUBST = None


def debug_subst():
    """(wb4) $B3_WEB_DEBUG_SUBST=<file.json>: {"src/x.cpp": [[orig, replacement], ..]} applied like WEB_SUBST, for a
    debug build only (with $B3_WEB_OUT): probes (fprintf of intermediate values) without touching src/."""
    global _DEBUG_SUBST
    if _DEBUG_SUBST is None:
        p = os.environ.get("B3_WEB_DEBUG_SUBST")
        _DEBUG_SUBST = {k: [tuple(x) for x in v] for k, v in json.load(open(p, encoding="utf-8")).items()} \
            if p else {}
    return _DEBUG_SUBST


def web_subst(text, rel):
    if rel.startswith("src/") and rel.endswith(".cpp"):
        # `inline` definitions in a .cpp that other TUs call (CListenerSet::Find in audioengine.cpp,
        # CRoadSeg::FindFreeRoadNode in vehiclemodel.cpp): MSVC emits an out-of-line COMDAT copy other TUs link to;
        # clang (and -fapple-kext makes inline functions internal to their TU) does not. Each is defined in one .cpp,
        # so a plain definition is the same thing (as portbuild does for `extern inline`). Only member functions
        # (`inline T C::F(`): TU-local helpers such as three TUs' own placement `operator new` stay inline.
        # `inline __declspec(noinline)` is the matching project's idiom for the game's out-of-line COMDAT copies
        # (Mat3Mul, SPeerSlot::Reset): always one definition, called from other TUs.
        text = INLINE_DEF_RE.sub(lambda m: m.group(0) if not (MEMBER_DEF_RE.match(text, m.end()) or
                                                              NOINLINE_RE.match(text, m.end()))
                                 else m.group(1) + "/*inline*/" + m.group(2), text)
    for orig, rep in list(WEB_SUBST.get(rel, ())) + debug_subst().get(rel, []):
        n = text.count(orig)
        if n != 1:
            raise RuntimeError(f"webbuild: {rel}: substitution found {n} times (src changed?): {orig[:80]!r}")
        text = text.replace(orig, portnoasm._pad(orig, rep))
    for f, decl, align in WEB_LAYOUT:
        if f == rel:
            n = text.count(decl)
            if n != 1:
                raise RuntimeError(f"webbuild: {rel}: layout fix found {n} times (src changed?): {decl[:80]!r}")
            lead = decl[:len(decl) - len(decl.lstrip())]
            text = text.replace(decl, f"{lead}alignas({align}) {decl.lstrip()}")
    fixes = f2u_fixes().get(rel) if F2U_FIXES else None
    if fixes:
        lines = text.split("\n")
        # right to left within a line, so earlier columns stay valid
        for fx in sorted(fixes, key=lambda x: (x["line"], -x["col"])):
            k, c0 = fx["line"] - 1, fx["col"] - 1
            ln = lines[k] if 0 <= k < len(lines) else ""
            if ln[c0:c0 + len(fx["expr"])] != fx["expr"]:
                _F2U_STALE.append(f"{rel}:{fx['line']}")
                continue
            lines[k] = ln[:c0] + f"({fx['cast']})({fx['expr']})" + ln[c0 + len(fx["expr"]):]
        text = "\n".join(lines)
    return text


# (wb4) float -> unsigned integer conversions (port/web/f2u_fixes.json, written by tools/webscan.py --write-fixes):
# C leaves a negative or too large value undefined; VS 2022 x86 converts narrow types through a 32-bit signed int
# (-31.0f -> (unsigned char)225) and unsigned int through a 64-bit one, clang for WebAssembly saturates to 0. Each
# site's operand gets the native build's intermediate cast: `(unsigned char)(x)` -> `(unsigned char)(int)(x)`. A site
# whose text moved is skipped and listed (re-run the scan). Signed conversions need no fix: -mno-nontrapping-fptoint
# gives x86's 0x80000000 for out-of-range values and NaN (COMMON below).
F2U_FIXES = True
_F2U = None
_F2U_STALE = []


def f2u_fixes():
    global _F2U
    if _F2U is None:
        p = os.path.join(ROOT, "port", "web", "f2u_fixes.json")
        _F2U = {k: v for k, v in json.load(open(p, encoding="utf-8")).items() if not k.startswith("_")} \
            if os.path.exists(p) else {}
    return _F2U


_TRANSFORMS = False
XINC = os.path.join(WEB, "xinc")


def install_transforms():
    """The web build's text transforms on top of portbuild's (noasm + WEB_SUBST + WEB_LAYOUT), and the include/
    headers they change copied to build/web/xinc/ (first among the game's include directories)."""
    global _TRANSFORMS
    if _TRANSFORMS:
        return
    _TRANSFORMS = True
    noasm = portnoasm.noasm_text
    portnoasm.noasm_text = lambda text, rel: web_subst(noasm(text, rel), rel)
    want = {r for r in WEB_SUBST if r.startswith("include/")} | {f for f, _, _ in WEB_LAYOUT
                                                                  if f.startswith("include/")} | \
        {r for r in f2u_fixes() if r.startswith("include/")}
    keep = set()
    for rel in sorted(want):
        p = os.path.join(ROOT, rel)
        text = open(p, encoding="utf-8", errors="replace").read()
        new = '#line 1 "%s"\n' % p.replace("\\", "/") + portnoasm.noasm_text(text, rel)
        out = os.path.join(XINC, rel[len("include/"):])
        keep.add(os.path.normcase(out))
        os.makedirs(os.path.dirname(out), exist_ok=True)
        if not os.path.exists(out) or open(out, encoding="utf-8").read() != new:
            with open(out, "w", encoding="utf-8") as f:
                f.write(new)
    for p in glob.glob(os.path.join(XINC, "**", "*.*"), recursive=True):
        if os.path.normcase(p) not in keep:
            os.remove(p)


_CFLAGS = None


def emsdk_python():
    cands = sorted(glob.glob(os.path.join(EMSDK, "python", "*", "python.exe")))
    return cands[-1] if cands else sys.executable


def emenv():
    env = dict(os.environ)
    env["EM_CONFIG"] = os.path.join(EMSDK, ".emscripten")
    env["EMSDK"] = EMSDK
    node = sorted(glob.glob(os.path.join(EMSDK, "node", "*", "node.exe")))
    if node:
        env["EMSDK_NODE"] = node[-1]
    env["PATH"] = os.pathsep.join([os.path.join(EMSDK, "upstream", "bin"), os.path.dirname(emsdk_python()),
                                   env.get("PATH", "")])
    return env


def emcc_cmd():
    return [emsdk_python(), os.path.join(EMSDK, "upstream", "emscripten", "emcc.py")]


def node_exe():
    node = sorted(glob.glob(os.path.join(EMSDK, "node", "*", "node.exe")))
    return node[-1] if node else "node"


def clang():
    return os.path.join(EMSDK, "upstream", "bin", "clang++.exe")


def base_cflags():
    """emcc's own clang flags (target, sysroot, ..) for a -pthread build."""
    global _CFLAGS
    if _CFLAGS is None:
        r = subprocess.run(emcc_cmd() + ["--cflags", "-pthread"], env=emenv(), capture_output=True, text=True,
                           timeout=120)
        import shlex
        _CFLAGS = shlex.split(r.stdout.strip(), posix=True)
    return _CFLAGS


OPT = "-O2"

# Flags for every TU. The game was written for VC 7.1: -fms-extensions / -fms-compatibility take __declspec,
# __forceinline, __int64, MSVC's permissive lookup; wchar_t is 16 bits (/Zc:wchar_t- there: the game's UTF16 text).
# -ffp-contract=off: no fused multiply-add, as on x86 SSE. -msse -msse2 -msimd128: the game's SSE intrinsics through
# Emscripten's xmmintrin.h / emmintrin.h on WebAssembly SIMD (emcc's -msse / -msse2 only define these macros; clang
# itself refuses the options for wasm32).
COMMON = ["-pthread", "-msimd128", "-D__SSE__=1", "-D__SSE2__=1","-fms-extensions", "-fms-compatibility", "-fms-compatibility-version=19.40", "-fdeclspec",
          "-fshort-wchar", "-Xclang", "-fno-wchar", "-ffp-contract=off", "-fno-strict-aliasing", "-fwrapv", "-fno-delete-null-pointer-checks",
          # a value-returning function whose end can be reached (decompiled switch fall-throughs, CNetSession::
          # Func_FC5D0) returns whatever is in EAX on x86; clang would compile the path to a trap
          "-fno-strict-return",
          # (wb4) a bool byte is true when it is not zero, as MSVC tests it (`test al,al`): the decompiled structs
          # declare flag bytes as bool that hold other values (UBSan: corona.cpp 16, audio_015 2..7); clang would
          # test bit 0 only or assume 0 / 1
          "-fno-strict-bool=nonzero",
          # (wb4) float -> int out of range or NaN: x86's cvttss2si gives 0x80000000; the saturating trunc_sat
          # instructions give INT_MAX / 0 (ai_014's NaN headings). Without nontrapping-fptoint LLVM lowers fptosi
          # to a range check that yields INT_MIN, x86's value (float -> unsigned: port/web/f2u_fixes.json)
          "-mno-nontrapping-fptoint",
          "-w", "-Wno-error", "-Wno-c++11-narrowing", "-Wno-error=address-of-temporary", "-ferror-limit=100", "-fno-exceptions", "-fno-rtti",
          "-DWIN32_LEAN_AND_MEAN", "-DNOMINMAX", "-D_CRT_SECURE_NO_WARNINGS", "-D_CRT_NONSTDC_NO_DEPRECATE"]
# -fapple-kext: every virtual call goes through the vtable, never devirtualized. clang turns `m_sub.Slot0()` on a member
# object into a direct call of the declared class's function; MSVC (and VC 7.1) dispatch through the object's vptr,
# which for many game objects is the XBE's own vtable (filled at start-up, port/platform/xbedata.cpp) whose slots are
# the decompiled functions under their real names, not the placeholder class's (CBootTask::m_sub, CBootSub::Slot0
# is declared and defined nowhere). Qualified calls `B::f()` also load B's vtable in this mode (tools/webdata.py
# generates the vtables clang emits nowhere).
SRC_FLAGS = ["-std=gnu++14", "-DB3_FINAL_DRAFTS", "-DB3_WHOLE_PROGRAM", "-fapple-kext"] + \
    os.environ.get("B3_WEB_SRC_CFLAGS", "").split()
PORT_FLAGS = ["-std=gnu++17", "-fapple-kext"]


def include_flags(port_side):
    inc = [os.path.join(ROOT, "port", "web", "include"), os.path.join(ROOT, "port", "include"), XINC,
           portnoasm.XINC, os.path.join(ROOT, "include")]
    flags = []
    for p in inc:
        flags += ["-I", p]
    if port_side:
        for p in portbuild.portdeps.paths()["include"]:
            flags += ["-idirafter", p]
    flags += ["-include", os.path.join(ROOT, "port", "web", "include", "webprelude.h")]
    return flags


ERR_RE = re.compile(r"^(.*?):(\d+):(\d+): (?:fatal )?error: (.*)$")


_SHADOW = None


def shadow_digest():
    """Hash of the header copies that shadow include/ (build/web/xinc, build/port/xinc_noasm) and the web shims: a
    new shadowing copy changes what a TU includes without touching any file its .d lists."""
    global _SHADOW
    if _SHADOW is None:
        h = hashlib.sha1()
        for d in (XINC, portnoasm.XINC, os.path.join(ROOT, "port", "web", "include")):
            for p in sorted(glob.glob(os.path.join(d, "**", "*"), recursive=True)):
                if os.path.isfile(p):
                    h.update(os.path.relpath(p, d).encode())
        _SHADOW = h.hexdigest()[:12]
    return _SHADOW


def flags_hash(cmd):
    return hashlib.sha1("\0".join(c for c in cmd if not c.startswith(ROOT)).encode() +
                        shadow_digest().encode()).hexdigest()[:12]


def up_to_date(obj, dep, stamp, h, src):
    """The object is newer than every header it read (its .d) and was built with the same flags and the same main
    source text (by hash: portbuild.transformed rewrites the build copies on every run)."""
    if not (os.path.exists(obj) and os.path.exists(dep) and os.path.exists(stamp)):
        return False
    if open(stamp).read().strip() != h:
        return False
    t = os.path.getmtime(obj)
    text = open(dep, encoding="utf-8", errors="replace").read().replace("\\\n", " ")
    _, _, rest = text.partition(".o:")          # (not the first ':', which is the drive's)
    me = os.path.normcase(os.path.abspath(src))
    for tok in re.split(r"(?<!\\) ", rest):
        tok = tok.strip().replace("\\ ", " ")
        if not tok or os.path.normcase(os.path.abspath(tok)) == me:
            continue
        if not os.path.exists(tok) or os.path.getmtime(tok) > t:
            return False
    return True


_RENAMES = None


def renames_for(objname):
    """-D flags of tools/webdata.py's signature renames for this object (build/web/gen/renames.json)."""
    global _RENAMES
    if _RENAMES is None:
        p = os.path.join(GEN, "renames.json")
        _RENAMES = json.load(open(p, encoding="utf-8")) if os.path.exists(p) else {}
    return [f"-D{n}={a}" for n, a in sorted(_RENAMES.get(objname, {}).items())]


def compile_src(src, objname, extra, port_side, force):
    extra = list(extra) + renames_for(objname)
    obj = os.path.join(OBJ, objname + ".o")
    dep = obj[:-2] + ".d"
    stamp = obj[:-2] + ".flags"
    if port_side == "c":      # third-party C (FFmpeg): its own flags only
        cmd = [clang(), *base_cflags(), "-pthread", "-msimd128", OPT, *extra, "-c", src, "-o", obj, "-MD", "-MF", dep]
    else:
        cmd = [clang(), *base_cflags(), *COMMON, OPT, *(PORT_FLAGS if port_side else SRC_FLAGS),
               *include_flags(port_side), *extra, "-c", src, "-o", obj, "-MD", "-MF", dep]
    with open(src, "rb") as f:
        h = flags_hash(cmd) + "-" + hashlib.sha1(f.read()).hexdigest()[:16]
    if not force and up_to_date(obj, dep, stamp, h, src):
        return objname, "ok", [], True
    try:
        r = subprocess.run(cmd, env=emenv(), capture_output=True, text=True, timeout=600, cwd=OBJ)
    except subprocess.TimeoutExpired:
        return objname, "timeout", [], False
    text = r.stdout + r.stderr
    errs = [m.groups() for m in (ERR_RE.match(l.strip()) for l in text.splitlines()) if m]
    if r.returncode != 0 and not errs:
        tail = [l for l in text.splitlines() if l.strip()]
        errs = [("", "0", "0", (tail[-1] if tail else f"exit {r.returncode}")[:300])]
    errfile = obj[:-2] + ".err"
    if r.returncode == 0:
        with open(stamp, "w") as f:
            f.write(h)
        if os.path.exists(errfile):
            os.remove(errfile)
    else:
        if os.path.exists(obj):
            os.remove(obj)
        with open(errfile, "w", encoding="utf-8") as f:     # the full diagnostics of a failed unit
            f.write(text)
    return objname, "ok" if r.returncode == 0 else "fail", errs, False


def src_unit(rel):
    """(path to compile, object name, extra flags) of a src/ TU: web override, port override or src/, transformed."""
    for top in (("port", "web", "src"), ("port", "src")):
        p = os.path.join(ROOT, *top, rel)
        if os.path.exists(p):
            override = p
            break
    else:
        override = None
    path, extra = portbuild.transformed(override or os.path.join(ROOT, "src", rel), rel)
    extra = ["-I" + e[2:] if e.startswith("/I") else e for e in extra]
    if override:
        with open(override, encoding="utf-8", errors="replace") as f:
            body = f.read()
        if "PORT_ORIGINAL_TU" in body:
            # a partial override (pc-port.md "Port build"); a web override may also include the native one through
            # PORT_NATIVE_OVERRIDE
            orig, oextra = portbuild.transformed(os.path.join(ROOT, "src", rel), rel[:-4] + ".orig.cpp")
            extra += ["-I" + e[2:] if e.startswith("/I") else e for e in oextra]
            extra.append('-DPORT_ORIGINAL_TU="%s"' % orig.replace("\\", "/"))
        native = os.path.join(ROOT, "port", "src", rel)
        if override != native and os.path.exists(native):
            npath, nextra = portbuild.transformed(native, rel[:-4] + ".native.cpp")
            extra.append('-DPORT_NATIVE_OVERRIDE="%s"' % npath.replace("\\", "/"))
        extra.append("-I" + os.path.dirname(os.path.join(ROOT, "src", rel)))
    return path, rel[:-4].replace("/", "__"), extra


# folders left out the same way (prefixes under port/)
WEB_EXCLUDE_DIRS = {
    "gfx/webgpu/": "the WebGPU backend (batch wb2, in progress; needs Emscripten's WebGPU port): the headless build "
                   "does not draw; include it when it builds (tools/webbuild.py --webgpu)",
}
WEBGPU = False
# --browser (batch wb5, docs/research/pc-port-web.md "Browser shell"): the WebGPU backend in, linked for a page
# (tools/webdata.py BROWSER). gfx.cpp is compiled again as port__gfx__gfx_webgpu (-DB3_WEBGPU) beside the headless-
# build object, and the link takes that one in place of port__gfx__gfx and nogpu.
BROWSER = False
BROWSER_DROP = {"port__gfx__gfx", "port__web__gfx__nogpu"}

_WGPU_FLAGS = None


def webgpu_flags():
    """The include directories Emscripten's emdawnwebgpu port adds (-isystem ..): emcc --cflags with the port, minus
    what the plain flags already have."""
    global _WGPU_FLAGS
    if _WGPU_FLAGS is None:
        import shlex
        r = subprocess.run(emcc_cmd() + ["--cflags", "-pthread", "--use-port=emdawnwebgpu"], env=emenv(),
                           capture_output=True, text=True, timeout=600)
        toks = shlex.split(r.stdout.strip(), posix=True)
        _WGPU_FLAGS = []
        for i, t in enumerate(toks):
            if t == "-isystem" and i + 1 < len(toks) and "emdawnwebgpu" in toks[i + 1]:
                _WGPU_FLAGS += ["-isystem", toks[i + 1]]
    return _WGPU_FLAGS


def publish_site():
    """--browser --link: the page and the server beside deburn3.js / .wasm in build/web/site/ (our files only: no game
    bytes; game/ is written by tools/webpack_game.py)."""
    site = SITE
    os.makedirs(site, exist_ok=True)
    for f in ("index.html", "serve.py"):
        shutil.copyfile(os.path.join(ROOT, "port", "web", "shell", f), os.path.join(site, f))
    # (wb9) the WebGPU pipeline seed: a pipeline list (saves/_cache/webgpu_pipelines.bin of a session that played the
    # scenes; the WGSL the renderer generated from the game's shaders plus pipeline states, no game files) put beside
    # index.html, so a browser's first session creates those pipelines at start-up instead of stalling on them in the
    # race (Firefox compiles them on its GPU process thread: ~290 ms at the race start). Source: <web out>/webgpu_seed.bin
    # (tools/webseed.py makes it from a site's saves); none = no seed (the page then warms from its own list only).
    seed = os.path.join(WEB, "webgpu_seed.bin")
    if os.path.exists(seed):
        shutil.copyfile(seed, os.path.join(site, "webgpu_seed.bin"))
        print(f"site: webgpu_seed.bin ({os.path.getsize(seed) // 1024} KB) from {seed}")
    print(f"site: {site} (python serve.py there, or `python build/web/site/serve.py`)")
    # (wb7) game/ belongs to tools/webpack_game.py; the link never writes or deletes there. A manifest that went
    # missing anyway (seen 2026-12-02 on build/web_main/site) is put back from the copy taken before the link.
    man = os.path.join(site, "game", "manifest.json")
    if not os.path.exists(man) and _GAME_MANIFEST:
        os.makedirs(os.path.dirname(man), exist_ok=True)
        with open(man, "wb") as f:
            f.write(_GAME_MANIFEST)
        print(f"site: game/manifest.json was missing after the link: restored from the copy taken before it")
    if os.path.exists(man):
        try:
            m = json.load(open(man))
            print(f"site: game/ {'linked to ' + m['link'] if m.get('link') else 'holds the packed image'}")
        except (OSError, ValueError) as e:
            print(f"site: game/manifest.json unreadable ({e})")
    else:
        print(f"site: no game/ yet: python tools/webpack_game.py <your .iso or xiso> --link --out {os.path.join(site, 'game')}")


_GAME_MANIFEST = None


def remember_game_manifest():
    global _GAME_MANIFEST
    p = os.path.join(SITE, "game", "manifest.json")
    if os.path.exists(p):
        _GAME_MANIFEST = open(p, "rb").read()


def port_units():
    out = []
    for p, name in portbuild.port_sources():
        rel = os.path.relpath(p, os.path.join(ROOT, "port")).replace("\\", "/")
        if rel in WEB_EXCLUDE or rel.startswith("web/"):
            continue
        if not WEBGPU and any(rel.startswith(d) for d in WEB_EXCLUDE_DIRS):
            continue
        extra = webgpu_flags() if BROWSER and rel.startswith("gfx/webgpu/") else []
        out.append((p, name, extra))
        if BROWSER and rel == "gfx/gfx.cpp":
            out.append((p, "port__gfx__gfx_webgpu", ["-DB3_WEBGPU"]))
    if BROWSER:   # portbuild.port_sources leaves port/gfx/webgpu/ out (the Windows build must not compile it)
        for p in sorted(glob.glob(os.path.join(ROOT, "port", "gfx", "webgpu", "*.cpp"))):
            if not any(os.path.samefile(p, q) for q, _n, _e in out):
                out.append((p, "port__gfx__webgpu__" + os.path.basename(p)[:-4], webgpu_flags()))
    for p in sorted(glob.glob(os.path.join(ROOT, "port", "web", "**", "*.cpp"), recursive=True)):
        rel = os.path.relpath(p, os.path.join(ROOT, "port")).replace("\\", "/")
        if rel.startswith("web/src/"):
            continue
        out.append((p, "port__" + rel[:-4].replace("/", "__"), []))
    return out


def data_units():
    """The native build's generated C++ data sources (build/port/data), compiled for wasm; MSVC-only ones skipped
    (tools/webdata.py makes their wasm versions)."""
    d = os.path.join(ROOT, "build", "port", "data")
    xd = os.path.join(WEB, "xdata")
    os.makedirs(xd, exist_ok=True)
    out = []
    for p in sorted(glob.glob(os.path.join(d, "*.cpp"))):
        b = os.path.basename(p)
        if b in ("porttraps.cpp", "portcode_alt.cpp"):
            continue
        # data stand-ins copy some TU-local class definitions: the WEB_LAYOUT fixes apply where their text occurs
        text = open(p, encoding="utf-8", errors="replace").read()
        # the PORT_XBE_DATA entries the generator writes out with MSVC's section syntax (g_boostCfgPath: the boost
        # volumes' ValueDB key): the web build's "b3pd" section (port/include/port/xbedata.h)
        new = text.replace('__declspec(allocate(".b3pd$m"))', '__attribute__((used, retain, section("b3pd")))')
        for _f, decl, align in WEB_LAYOUT:
            code = decl.split("//")[0].strip()          # the generator drops comments
            lines = new.split("\n")
            hits = [k for k, ln in enumerate(lines) if ln.split("//")[0].strip() == code]
            if len(hits) == 1:
                ln = lines[hits[0]]
                lines[hits[0]] = ln[:len(ln) - len(ln.lstrip())] + f"alignas({align}) " + ln.lstrip()
                new = "\n".join(lines)
        if new != text:
            q = os.path.join(xd, b)
            if not os.path.exists(q) or open(q, encoding="utf-8").read() != new:
                with open(q, "w", encoding="utf-8") as f:
                    f.write(new)
            p = q
        out.append((p, "data__" + b[:-4], []))
    return out


def ffmpeg_units():
    """FFmpeg's WMA v2 and WMV2 decoders with the XMV reader (the native build's b3wma.dll / b3xmv.dll: the same
    sources, configuration and glue, tools/portdeps.py WMA_SOURCES / XMV_SOURCES), compiled for wasm and linked in
    statically (LGPL 2.1+: docs/research/pc-port-web.md "FFmpeg")."""
    deps = portbuild.portdeps
    src = os.path.join(deps.DEPS, "ffmpeg")
    if not os.path.isdir(src):
        print("ffmpeg sources missing (python tools/portdeps.py): music and movies will not decode")
        return []
    version = open(os.path.join(src, "VERSION")).read().strip() if os.path.exists(os.path.join(src, "VERSION")) \
        else "?"
    base = ["-x", "c", "-std=gnu11", "-w", "-DHAVE_AV_CONFIG_H", "-D_USE_MATH_DEFINES", "-ffp-contract=off"]
    out = []
    # b3wma.c stands in for a few libavcodec / libavutil functions the full set (b3xmv) has for real: the WMA set
    # calls its own under private names
    wma = base + ["-I", deps.WMA_GLUE, "-I", src, f'-DB3WMA_FFMPEG_VERSION="{version}"'] + [
        f"-D{n}=b3wma_{n}" for n in ("ff_get_buffer", "av_log", "av_vlog", "avpriv_request_sample",
                                     "av_get_cpu_flags")]
    for f in [os.path.join(deps.WMA_GLUE, "b3wma.c")] + [os.path.join(src, s) for s in deps.WMA_SOURCES]:
        rel = os.path.relpath(f, src) if f.startswith(src) else os.path.basename(f)
        out.append((f, "ffwma__" + rel.replace("\\", "_").replace("/", "_")[:-2], wma, "c"))
    xmv = base + ["-I", deps.XMV_GLUE, "-I", deps.WMA_GLUE, "-I", src, f'-DB3XMV_FFMPEG_VERSION="{version}"']
    # one static link: the libavutil / libavcodec files both DLLs carry are compiled once (the WMA set's)
    for f in [os.path.join(deps.WMA_GLUE, "b3xmv.c")] + [os.path.join(src, s) for s in deps.XMV_SOURCES
                                                         if os.path.exists(os.path.join(src, s))
                                                         and s not in deps.WMA_SOURCES]:
        rel = os.path.relpath(f, src) if f.startswith(src) else os.path.basename(f)
        sub = ["-I", os.path.join(src, "libavcodec")] if rel.replace("\\", "/").count("/") > 1 else []
        out.append((f, "ffxmv__" + rel.replace("\\", "_").replace("/", "_")[:-2], xmv + sub, "c"))
    return out


def compile_all(items, jobs, force, label):
    t0 = time.time()
    with concurrent.futures.ThreadPoolExecutor(jobs) as ex:
        res = list(ex.map(lambda it: compile_src(it[0], it[1], it[2], it[3], force), items))
    bad = [r for r in res if r[1] != "ok"]
    cached = sum(1 for r in res if r[3])
    print(f"{label}: {len(res) - len(bad)} of {len(res)} compile ({cached} up to date), {time.time() - t0:.0f} s")
    return res


def write_report(res, path):
    with open(path, "w", encoding="utf-8") as f:
        f.write("unit\tstatus\terrors\tfirst_error\n")
        for name, st, errs, _ in res:
            first = ""
            if errs:
                fp, line, _col, msg = errs[0]
                first = f"{os.path.basename(fp)}:{line} {msg}"[:300]
            f.write(f"{name}\t{st}\t{len(errs)}\t{first}\n")


def main():
    args = sys.argv[1:]
    jobs, do_link, force = 10, False, False
    filters = []
    i = 0
    global OPT, WEBGPU, BROWSER, SITE
    while i < len(args):
        a = args[i]
        if a == "--jobs":
            jobs = int(args[i + 1]); i += 2
        elif a == "--link":
            do_link = True; i += 1
        elif a == "--force":
            force = True; i += 1
        elif a == "--O":
            OPT = "-O" + args[i + 1]; i += 2
        elif a == "--webgpu":
            WEBGPU = True; i += 1
        elif a == "--browser":
            BROWSER = WEBGPU = True; i += 1
        elif a == "--site":
            SITE = os.path.abspath(args[i + 1]); i += 2
        else:
            filters.append(a); i += 1
    for d in (OBJ, XSRC, GEN, os.path.join(ROOT, "build", "reports")):
        os.makedirs(d, exist_ok=True)
    if BROWSER and do_link:
        remember_game_manifest()
    # the no-asm configuration's transforms and headers (shared with portbuild --noasm), web copies in build/web/xsrc
    portbuild.set_noasm()
    portbuild.XSRC = XSRC
    portnoasm.write_headers()
    install_transforms()

    items = []
    for rel in portbuild.tus(filters):
        path, name, extra = src_unit(rel)
        items.append((path, name, extra, False))
    if not filters:
        items += [(p, n, e, True) for p, n, e in port_units()]
        items += [(p, n, e, True) for p, n, e in data_units()]
        items += ffmpeg_units()
    else:
        items += [(p, n, e, True) for p, n, e in port_units() + data_units() if any(f in p.replace("\\", "/")
                                                                                     for f in filters)]
    res = compile_all(items, jobs, force, "web compile")
    if _F2U_STALE:
        print(f"f2u fixes whose text moved (re-run python tools/webscan.py --write-fixes): {len(_F2U_STALE)}: "
              + ", ".join(sorted(set(_F2U_STALE))[:10]))
    write_report(res, os.path.join(ROOT, "build", "reports", "webbuild.tsv"))
    bad = [r for r in res if r[1] != "ok"]
    for name, st, errs, _ in bad[:40]:
        e = errs[0] if errs else ("", "", "", "?")
        print(f"  {name}: {len(errs)} errors; first: {os.path.basename(e[0])}:{e[1]} {e[3][:160]}")
    # generated data stand-ins that fail (as some do in the native build too: portbuild compile_data) are left out;
    # their symbols become data traps
    hard = [r for r in bad if not r[0].startswith("data__")]
    if do_link:
        if hard:
            print("not linking: compile failures (build/reports/webbuild.tsv)")
            return 1
        import webdata
        webdata.BROWSER = BROWSER
        for _round in range(3):
            r = webdata.link([os.path.join(OBJ, n + ".o") for n, st, *_ in res
                              if st == "ok" and not (BROWSER and n in BROWSER_DROP)], jobs)
            if r != "recompile":
                if r and BROWSER:
                    publish_site()
                return 0 if r else 1
            global _RENAMES
            _RENAMES = None
            res = compile_all(items, jobs, False, "web compile (signature renames)")
        return 1
    return 0 if not hard else 1


if __name__ == "__main__":
    sys.exit(main())
