// esc461: the real (MATCHing) bodies of ClipPolyAxis 0x1B09C0 and ClipTriangleAabb 0x1B0C00, copied from
// src/cg1/math/math_001.cpp. The game inlines ClipTriangleAabb into BoxContactTriangles 0x107950 and calls
// ClipPolyAxis (lo=XMM6, hi=XMM7, the rest on the stack) three times; without these bodies both stayed
// unresolved (/FORCE:UNRESOLVED: one opaque cdecl call).
#include "cg1/math_001.h"
#include "core/conv.h"

CVec4 g_boxClipMin = CVec4(_mm_set_ps(0.0f, 1000.0f, 1000.0f, 1000.0f));       // 0x0040A5E0
CVec4 g_boxClipMax = CVec4(_mm_set_ps(0.0f, -1000.0f, -1000.0f, -1000.0f));    // 0x0040A5F0
// esc465: Func_126520's .data axes (passed by address to SignedAngleAbout / CMatrix::Rotation).
CVec4 g_40ADE0 = CVec4(_mm_set_ps(0.0f, 0.0f, 0.0f, 1.0f));     // 0x0040ADE0
CVec4 g_40ADF0 = CVec4(_mm_set_ps(0.0f, 0.0f, 1.0f, 0.0f));     // 0x0040ADF0
#include "core/vec4init.h"
extern CVec4F g_40AE00;                                         // 0x0040AE00: defined in src/traffic/C_vt_003B1188.cpp (p9x)
// esc489: Func_126520's gravity (was a TU-private kPartGravity); the real definition is in
// src/vehicle/C_vt_003B1108.cpp (static .data form, esc487).
static const __m128 kGravity4Init = { 0.0f, -20.0f, 0.0f, 0.0f };
CVec4 g_gravity4 = kGravity4Init;       // 0x0040A8A0
void *volatile harness_escape_clip[] = { &g_boxClipMin, &g_boxClipMax, &g_40ADE0, &g_40ADF0, &g_40AE00, &g_gravity4 };

static __forceinline int SlabSide(float v, float lo, float hi)
{
    if (lo > v)
        return 1;
    if (v > hi)
        return 2;
    return 0;
}

static __forceinline CVec4 SlabCross(const CVec4 &prev, const CVec4 &cur, float bound, float prevVal, float inv)
{
    float u = (bound - prevVal) * inv;
    float a = 1.0f - u;
    float b = u;
    CVec4 pa = prev * a;
    CVec4 cb = cur * b;
    CVec4 r;
    r.v = _mm_add_ps(cb.v, pa.v);
    return r;
}

int ClipPolyAxis(CVec4 *dst, const CVec4 *src, int vertexCount, int axis, float lo, float hi)
{
    CONV_STACK(dst);
    CONV_STACK(src);
    CONV_STACK(axis);
    const float *coords = (const float *)src;
    register int outCount = 0;
    const float *lastCoord = &((const float *)&src[vertexCount - 1])[axis];
    long prevSide;
    if (lo > *lastCoord)
        prevSide = 1;
    else if (*lastCoord > hi)
        prevSide = 2;
    else
        prevSide = 0;
    for (int i = 0; i < vertexCount; i++) {
        const CVec4 *cur = &src[i];
        float val = coords[i * 4 + axis];
        int side = SlabSide(val, lo, hi);
        if (prevSide != side) {
            unsigned long prevIdx;
            if (i != 0)
                prevIdx = i - 1;
            else
                prevIdx = vertexCount - 1;
            const CVec4 *prevVert = &src[prevIdx];
            register float prevVal = coords[prevIdx * 4 + axis];
            float inv = 1.0f / (val - prevVal);
            if (prevSide == 1) {
                dst[outCount++] = SlabCross(*prevVert, *cur, lo, prevVal, inv);
            } else if (prevSide == 2) {
                dst[outCount++] = SlabCross(*prevVert, *cur, hi, prevVal, inv);
            }
            if (side == 1) {
                dst[outCount++] = SlabCross(*prevVert, *cur, lo, prevVal, inv);
            } else if (side == 2) {
                dst[outCount++] = SlabCross(*prevVert, *cur, hi, prevVal, inv);
            }
        }
        if (side == 0) {
            dst[outCount++] = *cur;
        }
        prevSide = side;
    }
    return outCount;
}

int ClipTriangleAabb(CVec4 *out, const CVec4 *tri, const CAabb *box)
{
    CVec4 tmp[15];
    int n = ClipPolyAxis(out, tri, 3, 0, box->b.x, box->a.x);
    if (n < 3)
        return 0;
    n = ClipPolyAxis(tmp, out, n, 2, box->b.z, box->a.z);
    if (n < 3)
        return 0;
    n = ClipPolyAxis(out, tmp, n, 1, box->b.y, box->a.y);
    if (n < 3)
        return 0;
    return n;
}
