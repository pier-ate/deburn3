// fx_r479. Part of C_vt_003B122C.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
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
#include "core/consts/oldnames.h"
#include "fx/fxtypes.h"
#include "core/rdataconst.h"            // g_k3A69C4 (0.1f)
#include "net/netsession_min.h"
#include "core/conv.h"
#include "game/raceobj.h"
#include "game/racers.h"
#include "app/racetask.h"
#include "audio/sfxplayer.h"
#include "score/boostbar.h"
#include "cg1/math_001.h"
#include "core/maths.h"
#include "render/water.h"
#include "debug/entitymgr.h"
#include "game/eventrequest.h"
#include <string.h>
#include "vehicle/netsnapshot.h"
#include "world/worldenv.h"
#include "audio/sound3d.h"
#include "gamemodes/modes007.h"
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order (row 479 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krSmallHeight  = 4.0f;
const float krSmallUp      = 1.2f;
const float krSmallWidth   = 3.0f;
const float krLargeHeight  = 6.0f;
const float krLargeUp      = 3.0f;
const float krLargeWidth   = 4.0f;
const float krTiltedHeight = 7.0f;
const float krTiltedUpNear = 1.0f;
const float krTiltedUpFar  = 3.2f;
const float krTiltedWidth  = 2.55f;

// The listener an environment channel follows (its position and a mode at +0x40).
struct CEnvTarget
{
    CVec4 row0;                         // +0x00
    CVec4 row1;                         // +0x10
    CVec4 row2;                         // +0x20
    CVec4 pos;                          // +0x30
    int   m_40;                         // +0x40 (2: ...)
};
#include "physics/physicsdebug.h"
#include "rw/rwcore.h"
#include "core/matrix.h"
#include "core/colour.h"
#include "race/playerflow.h"
#include "vehicle/vehiclemodelset.h"
#include <xtl.h>

extern "C" void RwXbDrawWithState(int mode, int b, int a, int size);   // 0x001D7D50 (cdecl)
extern float g_debugQuadAlpha;          // 0x004A1D34
#include "core/vec4init.h"
// A texture coordinate pair; the game copies whole pairs (two integer moves), not the floats.
struct SModelFxUV { float u, v; };

struct SModelFxVert                     // 0x20 bytes
{
    float x, y, z, pad0;
    SModelFxUV uv;                      // +0x10
    CRGBA colour;                       // +0x18
    int   pad1;
};

// FUNCTION: 0x0017ce70
// Lays out the channel's 6 corner points (this+0x00..+0x50) around the target's frame: the front/back
// pair at +-h along row 2 and +-w along row 0, then two raised points; the extents depend on the
// target's mode (+0x40). Modes outside 0..3 leave them unset (the game reads uninitialised floats).
// this=EAX, rec=ECX; always returns true.
bool CEnvChannel::Setup(const char *rec)
{
    float h, up5, up4, w;
    const CEnvTarget *t = (const CEnvTarget *)rec;
    m_60 = (int)rec;
    int mode = t->m_40;
    if (mode == 0) {
        h = krSmallHeight; up5 = krSmallUp; up4 = krSmallUp; w = krSmallWidth;
    } else if (mode == 1) {
        h = krLargeHeight; up5 = krLargeUp; up4 = krLargeUp; w = krLargeWidth;
    } else if (mode == 2) {
        h = krTiltedHeight; up5 = krTiltedUpNear; up4 = krTiltedUpFar; w = krTiltedWidth;
    } else if (mode == 3) {
        h = krTiltedHeight; up5 = krTiltedUpFar; up4 = krTiltedUpNear; w = krTiltedWidth;
    }
    CVec4 *c = (CVec4 *)this;
    c[0] = Vec4Sub(Vec4Add(t->pos, t->row2 * h), t->row0 * w);
    t = (const CEnvTarget *)m_60;
    c[1] = Vec4Add(Vec4Add(t->pos, t->row2 * h), t->row0 * w);
    t = (const CEnvTarget *)m_60;
    c[2] = Vec4Sub(Vec4Sub(t->pos, t->row2 * h), t->row0 * w);
    t = (const CEnvTarget *)m_60;
    c[3] = Vec4Add(Vec4Sub(t->pos, t->row2 * h), t->row0 * w);
    t = (const CEnvTarget *)m_60;
    c[4] = Vec4Add(Vec4Sub(Vec4Add(t->pos, t->row2 * h), t->row0 * w), t->row1 * up4);
    t = (const CEnvTarget *)m_60;
    c[5] = Vec4Add(Vec4Add(Vec4Add(t->pos, t->row2 * h), t->row0 * w), t->row1 * up5);
    return true;
}

// FUNCTION: 0x0017d0f0 ?Update@CEnvChannel@@QAEXPAM0H@Z
void CEnvChannel::Update(float *a, float *b, int numRacers)
{
    for (int i = 0; i < numRacers; i++) {
        float *dst = (i == 0) ? a : b;
        CSlotCar *car = g_slotCars[i].car;
        CVec4 carPos = ((SFxCar *)car)->m_vecs->v30;
        CEnvTarget *t = (CEnvTarget *)m_60;
        CVec4 d;
        d.v = _mm_sub_ps(carPos.v, t->pos.v);
        float dist = d.Length();
        if (*dst > dist) {
            if (t->m_40 == 2)
                EnvChannelApply(true, this, car, t);
            else
                EnvChannelApply(false, this, car, t);
            g_envSlotValue[i] = ((CEnvTarget *)m_60)->m_40;
            *dst = dist;
        }
    }
}

extern SVec4Init g_fxModel2ColourData;  // 0x00416010 (vertex colour of the second debug box)
#define g_fxModel2Colour ((CVec4 &)g_fxModel2ColourData)

// The second debug-draw effect object (0x70 bytes): six corner points (CVec4 each, +0x00..+0x50) and a
// pointer at +0x60 to a record whose +0x40 selects the shape of the last quad.
struct SModelFx2Target { char pad[0x40]; int m_mode; };
struct SModelFx2Data { CVec4 m_p[6]; SModelFx2Target *m_target; };

static __forceinline void Fx2Vert(SModelFxVert &d, const CVec4 &p, float u, float v)
{
    d.x = p.x; d.y = p.y; d.z = p.z;
    d.uv.u = u; d.uv.v = v;
}

// FUNCTION: 0x0017d1f0 ?Update@CModelFx2@@QAEXH@Z
// f4b: 18 -> MATCH with the fourth quad written as six Fx2Vert calls in EACH arm (v[0]..v[5] in order); the
// set-up the game runs before the `cmp mode, 2` branch is VC hoisting the arms' common v[0]/v[2] code, and the
// hoisted p[3] temporary takes XMM3 because XMM2 belongs to the arms' 0.5f. CONV_ALIGN16_OBJ is needed for
// `and esp, -16`.
// Debug draw of the six corner points as three groups of triangles with the shadow texture (the pushed
// argument is the texture; this=EDI). The game interleaves the vertex stores with the xmm reloads.
void CModelFx2::Update(int texture)
{
    CONV_STACK(texture);
    CONV_ALIGN16_OBJ();
    if (g_752D81)
        return;
    SModelFx2Data *fx = (SModelFx2Data *)this;
    SModelFxVert v[6];
    for (int i = 0; i < 6; i++)
        v[i].colour.Set(g_fxModel2Colour);
    BeginDebugDraw();
    g_debugQuadAlpha = krHalfFrame;
    RwXbSetRenderState(0x3D, 0x7F);
    BindShadowTexture((void *)texture);
    Fx2Vert(v[0], fx->m_p[5], 1.0f, 0.5f);
    Fx2Vert(v[1], fx->m_p[3], 0.0f, 1.0f);
    Fx2Vert(v[2], fx->m_p[1], 1.0f, 1.0f);
    D3DDevice_SetVertexShaderConstant4(0x70, g_graphicsManager.m_shadowConst);
    RwXbDrawWithState(5, 3, (int)v, 0x20);
    Fx2Vert(v[0], fx->m_p[4], 0.0f, 0.5f);
    Fx2Vert(v[1], fx->m_p[0], 0.0f, 1.0f);
    Fx2Vert(v[2], fx->m_p[2], 1.0f, 1.0f);
    D3DDevice_SetVertexShaderConstant4(0x70, g_graphicsManager.m_shadowConst);
    RwXbDrawWithState(5, 3, (int)v, 0x20);
    Fx2Vert(v[0], fx->m_p[5], 0.0f, 0.5f);
    Fx2Vert(v[1], fx->m_p[0], 1.0f, 1.0f);
    Fx2Vert(v[2], fx->m_p[1], 0.0f, 1.0f);
    Fx2Vert(v[3], fx->m_p[0], 1.0f, 1.0f);
    Fx2Vert(v[4], fx->m_p[4], 1.0f, 0.5f);
    Fx2Vert(v[5], fx->m_p[5], 0.0f, 0.5f);
    D3DDevice_SetVertexShaderConstant4(0x70, g_graphicsManager.m_shadowConst);
    RwXbDrawWithState(5, 6, (int)v, 0x20);
    // Each arm sets all six vertices; the compiler hoists the two that are the same (v[0], v[2]) above the
    // branch, which is what keeps XMM2 free for the arms' 0.5f.
    if (fx->m_target->m_mode == 2) {
        Fx2Vert(v[0], fx->m_p[5], 1.0f, 0.0f);
        Fx2Vert(v[1], fx->m_p[2], 0.0f, 0.5f);
        Fx2Vert(v[2], fx->m_p[3], 0.0f, 0.0f);
        Fx2Vert(v[3], fx->m_p[5], 1.0f, 0.0f);
        Fx2Vert(v[4], fx->m_p[4], 1.0f, 0.5f);
        Fx2Vert(v[5], fx->m_p[2], 0.0f, 0.5f);
    } else {
        Fx2Vert(v[0], fx->m_p[5], 1.0f, 0.0f);
        Fx2Vert(v[1], fx->m_p[4], 1.0f, 0.5f);
        Fx2Vert(v[2], fx->m_p[3], 0.0f, 0.0f);
        Fx2Vert(v[3], fx->m_p[4], 1.0f, 0.5f);
        Fx2Vert(v[4], fx->m_p[2], 0.0f, 0.5f);
        Fx2Vert(v[5], fx->m_p[3], 0.0f, 0.0f);
    }
    D3DDevice_SetVertexShaderConstant4(0x70, g_graphicsManager.m_shadowConst);
    RwXbDrawWithState(5, 6, (int)v, 0x20);
    ResetAlphaBlend();
}
#include "core/vec4init.h"
extern const float g_k3A3360 = 3.2f;                     // 0x003A3360   // q6x: until rdataconst.h read krTiltedUpFar
extern const float g_k3A3364 = 2.55f;                    // 0x003A3364   // q6x: until rdataconst.h read krTiltedWidth
extern SVec4Init g_fxModel2ColourData;
extern float g_debugQuadAlpha;
