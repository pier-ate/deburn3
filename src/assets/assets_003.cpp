// Point skinning (config/tu_split.csv tu 420, 0x156AB0-0x156D50).
#include "assets/skin.h"
#include "core/conv.h"

// A row scaled by a factor, returned by value (n1x). Not CVec4 operator*(float): that returns a named vector, a value the register allocator colours,
// and then the splats behind the bone loop come after the blend rows in its order.
static __forceinline __m128 ScaleRow(__m128 v, float s)
{
    return _mm_mul_ps(v, _mm_load1_ps(&s));
}

// FUNCTION: 0x00156ab0  (MATCH n1x 45 -> 0, plain C++: the products as by-value temporaries, all eight of them, and the old row first in every sum. One half alone: 109 / 167.
// About 5,000 forms before that kept operator* and never left 45: i1c 45, h5p 61, f21a / f27a 109, w33c 285 -> 109 (TransformPoint is the header's inline assembler),
// esc520 326 -> 285 (the bone loop's index is an unsigned char), esc439 353 -> 326 (out is the first stack parameter). Read off the register allocator's keys, ltcg-matching.md "n1x".)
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
            m.row[0].v = _mm_add_ps(m.row[0].v, ScaleRow(b.row[0].v, w));       // n1x
            m.row[1].v = _mm_add_ps(m.row[1].v, ScaleRow(b.row[1].v, w));
            m.row[2].v = _mm_add_ps(m.row[2].v, ScaleRow(b.row[2].v, w));
            m.row[3].v = _mm_add_ps(m.row[3].v, ScaleRow(b.row[3].v, w));
        }
        float rest = 1.0f - total;
        m.row[0].v = _mm_add_ps(m.row[0].v, ScaleRow(base.row[0].v, rest));     // n1x
        m.row[1].v = _mm_add_ps(m.row[1].v, ScaleRow(base.row[1].v, rest));
        m.row[2].v = _mm_add_ps(m.row[2].v, ScaleRow(base.row[2].v, rest));
        m.row[3].v = _mm_add_ps(m.row[3].v, ScaleRow(base.row[3].v, rest));

        out[i] = TransformPoint(m, points[i]);
    }
    return true;
}
