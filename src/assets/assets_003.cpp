// Point skinning (config/tu_split.csv tu 420, 0x156AB0-0x156D50).
#include "assets/skin.h"

static inline void AddScaled(CVec4 &acc, const CVec4 &v, float s)
{
    acc.v = _mm_add_ps(acc.v, (v * s).v);
}

// FUNCTION: 0x00156ab0  (NONMATCHING: first draft. The original copies each bone matrix into XMM1-4 before scaling, keeps the blended matrix in a stack local reloaded per row, and has a larger frame (0xD8); CVec4 lacks operator+/+= in include/core/vec4.h, which this probably used)
// Each point is moved by the weighted sum of two bone matrices; whatever weight is left over
// goes to the identity (the point stays in model space).
bool CSkinData::Skin(CVec4 *out, const CMatrix *bones)
{
    if (!(flags & 2))
        return false;

    CMatrix base;
    base.row[0].v = g_vecX.v;
    base.row[1].v = g_vecY.v;
    base.row[2].v = g_vecZ.v;
    base.row[3].v = g_vecOrigin.v;

    CVec4 zero;
    zero.v = _mm_setzero_ps();
    for (unsigned char i = 0; i < numPoints; i++) {
        const CSkinWeight &sw = weights[i];
        CMatrix m;
        m.row[0].v = zero.v;
        m.row[1].v = zero.v;
        m.row[2].v = zero.v;
        m.row[3].v = zero.v;
        float total = 0.0f;
        for (int k = 0; k < 2; k++) {
            float w = sw.weight[k];
            const CMatrix &b = bones[sw.bone[k]];
            total += w;
            AddScaled(m.row[0], b.row[0], w);
            AddScaled(m.row[1], b.row[1], w);
            AddScaled(m.row[2], b.row[2], w);
            AddScaled(m.row[3], b.row[3], w);
        }
        float rest = 1.0f - total;
        AddScaled(m.row[0], base.row[0], rest);
        AddScaled(m.row[1], base.row[1], rest);
        AddScaled(m.row[2], base.row[2], rest);
        AddScaled(m.row[3], base.row[3], rest);

        const CVec4 &p = points[i];
        CVec4 r;
        r.v = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_load1_ps(&p.x), m.row[0].v), m.row[3].v),
                                    _mm_mul_ps(_mm_load1_ps(&p.y), m.row[1].v)),
                         _mm_mul_ps(_mm_load1_ps(&p.z), m.row[2].v));
        out[i] = r;
    }
    return true;
}
