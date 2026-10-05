// Score light/shadow view (config/tu_split.csv score_007, 0x19A3E0-0x19A9E0; partial: only
// 0x19A3E0 so far). See include/score/scoreshadow.h.
#include "score/scoreshadow.h"
#include "game/racers.h"
#include "render/graphicsmgr.h"
#include "world/environment.h"
#include "core/maths.h"

template <class T> static inline T &RawAt(void *base, int off) { return *(T *)((char *)base + off); }

struct CLightBlock { unsigned int v[4]; };

// FUNCTION: 0x0019a3e0 (NONMATCHING prologue to the LookAt row copies match; differs in stack-slot sharing (frame 0xf8 vs 0xb8: the original reuses the dir/neg-temp slots for the segment pair) and in scheduling of the matrix row3 stores against the car loads; tried: b/a decl order, b copy order, dir as b.from, matrix m assign vs init, row3 position, light copy as struct)
// Builds the light view for the racer's score shadow: the graphics manager's light vector, the
// negated sun direction, and a segment pair (the car's two tracked points) drawn with a look-at
// matrix.
void SetupScoreShadow(CScoreShadowView *view, int racerIndex)
{
    CRacer *racer = g_raceState.racers[racerIndex];
    RawAt<CLightBlock>(view, 0) = RawAt<CLightBlock>(&g_graphicsManager, 0x660);

    CVec4 dir = *(CVec4 *)&g_environment.m_entries[g_environment.m_130];
    view->negSun = -dir;
    ShadowBeginState();

    dir.x = 0.0f;
    dir.y = 1.0f;
    dir.z = 0.0f;
    CMatrix m;
    m = LookAt(dir, RawAt<CVec4>(racer, 0x30));
    m.row[3].v = _mm_setzero_ps();
    m.row[3].y = 0.005f;

    char *car = RawAt<char *>(racer, 0x50);
    CMoveSegment a;
    a.from = RawAt<CVec4>(car, 0xE80);
    a.from.y = 0.0f;
    a.to = RawAt<CVec4>(car, 0xE90);
    a.to.y = 0.0f;
    CMoveSegment b;
    b.to = a.to;
    b.from = a.from;
    b.from.w = RawAt<float>(car, 0xBF8);
    b.to.z = RawAt<float>(car, RawAt<signed char>(car, 0xD) * 0x40 + 0xB38);
    ShadowDrawSegments(&a, &b, &m, 1.0f, 1.0f, 0.0f);
    SetAlphaBlendStages();
}

// FUNCTION: 0x0019a7c0 ?DrawShadow@CScoreShadowCaster@@QAEXPBUCVec4@@MM@Z (NONMATCHING frame 0xdc vs 0xbc: orig shares the LookAt result slot (esp+0x40) with the two segments and holds the 1.0 constant in XMM2 / the car pointer in EAX early; ours keeps the LookAt result in its own slot (esp+0xa0), loads 1.0 into XMM1, and copies the x/k arguments into temps before the pushes; operations and order otherwise as the original; tried: separate matrix m + rows copy, m2 = LookAt() directly, x as a single in-place variable, MinF chain)
// Draws the shadow of the car under the caster: a look-along matrix at the caster's position
// (lowered by `height`), the car's two tracked points faded by how long ago the car was seen.
void CScoreShadowCaster::DrawShadow(const CVec4 *fwd, float height, float fade)
{
    float k = MinF(1.0f, strength * 2.0f * (10.0f / 3.0f));
    float age = height - RawAt<float>(car, 0x18);
    float x = MinF(1.0f, age * 0.8f);
    x = 1.0f - x;
    if (x > 0.0f) {
        CMatrix m2;
        m2 = LookAt(*fwd, up);
        m2.row[3] = pos;
        m2.row[3].y -= height;

        CMoveSegment a;
        a.from = RawAt<CVec4>(car, 0xE80);
        a.to = RawAt<CVec4>(car, 0xE90);
        a.from.y = 0.0f;
        a.to.y = 0.0f;
        CMoveSegment b;
        b.to = a.to;
        b.from = a.from;
        b.to.z = RawAt<float>(car, RawAt<signed char>(car, 0xD) * 0x40 + 0xB38);
        b.from.w = RawAt<float>(car, 0xBF8);
        x = x * 0.4f + 1.0f;
        a.to = a.to * x;
        a.from = a.from * x;
        b.to = b.to * x;
        b.from = b.from * x;
        ShadowDrawSegments(&a, &b, &m2, x, k, fade);
    }
}
