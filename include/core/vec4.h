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
const float kVec4One = 1.0f;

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
        __m128 inv = _mm_div_ss(_mm_load1_ps(&kVec4One), len);
        v = _mm_mul_ps(v, _mm_shuffle_ps(inv, inv, 0));
    }

    // 0x000116A0
    CVec4 operator=(const CVec4 &o)
    {
        v = o.v;
        return *this;
    }

    float GetZ() const { return z; }                        // 0x000116D0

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

#endif
