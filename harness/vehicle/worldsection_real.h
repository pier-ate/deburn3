// The real body of WorldSectionAt 0x1AD4A0 (MATCH in src/world/entitymgr.cpp; keep in step) with its callee
// BlockContains 0x1AD430, for harness files: the function loops over up to nine blocks and only reads memory.
#pragma once
#include <xmmintrin.h>
#include "core/vec4.h"

struct CWorldStream;
struct SWorldSectionBounds { CVec4 x, z, offset; };

static bool WorldSectionContains(const SWorldSectionBounds *bounds, const CVec4 *pos)
{
    float x = pos->x;
    float z = pos->z;
    CVec4 v;
    v.v = _mm_sub_ps(_mm_add_ps(_mm_mul_ps(bounds->x.v, _mm_load1_ps(&x)),
                                _mm_mul_ps(bounds->z.v, _mm_load1_ps(&z))), bounds->offset.v);
    if (v.x < 0.0f || v.y < 0.0f || v.z < 0.0f || v.w < 0.0f)
        return false;
    return true;
}

int __stdcall WorldSectionAt(CWorldStream *stream, const CVec4 *pos)
{
    char *s = (char *)stream;
    if (!*(char *)(s + 0x44))
        return -1;
    int first = *(int *)(s + 0x4C) - 4;
    if (first < 0)
        first += *(int *)(s + 0x0C);
    int last = first + 9;
    int slot;
    if (first < last) {
        int n = *(int *)(s + 0x0C);
        int i = first;
        do {
            slot = i % n;
            if (WorldSectionContains((const SWorldSectionBounds *)(*(char **)(s + 0x17C + slot * 4) + 0x70), pos))
                return slot;
            i++;
        } while (i < last);
    }
    return -1;
}
