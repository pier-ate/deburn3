// Draws the meshes of a car model: lighting constants, render states, and each part of a mesh with its texture and shader.
// DrawModelAtLod 0x303D0 in carmodel.cpp is the main caller.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/halves.h"
#include "core/consts/smallranges.h"
#include "core/consts/heightrange.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/irradiance.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/inobject.h"
#include "core/rdataconst.h"
#include <xtl.h>
#include "core/conv.h"
#include "core/assign.h"                // AssignRef
#include "core/matrix.h"
#include "core/vec2.h"
#include "render/carmeshdraw.h"
#include "render/bitmapfonts.h"
#include "cg1/twod.h"                     // g_2dBoundTexture
#include "world/environment.h"            // g_environment
#include "track/texdict.h"
#include "rw/rwcore.h"
#include "cg1/packedtexture.h"
#include "physics/cardamage.h"            // SCarDamage
#include "audio/enginesoundcfg.h"
#include "cg1/rendertarget.h"
#include "audio/soundmgr.h"          // g_audioTime
#include <xgmath.h>
#include <xmmintrin.h>

// The file's own constants, in the game's order.
// Refractive indices, by their values (air is 1.000293, water 1.333, glass 1.5; 2.5 is near diamond's 2.42).
// No code of the game reads them, but the numbers that SReflectionConsts gets in viewsetup.cpp come from those of air, glass and 2.5.
const float krRefractionVacuum  = 1.0f;
const float krRefractionAir     = 1.000293f;
const float krRefractionDiamond = 2.5f;
const float krRefractionGlass   = 1.5f;
const float krRefractionWater   = 1.333f;
const float krRefractionNone    = 1.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants63(float r) { return r * krRefractionVacuum + r * krRefractionAir + r * krRefractionDiamond + r * krRefractionGlass + r * krRefractionWater + r * krRefractionNone; }

void __stdcall DrawPart(SModelDrawState *state, SCarMeshPart *part, unsigned short lampsOn);   // 0x31AB0
float g_carShine = 0.0f;                                                       // 0x004A1CF4
void Flush2D();                                                                 // 0x1C69C0

#define g_padTime IN_OBJECT(g_game, 0x7060, float *)  // 0x004AE200
// The +0x70 block of InitBlurView. ONLY-MATCHING: an inline helper, with a volatile read of the audio time.
static inline void InitBlurViewTail(SBlurView *view)
{
    view->blur.centre.x = 0.5f;
    view->blur.centre.y = 0.5f;
    view->blur.scaleX = 0.9999f;
    view->blur.scaleY = 0.9999f;
    view->blur.strength = 0.0f;
    view->blur.time = *(volatile float *)&g_audioTime;
    view->fogEnd = 0.0f;
    view->f94 = 0.0f;
    view->f98 = 1.0f;
}

#include <math.h>                          // fabsf
#include "app/racetask.h"                    // g_graphicsManager.m_currentView

#include "app/racetask.h"
#include "cg1/fenode.h"
#include "game/b3game.h"
#include "render/graphicsmgr.h"

#include "cg1/intersection.h"               // SphereInFrustum, CFrustumPlanes
#include "gamemodes/carparts.h"             // EPartState
extern const char *g_globalFontName;                                            // 0x003C84C8 "GlobalFont"
extern const char *g_headFontName;                                              // 0x003C84CC "HeadFont"
extern DWORD g_debugVertexShader;                                               // 0x00460764
extern const DWORD g_debugVSDecl[];                                              // 0x00387CD4
extern bool g_blurEffectsOn;                                                    // 0x004A1D28
void Flush2D();                         // 0x001C69C0

// FUNCTION: 0x000300a0
// The state of a mesh's glass (EGlassState): cracked glass gets its texture and is half opaque, smashed glass 0.6, whole glass has
// its own opacity.
void SetPartMode(SCarMesh *s, int mode)
{
    signed char c = s->cur;
    if (c < 0)
        return;
    switch (mode) {
    case GLASS_CRACKED:
        s->parts[c].mode = 3;
        s->parts[s->cur].f4 = 0.5f;
        break;
    case GLASS_SMASHED:
        s->parts[c].mode = 4;
        s->parts[s->cur].f4 = 0.6f;
        break;
    default:
        s->parts[c].mode = 2;
        s->parts[s->cur].f4 = s->parts[s->cur].f8;
        break;
    }
}

