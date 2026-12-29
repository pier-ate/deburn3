// CB3CrashRamp: a crash ramp on the road, as a wedge of six corner points; Update finds the one nearest to each racer's car and
// gives the car the ramp's faces to collide with. CRampMarker draws the ramp with a texture.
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
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "fx/fxtypes.h"
#include "core/rdataconst.h"
#include "net/netsession.h"
#include "core/conv.h"
#include "game/b3game.h"
#include "game/racers.h"
#include "app/racetask.h"
#include "audio/sfxplayer.h"
#include "score/boostbar.h"
#include "cg1/intersection.h"
#include "core/maths.h"
#include "render/viewrender.h"
#include "world/entitymgr.h"
#include "game/eventrequest.h"
#include <string.h>
#include "vehicle/snapshotbuffer.h"
#include "world/eventdata.h"
#include "audio/sound3d.h"
#include "gamemodes/offlinemodes.h"
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order.
const float krSmallHalfLength  = 4.0f;
const float krSmallUp      = 1.2f;
const float krSmallHalfWidth   = 3.0f;
const float krLargeHalfLength  = 6.0f;
const float krLargeUp      = 3.0f;
const float krLargeHalfWidth   = 4.0f;
const float krTiltedHalfLength = 7.0f;
const float krTiltedUpNear = 1.0f;
extern const float g_k3A3360 = 3.2f;                     // 0x003A3360
#define krTiltedUpFar g_k3A3360
extern const float g_k3A3364 = 2.55f;                    // 0x003A3364
#define krTiltedWidth g_k3A3364

#include "physics/physicsdebug.h"
#include "rw/rwcore.h"
#include "core/matrix.h"
#include "core/colour.h"
#include "race/playerflow.h"
#include "world/eventmarkers.h"
#include <xtl.h>

extern "C" void RwXbDrawWithState(int mode, int b, int a, int size);   // 0x001D7D50
extern float g_debugQuadAlpha;          // 0x004A1D34
#include "core/vec4init.h"
// A texture coordinate pair; the game copies whole pairs (two integer moves), not the floats.
struct SModelFxUV { float u, v; };

// A corner of a face that is drawn at once from memory, without a model.
struct SModelFxVert                     // 0x20 bytes
{
    float x, y, z, pad0;
    SModelFxUV uv;                      // +0x10
    CRGBA colour;                       // +0x18
    int   pad1;
};

// FUNCTION: 0x0017ce70
// Works out the ramp's 6 corner points from its place: four on the ground, half the length along row 2 and half the width along
// row 0 to each side, then two raised ones above the end at +row 2. On the tilted kinds one of these is higher than the other. The
// extents depend on the ramp's kind. Kinds outside 0..3 leave them unset (the game reads uninitialised floats).
// Always returns true.
bool CB3CrashRamp::Setup(const char *rec)
{
    float halfLength, up5, up4, halfWidth;      // up4, up5: how far m_points[4] and [5] are raised
    const CB3CrashModeRampStruct *t = (const CB3CrashModeRampStruct *)rec;
    m_rec = (const CB3CrashModeRampStruct *)rec;
    int kind = t->kind;
    if (kind == RAMP_SMALL) {
        halfLength = krSmallHalfLength; up5 = krSmallUp; up4 = krSmallUp; halfWidth = krSmallHalfWidth;
    } else if (kind == RAMP_LARGE) {
        halfLength = krLargeHalfLength; up5 = krLargeUp; up4 = krLargeUp; halfWidth = krLargeHalfWidth;
    } else if (kind == RAMP_TILTED_A) {
        halfLength = krTiltedHalfLength; up5 = krTiltedUpNear; up4 = krTiltedUpFar; halfWidth = krTiltedWidth;
    } else if (kind == RAMP_TILTED_B) {
        halfLength = krTiltedHalfLength; up5 = krTiltedUpFar; up4 = krTiltedUpNear; halfWidth = krTiltedWidth;
    }
    CVec4 *c = m_points;
    c[0] = Vec4Sub(Vec4Add(t->pos, t->row2 * halfLength), t->row0 * halfWidth);
    t = m_rec;
    c[1] = Vec4Add(Vec4Add(t->pos, t->row2 * halfLength), t->row0 * halfWidth);
    t = m_rec;
    c[2] = Vec4Sub(Vec4Sub(t->pos, t->row2 * halfLength), t->row0 * halfWidth);
    t = m_rec;
    c[3] = Vec4Add(Vec4Sub(t->pos, t->row2 * halfLength), t->row0 * halfWidth);
    t = m_rec;
    c[4] = Vec4Add(Vec4Sub(Vec4Add(t->pos, t->row2 * halfLength), t->row0 * halfWidth), t->row1 * up4);
    t = m_rec;
    c[5] = Vec4Add(Vec4Add(Vec4Add(t->pos, t->row2 * halfLength), t->row0 * halfWidth), t->row1 * up5);
    return true;
}

