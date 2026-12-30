"""PC port, no-asm configuration (docs/research/pc-port.md "No-asm build"): src/ and include/ keep their inline
assembly (the matching form); this tool gives the port a build with none of it.

usage: python tools/portnoasm.py [--scan] [-v]        # asm lines of src/ + include/ before / after the transform
       python tools/portnoasm.py --check               # exit 1 unless the transform leaves no live `__asm` line
       python tools/portnoasm.py --headers             # write build/port/xinc_noasm/ (the transformed headers)
       python tools/portnoasm.py --pp [--default]      # every src/ TU + port/ source preprocessed (MSVC /E) in the
                                                       # no-asm (or default) configuration: `__asm` tokens per project
                                                       # file (Windows SDK headers listed apart) -> build/reports/
       python tools/portnoasm.py --clang arm|arm64|wasm32 [--default]   # every src/ TU syntax-checked by clang-cl for
                                                       # a non-x86 target: MS-style inline-asm errors (0 = complete)
                                                       # and the other errors by kind (the non-x86 to-do list)
       python tools/portnoasm.py --diff [N] [kernel] [--game-fpenv]     # differential test: tools/portnoasm_diff/
                                                       # kernels.inc built twice (asm / C) from the real src/ +
                                                       # include/ text, N samples per kernel, outputs compared bit for
                                                       # bit (--game-fpenv: x87 precision 24, DAZ, FTZ as in the game)

The transform (noasm_text) is mechanical and table-driven, applied to copies under build/port/ (src/ and include/
are never edited):
1. `#if defined(_M_IX86)` -> `#if 0 /*noasm*/` and `#if !defined(_M_IX86)` -> `#if 1 /*noasm*/` in every src/ and
   include/ file: most asm sites already sit in a `#if defined(_M_IX86)` branch with a C `#else` (the matching
   project's own portable bodies). Only these two exact guard forms occur (checked: --scan fails on another form).
2. SUBST: the asm blocks without a guard, replaced in place by a C statement with the same effect (the exact block
   text -> the replacement; a block that no longer occurs is an error, so a src/ edit cannot drop a substitution
   silently). Line counts are kept (#line-stable diagnostics).
tools/portbuild.py uses it under `--noasm` / B3_PORT_NOASM=1: headers from build/port/xinc_noasm/ first on the include
path, TUs through build/port/xsrc_noasm/, objects in build/port/obj_noasm/.
"""
import glob
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
XINC = os.path.join(ROOT, "build", "port", "xinc_noasm")

GUARD_RE = re.compile(r"^(\s*#\s*(?:if|elif)\s+)(!?)defined\(_M_IX86\)(?: && (?:defined\(_MSC_VER\) && )?_MSC_VER < 1400)?(\s*(?://.*|/\*.*)?)$", re.M)   # g6: the old compiler's guard too
ANY_GUARD_RE = re.compile(r"_M_IX86")
ASM_RE = re.compile(r"\b__asm\b|\b_asm\b")

