// CVec4: the game's 16-byte-aligned SSE vector (x, y, z, w), also used for positions,
// directions, colours and quaternions.
//
// Every method is a header inline. Callers normally inline them; a few big callers ran out of
// inlining budget and call the out-of-line copies, which sit at 0x11540-0x116D5 (see
// src/core/vec4.cpp). Layout and codegen rules (docs/research/pilot-core.md):
// - Some operators are inline asm (operator-); naming `this` in the asm forces `this` into
//   memory, so the out-of-line copy takes it on the stack.
// - The union of __m128 and four floats matters: copying a CVec4 (`return *this;`, or a named
//   local whose floats were written) is a memberwise union copy, i.e. four integer moves, while
//   assigning the __m128 directly (`r.v = ...; return r;`) is forwarded into the return slot as
//   one movaps.
// - A float scale is copied to a local before its address is taken (`float t = s;
//   _mm_load1_ps(&t)`). That keeps s in XMM0 and gives the `lea reg,[t]; movss xmm0,[reg]`
//   splat seen throughout the game.
// - operator= and operator*= return by value, not by reference.
#ifndef CORE_VEC4_H
#define CORE_VEC4_H

#include <xmmintrin.h>
#include "core/maths.h"

// 1.0f splatted by Normalise through its address, so every module that uses Normalise gets its
// own .rdata copy (internal linkage); the copy used by the out-of-line Normalise is 0x003832AC.
#if defined(CORE_CONSTS_MATHCONSTS_H) && !defined(CORE_CONSTS_UNITSCALE_H)
// (q21x) The game's file has no krUnitScale (thirteen files of cg1/): it must not get one from here, the file's own constants stand in its place.
#define kVec4OneSS      _mm_set_ss(1.0f)
#define kVec4ZeroLenSq  2.3283064e-10f
#elif defined(B3_HEADER_CONSTS) || defined(CORE_CONSTS_MATHCONSTS_H)
// (q1x, q6x: also in a file that includes the game's header constants itself) The game's name for it is krUnitScale: 0x3832AC is dword 15 of its file's header constants, the lone 1.0 behind the maths constants.
#include "core/consts/unitscale.h"
#define kVec4One        krUnitScale
#define kVec4ZeroLenSq  2.3283064e-10f      // a literal: 0x3B191C is in the pool, no file has a copy of its own
#else
const float kVec4One = 1.0f;
#endif
#ifndef kVec4OneSS
#define kVec4OneSS      _mm_load1_ps(&kVec4One)
#endif

struct __declspec(align(16)) CVec4
{
    union {
        __m128 v;
        struct { float x, y, z, w; };
    };

    CVec4() {}
    CVec4(__m128 m) { v = m; }

    float GetX() const { return x; }                        // 0x00011540
    float GetY() const { return y; }                        // 0x00011550
    void  SetY(float a) { y = a; }                          // 0x00011560

    // 0x00011570: negation in inline asm. The asm names `this`, so the out-of-line copy takes it on
    // the stack (ret 4); the return slot still gets an LTCG register (EAX), and the copy-out of r
    // is compiler code (four integer moves). Inlined, `this` is spilled to a stack slot first
    // (see 0x11900).
    CVec4 operator-() const
    {
#if defined(_M_IX86)
        int sign = 0x80000000;
        CVec4 r;
        __asm {
            mov     esi, this
            movss   xmm0, sign
            shufps  xmm0, xmm0, 0
            xorps   xmm0, [esi]
            movaps  r, xmm0
        }
        return r;
#else
        CVec4 r;
        r.v = _mm_xor_ps(_mm_set1_ps(-0.0f), v);
        return r;
#endif
    }

    // 0x000115C0
    CVec4 operator*=(float s)
    {
        float t = s;
        v = _mm_mul_ps(v, _mm_load1_ps(&t));
        return *this;
    }

