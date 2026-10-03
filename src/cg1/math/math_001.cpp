// Math library 2 (SSE geometry), config/tu_split.csv tu 521 (0x1AF980-0x1B2B90). Only the small
// functions are decompiled so far.
#include "cg1/math_001.h"
#include "core/conv.h"

// FUNCTION: 0x001b02b0
// Turns the header's stored offsets into pointers.
void CFixupHeader::Fixup()
{
    if (m_20)
        m_20 += (int)this;
    if (m_24)
        m_24 = (CFixupRecord *)((int)m_24 + (int)this);
    unsigned short i = 0;
    if (m_2C != 0) {
        if (i < m_count) {
            do {
                CFixupRecord *r = &m_24[i];
                r->a += (int)r;
                i++;
                r->b += (int)r;
            } while (i < m_count);
        }
        return;
    }
    if (m_count > 0) {
        do {
            CFixupRecord *r = &m_24[i];
            r->a += (int)r;
            i++;
            r->b += (int)r;
        } while (i < m_count);
    }
}

// FUNCTION: 0x001b0c00 (NONMATCHING the 0x1B09C0 stand-in puts its slab bounds in XMM4/XMM5 instead of XMM6/XMM7 (so the caller loads xmm4/5), and the first `return 0` block is placed at the end instead of right after the first test; tried: early returns, nested ifs, ternary/mask result forms, stand-in with the real clip loop and extra live floats)
int ClipTriangleToBox(const CVec4 *tri, CVec4 *out, const CAabb *box)
{
    CVec4 tmp[15];
    int n = ClipPolyAxis(out, tri, 3, 0, box->b.x, box->a.x);
    if (n < 3)
        return 0;
    n = ClipPolyAxis(tmp, out, n, 2, box->b.z, box->a.z);
    if (n < 3)
        return 0;
    n = ClipPolyAxis(out, tmp, n, 1, box->b.y, box->a.y);
    return n < 3 ? 0 : n;
}

// FUNCTION: 0x001b0ea0 (NONMATCHING the original keeps this=ECX with box on the stack but spills this to a slot and homes this/box in EDI/ESI (push ecx/esi/edi, no frame); ours gets an EBP frame with `and esp,-16` and the corners in other xmm registers; tried: plain expressions, locals then stores, return-by-value, constructor (custom convention), forceinline helper, Vec4Add helper, volatile out pointer, CONV_STACK(box), PIN_METHOD)
void CBoxCorners::Build(const CBoxBasis *box)
{
    __m128 c0 = box->origin.v;
    __m128 c1 = _mm_add_ps(box->edge[2].v, c0);
    __m128 c2 = _mm_add_ps(box->edge[0].v, c1);
    __m128 c3 = _mm_add_ps(box->edge[0].v, c0);
    corner[0].v = c0;
    corner[1].v = c1;
    corner[2].v = c2;
    corner[3].v = c3;
    __m128 e1 = box->edge[1].v;
    corner[4].v = _mm_add_ps(c0, e1);
    corner[5].v = _mm_add_ps(c1, e1);
    corner[6].v = _mm_add_ps(c2, e1);
    corner[7].v = _mm_add_ps(c3, e1);
}

// The game calls the out-of-line Normalise (0x11640).
#pragma inline_depth(0)
// FUNCTION: 0x001b0fe0
CVec4 TriangleNormal(const CVec4 *a, const CVec4 *b, const CVec4 *c)
{
    // inline_depth(0) also stops the header's Vec4Sub/Vec4Cross inlining: written out here
    __m128 u = _mm_sub_ps(b->v, a->v);
    __m128 w = _mm_sub_ps(c->v, a->v);
    __m128 u1 = _mm_shuffle_ps(u, u, 0xC9);
    __m128 w1 = _mm_shuffle_ps(w, w, 0xD2);
    __m128 u2 = _mm_shuffle_ps(u1, u1, 0xC9);
    __m128 w2 = _mm_shuffle_ps(w1, w1, 0xD2);
    CVec4 n;
    n.v = _mm_sub_ps(_mm_mul_ps(u1, w1), _mm_mul_ps(u2, w2));
    n.Normalise();
    return n;
}
#pragma inline_depth()