# path (relative to the repo, forward slashes) -> [(exact original text, replacement)]. The replacement must have
# the same number of newlines as the original (padding added if shorter). Two kinds:
# - the one asm block without a guard (trafficwreck.cpp's written-out Abs);
# - `#else` bodies of guarded sites that are not exactly the asm's result (the matching project wrote them as
#   portable sketches): sign of zero and NaN operand order of minss / maxss / minps, movmskps' sign bit, x87
#   transcendental precision, fist's integer indefinite. With these the no-asm build computes what the asm does
#   (`--diff`: 0 differences except fptan of |x| >= 2^63, undefined in the asm, and NaN payloads).
SUBST = {
    "include/core/maths.h": [
        # fsin / fcos / fptan / fpatan work in 64-bit extended precision and round once to float at the fstp;
        # sinf & co. are float routines (up to 1 ulp off). The double routines, rounded once, give the x87 result
        # except for arguments where fsin's 66-bit pi reduction drifts (|x| > ~1e5) or |x| >= 2^63 (fsin leaves
        # x unchanged), neither of which game angles reach.
        # The game runs with SSE denormals-are-zero and flush-to-zero (src/assets/main.cpp `_controlfp(_DN_FLUSH)`,
        # src/renderware/driver/xbox/xbdevice.c, as on the Xbox); the x87 ignores both. So the
        # C forms of the x87 helpers widen the float and narrow the result without the SSE unit seeing a denormal
        # (PortF2D / PortD2F), and Abs / Floor test the bits: a denormal argument gives what fabs / fsin / fpatan /
        # fist give (tools/portnoasm.py --diff --game-fpenv).
        ("    return fabsf(x);\n",
         "    union { float f; unsigned u; } q; q.f = x; q.u &= 0x7FFFFFFFu; return q.f;   // fabs: bits only\n"),
        ("    return sinf(x);\n", "    return PortX87Range(x) ? PortD2F(sin(PortF2D(x))) : x;   // x87 fsin: extended precision, rounded once\n"),
        ("    return cosf(x);\n", "    return PortX87Range(x) ? PortD2F(cos(PortF2D(x))) : x;   // x87 fcos\n"),
        # fptan out of range: the operand stays, nothing is pushed, and the asm's `ffree st(0); fincstp; fstp`
        # stores the next stack register: undefined (no game angle reaches 2^63)
        ("    return tanf(x);\n", "    return PortD2F(tan(PortF2D(x)));         // x87 fptan\n"),
        # fsin / fcos / fptan leave an operand with |x| >= 2^63 unchanged (C2 set); infinities and NaNs go through
        ("inline float Sin(float x)\n",
         "__forceinline bool PortX87Range(float x) { return !(x >= 9.2233720e18f || x <= -9.2233720e18f) || x - x != 0.0f; } "
         # float -> double as fld does: a denormal is m * 2^-149, built without the SSE unit reading it
         "__forceinline double PortF2D(float f) { union { float f; unsigned u; } q; q.f = f; if ((q.u & 0x7F800000u) == 0) "
         "{ double d = (double)(int)(q.u & 0x7FFFFFu) * 1.4012984643248171e-45; return (q.u >> 31) ? -d : d; } "
         "return (double)f; } "
         # double -> float as fstp does: below FLT_MIN round to nearest even in units of 2^-149 (a denormal, not 0)
         "__forceinline float PortD2F(double d) { union { double d; unsigned long long u; } b; b.d = d; double a = d < 0 ? -d : d; "
         "if (!(a < 1.1754943508222875e-38)) return (float)d; double m = a * 7.1362384635297994e+44; double r = floor(m); "
         "double fr = m - r; if (fr > 0.5 || (fr == 0.5 && fmod(r, 2.0) != 0.0)) r += 1.0; "
         "union { float f; unsigned u; } q; q.u = (unsigned)r | (unsigned)(b.u >> 32 & 0x80000000u); return q.f; } "
         "__forceinline float Sin(float x)\n"),
        # __forceinline: an out-of-line float helper returns in ST0, and the caller may then do x87 arithmetic on it
        # (`fmul [k]`), which ignores DAZ / FTZ: the asm forms leave the result in memory for SSE code (seen as
        # AtanDeg(denormal) = denormal; physics/partdamage's part physics followed the inlining choices). Inlined, the C
        # forms' results stay in XMM registers like the asm forms' memory results.
        ("inline float Abs(float x)\n", "__forceinline float Abs(float x)\n"),
        ("inline float Cos(float x)\n", "__forceinline float Cos(float x)\n"),
        ("inline float Tan(float x)\n", "__forceinline float Tan(float x)\n"),
        ("inline float ATan2(float y, float x)\n", "__forceinline float ATan2(float y, float x)\n"),
        ("inline float MinF(float a, float b)\n", "__forceinline float MinF(float a, float b)\n"),
        ("inline float MaxF(float a, float b)\n", "__forceinline float MaxF(float a, float b)\n"),
        ("inline float ClampF(float x, float lo, float hi)\n", "__forceinline float ClampF(float x, float lo, float hi)\n"),
        ("inline float Floor(float x)\n", "__forceinline float Floor(float x)\n"),
        ("inline float Sqrt(float x)\n", "__forceinline float Sqrt(float x)\n"),
        ("inline float AtanDeg(float t)\n", "__forceinline float AtanDeg(float t)\n"),
        ("    return atan2f(y, x);\n", "    return PortD2F(atan2(PortF2D(y), PortF2D(x)));   // x87 fpatan\n"),
        # fist (round to nearest) + the remainder's sign = floor, as an int; -0.0 gives +0.0 (the result is (float)i).
        # Out of int range or NaN: fist stores the integer indefinite 0x80000000, and the remainder x - i is negative
        # (borrow: 0x7FFFFFFF) for negative x and negative NaNs. A denormal: fist 0, remainder x: -1 when negative.
        ("    return floorf(x);\n",
         "    union { float f; int i; } q; q.f = x; if ((q.i & 0x7F800000) == 0) return (q.i & 0x7FFFFF) && q.i < 0 ? -1.0f : 0.0f; "
         "if (!(x >= -2147483648.0f && x < 2147483648.0f)) return q.i < 0 ? 2147483647.0f : -2147483648.0f; "
         "return (float)(int)floorf(x);\n"),
    ],
    # the other float-returning asm helpers, __forceinline for the same reason as maths.h's
    "include/audio/dspfilter.h": [("inline float MinSS(float a, float b)\n", "__forceinline float MinSS(float a, float b)\n")],
    "include/render/carmeshdraw.h": [("inline float CosF(float a)\n", "__forceinline float CosF(float a)\n")],
    "include/renderware/rwmath.h": [("    __asm cvttss2si eax, x\n", "    return (RwInt32)x;\n")],
    # The matrix product and the point by a matrix, both written with SSE by hand: the same sums in the same order, the words behind
    # the vectors (+0x1C, +0x2C, +0x3C) as the asm leaves them.
    "src/renderware/src/plcore/bamatrix.c": [
        ("""    __asm {
        mov      ecx, matB
        mov      ebx, matA
        mov      eax, dstMat

        movaps   xmm0, [ebx]
        movaps   xmm2, [ebx + 0x10]
        movaps   xmm3, [ebx + 0x20]
        movaps   xmm5, [ebx + 0x30]
        movaps   xmm1, xmm0
        movaps   xmm4, xmm3
        unpcklps xmm0, xmm2
        unpckhps xmm1, xmm2
        unpcklps xmm3, xmm5
        unpckhps xmm4, xmm5
        movlhps  xmm1, xmm4
        movaps   xmm4, xmm0
        movlhps  xmm4, xmm3
        movhlps  xmm3, xmm0

        movaps   xmm0, [ecx]
        shufps   xmm0, xmm0, 0x00
        mulps    xmm0, xmm4
        movaps   xmm2, [ecx + 0x10]
        shufps   xmm2, xmm2, 0x00
        mulps    xmm2, xmm3
        movaps   xmm5, [ecx + 0x20]
        shufps   xmm5, xmm5, 0x00
        mulps    xmm5, xmm1
        addps    xmm0, xmm2

        movaps   xmm2, [ecx]
        shufps   xmm2, xmm2, 0x55
        mulps    xmm2, xmm4
        addps    xmm0, xmm5
        movaps   xmm5, [ecx + 0x10]
        shufps   xmm5, xmm5, 0x55
        mulps    xmm5, xmm3
        movaps   xmm6, [ecx + 0x20]
        shufps   xmm6, xmm6, 0x55
        mulps    xmm6, xmm1
        addps    xmm2, xmm5

        movaps   xmm5, [ecx]
        shufps   xmm5, xmm5, 0xAA
        mulps    xmm5, xmm4
        addps    xmm2, xmm6
        movaps   xmm6, [ecx + 0x10]
        shufps   xmm6, xmm6, 0xAA
        mulps    xmm6, xmm3
        movaps   xmm7, [ecx + 0x20]
        shufps   xmm7, xmm7, 0xAA
        mulps    xmm7, xmm1

        mov      edx, [ebx + 0x0C]          /* the flags both have */
        addps    xmm5, xmm6
        and      edx, [ecx + 0x0C]
        movaps   xmm1, xmm0
        unpcklps xmm0, xmm2
        unpckhps xmm1, xmm2
        addps    xmm5, xmm7

        movlps   qword ptr [eax], xmm0
        movss    dword ptr [eax + 0x08], xmm5
        mov      [eax + 0x0C], edx
        shufps   xmm0, xmm5, 0x1E
        movaps   xmm2, [ecx + 0x30]
        movaps   [eax + 0x10], xmm0
        shufps   xmm2, xmm2, 0xA4
        movlps   qword ptr [eax + 0x20], xmm1
        movhps   qword ptr [eax + 0x28], xmm5
        shufps   xmm1, xmm5, 0x3E
        addps    xmm1, xmm2
        movaps   [eax + 0x30], xmm1
    }
""", """    const float *a = (const float *)matA, *b = (const float *)matB;
    float *d = (float *)dstMat, sums[4][3], pos[3];
    int row, col, flags = ((const int *)matA)[3] & ((const int *)matB)[3];
    for (row = 0; row < 4; row++)
        for (col = 0; col < 3; col++)
            sums[row][col] = a[row * 4] * b[col] + a[row * 4 + 1] * b[4 + col] + a[row * 4 + 2] * b[8 + col];
    for (col = 0; col < 3; col++)
        pos[col] = b[12 + col];
    for (row = 0; row < 4; row++)
        for (col = 0; col < 3; col++)
            d[row * 4 + col] = row == 3 ? sums[3][col] + pos[col] : sums[row][col];
    ((int *)d)[3] = flags;
    d[7] = sums[0][2];
    d[11] = sums[3][2];
    d[15] = sums[0][2] + pos[2];
"""),
    ],
    "src/renderware/src/plcore/bavector.c": [
        ("""    __asm {
        mov     eax, matrix
        movaps  xmm3, [eax]
        movaps  xmm4, [eax + 0x10]
        movaps  xmm5, [eax + 0x20]
        movaps  xmm6, [eax + 0x30]
        shufps  xmm3, xmm3, 0xa4
        mov     esi, pointIn
        shufps  xmm4, xmm4, 0xa4
        shufps  xmm5, xmm5, 0xa4
        shufps  xmm6, xmm6, 0xa4
        movss   xmm0, [esi]
        movss   xmm1, [esi + 4]
        movss   xmm2, [esi + 8]
        shufps  xmm0, xmm0, 0
        shufps  xmm1, xmm1, 0
        shufps  xmm2, xmm2, 0
        mulps   xmm0, xmm3
        mulps   xmm1, xmm4
        mulps   xmm2, xmm5
        addps   xmm0, xmm6
        addps   xmm2, xmm1
        addps   xmm2, xmm0
        mov     edi, pointOut
        movhlps xmm0, xmm2
        movlps  [edi], xmm2
        movss   [edi + 8], xmm0
    }
""", """    const float *m = (const float *)matrix, x = ((const float *)pointIn)[0], y = ((const float *)pointIn)[1],
                z = ((const float *)pointIn)[2];
    float out0 = (z * m[8] + y * m[4]) + (x * m[0] + m[12]);
    float out1 = (z * m[9] + y * m[5]) + (x * m[1] + m[13]);
    float out2 = (z * m[10] + y * m[6]) + (x * m[2] + m[14]);
    ((float *)pointOut)[0] = out0;
    ((float *)pointOut)[1] = out1;
    ((float *)pointOut)[2] = out2;
"""),
    ],
    # RenderWare's two copies of vertices with MMX registers, past the cache
    "src/renderware/driver/xbox/xb2drend.c": [
        ("""        __asm {
            mov     eax, numVertices
            mov     esi, vertices
            mov     ecx, eax
            mov     edi, moved
            shr     ecx, 1
            jz      lastVertex
        twoVertices:
            prefetchnta [esi + 40h]
            prefetchnta [esi + 60h]
            movq    mm0, [esi]
            movq    mm1, [esi + 08h]
            movq    mm2, [esi + 10h]
            movq    mm3, [esi + 18h]
            movq    mm4, [esi + 20h]
            movq    mm5, [esi + 28h]
            movq    mm6, [esi + 30h]
            movntq  [edi], mm0
            movntq  [edi + 08h], mm1
            movntq  [edi + 10h], mm2
            movntq  [edi + 18h], mm3
            movntq  [edi + 20h], mm4
            movntq  [edi + 28h], mm5
            movntq  [edi + 30h], mm6
            add     esi, 38h
            add     edi, 38h
            dec     ecx
            jnz     twoVertices
        lastVertex:
            and     eax, 1
            jz      done
            movq    mm0, [esi]
            movq    mm1, [esi + 08h]
            movq    mm2, [esi + 10h]
            mov     eax, [esi + 18h]
            movntq  [edi], mm0
            movntq  [edi + 08h], mm1
            movntq  [edi + 10h], mm2
            mov     [edi + 18h], eax
        done:
            emms
        }
""", "        memcpy(moved, vertices, numVertices * sizeof(RwIm2DVertex));\n"),
    ],
    "src/renderware/world/pipe/p2/xbox/xbvtxfmt.c": [
        ("""                __asm {
                    mov     eax, numVertices
                    lea     eax, [eax + eax * 2]
                    mov     esi, source
                    mov     ecx, eax
                    mov     edi, mem
                    shr     ecx, 1
                copy:
                    movq    mm0, [esi]
                    movntq  [edi], mm0
                    add     esi, 8
                    add     edi, 8
                    dec     ecx
                    jnz     copy
                    and     eax, 1
                    jz      done
                    mov     eax, [esi]
                    mov     [edi], eax
                done:
                    emms
                }
""", "                memcpy(mem, source, numVertices * sizeof(RwV3d));\n"),
    ],
    "src/camera/blendcamera.cpp": [("static inline float Dot4(const CVec4 *x, const CVec4 *y)\n",
                                      "static __forceinline float Dot4(const CVec4 *x, const CVec4 *y)\n")],
    "src/physics/partdamage.cpp": [
        # maxss(x, 0) then minss(.., 1): -0.0 -> +0.0 and NaN -> 0.0, as ClampF's C body (exact) does
        ("    clamped = fx->hitStrength < 0.0f ? 0.0f : (fx->hitStrength > 1.0f ? 1.0f : fx->hitStrength);\n",
         "    clamped = ClampF(fx->hitStrength, 0.0f, 1.0f);\n"),
    ],
    "src/cg1/math/intersection.cpp": [
        # movmskps takes the sign bit: -0.0 and negative NaNs count as outside, as in the asm
        ("                if (c[i][0] * px[k] + c[i][1] * py[k] + c[i][2] * pz[k] - pw[k] < 0.0f)\n",
         "                if (PortSignBit(c[i][0] * px[k] + c[i][1] * py[k] + c[i][2] * pz[k] - pw[k]))\n"),
        ("int FrustumTest(void *frustum, const void *corners)\n{\n    const float *f",
         "static inline bool PortSignBit(float v) { union { float f; unsigned u; } q; q.f = v; return (q.u >> 31) != 0; }"
         " int FrustumTest(void *frustum, const void *corners)\n{\n    const float *f"),
    ],
    "src/vehicle/hullcollision.cpp": [
        # the asm macro is a statement (`TRANSFORM_POINTS_ASM(..)` is written without a `;`); the C form needs one
        ("#define TRANSFORM_POINTS_ASM(m_, dst_, src_, count_, lbl_) TransformPointsSSE(m_, dst_, src_, count_)\n",
         "#define TRANSFORM_POINTS_ASM(m_, dst_, src_, count_, lbl_) TransformPointsSSE(m_, dst_, src_, count_);\n"),
    ],
    "src/traffic/trafficwreck.cpp": [
        # the one unguarded block: maths.h's Abs written out (fld / fabs / fstp on the variable)
        ("            __asm fld absLift\n            __asm fabs\n            __asm fstp absLift\n",
         "            { union { float f; unsigned u; } q; q.f = absLift; q.u &= 0x7fffffffu; absLift = q.f; }   // fabs\n"),
    ],
}