    // 0x00011610
    CVec4 operator*(float s) const
    {
        float t = s;
        CVec4 r;
        r.v = _mm_mul_ps(v, _mm_load1_ps(&t));
        return r;
    }

    // 0x00011640: scales all four lanes by 1/|xyz|.
    void Normalise()
    {
        __m128 sq = _mm_mul_ps(v, v);
        __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
        __m128 len = _mm_add_ss(sq, yzwx);
        __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
        len = _mm_add_ss(len, zwxy);
        len = _mm_sqrt_ss(len);
        __m128 inv = _mm_div_ss(kVec4OneSS, len);
        v = _mm_mul_ps(v, _mm_shuffle_ps(inv, inv, 0));
    }

    // 0x000116A0
    CVec4 operator=(const CVec4 &o)
    {
        v = o.v;
        return *this;
    }

    float GetZ() const { return z; }                        // 0x000116D0
    // No out-of-line copy found. (i1p) `s.GetY() * s.GetY()` is not `s.y * s.y` to VC 7.1: each by-value result is a
    // value of its own, which adds register copies and changes the homes (0x11D90, 0x17E490).
    float GetW() const { return w; }
    void  SetX(float a) { x = a; }                          // no out-of-line copy found, like SetY
    void  SetZ(float a) { z = a; }

    // 0x00013BD0 (app_001): this in ECX, o pushed, return slot in EAX (ret 4). Returns by value,
    // like operator*=.
    CVec4 operator+=(const CVec4 &o)
    {
        v = _mm_add_ps(v, o.v);
        return *this;
    }

    // 0x00013C10 (app_001): |xyz| (this in EAX, result in XMM0).
    float Length() const
    {
        __m128 sq = _mm_mul_ps(v, v);
        __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
        __m128 len = _mm_add_ss(sq, yzwx);
        __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
        CVec4 t;
        t.v = _mm_add_ss(len, zwxy);
        t.v = _mm_sqrt_ss(t.v);
        float r;
        _mm_store_ss(&r, t.v);
        return r;
    }

    // 0x00013C60 (app_001): xyz dot product (this in ECX, o in EAX, result in XMM0). m43x: a caller-pop call: 0x118410 carries the pop of the
    // cdecl call before over two calls of Dot (0x118B87, 0x118B98), which a thiscall callee would end. Perhaps a free function originally.
    float __cdecl Dot(const CVec4 &o) const
    {
        __m128 sq = _mm_mul_ps(v, o.v);
        __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
        __m128 len = _mm_add_ss(sq, yzwx);
        __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
        len = _mm_add_ss(len, zwxy);
        float r;
        _mm_store_ss(&r, len);
        return r;
    }

    // 0x0002C0D0: Normalise that also returns the length (this in EAX, length in XMM0; 54 callers
    // across the game). A header inline the game never expands (defined below the class): an out-of-line
    // COMDAT, so no caller keeps an XMM register across the call (esc175). Out-of-line copy marked in
    // src/gamemodes/gamemodes_016.cpp.
    float NormaliseLength();

    // 0x000328B0 (render_005): componentwise *=, returning a copy (this in ECX, o pushed, return
    // slot in EAX, ret 4). The member form matters: a free function gives a caller-pop `ret`.
    CVec4 operator*=(const CVec4 &o)
    {
        v = _mm_mul_ps(v, o.v);
        return *this;
    }

    // 0x000FF030: fast normalise with the rsqrtss estimate, returning the inverse length (this in
    // EAX, result in XMM0). Defined in src/net/net_019.cpp.
    float NormaliseFast();

    // 0x000458C0: divides by s in place, returning a copy (this in ECX, s in XMM0, return slot in EAX).
    // Defined in src/render/render_022.cpp. A member: its caller sets the return slot up before `this` (0x459C0).
    CVec4 operator/=(float s);