// Gives this ramp's faces to each racer's car that is nearer to it than to the ramps before. The first two arguments hold the
// smallest distance so far: that of the first racer, and one for all others.
// FUNCTION: 0x0017d0f0 ?Update@CB3CrashRamp@@QAEXPAM0H@Z
void CB3CrashRamp::Update(float *nearestFirst, float *nearestOthers, int numRacers)
{
    for (int i = 0; i < numRacers; i++) {
        float *nearest = (i == 0) ? nearestFirst : nearestOthers;
        CSlotCar *car = g_slotCars[i].car;
        CVec4 carPos = ((SFxCar *)car)->m_matrix->row[3];
        CB3CrashModeRampStruct *t = (CB3CrashModeRampStruct *)m_rec;
        CVec4 d;
        d.v = _mm_sub_ps(carPos.v, t->pos.v);
        float dist = d.Length();
        if (*nearest > dist) {
            if (t->kind == RAMP_TILTED_A)
                ApplyCrashRamp(true, this, car, t);
            else
                ApplyCrashRamp(false, this, car, t);
            g_nearRampKinds[i] = m_rec->kind;
            *nearest = dist;
        }
    }
}

extern SVec4Init g_fxModel2ColourData;  // 0x00416010 (the colour of the ramp's corners)
#define g_fxModel2Colour ((CVec4 &)g_fxModel2ColourData)

static __forceinline void Fx2Vert(SModelFxVert &d, const CVec4 &p, float u, float v)
{
    d.x = p.x; d.y = p.y; d.z = p.z;
    d.uv.u = u; d.uv.v = v;
}

// FUNCTION: 0x0017d1f0 ?Update@CRampMarker@@QAEXH@Z
// Draws the ramp over the six corner points: two side triangles, the upright end and the sloping top (which of its diagonals is
// used depends on the kind of the ramp), with the given texture.
void CRampMarker::Update(int texture)
{
    CONV_STACK(texture);
    CONV_ALIGN16_OBJ();
    if (g_aftermathTint)
        return;
    SModelFxVert v[6];
    for (int i = 0; i < 6; i++)
        v[i].colour.Set(g_fxModel2Colour);
    BeginSimpleDraw();
    g_debugQuadAlpha = krHalfFrame;
    RwXbSetRenderState(D3DRS_ALPHAREF, 0x7F);
    BindDrawTexture((void *)texture);
    Fx2Vert(v[0], m_points[5], 1.0f, 0.5f);
    Fx2Vert(v[1], m_points[3], 0.0f, 1.0f);
    Fx2Vert(v[2], m_points[1], 1.0f, 1.0f);
    D3DDevice_SetVertexShaderConstant4(0x70, g_graphicsManager.m_viewProjTransposed);
    RwXbDrawWithState(5, 3, (int)v, 0x20);
    Fx2Vert(v[0], m_points[4], 0.0f, 0.5f);
    Fx2Vert(v[1], m_points[0], 0.0f, 1.0f);
    Fx2Vert(v[2], m_points[2], 1.0f, 1.0f);
    D3DDevice_SetVertexShaderConstant4(0x70, g_graphicsManager.m_viewProjTransposed);
    RwXbDrawWithState(5, 3, (int)v, 0x20);
    Fx2Vert(v[0], m_points[5], 0.0f, 0.5f);
    Fx2Vert(v[1], m_points[0], 1.0f, 1.0f);
    Fx2Vert(v[2], m_points[1], 0.0f, 1.0f);
    Fx2Vert(v[3], m_points[0], 1.0f, 1.0f);
    Fx2Vert(v[4], m_points[4], 1.0f, 0.5f);
    Fx2Vert(v[5], m_points[5], 0.0f, 0.5f);
    D3DDevice_SetVertexShaderConstant4(0x70, g_graphicsManager.m_viewProjTransposed);
    RwXbDrawWithState(5, 6, (int)v, 0x20);
    // Must stay: each arm sets all six vertices, though some are the same.
    if (m_rec->kind == RAMP_TILTED_A) {
        Fx2Vert(v[0], m_points[5], 1.0f, 0.0f);
        Fx2Vert(v[1], m_points[2], 0.0f, 0.5f);
        Fx2Vert(v[2], m_points[3], 0.0f, 0.0f);
        Fx2Vert(v[3], m_points[5], 1.0f, 0.0f);
        Fx2Vert(v[4], m_points[4], 1.0f, 0.5f);
        Fx2Vert(v[5], m_points[2], 0.0f, 0.5f);
    } else {
        Fx2Vert(v[0], m_points[5], 1.0f, 0.0f);
        Fx2Vert(v[1], m_points[4], 1.0f, 0.5f);
        Fx2Vert(v[2], m_points[3], 0.0f, 0.0f);
        Fx2Vert(v[3], m_points[4], 1.0f, 0.5f);
        Fx2Vert(v[4], m_points[2], 0.0f, 0.5f);
        Fx2Vert(v[5], m_points[3], 0.0f, 0.0f);
    }
    D3DDevice_SetVertexShaderConstant4(0x70, g_graphicsManager.m_viewProjTransposed);
    RwXbDrawWithState(5, 6, (int)v, 0x20);
    ResetAlphaBlend();
}
SVec4Init g_fxModel2ColourData(0.5f, 0.5f, 0.5f, 1.0f);  // 0x00416010