def _pad(orig, new):
    d = orig.count("\n") - new.count("\n")
    if d < 0:
        raise ValueError("substitution longer than the original: " + orig[:60])
    return new + "\n" * d


def noasm_text(text, rel):
    """The no-asm form of a src/ or include/ file's text (rel: path from the repo root, forward slashes)."""
    def guard(m):
        return m.group(1) + ("1" if m.group(2) else "0") + " /*noasm: defined(_M_IX86)*/" + m.group(3)
    new = GUARD_RE.sub(guard, text)
    for orig, rep in SUBST.get(rel, ()):
        n = new.count(orig)
        if n != 1:
            raise RuntimeError(f"portnoasm: {rel}: substitution found {n} times (src changed?): {orig[:80]!r}")
        new = new.replace(orig, _pad(orig, rep))
    return new


def _strip_comments(line, in_block):
    out = []
    i = 0
    while i < len(line):
        if in_block:
            j = line.find("*/", i)
            if j < 0:
                return "".join(out), True
            i, in_block = j + 2, False
            continue
        if line.startswith("//", i):
            break
        if line.startswith("/*", i):
            in_block = True
            i += 2
            continue
        if line[i] == '"':
            j = i + 1
            while j < len(line) and line[j] != '"':
                j += 2 if line[j] == "\\" else 1
            out.append('""')
            i = j + 1
            continue
        out.append(line[i])
        i += 1
    return "".join(out), in_block


