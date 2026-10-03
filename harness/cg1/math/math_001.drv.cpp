// Harness driver for src/cg1/math/math_001.cpp.
#include "cg1/math_001.h"
#include "common/conv.h"
#include "common/pin.h"
#include <new>

static void (*volatile g_fp)();
static int g_sink;
typedef void (CBoxCorners::*PFN_Build)(const CBoxBasis *);
PIN_METHOD(CBoxCorners, Build, PFN_Build);
static volatile float g_fsink, g_fsink2;

// 0x1B09C0: min=XMM7, max=XMM6 (live across the calls), the rest on the stack, caller-pop.
static inline CVec4 Lerp(const CVec4 *p, const CVec4 *c, float a)
{
    float w0 = 1.0f - a;
    float w1 = a;
    CVec4 r;
    __m128 pp = _mm_mul_ps(p->v, _mm_load1_ps(&w0));
    __m128 cc = _mm_mul_ps(c->v, _mm_load1_ps(&w1));
    r.v = _mm_add_ps(cc, pp);
    return r;
}
int ClipPolyAxis(CVec4 *dst, const CVec4 *src, int n, int axis, float lo, float hi)
{
    CONV_STACK(dst);
    CONV_STACK(src);
    CONV_STACK(n);
    CONV_STACK(axis);
    int count = 0;
    float keep = g_fsink;
    float keep2 = g_fsink2;
    float last = ((const float *)&src[n - 1])[axis];
    int prev = last < lo ? 1 : (last > hi ? 2 : 0);
    for (int i = 0; i < n; i++) {
        const CVec4 *cur = &src[i];
        float cv = ((const float *)cur)[axis];
        int side = cv < lo ? 1 : (cv > hi ? 2 : 0);
        if (side != prev) {
            const CVec4 *p = &src[(i == 0 ? n : i) - 1];
            float pv = ((const float *)p)[axis];
            float t = 1.0f / (cv - pv);
            if (prev == 1)
                dst[count++] = Lerp(p, cur, (lo - pv) * t);
            else if (prev == 2)
                dst[count++] = Lerp(p, cur, (hi - pv) * t);
            if (side == 1)
                dst[count++] = Lerp(p, cur, (lo - pv) * t);
            else if (side == 2)
                dst[count++] = Lerp(p, cur, (hi - pv) * t);
        }
        if (side == 0)
            dst[count++] = *cur;
        prev = side;
    }
    g_fsink = keep + keep2;
    return count;
}

// 0x11AD90 / 0x1AD063: callers have aligned frames.
extern "C" __declspec(dllexport) void HarnessEntry(int which, CBoxCorners *corners, const CBoxBasis *box,
                                                   CVec4 *out, const CVec4 *tri, CFixupHeader *hdr, const CAabb *aabb)
{
    CVec4 aligned;
    out[15] = aligned;
    switch (which) {
    case 0: corners->Build(box); break;
    case 1: out[0] = TriangleNormal(&tri[0], &tri[1], &tri[2]); break;
    case 2: hdr->Fixup(); break;
    case 3: g_sink = ClipTriangleToBox(tri, out, aabb); break;
    }
}