// FUNCTION: 0x00030120
// Turns the file offsets of a freshly loaded set into pointers.
void SCarMesh::Relocate()
{
    partsOff += (int)this;
    for (int i = 0; i < count; i++) {
        SCarMeshPart *e = (SCarMeshPart *)((char *)parts + i * 0x1c);
        e->off_c += (int)e;
    }
}

// 0x45BB20..0x45BB8C: constant block written by ResetModelDrawState.
extern int   g_paintReflection;                                // 0x0045BB20
extern int   g_paintReflection1;                                // 0x0045BB24
extern float g_paintLevelLo[8];                          // 0x0045BB28
extern float g_paintLevelMid[8];                         // 0x0045BB48
extern float g_paintLevelHi[8];                          // 0x0045BB68
extern float g_glassLevelLo;                                // 0x0045BB88
extern float g_glassLevelHi;                                // 0x0045BB8C

// RwXbSetRenderState (rw/rwcore.h), always expanded. Must stay: that one would become a call at some places.
static __forceinline void SetRenderStateInline(RwUInt32 state, RwUInt32 value)
{
    if (!g_rwXbRenderStateDirty[state]) {
        g_rwXbRenderStateDirty[state] = 1;
        g_rwXbRenderStateList[g_rwXbRenderStateNumDirty] = state;
        g_rwXbRenderStateNumDirty++;
    }
    g_rwXbRenderState[state] = value;
}
void __stdcall SetMeshLightAndStreams(const SCarDefinition *car, SCarModelLod *lod, float shine, float lightScale);

// FUNCTION: 0x00031330
HEADER_INLINE(CVec4 TransformDirection(const CMatrix &m, const CVec4 &p))


// FUNCTION: 0x000313a0
// Sets state `id` of texture stage `slot` in the cache of RenderWare's Xbox driver (RwXbSetStageState): queues it once and
// records its value. g_stageState.. are the driver's own arrays under other names (g_rwXbStageState.. in rw/rwcore.h).
// Must stay `extern inline`: its callers in lensflare.cpp then assume that it changes every register, as in the game.
extern inline void SetCarStageState(int slot, int id, int value)
{
    if (!g_stageStateQueued[slot + id * 4]) {
        int n = g_stageStateCount[slot];
        g_stageStateList[slot + n * 4] = id;
        g_stageStateQueued[slot + id * 4] = 1;
        g_stageStateCount[slot] = n + 1;
    }
    g_stageStateValue[slot + id * 4] = value;
}
// FUNCTION: 0x000313e0
// Builds the symmetric 4x4 matrix of an order-2 spherical-harmonic irradiance fit (Ramamoorthi and
// Hanrahan's constants) from nine coefficients; returns `out`.
CMatrix *BuildIrradianceMatrix(CMatrix *out, const void *shCoefficients)
{
    const float *L = (const float *) shCoefficients;
    CVec4 unused;
    struct SMat16 { float f[16]; } irradiance;
    unused.v = _mm_setzero_ps();
    irradiance.f[0] = krIrradianceC1 * L[8];
    irradiance.f[1] = krIrradianceC1 * L[4];
    irradiance.f[2] = krIrradianceC1 * L[7];
    irradiance.f[3] = krIrradianceC2 * L[3];
    irradiance.f[4] = krIrradianceC1 * L[4];
    irradiance.f[5] = -krIrradianceC1 * L[8];
    irradiance.f[6] = krIrradianceC1 * L[5];
    irradiance.f[7] = krIrradianceC2 * L[1];
    irradiance.f[8] = krIrradianceC1 * L[7];
    irradiance.f[9] = krIrradianceC1 * L[5];
    irradiance.f[10] = krIrradianceC3 * L[6];
    irradiance.f[11] = krIrradianceC2 * L[2];
    irradiance.f[12] = krIrradianceC2 * L[3];
    irradiance.f[13] = krIrradianceC2 * L[1];
    irradiance.f[14] = krIrradianceC2 * L[2];
    irradiance.f[15] = krIrradianceC4 * L[0] - krIrradianceC5 * L[6];
    *(SMat16 *) out = irradiance;
    return out;
}