def live_asm(text):
    """[(line number, line)] of `__asm` code lines outside comments and outside `#if 0` regions (other conditions
    count as live on both branches)."""
    out = []
    stack = []          # per #if frame: (state of this branch: 'off' / 'on' / '?', taken-before)
    in_block = False
    for k, raw in enumerate(text.split("\n"), 1):
        code, in_block = _strip_comments(raw, in_block)
        s = code.strip()
        m = re.match(r"#\s*(if|ifdef|ifndef|elif|else|endif)\b(.*)", s)
        if m:
            kw, cond = m.group(1), m.group(2).strip()
            if kw in ("if", "ifdef", "ifndef"):
                st = "off" if kw == "if" and cond == "0" else "on" if kw == "if" and cond == "1" else "?"
                stack.append([st, st == "on"])
            elif kw == "elif" and stack:
                st = "off" if stack[-1][1] or cond == "0" else "on" if cond == "1" else "?"
                stack[-1] = [st, stack[-1][1] or st == "on"]
            elif kw == "else" and stack:
                prev = stack[-1][0]
                st = "off" if stack[-1][1] else ("on" if prev == "off" else "?")
                stack[-1] = [st, True]
            elif kw == "endif" and stack:
                stack.pop()
            continue
        if any(f[0] == "off" for f in stack):
            continue
        if ASM_RE.search(code):
            out.append((k, raw.rstrip()))
    return out


