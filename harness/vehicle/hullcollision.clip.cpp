// esc463: the real bodies of ClipPolyToPlanes 0x1B2A90 (MATCH) and its callee ClipPolyPlane 0x1B0C80, copied from
// src/cg1/math/intersection.cpp, for 0x10B500 BuildContactManifold. With the old stand-in the call took src in ECX and
// n on the stack the wrong way round (game: dst=EAX, src=EDX, n/list/outSum pushed).
#include "cg1/intersection.h"
#include "core/conv.h"

static __forceinline void ClipEdge(CVec4 *&out, int &count, const CVec4 &prev, const CVec4 &cur, float dPrev, float dCur,
                                   float w, int inPrev, int inCur)
{
    if (inPrev != inCur) {
        float t = (w - dPrev) / (dCur - dPrev);
        count++;
        *out++ = Lerp(prev, cur, t);
    }
    if (inCur == 1) {
        count++;
        *out++ = cur;
    }
}

int ClipPolyPlane(const CVec4 *plane, int n, const CVec4 *src, CVec4 *dst)
{
    float w = plane->w;
    CVec4 pl;
    pl = *plane;
    CVec4 prev;
    prev = src[n - 1];
    float dLast = pl.Dot(prev);
    int inLast = (dLast > w) ? 0 : 1;
    float dPrev = dLast;
    int inPrev = inLast;
    int count = 0;
    CVec4 cur;
    int i;
    CVec4 *out = dst;
    const CVec4 *s = src;
    for (i = 0; i < n - 1; i++, s++) {
        cur = *s;
        float dCur = pl.Dot(cur);
        int inCur = (dCur > w) ? 0 : 1;
        ClipEdge(out, count, prev, cur, dPrev, dCur, w, inPrev, inCur);
        prev = cur;
        dPrev = dCur;
        inPrev = inCur;
    }
    cur = src[i];
    if (inPrev != inLast) {
        float t = (w - dPrev) / (dLast - dPrev);
        dst[count++] = Lerp(prev, cur, t);
    }
    if (inLast == 1)
        dst[count++] = cur;
    return count;
}

#pragma inline_depth(0)
int ClipPolyToPlanes(const CVec4 *src, CVec4 *dst, int n, const CPlaneList *list, CVec4 *outSum)
{
    __declspec(align(16)) char localStorage[32 * sizeof(CVec4)];
    CVec4 *local = (CVec4 *)localStorage;
    CVec4 *buf[2];
    if (list->count & 1) {
        buf[0] = local;
        buf[1] = dst;
    } else {
        buf[0] = dst;
        buf[1] = local;
    }
    int cnt = ClipPolyPlane(list->planes, n, src, buf[1]);
    if (cnt < 3)
        return 0;
    CVec4 acc;
    acc.v = list->planes[0].v;
    int cur = 1;
    for (int i = 1; i < list->count; i++) {
        cnt = ClipPolyPlane(&list->planes[i], cnt, buf[cur], buf[1 - cur]);
        if (cnt < 3)
            return 0;
        acc.v = _mm_add_ps(acc.v, list->planes[i].v);
        cur = 1 - cur;
    }
    if (outSum) {
        acc.Normalise();
        outSum->v = acc.v;
    }
    return cnt;
}
#pragma inline_depth()
