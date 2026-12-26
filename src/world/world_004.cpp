// Track bloom / static world, first function (config/tu_split.csv world_004, 0x19AAC0-0x19AE10).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/oldnames.h"

// The file's own constants, in the game's order: the tables and texts further down, or none (row 499 of config/xcu/header_profiles.csv).

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants499(float r) { return r * krHalfFrame; }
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

// FUNCTION: 0x0019aac0
// g10 80 -> MATCH: the centre and the lift are `__m128` locals read once before the corners (the game holds
// them in XMM2 / XMM4 across the `-up` asm blocks; a CVec4 copy or a by-value helper parameter is loaded at
// its use instead), each corner is `(up +- side) + pos + lift` with the offset as the add's destination, and
// the centre is read again through `this` once, between corners 2 and 3 (`mov ecx,[ecx]; movaps xmm2,[ecx]`).
// this=ECX is the body's own choice (the harness needs no pin).
// Earlier: f10c centre-first corners 99 -> 80; esc387 / esc506 cross and pose re-read forms.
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
    __m128 liftv = lift.v;
    __m128 posv = pose->pos.v;
    corner[0].v = _mm_add_ps(_mm_add_ps(Vec4Add(up, side).v, posv), liftv);
    corner[1].v = _mm_add_ps(_mm_add_ps(Vec4Sub(up, side).v, posv), liftv);
    corner[2].v = _mm_add_ps(_mm_add_ps(Vec4Add(-up, side).v, posv), liftv);
    posv = (*(SLightPose **)this)->pos.v;
    corner[3].v = _mm_add_ps(_mm_add_ps(Vec4Sub(-up, side).v, posv), liftv);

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

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
float g_lightGlowSide = 10.0f;                           // 0x0041A79C
float g_lightGlowUp = 5.0f;                              // 0x0041A7A0
// ==== end of data ====
