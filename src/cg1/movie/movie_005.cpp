// Light rig -> shader constants, config/tu_split.csv tu 556 (not movie code).
#include "cg1/lightconsts.h"

static inline float Lane(__m128 v, int i)
{
    return v.m128_f32[i];
}

// One light's colour transposed into lane i of the four channel registers. The game unrolls the
// four lights and reuses the ambient/sun temporary for each (one slot, the lane copy in a second).
static __forceinline void LightColumn(CShaderLighting *out, CVec4 &l, const SRigColour &c, int i)
{
    l.x = c.r;
    l.y = c.g;
    l.z = c.b;
    l.w = c.a;
    out->m_lights[0][i] = Lane(l.v, 0);
    out->m_lights[1][i] = Lane(l.v, 1);
    out->m_lights[2][i] = Lane(l.v, 2);
    out->m_lights[3][i] = l.w;
}

// FUNCTION: 0x001c8f70  (NONMATCHING esc387 114 -> 111: the game unrolls the light loop and reuses `c` for every light (LightColumn x4 on the same CVec4; a loop is not unrolled, a fresh CVec4 per light shares its slot with the lane copy, frame 0x1c, 132). Left: scheduling only: the game hoists the first three loads of each colour ahead of the stores into the temporary; here each load is followed by its store. Tried esc387: by-value MakeColour(r, g, b, a) helper (287), memcpy for the ambient/sun copies (identical); esc506: a by-value SetColour(l, r, g, b, a) forceinline helper (111, identical), the temporary as a union {SColour4; __m128} with no address taken (111 with Lane() by value; 240 reading the lanes directly): not an aliasing effect; f12c, no gain: `c.v = _mm_set_ps(a, b, g, r)` also alternates load/store (and a loop over the lights is not unrolled: 302-309), an aggregate `SColour4 t = { r, g, b, a }` for ambient/sun (111, identical code), float locals read in the game's order r, g, b, store, a (111), a struct copy of the SRigColour head (180))
void CLightRig::GetShaderLighting(CShaderLighting *out) const
{
    CVec4 c;
    c.x = m_ambient.r;
    c.y = m_ambient.g;
    c.z = m_ambient.b;
    c.w = m_ambient.a;
    out->m_ambient = *(const SColour4 *)&c;

    c.x = m_sun.r;
    c.y = m_sun.g;
    c.z = m_sun.b;
    c.w = m_sun.a;
    out->m_sun = *(const SColour4 *)&c;

    LightColumn(out, c, m_lights[0], 0);
    LightColumn(out, c, m_lights[1], 1);
    LightColumn(out, c, m_lights[2], 2);
    LightColumn(out, c, m_lights[3], 3);
}
