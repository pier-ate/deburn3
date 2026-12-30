// Two small vector functions, used by the collisions of the cars and by the sound player.
#include <xtl.h>
#include "core/defs.h"
#include "core/vec4.h"
#include "core/matrix.h"
#include "rw/rwcore.h"

// FUNCTION: 0x00038bc0 ?LengthSq@@
HEADER_INLINE(float LengthSq(const CVec4 &v))

// FUNCTION: 0x00038c00
// dst[i] = src[i].xyz * m (with translation), four lanes. The game's function was written in assembler too.
// Must stay `extern inline`: its caller CollideHulls 0x10AC20 then assumes that it changes every register.
extern inline __declspec(noinline) void TransformPointsSSE(const CMatrix *m, CVec4 *dst, const CVec4 *src, int count)
{
#if defined(_M_IX86)
    __asm {
        mov     esi, m
        movaps  xmm4, [esi]
        movaps  xmm5, [esi + 0x10]
        movaps  xmm6, [esi + 0x20]
        movaps  xmm7, [esi + 0x30]
        mov     esi, src
        mov     edi, dst
        mov     ecx, count
    next:
        movss   xmm0, [esi]
        shufps  xmm0, xmm0, 0
        mulps   xmm0, xmm4
        addps   xmm0, xmm7
        movss   xmm1, [esi + 4]
        shufps  xmm1, xmm1, 0
        mulps   xmm1, xmm5
        addps   xmm0, xmm1
        movss   xmm1, [esi + 8]
        shufps  xmm1, xmm1, 0
        mulps   xmm1, xmm6
        addps   xmm0, xmm1
        movaps  [edi], xmm0
        add     edi, 0x10
        add     esi, 0x10
        dec     ecx
        jnz     next
    }
#else
    for (int i = 0; i < count; i++) {
        __m128 r = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(src[i].x), m->row[0].v), m->row[3].v);
        r = _mm_add_ps(r, _mm_mul_ps(_mm_set1_ps(src[i].y), m->row[1].v));
        r = _mm_add_ps(r, _mm_mul_ps(_mm_set1_ps(src[i].z), m->row[2].v));
        dst[i].v = r;
    }
#endif
}