// FUNCTION: 0x000314f0
// Prepares a car for drawing: works out whether its bounding sphere is in the view, and whether any of its panels or wheels has
// come off (PART_FLYING). Callers: CB3TrafficSystem::Render 0x1A4D16 (crashed traffic cars), 0x1AB02A (the racers' cars).
void __stdcall PrepareTrafficView(SCarDefinition *car, SCarDamage *carDamage)
{
    SCarDefinition *placement = car;
    SCarDamage *damage = carDamage;
    SLoadedModel *model = (SLoadedModel *)placement->model;
    CVec4 sphere;
    sphere.x = placement->m.row[3].x;
    sphere.y = placement->m.row[3].y;
    sphere.z = placement->m.row[3].z;
    sphere.w = model->radius;
    unsigned char vis = (unsigned char)SphereInFrustum(&sphere, (const CFrustumPlanes *)g_graphicsManager.m_viewFrustum);
    unsigned char any = 0;
    for (int j = 0; j < model->numPanels; j++) {
        if (damage->partState[j] == PART_FLYING) {
            any = 1;
            break;
        }
    }
    for (int j = 0; j < model->numWheels; j++) {
        if (damage->wheelState[j] == PART_FLYING) {
            any = 1;
            break;
        }
    }
    placement->visible = vis;
    damage->somethingGone = any;
}

// FUNCTION: 0x000315c0
// Prepares a car's meshes for drawing: its light (the matrix from the car's nine coefficients, scaled by `lightScale`) goes to
// shader constant 0x60, and the model's two vertex buffers are bound to streams 0 and 1. `shine` is kept for DrawPart.
// The copy `unscaled` and the rows scaled from the last to the first must stay.
void __stdcall SetMeshLightAndStreams(const SCarDefinition *car, SCarModelLod *lod, float shine, float lightScale)
{
    CMatrix light;
    g_carShine = shine;
    const CMatrix *built = BuildIrradianceMatrix(&light, car->light);
    CMatrix unscaled;
    unscaled = *built;
    CVec4 row3 = unscaled.row[3] * lightScale;
    CVec4 row2 = unscaled.row[2] * lightScale;
    CVec4 row1 = unscaled.row[1] * lightScale;
    CVec4 row0 = unscaled.row[0] * lightScale;
    light.row[0].v = row0.v;
    light.row[1].v = row1.v;
    light.row[2].v = row2.v;
    light.row[3].v = row3.v;
    D3DDevice_SetVertexShaderConstant4(0x60, &light);
    D3DDevice_SetStreamSource(0, (D3DVertexBuffer *)&lod->blob[0], 0x18);
    D3DDevice_SetStreamSource(1, (D3DVertexBuffer *)&lod->blob[1], 8);
}

extern void *g_carMeshTex;                            // 0x004D6C00