    // 0x000BFB10 (carstats, W4D): componentwise -=, returning a copy (this in ECX, o pushed,
    // return slot in EAX, ret 4); the counterpart of operator+=.
    CVec4 operator-=(const CVec4 &o)
    {
        v = _mm_sub_ps(v, o.v);
        return *this;
    }

    // Componentwise product.
    CVec4 operator*(const CVec4 &o) const
    {
        CVec4 r;
        r.v = _mm_mul_ps(v, o.v);
        return r;
    }

    CVec4 operator+(float s) const
    {
        float t = s;
        CVec4 r;
        r.v = _mm_add_ps(v, _mm_load1_ps(&t));
        return r;
    }
};

// 0x0002C0D0 CVec4::NormaliseLength: the same body as Normalise plus the length stored through a float local.
// esc229: was a plain member in gamemodes_016.cpp while every caller's harness used this COMDAT form
// (harness/common/normaliselength.h, esc175); the final link then knew its real clobbers (XMM0-3) and kept
// XMM4-6 live across the call (0x164480, 0x1A7600, 0x1A8220; linkctx.py kind 1).
inline __declspec(noinline) float CVec4::NormaliseLength()
{
    __m128 sq = _mm_mul_ps(v, v);
    __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
    __m128 len = _mm_add_ss(sq, yzwx);
    __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
    len = _mm_add_ss(len, zwxy);
    len = _mm_sqrt_ss(len);
    float length;
    _mm_store_ss(&length, len);
    __m128 inv = _mm_div_ss(kVec4OneSS, len);
    v = _mm_mul_ps(v, _mm_shuffle_ps(inv, inv, 0));
    return length;
}

// ---------------------------------------------------------------------------------------------
// Free helpers (from the vehicle wave; carentity.h).

// a + b. Kept a by-value helper: accumulating through it (`m_force = Vec4Add(m_force, f)`) keeps
// the store ahead of later loads from the same object, as in 0x106500; a direct
// `m_force.v = _mm_add_ps(...)` lets VC hoist them (wave1-audio-vehicle-camera.md rule 2).
inline CVec4 Vec4Add(const CVec4 &a, const CVec4 &b)
{
    CVec4 r;
    r.v = _mm_add_ps(a.v, b.v);
    return r;
}

inline CVec4 Vec4Sub(const CVec4 &a, const CVec4 &b)
{
    CVec4 r;
    r.v = _mm_sub_ps(a.v, b.v);
    return r;
}

// 0x000328F0 (render_005): a x b with SSE shuffles, a.yzx * b.zxy - a.zxy * b.yzx (w = 0).
inline CVec4 Vec4Cross(const CVec4 &a, const CVec4 &b)
{
    __m128 a1 = _mm_shuffle_ps(a.v, a.v, 0xC9);
    __m128 b1 = _mm_shuffle_ps(b.v, b.v, 0xD2);
    __m128 a2 = _mm_shuffle_ps(a1, a1, 0xC9);
    __m128 b2 = _mm_shuffle_ps(b1, b1, 0xD2);
    CVec4 r;
    r.v = _mm_sub_ps(_mm_mul_ps(a1, b1), _mm_mul_ps(a2, b2));
    return r;
}

// 0x00038BC0 (render_008): |v.xyz|^2 (the same sum as Normalise, through a stack slot; v in EAX,
// result in XMM0).
inline float LengthSq(const CVec4 &v)
{
    __m128 sq = _mm_mul_ps(v.v, v.v);
    __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
    __m128 len = _mm_add_ss(sq, yzwx);
    __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
    len = _mm_add_ss(len, zwxy);
    float lenSq;
    _mm_store_ss(&lenSq, len);
    return lenSq;
}

// |v.xyz|^2 below 2^-32.
#ifndef kVec4ZeroLenSq
const float kVec4ZeroLenSq = 2.3283064e-10f;    // 0x003B191C (pool)
#endif