def files():
    out = []
    for top in ("src", "include"):
        for p in sorted(glob.glob(os.path.join(ROOT, top, "**", "*.*"), recursive=True)):
            if p.endswith((".cpp", ".h", ".inc", ".hpp", ".c")) and not os.path.basename(p).startswith("_variant_"):
                out.append(p)
    # rwatimer.c (rdtsc) is replaced as a whole by port/src/renderware/audio/core/rwatimer.c
    return [p for p in out if rel_of(p) != "src/renderware/audio/core/rwatimer.c"]


def rel_of(p):
    return os.path.relpath(p, ROOT).replace("\\", "/")


def scan(verbose=False):
    """(files with asm, original asm lines, live asm lines after the transform, odd guards)."""
    nfiles = norig = 0
    live = []
    odd = []
    for p in files():
        text = open(p, encoding="utf-8", errors="replace").read()
        if not ASM_RE.search(text):
            continue
        rel = rel_of(p)
        orig = live_asm(text.replace("defined(_M_IX86)", "1"))       # all asm lines (guards taken on x86)
        lines_all = [ln for ln in orig]
        nfiles += bool(lines_all)
        norig += len(lines_all)
        for line in text.split("\n"):
            if ANY_GUARD_RE.search(line) and line.lstrip().startswith("#") and not GUARD_RE.match(line):
                odd.append((rel, line.strip()))
        after = live_asm(noasm_text(text, rel))
        live += [(rel, k, l) for k, l in after]
        if verbose:
            print(f"{len(lines_all):4d} -> {len(after):3d}  {rel}")
    return nfiles, norig, live, odd


def write_headers():
    """build/port/xinc_noasm/<path under include/>: every include/ header whose no-asm form differs."""
    n = 0
    for p in files():
        rel = rel_of(p)
        if not rel.startswith("include/"):
            continue
        text = open(p, encoding="utf-8", errors="replace").read()
        new = noasm_text(text, rel)
        out = os.path.join(XINC, rel[len("include/"):])
        if new == text:
            if os.path.exists(out):
                os.remove(out)
            continue
        new = '#line 1 "%s"\n' % p.replace("\\", "/") + new
        os.makedirs(os.path.dirname(out), exist_ok=True)
        if not os.path.exists(out) or open(out, encoding="utf-8").read() != new:
            with open(out, "w", encoding="utf-8") as f:
                f.write(new)
        n += 1
    return n


DIFF_DIR = os.path.join(ROOT, "tools", "portnoasm_diff")
DIFF_OUT = os.path.join(ROOT, "build", "port", "noasm_diff")
DIRECTIVE_RE = re.compile(r"^@(FUNC|GUARD|GUARDUP|BLOCK) (\S+) (.+)@$", re.M)
GUARD_START_RE = re.compile(r"\s*#\s*if\s+(?:!?defined\(_M_IX86\)|[01] /\*noasm)")