// FUNCTION: 0x00031690
// Prepares the drawing of cars: the render and texture-stage states, the eye in vertex shader constant 0x6C, and the textures of
// the underside and the glass in the draw state.
void BeginVehicleRendering(SModelDrawState *drawState)
{
    CVec4 eye = *(const CVec4 *)g_graphicsManager.m_eye;
    RwXbSetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    RwXbSetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
    RwXbSetRenderState(D3DRS_ZWRITEENABLE, TRUE);
    g_rwXbStageTexture[1] = g_carMeshTex;
    D3DDevice_SetVertexShaderConstant1(0x6C, &eye);
    RwXbSetStageState(1, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
    RwXbSetStageState(1, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
    SModelDrawState *state = drawState;
    state->textures[1] = g_graphicsManager.m_undersideTexture;
    state->textures[2] = g_graphicsManager.m_glassTextures[0];
    state->textures[3] = g_graphicsManager.m_glassTextures[1];
    state->textures[4] = g_graphicsManager.m_glassTextures[2];
}

// 0x0034C750, from d3d8ltcg.lib; not in the XDK's headers. The name and the namespace must stay: the linker finds it by them.
namespace D3D { void __stdcall DestroyResource(D3DResource *res); }

// FUNCTION: 0x00031800
// The end of the drawing of cars that BeginVehicleRendering starts: unbinds the index buffer, both vertex streams and the textures of
// stages 0 and 1, and puts the states back (no alpha kill, wrapping, clockwise faces culled).
void EndVehicleRendering()
{
    SD3DDeviceIndices *device = (SD3DDeviceIndices *)D3D__pDevice;      // 0x0035FB48
    // Release the bound index buffer (D3D refcount lives in the top bits of the resource flags;
    // the decrement is tested in place to match the game's code).
    unsigned int *indexBuffer = device->indexBuffer;
    if (indexBuffer) {
        indexBuffer[2] = device->time;
        unsigned int *boundBuffer = device->indexBuffer;
        if (((*boundBuffer -= 0x80000) & 0x78ffff) == 0)
            D3D::DestroyResource((D3DResource *)boundBuffer);
    }
    device->indexBuffer = 0;
    D3DDevice_SetStreamSource(0, NULL, 0);
    D3DDevice_SetStreamSource(1, NULL, 0);
    g_rwXbStageTexture[0] = NULL;
    g_rwXbStageTexture[1] = NULL;
    RwXbSetStageState(0, D3DTSS_ALPHAKILL, D3DTALPHAKILL_DISABLE);
    RwXbSetStageState(1, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
    RwXbSetStageState(1, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
    RwXbSetRenderState(D3DRS_CULLMODE, D3DCULL_CW);
}

// FUNCTION: 0x00031920
// The mesh's place in the world goes (w column forced to 0,0,0,1) to vertex constant 0x74, and its product with the graphics
// manager's view and projection matrix (+0x580) to 0x70, both transposed.
void SetPlacementConstants(const CMatrix *placement)
{
    float world[16];
    world[0] = placement->row[0].x;  world[1] = placement->row[0].y;  world[2] = placement->row[0].z;  world[3] = 0.0f;
    world[4] = placement->row[1].x;  world[5] = placement->row[1].y;  world[6] = placement->row[1].z;  world[7] = 0.0f;
    world[8] = placement->row[2].x;  world[9] = placement->row[2].y;  world[10] = placement->row[2].z; world[11] = 0.0f;
    world[12] = placement->row[3].x; world[13] = placement->row[3].y; world[14] = placement->row[3].z; world[15] = 1.0f;
    XGMATRIX worldViewProj;
    XGMatrixMultiply(&worldViewProj, (XGMATRIX *)world, (XGMATRIX *)g_graphicsManager.m_viewProjMatrix);
    XGMatrixTranspose((XGMATRIX *)world, (const XGMATRIX *)world);
    XGMatrixTranspose(&worldViewProj, &worldViewProj);
    D3DDevice_SetVertexShaderConstant4(0x70, &worldViewProj);
    D3DDevice_SetVertexShaderConstant4(0x74, world);
}

extern "C" void LightDraw(int a, int b, int c);                                 // 0x1D7D10 (RW draw, cdecl)
void RwXbSetRenderStateOOL(unsigned state, unsigned value);                     // 0x15750 (game/gameobj.cpp)

// FUNCTION: 0x00031ab0
// Draws one part of a mesh: binds its texture, picks the pixel shader and constants by the part's pass mask. lampsOn = the
// car's lamps that are on (SCarDefinition::lights without its two low bits): a part with one of these bits in its mask is a
// lamp that is lit now. Parts with a bit of 0x300 are drawn twice: first with the opacity part->f4 (the glass itself), then
// with a reflection.
void __stdcall DrawPart(SModelDrawState *drawState, SCarMeshPart *part, unsigned short lampsOn)
{
    SModelDrawState *state = drawState;
    CTexture *tex = state->textures[part->mode];
    if (tex)
        g_2dBoundTexture = tex;
    RwXbSetStageState(0, D3DTSS_ALPHAKILL, D3DTALPHAKILL_DISABLE);
    if (part->mask & 2) {
        RwXbSetRenderState(D3DRS_ALPHABLENDENABLE, part->f14);
        RwXbSetPixelShader(g_graphicsManager.m_carPassMask02PS);
    } else if (part->mask & lampsOn & 0xFC) {
        RwXbSetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
        RwXbSetPixelShader(g_graphicsManager.m_carPassMaskFCPS);
    } else {
        // The constants of the reflecting parts, from the paint's levels or the glass's: vertex shader 0x6F, pixel shader 0xE
        // (the colour of the light, and a level in w), 0xF (two levels) and 3 (how much this car shines, see SetMeshLightAndStreams).
        CVec4 lightAndLevel, glassColour, shine, vertexConst;
        {
            CVec4 light = g_environment.m_lightColour;
            lightAndLevel.x = light.x;
            lightAndLevel.y = light.y;
            lightAndLevel.z = light.z;
        }
        CVec4 levels;
        float one;
        float rest;                     // 1 - the first level
        if ((part->mask & 0x300) == 0) {
            // paint
            RwXbSetRenderStateOOL(D3DRS_ALPHABLENDENABLE, part->f14);
            float level;
            if (part->f14) {
                RwXbSetPixelShader(g_graphicsManager.m_carBlendedPS);
                level = 0.5f;
            } else {
                RwXbSetPixelShader(g_graphicsManager.m_carOpaquePS);
                level = state->reflection->levelLo[state->palette];
            }
            lightAndLevel.w = level;
            int palette = state->palette;
            vertexConst = *(const CVec4 *)state->paintConst;
            SPaintReflection *tune = state->reflection;
            one = 1.0f;
            rest = one - tune->levelMid[palette];
            float inverse = part ? one / rest : one / rest;     // ONLY-MATCHING: equal arms, for the choice of registers
            float quarter = inverse * 0.25f;
            levels.w = quarter * tune->levelHi[palette];
        } else {
            // glass: first itself, in black with its opacity, then its reflection
            glassColour.x = 0.0f;
            glassColour.y = 0.0f;
            glassColour.z = 0.0f;
            glassColour.w = part->f4;
            SetRenderStateInline(D3DRS_ALPHABLENDENABLE, TRUE);
            SetCarStageState(0, D3DTSS_ALPHAKILL, D3DTALPHAKILL_ENABLE);
            RwXbSetPixelShader(g_graphicsManager.m_carGlassPS);
            D3DDevice_SetPixelShaderConstant(0xD, &glassColour, 1);
            LightDraw(D3DPT_TRIANGLESTRIP, (unsigned short)part->f10, part->off_c);
            RwXbSetPixelShader(g_graphicsManager.m_carGlassReflectionPS);
            vertexConst = *(const CVec4 *)state->glassConst;
            SPaintReflection *tune = state->reflection;
            one = 1.0f;
            rest = one - tune->glassLo;
            float inverse = part ? one / rest : one / rest;     // ONLY-MATCHING: as above
            float quarter = inverse * 0.25f;
            levels.w = quarter * tune->glassHi;
            lightAndLevel.w = kPoint8;
        }
        levels.x = one;
        levels.y = one;
        levels.z = rest;
        D3DDevice_SetVertexShaderConstant1(0x6F, &vertexConst);
        D3DDevice_SetPixelShaderConstant(0xE, &lightAndLevel, 1);
        D3DDevice_SetPixelShaderConstant(0xF, &levels, 1);
        shine.x = 0.0f;
        shine.y = 0.0f;
        shine.z = 0.0f;
        shine.w = g_carShine;
        D3DDevice_SetPixelShaderConstant(3, &shine, 1);
    }
    LightDraw(D3DPT_TRIANGLESTRIP, (unsigned short)part->f10, part->off_c);
}

// FUNCTION: 0x00031e10
// Draws every part of the set whose pass mask intersects `mask`.
void __stdcall DrawMeshParts(SModelDrawState *state, int unused1, const CMatrix *placement, SCarMesh *set,
                             float unused2, unsigned short mask, unsigned short lampsOn)
{
    CONV_STACK(unused1);
    CONV_STACK(unused2);
    SetPlacementConstants(placement);
    RwXbSetVertexShader(g_graphicsManager.m_carVS);
    for (int i = 0; i < set->count; i++) {
        if ((set->parts[i].mask & mask) != 0)
            DrawPart(state, &set->parts[i], lampsOn);
    }
}

// FUNCTION: 0x00031e70
// Draws the parts of a set that intersect `partMask` with a palette of `matrixCount` matrices: each matrix is transposed and its
// first three rows go to vertex constants 0xA7.., then constants 0xA4..0xA6 get an identity 3x4. (The library adds 0x60 to
// the numbers below.)
void __stdcall DrawMeshPartsSkinned(SModelDrawState *state, int unused1, const CMatrix *placement, int matrixCount, SCarMesh *set,
                                    float unused2, unsigned short partMask, unsigned short lampsOn, const CMatrix *matrices)
{
    CONV_STACK(unused1);
    CONV_STACK(unused2);
    CONV_STACK(set);
    SetPlacementConstants(placement);
    RwXbSetVertexShader(g_graphicsManager.m_carSkinnedVS);
    CVec4 palette[8 * 3];
    CVec4 transposed[4];
    for (int i = 0; i < matrixCount; i++) {
        XGMatrixTranspose((XGMATRIX *)transposed, (const XGMATRIX *)&matrices[i]);
        palette[i * 3 + 0].v = transposed[0].v;
        palette[i * 3 + 1].v = transposed[1].v;
        palette[i * 3 + 2].v = transposed[2].v;
    }
    D3DDevice_SetVertexShaderConstant(0x47, palette, matrixCount * 3);
    CVec4 identity[3];
    identity[0].v = _mm_setzero_ps();
    identity[1].v = _mm_setzero_ps();
    identity[2].v = _mm_setzero_ps();
    identity[0].x = 1.0f;
    identity[1].y = 1.0f;
    identity[2].z = 1.0f;
    D3DDevice_SetVertexShaderConstant(0x44, identity, 3);
    for (int i = 0; i < set->count; i++) {
        if ((set->parts[i].mask & partMask) != 0)
            DrawPart(state, &set->parts[i], lampsOn);
    }
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
const char *g_globalFontName = "GlobalFont";             // 0x003C84C8
const char *g_headFontName = "HeadFont";                 // 0x003C84CC
// The three linked-in bitmap fonts (render/bitmapfonts.h). The fonts themselves lie in front of these words, 0x3C84D8-0x3E7B98;
// they are artwork, so they stay names whose bytes come from the disc image.
extern unsigned char g_globalFontData[];                 // 0x003C84D8
extern unsigned char g_fontTexDictGlobal[];              // 0x003C9BB8
extern unsigned char g_smallFontData[];                  // 0x003E23B8
extern unsigned char g_fontTexDict1[];                   // 0x003E3A98
extern unsigned char g_headFontData[];                   // 0x003D9CB8
extern unsigned char g_fontTexDict2[];                   // 0x003DA2B8
SBitmapFont g_fontGlobal = { (CFont *)g_globalFontData, (CTexDict *)g_fontTexDictGlobal, 0x10100 };      // 0x003E7B98
SBitmapFont g_fontSmall  = { (CFont *)g_smallFontData,  (CTexDict *)g_fontTexDict1,      0x4100 };       // 0x003E7BA4
SBitmapFont g_fontHead   = { (CFont *)g_headFontData,   (CTexDict *)g_fontTexDict2,      0x8100 };       // 0x003E7BB0
int g_paintReflection;                                          // 0x0045BB20
int g_paintReflection1;                                          // 0x0045BB24
float g_paintLevelLo[8];                                  // 0x0045BB28
float g_paintLevelMid[8];                                 // 0x0045BB48
float g_paintLevelHi[8];                                  // 0x0045BB68
float g_glassLevelLo;                                        // 0x0045BB88
float g_glassLevelHi;                                        // 0x0045BB8C
DWORD g_debugVertexShader;                               // 0x00460764
CGraphicsManager g_graphicsManager;                      // 0x004D6170
void *g_carMeshTex;                                    // 0x004D6C00
// ==== end of data ====
