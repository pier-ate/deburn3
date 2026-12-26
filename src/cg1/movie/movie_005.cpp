// Light rig -> shader constants, config/tu_split.csv tu 556 (not movie code).
#include "core/consts/barrier.h"
#include "core/consts/mathconsts.h"
#include "core/consts/worldaxes.h"
#include "core/consts/randomconsts.h"
#include "core/consts/oldnames.h"
#include "cg1/lightconsts.h"
#include "core/conv.h"

static inline float Lane(__m128 v, int i)
{
    return v.m128_f32[i];
}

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

// One light's colour transposed into lane i of the four channel registers. The game unrolls the
// four lights and reuses the ambient/sun temporary for each (one slot, the lane copy in a second).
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
// m6c 8 -> MATCH: a block border after the third light's first store and one behind that light (either alone 6-8, volatile stores 6-8).
// History: (i1c 111 -> 8: the colour through a three-float struct (21; the same as three floats 111) and the alpha
// stored through a reference (8). Left: one store of the third light, [out+0x38], two instructions early. No gain from about 2,000 forms:
// component and store orders, per-light helpers, references / pointers / inline setters per row. Older notes: esc387 114 -> 111: the game unrolls the light loop and reuses `c` for every light (LightColumn x4 on the same CVec4; a loop is not unrolled, a fresh CVec4 per light shares its slot with the lane copy, frame 0x1c, 132). Left: scheduling only: the game hoists the first three loads of each colour ahead of the stores into the temporary; here each load is followed by its store. Tried esc387: by-value MakeColour(r, g, b, a) helper (287), memcpy for the ambient/sun copies (identical); esc506: a by-value SetColour(l, r, g, b, a) forceinline helper (111, identical), the temporary as a union {SColour4; __m128} with no address taken (111 with Lane() by value; 240 reading the lanes directly): not an aliasing effect; f12c, no gain: `c.v = _mm_set_ps(a, b, g, r)` also alternates load/store (and a loop over the lights is not unrolled: 302-309), an aggregate `SColour4 t = { r, g, b, a }` for ambient/sun (111, identical code), float locals read in the game's order r, g, b, store, a (111), a struct copy of the SRigColour head (180))
void CLightRig::GetShaderLighting(CShaderLighting *out) const
{
    CVec4 c;
    LoadColour(c, m_ambient);
    out->m_ambient = *(const SColour4 *)&c;

    LoadColour(c, m_sun);
    out->m_sun = *(const SColour4 *)&c;

    LightColumn(out, c, m_lights[0], 0);
    LightColumn(out, c, m_lights[1], 1);
    // matching: LightColumn(out, c, m_lights[2], 2) written out, with two block borders that keep its stores in order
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