def _extract(kind, rel, rx, noasm):
    """The lines a directive names, from the file as it is (config A) or its no-asm form (B). The positions come
    from the original text; the transform keeps line numbers, so they hold for both."""
    text = open(os.path.join(ROOT, rel), encoding="utf-8", errors="replace").read()
    lines = text.split("\n")
    tl = noasm_text(text, rel).split("\n") if noasm else lines
    assert len(tl) == len(lines), rel
    start = next((i for i, l in enumerate(lines) if re.search(rx, l)), None)
    if start is None:
        raise RuntimeError(f"portnoasm --diff: {rel}: no line matches {rx!r}")
    if kind == "FUNC":
        end = next(i for i in range(start, len(lines)) if lines[i].rstrip() == "}")
    elif kind in ("GUARD", "GUARDUP"):
        # GUARD: the first guard at or after the regex line; GUARDUP: the last one at or before it
        rng = range(start, len(lines)) if kind == "GUARD" else range(start, -1, -1)
        start = next(i for i in rng if GUARD_START_RE.match(lines[i]))
        depth, end = 0, start
        for end in range(start, len(lines)):
            m = re.match(r"\s*#\s*(if|ifdef|ifndef|endif)\b", lines[end])
            if m:
                depth += 1 if m.group(1) != "endif" else -1
                if depth == 0:
                    break
    else:   # BLOCK: the run of `__asm` lines after the regex line
        start += 1
        end = start
        while end + 1 < len(lines) and lines[end + 1].lstrip().startswith("__asm"):
            end += 1
    body = "\n".join(tl[start:end + 1])
    body = EXTERN_INLINE_FIX.sub("inline", body)
    return f'#line {start + 1} "{rel}"\n{body}\n'


EXTERN_INLINE_FIX = re.compile(r"\bextern\s+inline\b")
GAME_ENV = False      # --game-fpenv: run the kernels in the game's floating-point environment (x87 PC 24, DAZ, FTZ)


def diff(samples, only):
    """Build and run the differential test: kernels.inc twice (A: the asm as it is; B: the no-asm transform), each in
    its own namespace and include path, with the port's compiler and flags, linked with main.cpp."""
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import subprocess
    import portbuild
    os.makedirs(DIFF_OUT, exist_ok=True)
    write_headers()
    template = open(os.path.join(DIFF_DIR, "kernels.inc"), encoding="utf-8").read()
    objs = []
    for cfg in ("A", "B"):
        body = DIRECTIVE_RE.sub(lambda m: _extract(m.group(1), m.group(2), m.group(3), cfg == "B"), template)
        # the namespace closes before the table, which is extern "C" under a per-configuration name
        body = body.replace('extern "C" const KernelRow KERNELS[]',
                            "}\nusing namespace %s;\n" % cfg + f'extern "C" const KernelRow KERNELS_{cfg}[]')
        src = ("// generated by tools/portnoasm.py --diff (config %s)\n" % cfg +
               "#include <xmmintrin.h>\n#include <math.h>\n#include <string.h>\n#include \"core/defs.h\"\n"
               "namespace %s {\n#include \"core/maths.h\"\n#include \"core/vec4.h\"\n#include \"core/matrix.h\"\n"
               "#include \"core/ftoi.h\"\n" % cfg + body)
        path = os.path.join(DIFF_OUT, f"kern_{cfg.lower()}.cpp")
        with open(path, "w", encoding="utf-8") as f:
            f.write(src)
        portbuild.NOASM = cfg == "B"
        env, cl, _ = portbuild.find_vs()
        obj = os.path.join(DIFF_OUT, f"kern_{cfg.lower()}.obj")
        r = subprocess.run([cl, *portbuild.FLAGS, "/EHsc", path, f"/Fo{obj}"], env=env, capture_output=True,
                           text=True, timeout=300, cwd=DIFF_OUT)
        if r.returncode:
            print((r.stdout + r.stderr)[-4000:])
            return 1
        objs.append(obj)
    portbuild.NOASM = False
    env, cl, _ = portbuild.find_vs()
    msvc = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(cl))))
    kits = r"C:\Program Files (x86)\Windows Kits\10"
    kver = sorted(os.listdir(os.path.join(kits, "Lib")))[-1]
    env["LIB"] = ";".join([os.path.join(msvc, "lib", "x86"), os.path.join(kits, "Lib", kver, "ucrt", "x86"),
                           os.path.join(kits, "Lib", kver, "um", "x86")])
    exe = os.path.join(DIFF_OUT, "noasm_diff.exe")
    r = subprocess.run([cl, *[f for f in portbuild.FLAGS if f not in ("/c", "/TP")], "/EHsc",
                        os.path.join(DIFF_DIR, "main.cpp"),
                        *objs, f"/Fe{exe}"], env=env, capture_output=True, text=True, timeout=300, cwd=DIFF_OUT)
    if r.returncode:
        print((r.stdout + r.stderr)[-4000:])
        return 1
    r = subprocess.run([exe, str(samples), only or "-"] + (["game"] if GAME_ENV else []), capture_output=True,
                       text=True, timeout=900)
    print(r.stdout + r.stderr)
    with open(os.path.join(DIFF_OUT, "report.txt"), "w", encoding="utf-8") as f:
        f.write(r.stdout)
    return r.returncode


