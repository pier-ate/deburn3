// The planes of a camera's view frustum in the order the culling tests want them (not movie code, and no lights in spite of the
// names; see cg1/lightconsts.h).
#include "core/consts/barrier.h"
#include "core/consts/mathconsts.h"
#include "core/consts/worldaxes.h"
#include "core/consts/randomconsts.h"
#include "cg1/lightconsts.h"
#include "core/conv.h"

static inline float Lane(__m128 v, int i)
{
    return v.m128_f32[i];
}

// The normal of a plane.
struct SRgb
{
    float r, g, b;
};

// The three components go through a struct of their own: the game loads all three before the first store.
static __forceinline void LoadColour(CVec4 &out, const SRigColour &c)
{
    SRgb rgb;
    rgb.r = c.r;
    rgb.g = c.g;
    rgb.b = c.b;
    out.x = rgb.r;
    out.y = rgb.g;
    out.z = rgb.b;
    out.w = c.a;
}

// One side plane transposed into lane i of the four registers. The game unrolls the
// four sides and reuses the far/near temporary for each (one slot, the lane copy in a second).
static __forceinline void LightColumn(CShaderLighting *out, CVec4 &l, const SRigColour &c, int i)
{
    LoadColour(l, c);
    out->m_lights[0][i] = Lane(l.v, 0);
    out->m_lights[1][i] = Lane(l.v, 1);
    out->m_lights[2][i] = Lane(l.v, 2);
    float &alpha = out->m_lights[3][i];
    alpha = l.w;
}

// FUNCTION: 0x001c8f70
void CLightRig::GetShaderLighting(CShaderLighting *out) const
{
    CVec4 c;
    LoadColour(c, m_ambient);
    out->m_ambient = *(const SColour4 *)&c;

    LoadColour(c, m_sun);
    out->m_sun = *(const SColour4 *)&c;

    LightColumn(out, c, m_lights[0], 0);
    LightColumn(out, c, m_lights[1], 1);
    // ONLY-MATCHING: LightColumn(out, c, m_lights[2], 2) written out, with two block borders that keep its stores in order
    LoadColour(c, m_lights[2]);
    out->m_lights[0][2] = Lane(c.v, 0);
    BLOCK_BORDER(green)
    out->m_lights[1][2] = Lane(c.v, 1);
    out->m_lights[2][2] = Lane(c.v, 2);
    {
        float &alpha = out->m_lights[3][2];
        alpha = c.w;
    }
    BLOCK_BORDER(light3)
    LightColumn(out, c, m_lights[3], 3);
}
