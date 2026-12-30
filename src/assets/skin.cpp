// Moves the vertices of a car's collision hull with the bones of the dented body.
#include "assets/skin.h"
#include "core/conv.h"

// A row scaled by a factor. ONLY-MATCHING: must stay this helper, not CVec4's operator*(float).
static __forceinline __m128 ScaleRow(__m128 v, float s)
{
    return _mm_mul_ps(v, _mm_load1_ps(&s));
}

// FUNCTION: 0x00156ab0
// This form is fragile: all eight products through ScaleRow, the old row first in every sum, and `k` as unsigned char must stay.
// Each point is moved by the weighted sum of two bone matrices; whatever weight is left over
// goes to the identity (that share of the point stays where it is). False if the hull has no weights.
bool CSkinData::Skin(CVec4 *out, const CMatrix *bones)
{
    if (!(flags & 2))
        return false;

    CMatrix base;
    base.row[0].v = g_vecX.v;
    base.row[1].v = g_vecY.v;
    base.row[2].v = g_vecZ.v;
    base.row[3].v = g_vecOrigin.v;

    for (unsigned char i = 0; i < numPoints; i++) {
        const CSkinWeight &sw = weights[i];
        CVec4 zero;
        zero.v = _mm_setzero_ps();
        CMatrix m;
        m.row[0].v = zero.v;
        m.row[1].v = zero.v;
        m.row[2].v = zero.v;
        m.row[3].v = zero.v;
        float total = 0.0f;
        for (unsigned char k = 0; k < 2; k++) {
            float w = sw.weight[k];
            CMatrix b;
            const CMatrix &bm = bones[sw.bone[k]];
            b.row[0].v = bm.row[0].v;
            b.row[1].v = bm.row[1].v;
            b.row[2].v = bm.row[2].v;
            b.row[3].v = bm.row[3].v;
            total += w;
            m.row[0].v = _mm_add_ps(m.row[0].v, ScaleRow(b.row[0].v, w));
            m.row[1].v = _mm_add_ps(m.row[1].v, ScaleRow(b.row[1].v, w));
            m.row[2].v = _mm_add_ps(m.row[2].v, ScaleRow(b.row[2].v, w));
            m.row[3].v = _mm_add_ps(m.row[3].v, ScaleRow(b.row[3].v, w));
        }
        float rest = 1.0f - total;
        m.row[0].v = _mm_add_ps(m.row[0].v, ScaleRow(base.row[0].v, rest));
        m.row[1].v = _mm_add_ps(m.row[1].v, ScaleRow(base.row[1].v, rest));
        m.row[2].v = _mm_add_ps(m.row[2].v, ScaleRow(base.row[2].v, rest));
        m.row[3].v = _mm_add_ps(m.row[3].v, ScaleRow(base.row[3].v, rest));

        out[i] = TransformPoint(m, points[i]);
    }
    return true;
}
