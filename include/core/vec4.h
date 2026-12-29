// CVec4: the game's 16-byte-aligned SSE vector (x, y, z, w), also used for positions,
// directions, colours and quaternions. For a position or a direction w means nothing: the lengths, the dot product and
// TransformPoint (core/matrix.h) use x, y and z only, while +, - and * work on all four.
// How the sums of three are made: _mm_shuffle_ps(a, a, 0x39) turns the lanes by one (x y z w becomes y z w x), so that y and then
// z come to the front, where the _ss instructions add them up.
//
// Most methods are header inlines. Some callers expand them, others call the game's separate copies (Normalise is called from 168
// places), which sit at 0x11540-0x116D5 (src/core/vec4.cpp) and where the address beside a method says. NormaliseLength,
// NormaliseFast and operator/= are functions to call; the files in which the game expands NormaliseFast (net/networkplayer,
// audio/trackaudio, vehicle/crashdirector, world/markerboard) have it written out.
// What must stay as it is, because the game's code shows it (docs/research/pilot-core.md):
// - the union of __m128 and four floats: `return *this;` copies four integers, `r.v = ...; return r;`
//   one SSE register;
// - a float scale is copied to a local before its address is taken (`float t = s; _mm_load1_ps(&t)`);
// - operator= and operator*= return by value, not by reference;
// - operator- is inline asm.
#ifndef CORE_VEC4_H
#define CORE_VEC4_H

#include <xmmintrin.h>
#include "core/maths.h"

// The 1.0f that Normalise divides by the length. It is a constant with an address, so every file that uses Normalise gets
// its own copy; the separate copy of Normalise reads 0x003832AC.
#if defined(CORE_CONSTS_MATHCONSTS_H) && !defined(CORE_CONSTS_UNITSCALE_H)
// Thirteen files of cg1/ have no krUnitScale in the game; they must not get one from here.
#define kVec4OneSS      _mm_set_ss(1.0f)
#define kVec4ZeroLenSq  2.3283064e-10f
#elif defined(B3_HEADER_CONSTS) || defined(CORE_CONSTS_MATHCONSTS_H)
// It is krUnitScale: 0x3832AC is the lone 1.0 behind the maths constants of its file's header constants.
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

    // 0x00011570: negation, inline asm in the original too.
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

    // 0x00011640: scales all four lanes by 1/|xyz|. A vector of length zero gives NaN, and nothing here tests for
    // it: where one is possible the caller has to (IsNearZero below).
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
    // No separate copy found. `s.GetY() * s.GetY()` and `s.y * s.y` give different code: use the one that the
    // function has (0x11D90 and 0x17E490 need the accessors).
    float GetW() const { return w; }
    void  SetX(float a) { x = a; }                          // no out-of-line copy found, like SetY
    void  SetZ(float a) { z = a; }

    // 0x00013BD0: returns by value, like operator*=.
    CVec4 operator+=(const CVec4 &o)
    {
        v = _mm_add_ps(v, o.v);
        return *this;
    }

    // 0x00013C10: |xyz|.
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

    // 0x00013C60: xyz dot product. Must stay __cdecl (0x118410 shows it); perhaps a free function originally.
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

    // 0x0002C0D0: Normalise that also returns the length (54 callers across the game). Defined below the
    // class; the game never expands it. The copy's address is marked in src/gamemodes/normaliselength.cpp.
    float NormaliseLength();

    // 0x000328B0: componentwise *=, returning a copy. Must be a member.
    CVec4 operator*=(const CVec4 &o)
    {
        v = _mm_mul_ps(v, o.v);
        return *this;
    }

    // 0x000FF030: fast normalise with the rsqrtss estimate, returning the inverse length. Defined in
    // src/net/normalisefast.cpp.
    float NormaliseFast();

    // 0x000458C0: divides by s in place, returning a copy. Defined in src/render/blursetup.cpp. Must be a member.
    CVec4 operator/=(float s);

    // 0x000BFB10: componentwise -=, returning a copy; the counterpart of operator+=.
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

// 0x0002C0D0 CVec4::NormaliseLength: the same body as Normalise plus the length. Must stay an inline function in the
// header that is never expanded: as a plain member it gives its callers other registers.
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
// Free helpers.

// a + b. Must return by value: `m_force = Vec4Add(m_force, f)` keeps the store in front of later loads from the
// same object, as the game has it (0x106500).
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

// 0x000328F0: a x b with SSE shuffles, a.yzx * b.zxy - a.zxy * b.yzx (w = 0).
inline CVec4 Vec4Cross(const CVec4 &a, const CVec4 &b)
{
    __m128 aYzx = _mm_shuffle_ps(a.v, a.v, 0xC9);
    __m128 bZxy = _mm_shuffle_ps(b.v, b.v, 0xD2);
    __m128 aZxy = _mm_shuffle_ps(aYzx, aYzx, 0xC9);
    __m128 bYzx = _mm_shuffle_ps(bZxy, bZxy, 0xD2);
    CVec4 r;
    r.v = _mm_sub_ps(_mm_mul_ps(aYzx, bZxy), _mm_mul_ps(aZxy, bYzx));
    return r;
}

// 0x00038BC0: |v.xyz|^2.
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

// 0x0003B060: true when |v.xyz|^2 is (nearly) zero (19 callers; the skid marks expand it, 0x3B4C1).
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

// a + (b - a) * t in SSE inline asm, for the places where the game expands it; the places that call the separate
// copy 0x340E0 use LerpCall below. The pointer locals must stay: naming the parameters in the asm gives other
// code. Some files need another form of the same asm and have it themselves: LerpDirect (both operands named; for example
// math/intersection) and LerpSpillA (only `a` through a pointer local; for example frontend/widgets/postevent).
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

// Lerp as a call: the separate copy 0x340E0, for the 19 places in the game that do not expand it. The asm names
// the parameters here, unlike Lerp; that and noinline must stay.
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

// Unit axes and the origin.
extern const CVec4 g_vecX;              // 0x003F8110
extern const CVec4 g_vecY;              // 0x003F8120
extern const CVec4 g_vecZ;              // 0x003F8130
extern CVec4 g_vecOrigin;               // 0x004A1F70

#endif