// 0x0003B060 (render_011): true when |v.xyz|^2 is (nearly) zero (v in EAX, callers test AL; 19
// callers). A header inline: 0x3B0B0's module (skids) inlines it (0x3B4C1).
inline bool IsNearZero(const CVec4 &v)
{
    __m128 sq = _mm_mul_ps(v.v, v.v);
    __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
    __m128 len = _mm_add_ss(sq, yzwx);
    __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
    len = _mm_add_ss(len, zwxy);
    float lenSq;
    _mm_store_ss(&lenSq, len);
    if (lenSq < kVec4ZeroLenSq)
        return true;
    return false;
}

// a + (b - a) * t in SSE inline asm (from the HUD pilot). The HUD code spills both addresses to
// stack slots (b's first) and reloads them into ESI/EDI. Referencing the parameters directly in
// the asm (as references or as pointers) lets VC fold a constant address into `mov esi, imm`;
// going through pointer locals reproduces the spill. This form is only ever inlined: the 19 game
// sites that call the out-of-line copy 0x340E0 use LerpCall below (esc383; esc380's dead
// `__asm mov eax, a/b` pin here gave that copy's stack a/b but cost two inlined users one slot each
// and left pa/pb copied out of the parameter slots).
// Other source forms of the same asm: LerpDirect (operands named in the asm; math_001, game_010,
// C_vt_003AB368) and LerpSpillA (only `a` through a pointer local; C_vt_003AB500).
// esc679: __forceinline (the whole-program link called it twice from 0x16F400).
__forceinline CVec4 Lerp(const CVec4 &a, const CVec4 &b, float t)
{
#if defined(_M_IX86)
    const CVec4 *pb = &b;
    const CVec4 *pa = &a;
    CVec4 r;
    __asm
    {
        mov     esi, pa
        mov     edi, pb
        movaps  xmm0, [edi]
        subps   xmm0, [esi]
        movss   xmm1, t
        shufps  xmm1, xmm1, 0
        mulps   xmm0, xmm1
        addps   xmm0, [esi]
        movaps  r, xmm0
    }
    return r;
#else
    CVec4 r;
    r.v = _mm_add_ps(_mm_mul_ps(_mm_sub_ps(b.v, a.v), _mm_set1_ps(t)), a.v);
    return r;
#endif
}

// esc383: the out-of-line Lerp, 0x340E0 (render_007), for the game's 19 call sites that do not inline
// it (render_007 0x34130 x5, hud_010 0x542D0 x2, hud_012 0x57FA0, game_010 0x5B670/0x5C380 x2 each,
// C_vt_003AB530 0xC6720, C_vt_003AB500 0xE8A70, carstats 0xC0960 x4, C_vt_003AA0C4 0x15D340). Its body
// is the direct form: the asm names the reference parameters, which keeps a/b on the stack with the
// result slot in EAX and reads [ebp+8]/[ebp+0xc] straight into ESI/EDI, as the game's copy does
// (harness MATCH). noinline: the direct form is small enough that VC inlines it otherwise (0xE8A70 97).
inline __declspec(noinline) CVec4 LerpCall(const CVec4 &a, const CVec4 &b, float t)
{
#if defined(_M_IX86)
    CVec4 r;
    __asm
    {
        mov     esi, a
        mov     edi, b
        movaps  xmm0, [edi]
        subps   xmm0, [esi]
        movss   xmm1, t
        shufps  xmm1, xmm1, 0
        mulps   xmm0, xmm1
        addps   xmm0, [esi]
        movaps  r, xmm0
    }
    return r;
#else
    return Lerp(a, b, t);
#endif
}

// Unit axes and the origin (were declared in assets/skin.h and cg1/childgroup.h).
extern const CVec4 g_vecX;              // 0x003F8110
extern const CVec4 g_vecY;              // 0x003F8120
extern const CVec4 g_vecZ;              // 0x003F8130
extern CVec4 g_vecOrigin;               // 0x004A1F70

#endif
