// Track bloom / static world, first function (config/tu_split.csv world_004, 0x19AAC0-0x19AE10).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include <xtl.h>
#include "core/vec4.h"
#include "core/colour.h"
#include "core/conv.h"
#include "rw/rwcore.h"
#include "render/graphicsmgr.h"
#include "physics/physicsdebug.h"
#include "vehicle/vehiclemodelset.h"

extern "C" void RwXbDrawWithState(int mode, int b, int a, int size);   // 0x001D7D50 (cdecl)
extern float g_debugQuadAlpha;         // 0x004A1D34 (the float after g_blendMode 0x4A1D30)

// The pose a model light hangs on: position and facing.
struct SLightPose
{
    CVec4 pos;                          // +0x00
    CVec4 dir;                          // +0x10
};

// A vertex of the light's quad: the RW immediate-mode layout (0x20 bytes).
struct SLightVert
{
    float        x, y, z;               // +0x00
    float        pad0C;                 // +0x0C
    float        u, v;                  // +0x10
    unsigned int colour;                // +0x18 packed RGBA (CRGBA::Set)
    float        pad1C;                 // +0x1C
};

extern float g_lightGlowUp;             // 0x0041A7A0 (5.0)
extern float g_lightGlowSide;           // 0x0041A79C (10.0)

// CRGBA::Set (0x11F10) is called out of line here; the pragma applies to this wrapper only.
#pragma inline_depth(0)
static __forceinline void PackColour(CRGBA *c, const CVec4 *colour)
{
    c->Set(*colour);
}
#pragma inline_depth()

// FUNCTION: 0x0019aac0 (NONMATCHING)
// f10c 99 -> 80: each corner written centre first, `pos + (up +- side) + lift`. Reading of the game: corner 2
// still adds the pos value cached in XMM2 although the first `-up` (an __asm block, which ends every cached
// load) comes before the add, and only corner 3 re-reads pointer and pos: the pos VALUE is taken before the
// offset is worked out, yet the offset is the addps destination (`addps offset, pos`), which no form here
// gives (centre first makes pos the destination and reloads it per corner). Tried: a helper taking the centre
// as an `__m128` by value (VC substitutes the load at its use: identical to the old 99 form).
// Differs: SSE register assignment and scheduling only (frame 0xfc, this=ECX, calls and stores agree):
// the game keeps `lift` in XMM4 across the corners and multiplies the cross terms in the other order.
// Tried: esc387 a local cross with the two mulps as separate statements (identical, 108), lift declared
// right after the cross (135, though the cross mulps then come out in the game's order);
// lift declared after the scaling (worse), pose pointer re-read for the last corner only,
// NormaliseFast as a call (unresolved), inline_depth(0) over the whole body (kills the vector inlines).
// esc506 108 -> 99: corner[2] re-reads the pose pointer as corner[3] does (the game's `mov ecx,[ecx]` comes
// after the first `-up`, whose mask store through a pointer kills the cached pointer); left: the game keeps
// pose->pos in XMM2 for corners 0-2 and lift in XMM4 (loaded inside the normalise block); a CVec4 pos copy
// for corners 0-2 (128, with or without a lift copy).
// Draws the light's glow: a camera-facing-ish quad of 10 x 5 units around the light (centre lifted
// by 11 on Y), textured with `material` and tinted with `colour`, as a four-vertex triangle strip
// through the debug-draw state. `this` is a slot whose first field points to the light's pose.
void CModelLight::SetColour(int material, const CVec4 *colour)
{
    SLightPose *pose = *(SLightPose **)this;

    CVec4 up;
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    CVec4 lift;
    lift.x = 0.0f;
    lift.y = 11.0f;
    lift.z = 0.0f;

    CVec4 side = Vec4Cross(up, pose->dir);
    {
        // CVec4::NormaliseFast (0xFF030) inlined.
        __m128 sq = _mm_mul_ps(side.v, side.v);
        __m128 yzwx = _mm_shuffle_ps(sq, sq, 0x39);
        __m128 len = _mm_add_ss(sq, yzwx);
        __m128 zwxy = _mm_shuffle_ps(yzwx, yzwx, 0x39);
        len = _mm_add_ss(len, zwxy);
        len = _mm_rsqrt_ss(len);
        len = _mm_shuffle_ps(len, len, 0);
        float inv;
        _mm_store_ss(&inv, len);
        up *= g_lightGlowUp;
        side.v = _mm_mul_ps(side.v, len);
    }
    side *= g_lightGlowSide;

    CVec4 corner[4];
    corner[0] = Vec4Add(Vec4Add(pose->pos, Vec4Add(up, side)), lift);
    corner[1] = Vec4Add(Vec4Add(pose->pos, Vec4Sub(up, side)), lift);
    corner[2] = Vec4Add(Vec4Add((*(SLightPose **)this)->pos, Vec4Add(-up, side)), lift);
    corner[3] = Vec4Add(Vec4Add((*(SLightPose **)this)->pos, Vec4Sub(-up, side)), lift);

    SLightVert verts[4];
    for (int i = 0; i < 4; i++) {
        verts[i].x = corner[i].x;
        verts[i].y = corner[i].y;
        verts[i].z = corner[i].z;
    }
    CRGBA c;
    PackColour(&c, colour);
    unsigned int packed = *(unsigned int *)&c;
    for (int i = 0; i < 4; i++)
        verts[i].colour = packed;
    verts[0].u = 0.0f;
    verts[1].u = 1.0f;
    verts[2].u = 0.0f;
    verts[3].u = 1.0f;
    verts[0].v = 0.0f;
    verts[1].v = 0.0f;
    verts[2].v = 1.0f;
    verts[3].v = 1.0f;

    BeginDebugDraw();
    BindShadowTexture((void *)material);
    g_debugQuadAlpha = 0.25f;
    RwXbSetRenderState(0x3D, 0x3F);
    D3DDevice_SetVertexShaderConstant4(0x70, (char *)&g_graphicsManager + 0x5C0);
    RwXbDrawWithState(6, 4, (int)verts, 0x20);
    ResetAlphaBlend();
}