_VS = None
# clang targets for the completeness check: 32-bit Windows ARM (32-bit pointers like the port, Windows headers work),
# 64-bit Windows ARM, and wasm32 (the pc-port-future.md "Other platforms" route)
TRIPLES = {"arm": "thumbv7-pc-windows-msvc", "arm64": "aarch64-pc-windows-msvc", "wasm32": "wasm32-unknown-unknown"}
ASM_ERR_RE = re.compile(r"MS-style inline assembly|'naked' attribute is not supported")
CLANG_ERR_RE = re.compile(r"^(.*?)\((\d+),(\d+)\):\s*(?:fatal )?error:\s*(.*)$")


def _tu_command(rel, noasm, mode):
    """(cmd, env) for one src/ TU as portbuild compiles it (override / transform / defines), for clang-cl aarch64
    syntax-only (mode 'arm64') or MSVC preprocess-only (mode 'pp')."""
    import portbuild
    if noasm:
        portbuild.set_noasm()
    else:
        portbuild.NOASM = False
        portbuild.XSRC = os.path.join(ROOT, "build", "port", "xsrc")
    # transforms go to a scratch xsrc so the build's own copies are not touched
    portbuild.XSRC = os.path.join(ROOT, "build", "port", "xsrc_check_" + ("noasm" if noasm else "default"))
    global _VS
    if _VS is None:
        _VS = portbuild.find_vs()
    env, cl, clang = _VS
    src = os.path.join(ROOT, "port", "src", rel)
    override = os.path.exists(src)
    if not override:
        src = os.path.join(ROOT, "src", rel)
    src, extra = portbuild.transformed(src, rel)
    if override and "PORT_ORIGINAL_TU" in open(src, encoding="utf-8", errors="replace").read():
        orig, oextra = portbuild.transformed(os.path.join(ROOT, "src", rel), rel[:-4] + ".orig.cpp")
        extra = extra + oextra + ['/DPORT_ORIGINAL_TU="%s"' % orig.replace("\\", "/")]
    defs = [f for f in portbuild.FLAGS if f.startswith("/D")] + portbuild.SRC_DEFINES
    if mode != "pp":
        clang = os.path.join(os.path.dirname(clang), "clang-cl.exe")
        # (a non-Windows triple does not read %INCLUDE%: the same directories as -I)
        inc = [] if "windows" in TRIPLES[mode] else ["-I" + d for d in env["INCLUDE"].split(";") if d]
        cmd = [clang, "--target=" + TRIPLES[mode], "/nologo", "/TP", "/std:c++14", "/Zc:wchar_t-", "/Zs",
               "-fms-compatibility", "-fms-extensions", "-Wno-everything", "-ferror-limit=0", *defs, *extra, *inc,
               src]
    else:
        cmd = [cl, *[f for f in portbuild.FLAGS if f not in ("/c",)], *portbuild.SRC_DEFINES, *extra, "/E", src]
    return cmd, env


