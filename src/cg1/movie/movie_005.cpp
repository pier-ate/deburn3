// Light rig -> shader constants, config/tu_split.csv tu 556 (not movie code).
#include "cg1/lightconsts.h"

static inline float Lane(__m128 v, int i)
{
    return v.m128_f32[i];
}

// FUNCTION: 0x001c8f70  (NONMATCHING: instruction scheduling only. The game hoists the first three loads of each colour ahead of the stores into the temporary; here each load is followed by its store)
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

    for (int i = 0; i < 4; i++) {
        CVec4 l;
        l.x = m_lights[i].r;
        l.y = m_lights[i].g;
        l.z = m_lights[i].b;
        l.w = m_lights[i].a;
        out->m_lights[0][i] = Lane(l.v, 0);
        out->m_lights[1][i] = Lane(l.v, 1);
        out->m_lights[2][i] = Lane(l.v, 2);
        out->m_lights[3][i] = l.w;
    }
}
