// The textured board over a check, finish or split line (world/eventmarkers.h).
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

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants499(float r) { return r * krHalfFrame; }
#include <xtl.h>
#include "core/vec4.h"
#include "core/colour.h"
#include "core/conv.h"
#include "rw/rwcore.h"
#include "render/graphicsmgr.h"
#include "physics/physicsdebug.h"
#include "world/eventmarkers.h"

extern "C" void RwXbDrawWithState(int mode, int b, int a, int size);   // 0x001D7D50
extern float g_debugQuadAlpha;         // 0x004A1D34 (the float after g_blendMode 0x4A1D30)

// The place of a marker in the event's data: position and facing.
struct SMarkerPose
{
    CVec4 pos;                          // +0x00
    CVec4 dir;                          // +0x10
};

// A vertex of the board: the RW immediate-mode layout (0x20 bytes).
struct SMarkerVert
{
    float        x, y, z;               // +0x00
    float        pad0C;                 // +0x0C
    float        u, v;                  // +0x10
    unsigned int colour;                // +0x18 packed RGBA (CRGBA::Set)
    float        pad1C;                 // +0x1C
};


// ONLY-MATCHING: CRGBA::Set (0x11F10) must be called here, not inlined, hence the pragma and the wrapper.
#pragma inline_depth(0)
static __forceinline void PackColour(CRGBA *c, const CVec4 *colour)
{
    c->Set(*colour);
}
#pragma inline_depth()

// FUNCTION: 0x0019aac0
// Draws the board: a quad of 20 x 10 units across the marker's facing, its centre 11 above the marker,
// textured with `material` and tinted with `colour`, as a four-vertex triangle strip
// through the debug-draw state. `this` is a slot whose first field points to the marker's place.
// Must stay: `posv` and `liftv` as __m128 locals, and the position read again before the last corner.
void CMarkerBoard::Draw(int material, const CVec4 *colour)
{
    static float g_markerHalfHeight = 5.0f;          // 0x0041A7A0
    static float g_markerHalfWidth = 10.0f;       // 0x0041A79C
    SMarkerPose *pose = *(SMarkerPose **)this;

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
        up *= g_markerHalfHeight;
        side.v = _mm_mul_ps(side.v, len);
    }
    side *= g_markerHalfWidth;

    CVec4 corner[4];
    __m128 liftv = lift.v;
    __m128 posv = pose->pos.v;
    corner[0].v = _mm_add_ps(_mm_add_ps(Vec4Add(up, side).v, posv), liftv);
    corner[1].v = _mm_add_ps(_mm_add_ps(Vec4Sub(up, side).v, posv), liftv);
    corner[2].v = _mm_add_ps(_mm_add_ps(Vec4Add(-up, side).v, posv), liftv);
    posv = (*(SMarkerPose **)this)->pos.v;
    corner[3].v = _mm_add_ps(_mm_add_ps(Vec4Sub(-up, side).v, posv), liftv);

    SMarkerVert verts[4];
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
    BindDrawTexture((void *)material);
    g_debugQuadAlpha = 0.25f;
    RwXbSetRenderState(0x3D, 0x3F);
    D3DDevice_SetVertexShaderConstant4(0x70, g_graphicsManager.m_viewProjTransposed);
    RwXbDrawWithState(6, 4, (int)verts, 0x20);
    ResetAlphaBlend();
}