def check_tus(mode, noasm, jobs, filters):
    """Every src/ TU in one configuration: mode 'arm64' = clang-cl --target=aarch64 -fsyntax-only, counting
    MS-style inline-asm errors (and the other non-x86 errors, by message); mode 'pp' = MSVC /E, counting `__asm`
    tokens in the preprocessed text. Writes build/reports/portnoasm_<mode>_<config>.tsv."""
    import concurrent.futures
    import collections
    import subprocess
    import portbuild
    units = portbuild.tus(filters)

    # the transforms write files: build every command up front (single-threaded) so the workers only read
    cmds = {rel: _tu_command(rel, noasm, mode) for rel in units}
    if mode == "pp" and not filters:
        # the port's own sources too (they include the game headers): as portbuild.compile_path compiles them
        env, cl, _ = _VS
        for p, name in portbuild.port_sources():
            rel = "port/" + os.path.relpath(p, os.path.join(ROOT, "port")).replace("\\", "/")
            cmds[rel] = ([cl, *[f for f in portbuild.FLAGS if f != "/c"], "/EHsc", *portbuild.dep_flags(), "/E", p],
                         env)
            units.append(rel)
    own = collections.defaultdict(set)      # pp: TU -> project files with asm tokens
    sysfiles = collections.Counter()        # pp: system header -> asm tokens (summed over TUs)

    def one(rel):
        cmd, env = cmds[rel]
        try:
            r = subprocess.run(cmd, env=env, capture_output=True, text=True, errors="replace", timeout=600,
                               cwd=os.path.join(ROOT, "build", "port"))
        except subprocess.TimeoutExpired:
            return rel, -1, [], 0
        if mode == "pp":
            # `__asm` tokens of the preprocessed text, by the file the `#line` markers name: the project's own
            # (src/, include/, port/, build/port/) count; the Windows SDK's x86 inline functions (winnt.h's
            # MemoryBarrier & co.) are reported apart, as `sys`
            n = 0
            cur = ""
            root = ROOT.replace("\\", "/").lower()
            for line in r.stdout.split("\n"):
                if line.startswith("#line"):
                    m = re.match(r'#line\s+\d+\s+"(.*)"', line)
                    if m:
                        cur = m.group(1).replace("\\\\", "/").replace("\\", "/").lower()
                    continue
                if "_asm" in line:
                    k = len(re.findall(r"\b__asm\b|\b_asm\b", line))
                    if k:
                        if cur.startswith(root):
                            n += k
                            own[rel].add(cur[len(root) + 1:])
                        else:
                            sysfiles[cur.rsplit("/", 1)[-1]] += k
            errs = [l for l in r.stderr.split("\n") if " error " in l]
            return rel, r.returncode, errs, n
        errs = []
        for line in (r.stdout + r.stderr).split("\n"):
            m = CLANG_ERR_RE.match(line.strip())
            if m:
                errs.append((m.group(1), int(m.group(2)), m.group(4)))
        nasm = sum(1 for e in errs if ASM_ERR_RE.search(e[2]))
        return rel, r.returncode, errs, nasm

    with concurrent.futures.ThreadPoolExecutor(jobs) as ex:
        res = list(ex.map(one, units))
    cfg = "noasm" if noasm else "default"
    out = os.path.join(ROOT, "build", "reports", f"portnoasm_{mode}_{cfg}.tsv")
    os.makedirs(os.path.dirname(out), exist_ok=True)
    cats = collections.Counter()
    cat_tus = collections.defaultdict(set)
    where = collections.Counter()
    total_asm = 0
    with open(out, "w", encoding="utf-8") as f:
        f.write("tu\texit\tasm\terrors\tfirst_error\n")
        for rel, rc, errs, nasm in res:
            total_asm += nasm
            if mode != "pp":
                first = next(("%s:%d %s" % (os.path.basename(e[0]), e[1], e[2]) for e in errs), "")
                for fpath, line, msg in errs:
                    key = re.sub(r"'[^']*'", "'X'", msg)[:90]
                    cats[key] += 1
                    cat_tus[key].add(rel)
                    fp = fpath.replace("\\", "/")
                    root = ROOT.replace("\\", "/") + "/"
                    where[fp[len(root):] if fp.lower().startswith(root.lower()) else fp] += 1
            else:
                first = errs[0][:200] if errs else ""
            f.write(f"{rel}\t{rc}\t{nasm}\t{len(errs)}\t{first}\n")
    kind = "MS-style inline-asm errors" if mode != "pp" else "`__asm` tokens in the preprocessed text"
    print(f"portnoasm {mode} ({cfg}): {len(res)} TUs, {total_asm} {kind} in "
          f"{sum(1 for r in res if r[3])} TUs -> {os.path.relpath(out, ROOT)}")
    if mode == "pp":
        bad = [(rel, rc, errs) for rel, rc, errs, _ in res if rc]
        print(f"  {len(bad)} TUs failed to preprocess" + "".join(f"\n    {r} {e[:1]}" for r, _, e in bad[:10]))
        files = collections.Counter(f for fs in own.values() for f in fs)
        print(f"  project files with asm tokens (TUs that include them): " +
              (", ".join(f"{f} ({n})" for f, n in files.most_common(20)) or "none"))
        print(f"  system headers (not counted; summed over TUs): " +
              ", ".join(f"{f} {n}" for f, n in sysfiles.most_common(8)))
    if mode != "pp":
        print(f"  other errors: {sum(cats.values()) - total_asm} in {sum(1 for r in res if r[2])} TUs; top kinds:")
        for key, n in cats.most_common(30):
            print(f"    {n:6d} {len(cat_tus[key]):4d} TUs  {key}")
        print("  top files the errors are in:")
        for p, n in where.most_common(25):
            print(f"    {n:6d}  {p}")
    return total_asm


def main():
    args = sys.argv[1:]
    if "--clang" in args or "--pp" in args:
        mode = args[args.index("--clang") + 1] if "--clang" in args else "pp"
        noasm = "--default" not in args
        jobs = int(args[args.index("--jobs") + 1]) if "--jobs" in args else 8
        filters = [a for a in args if not a.startswith("--") and not a.isdigit() and a not in TRIPLES]
        sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
        if noasm:
            write_headers()
        n = check_tus(mode, noasm, jobs, filters)
        return 1 if n and noasm else 0
    if "--diff" in args:
        global GAME_ENV
        GAME_ENV = "--game-fpenv" in args
        rest = [a for a in args if a not in ("--diff", "--game-fpenv")]
        samples = int(rest[0]) if rest and rest[0].isdigit() else 200000
        only = next((a for a in rest if not a.isdigit()), None)
        return diff(samples, only)
    if "--headers" in args:
        print(f"portnoasm: {write_headers()} headers in build/port/xinc_noasm/")
        return 0
    nfiles, norig, live, odd = scan("-v" in args)
    print(f"portnoasm: {norig} asm lines in {nfiles} files; {len(live)} live after the no-asm transform")
    for rel, k, l in live:
        print(f"  {rel}:{k}: {l.strip()[:100]}")
    for rel, l in odd:
        print(f"  odd guard {rel}: {l}")
    return 1 if (live or odd) and "--check" in args else 0


if __name__ == "__main__":
    sys.exit(main())
