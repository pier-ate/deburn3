// CLightVolume (include/render/lightvolume.h): sets the shaders, constants and render states for a mesh of the track by the
// type of its material. Also the states of a frame's start and of the blur and trail passes. The class name is ours and
// doubtful: the meshes are ordinary scenery.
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
#include "core/rdataconst.h"
#include <xtl.h>
#include "render/lightvolume.h"
#include "render/graphicsmgr.h"
#include "rw/rwcore.h"
#include "cg1/twod.h"                     // g_2dBoundTexture
#include "world/environment.h"            // g_environment
#include "game/gameobj.h"                  // RwXbSetRenderStateOOL
#include <math.h>
#include "world/texanim.h"                 // g_graphicsManager.m_texAnimPhase
#include "cg1/viewcamera.h"

// The file's own constants, in the game's order.
const float krLightVolumeScale = 0.75f;                                 // nothing in our source reads the first and the third
const float krBlurDepthScale   = 16777200.0f;                           // the largest depth written, one step of 16 below 2^24
const float krLightVolumeFade  = 0.9f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants72(float r) { return r * krLightVolumeScale + r * krLightVolumeFade; }


// FUNCTION: 0x00038c60
// Must stay an inline function of the header (include/render/lightvolume.h) that Setup calls.
HEADER_INLINE(void CLightVolume::SetBox(const CLightBox &box))

extern D3DResource *g_blurPassResource;           // 0x004A1D10 (a D3D resource released by 0x39140)

// Four floats built from four arguments (an unaligned vector constant for the vertex shader).
struct SConst4
{
    float x, y, z, w;
    SConst4(float a, float b, float c, float d) : x(a), y(b), z(c), w(d) {}
};

// The fields of a CEnvEntry (include/world/environment.h) that 0x38D10 reads, laid over its padding.
struct SEnvFogView                      // starts at entry +0x10
{
    float m_fogRGB[3];                  // +0x10 fog colour (0..1)
    float m_pad1C;
    float m_fogEnd;                     // +0x20
    float m_fogRange;                   // +0x24 > 0 enables the fog states
};

// The negated colour of an environment entry.
static inline CVec4 NegatedColour(const CVec4 &c)
{
    CVec4 n = -c;
    return n;
}


// FUNCTION: 0x00038d10 Render_Begin
// Sets the frame's fog and light vertex-shader constants (0x78, 0x61, 0x60, 0x70) from the current
// environment entry, programs the fog render states and puts stage 0 back to the draw defaults.
// `m2` must be set before `fog`.
void Render_Begin()
{
    CVec4 col = g_environment.m_entries[g_environment.m_entry].m_sunDir;      // the sun's direction
    CVec4 negCol = NegatedColour(col);
    const SEnvFogView &e = *(const SEnvFogView *)((char *) & g_environment.m_entries[g_environment.m_entry] + 0x10);
    CVec4 lightB = *(CVec4 *)g_graphicsManager.m_eye;
    float m2 = -2.0f;
    SConst4 fog(krOneOverFarDistance, 0.0f, e.m_fogEnd, 0.0f);
    float b;
    if (0.0f < e.m_fogRange) {
        float a = e.m_fogEnd * 0.05f;
        b = (e.m_fogEnd - a) / e.m_fogRange + a;
        RwXbSetRenderState(0x8A, ((((((int)(127.5f * e.m_fogRGB[0])) | 0xFFFFFF00) << 8 | (((int)(e.m_fogRGB[1] * 127.5f)) & 0xFF)) << 8) | (((int)(e.m_fogRGB[2] * 127.5f)) & 0xFF)));
        RwXbSetRenderState(0x5E, *(RwUInt32 *) & a);
        RwXbSetRenderState(0x5F, *(RwUInt32 *) & b);
        RwXbSetRenderState(0x5D, 3);
        RwXbSetRenderState(0x5C, 1);
    }
    D3DDevice_SetVertexShaderConstant1(0x78, &fog);
    lightB.y += 5.0f;
    RwXbSetRenderState(0x40, 1);
    RwXbSetRenderState(0x3C, 0);
    RwXbSetRenderState(0x3D, 0x40);
    RwXbSetRenderState(0x3A, 0x204);
    RwXbSetRenderState(0x9D, 0x3F666666);
    RwXbSetStageState(0, 6, *(RwUInt32 *) & m2);
    RwXbSetStageState(0, 3, 2);
    RwXbSetStageState(0, 4, 2);
    RwXbSetStageState(0, 5, 2);
    D3DDevice_SetVertexShaderConstant4(0x70, g_graphicsManager.m_viewProjTransposed);
    D3DDevice_SetVertexShaderConstant1(0x61, &negCol);
    D3DDevice_SetVertexShaderConstant1(0x60, &lightB);
}

// FUNCTION: 0x00039140
// Restores the default render and texture-stage states after the blur passes (via the RenderWare Xbox
// driver's deferred state queues), unbinds the vertex stream and releases the held resource.
void ResetBlurPassStates()
{
    RwXbSetRenderState(0x93, 0x900);
    RwXbSetRenderState(0x43, 0x01010101);
    RwXbSetRenderState(0x5C, 0);
    RwXbSetRenderState(0x97, 0);
    RwXbSetStageState(0, 3, 2);
    RwXbSetStageState(0, 4, 2);
    RwXbSetStageState(0, 5, 1);
    RwXbSetStageState(0, 11, 0);
    RwXbSetStageState(0, 10, 0);
    RwXbSetStageState(0, 6, 0);
    RwXbSetStageState(1, 0, 1);
    RwXbSetStageState(1, 1, 1);
    RwXbSetStageState(2, 0, 1);
    RwXbSetStageState(2, 1, 1);
    g_rwXbStageTexture[1] = NULL;
    D3DDevice_SetStreamSource(0, NULL, 0);
    if (g_blurPassResource) {
        D3DResource_Release(g_blurPassResource);
        g_blurPassResource = NULL;
    }
}

class CViewCamera;
// A type record as SetType 0x393C0 reads it: kind = which shaders, flags = render states.
struct SLightTypeA
{
    int            kind;                // +0x00
    float          a;                   // +0x04 (tint scale)
    float          b;                   // +0x08
    C2DTexture   **textures;            // +0x0C
    signed char    texIndex;            // +0x10
    char           pad11[0x0B];
    float          scroll;              // +0x1C
    float          factor;              // +0x20
    unsigned short flags;               // +0x24 (1, 2, 0x10, 0x18, 0x20, 0x40, 0x80; bit 10: 0x40 off)
};

// FUNCTION: 0x000393c0 ?SetType@CLightVolume@@QAEXPAH@Z
// Binds the shaders, constants, texture and render states of a type for the track's meshes (DrawLightChainA 0x1AD510,
// CMeshRenderer::RenderGroup 0x1AD050). Kinds: 1 and 7 tinted by the light, 2 the same relative to the camera, 3 in screen
// space with the off-screen scene as second texture, 4 additive (returns early), 5 nothing, the others the plain lit shaders.
// Must stay: each case and each arm sends its constant itself, and `target` in case 2 comes first.
void CLightVolume::SetType(int *t)
{
    SLightTypeA *ty = (SLightTypeA *)t;
    type = t;
    const CVec4 &env = g_environment.m_lightColour;
    switch (*t) {
    case 7: {
        CVec4 vc, pc;
        vc.x = 1.0f; vc.y = 0.0f; vc.z = 0.0f; vc.w = ty->b;
        CVec4 e = env * ty->a;
        pc.x = e.x; pc.y = e.y; pc.z = e.z; pc.w = ty->factor;
        if (ty->flags & 0x40)
            RwXbSetVertexShader(g_graphicsManager.m_trackTintFlag40VS);
        else
            RwXbSetVertexShader(g_graphicsManager.m_trackTintVS);
        RwXbSetPixelShader(g_graphicsManager.m_trackKind7PS);
        D3DDevice_SetVertexShaderConstant1(0x62, &vc);
        D3DDevice_SetPixelShaderConstant(0, &pc, 1);
        break;
    }
    case 1: {
        CVec4 vc, pc;
        vc.x = 1.0f; vc.y = 0.0f; vc.z = 0.0f; vc.w = ty->b;
        CVec4 e = env * ty->a;
        pc.x = e.x; pc.y = e.y; pc.z = e.z; pc.w = ty->factor;
        if (ty->flags & 0x40)
            RwXbSetVertexShader(g_graphicsManager.m_trackTintFlag40VS);
        else
            RwXbSetVertexShader(g_graphicsManager.m_trackTintVS);
        RwXbSetPixelShader(g_graphicsManager.m_trackKind1PS);
        if (ty->flags & 0x10)
            RwXbSetRenderStateOOL(0x3D, 4);
        D3DDevice_SetVertexShaderConstant1(0x62, &vc);
        D3DDevice_SetPixelShaderConstant(0, &pc, 1);
        break;
    }
    case 3: {
        CVec4 vc, pc;
        vc.x = krHalfFrame; vc.y = 320.0f; vc.z = 240.0f; vc.w = -240.0f;
        CVec4 e = env;
        pc.x = e.x; pc.y = e.y; pc.z = e.z; pc.w = ty->factor;
        RwXbSetVertexShader(g_graphicsManager.m_trackScreenSpaceVS);
        RwXbSetPixelShader(g_graphicsManager.m_trackScreenSpacePS);
        D3DDevice_SetVertexShaderConstant1(0x64, &vc);
        D3DDevice_SetPixelShaderConstant(0, &pc, 1);
        break;
    }
    case 10: {
        CVec4 pc;
        CVec4 e = env;
        pc.x = e.x; pc.y = e.y; pc.z = e.z; pc.w = ty->factor;
        RwXbSetVertexShader(g_graphicsManager.m_trackVS);
        RwXbSetPixelShader(g_graphicsManager.m_trackKind10PS);
        D3DDevice_SetPixelShaderConstant(0, &pc, 1);
        break;
    }
    case 6: {
        CVec4 pc;
        pc.x = 0.0f; pc.y = 0.0f; pc.z = 0.0f; pc.w = ty->factor;
        RwXbSetVertexShader(g_graphicsManager.m_trackVS);
        RwXbSetPixelShader(g_graphicsManager.m_trackKind6PS);
        D3DDevice_SetPixelShaderConstant(0, &pc, 1);
        break;
    }
    case 4:
        RwXbSetVertexShader(g_graphicsManager.m_trackAdditiveVS);
        RwXbSetPixelShader(g_graphicsManager.m_trackAdditivePS);
        RwXbSetRenderStateOOL(0x97, 1);
        RwXbSetRenderStateOOL(0x3B, 1);
        RwXbSetRenderStateOOL(0x43, 0x1010101);
        RwXbSetRenderStateOOL(0x40, 0);
        g_2dBoundTexture = NULL;
        return;
    case 5:
        return;
    case 8: {
        CVec4 pc;
        RwXbSetVertexShader(g_graphicsManager.m_trackKind8VS);
        if (ty->flags & 0x18) {
            RwXbSetPixelShader(g_graphicsManager.m_trackKind8Flag18PS);
            pc.x = 0.0f; pc.y = 0.0f; pc.z = 0.0f;
            pc.w = ty->factor;
        } else if (ty->flags & 0x80) {
            RwXbSetPixelShader(g_graphicsManager.m_trackKind8Flag80PS);
            CVec4 e = env;
            pc.x = e.x; pc.y = e.y; pc.z = e.z;
            pc.w = ty->factor;
        } else {
            RwXbSetPixelShader(g_graphicsManager.m_trackKind8PS);
            pc.x = 0.0f; pc.y = 0.0f; pc.z = 0.0f;
            pc.w = ty->factor;
        }
        D3DDevice_SetPixelShaderConstant(0, &pc, 1);
        break;
    }
    case 9: {
        CVec4 pc;
        pc.x = 0.0f; pc.y = 0.0f; pc.z = 0.0f; pc.w = ty->factor;
        RwXbSetVertexShader(g_graphicsManager.m_trackKind9VS);
        if (ty->flags & 0x18)
            RwXbSetPixelShader(g_graphicsManager.m_trackKind6PS);
        else
            RwXbSetPixelShader(g_graphicsManager.m_trackPS);
        D3DDevice_SetPixelShaderConstant(0, &pc, 1);
        break;
    }
    case 2: {
        CVec4 c40, c30, c10, pc;
        CViewTarget *target = g_graphicsManager.m_currentView->m_target;
        c40.x = 0.5f; c40.y = ty->a; c40.z = 0.0f; c40.w = ty->b;
        c30.x = 1.0f; c30.y = 1.0f; c30.z = 1.0f; c30.w = 1.0f;
        CVec4 e = env * ty->a;
        pc.x = e.x; pc.y = e.y; pc.z = e.z; pc.w = ty->factor;
        const CVec4 &right = target->m_placement.ToMatrix().row[0];
        c10.x = right.x; c10.y = right.y; c10.z = right.z; c10.w = 1.0f;
        RwXbSetVertexShader(g_graphicsManager.m_trackCameraTintVS);
        RwXbSetPixelShader(g_graphicsManager.m_trackCameraTintPS);
        D3DDevice_SetVertexShaderConstant1(0x64, &pc);
        D3DDevice_SetVertexShaderConstant1(0x65, &c40);
        D3DDevice_SetVertexShaderConstant1(0x67, &c10);
        D3DDevice_SetVertexShaderConstant1(0x68, &c30);
        D3DDevice_SetPixelShaderConstant(0, &pc, 1);
        break;
    }
    default: {
        CVec4 pc;
        pc.x = 0.0f; pc.y = 0.0f; pc.z = 0.0f; pc.w = ty->factor;
        RwXbSetVertexShader(g_graphicsManager.m_trackVS);
        RwXbSetPixelShader(g_graphicsManager.m_trackPS);
        D3DDevice_SetPixelShaderConstant(0, &pc, 1);
        break;
    }
    }
    // The textures, then the render states from the flags: 1 blend with what is there, 0x10 alpha test, 0x400 no writing of depth,
    // 0x20 both sides of a face, 0x200 a texture that scrolls. (0x3B, 0x3C, 0x40, 0x93 are D3DRS_ALPHABLENDENABLE,
    // ALPHATESTENABLE, ZWRITEENABLE and CULLMODE.)
    if (ty->textures)
        g_2dBoundTexture = ty->textures[ty->texIndex];
    else
        g_2dBoundTexture = NULL;
    if (*t == 3) {
        RwXbSetStageState(1, 0, 3);
        RwXbSetStageState(1, 1, 3);
        g_rwXbStageTexture[1] = g_graphicsManager.m_blurSurfaces[0];
    } else {
        g_rwXbStageTexture[1] = 0;
    }
    g_rwXbStageTexture[2] = 0;
    RwXbSetStageState(0, 0xA, 0);
    RwXbSetRenderState(0x97, 0);
    RwXbSetRenderState(0x40, ~(ty->flags >> 10) & 1);
    if (ty->flags & 1) {
        RwXbSetRenderState(0x3B, 1);
        RwXbSetRenderState(0x43, 0x10101);
    } else {
        RwXbSetRenderState(0x43, 0x1010101);
        RwXbSetRenderState(0x3B, 0);
    }
    if (ty->flags & 0x10) {
        RwXbSetRenderState(0x3C, 1);
        RwXbSetRenderState(0x43, 0x10101);
    } else {
        RwXbSetRenderState(0x3C, 0);
    }
    RwXbSetStageState(0, 0xB, (ty->flags & 2) << 1);
    if (ty->flags & 0x20)
        RwXbSetRenderState(0x93, 0);
    else
        RwXbSetRenderState(0x93, g_graphicsManager.m_rsDefault93);
    if (ty->flags & 0x200) {
        CVec4 scrollConst;
        scrollConst.x = 1.0f - (ty->scroll - floor(ty->scroll));
        scrollConst.y = 0.0f;
        scrollConst.z = 0.0f;
        D3DDevice_SetVertexShaderConstant1(0x63, &scrollConst);
    } else {
        CVec4 scrollConst;
        scrollConst.x = 0.0f;
        scrollConst.y = 0.0f;
        scrollConst.z = 0.0f;
        D3DDevice_SetVertexShaderConstant1(0x63, &scrollConst);
    }
}

// FUNCTION: 0x00039d60
// Sets up the blur quad's draw state: the vertex-shader constant, the manager's blur shaders, the
// render states and stage 0 reading the second blur texture.
void SetBlurPassStates()
{
    SConst4 blurConstants(krBlurDepthScale, 0.0f, 0.5f, -0.5f);
    SConst4 shaderConstant = blurConstants;
    D3DDevice_SetVertexShaderConstant1(100, &shaderConstant);
    RwXbSetVertexShader(g_graphicsManager.m_blurVS);
    RwXbSetPixelShader(g_graphicsManager.m_blurPS);
    RwXbSetRenderState(0x3B, 0);
    RwXbSetRenderState(0x3C, 0);
    RwXbSetRenderState(0x40, 0);
    RwXbSetRenderState(0x43, 0x01010101);
    RwXbSetRenderState(0x93, 0);
    g_rwXbStageTexture[0] = g_graphicsManager.m_blurTextures[1];
    RwXbSetStageState(0, 0, 3);
    RwXbSetStageState(0, 1, 3);
    RwXbSetStageState(0, 3, 2);
    RwXbSetStageState(0, 4, 2);
}

// FUNCTION: 0x00039f60
// Sets up the draw state of the pass with the water's textures (the name with "Trail" is ours and wrong): the vertex-shader
// constant, the shaders, the render states and the stage states of two stages (stage 0 the bump map of this moment, stage 1
// "WaterFresnel" with a bump matrix).
void SetWaterPassStates()
{
    SConst4 constTemplate(0.0f, 0.0f, 0.5f, -0.5f);
    SConst4 shaderConst = constTemplate;
    D3DDevice_SetVertexShaderConstant1(100, &shaderConst);
    RwXbSetRenderState(0x40, 1);
    RwXbSetRenderState(0x3B, 1);
    RwXbSetRenderState(0x43, 0x01010101);
    RwXbSetRenderState(0x93, 0);
    RwXbSetRenderState(0x3C, 0);
    RwXbSetVertexShader(g_graphicsManager.m_waterVS);
    RwXbSetPixelShader(g_graphicsManager.m_waterPS);
    g_rwXbStageTexture[0] = (&g_graphicsManager.m_waterTextures[1])[g_graphicsManager.m_texAnimPhase];
    RwXbSetStageState(0, 5, 2);
    RwXbSetStageState(0, 10, 0xE0000000);
    RwXbSetStageState(0, 11, 0);
    RwXbSetStageState(0, 3, 3);
    RwXbSetStageState(0, 4, 3);
    RwXbSetStageState(0, 0, 1);
    RwXbSetStageState(0, 1, 1);
    float minusOne = -1.0f;
    RwXbSetStageState(0, 6, *(RwUInt32 *)&minusOne);
    g_rwXbStageTexture[1] = g_graphicsManager.m_waterTextures[0];
    RwXbSetStageState(1, 0, 3);
    RwXbSetStageState(1, 1, 3);
    RwXbSetStageState(1, 0x16, 0);
    RwXbSetStageState(1, 0x17, 0);
    RwXbSetStageState(1, 0x19, 0);
    RwXbSetStageState(1, 0x18, 0);
    float half = 0.5f;
    RwXbSetStageState(1, 0x16, *(RwUInt32 *)&half);
    RwXbSetStageState(1, 0x17, 0);
    RwXbSetStageState(1, 0x19, 0);
    RwXbSetStageState(1, 0x18, *(RwUInt32 *)&half);
}


// The same type record as SetTypeB 0x3A3C0 reads it.
struct SLightTypeB
{
    int            kind;                // +0x00
    int            pad04[2];
    C2DTexture   **textures;            // +0x0C
    signed char    texIndex;            // +0x10
    char           pad11[0x0B];
    float          scroll;              // +0x1C
    float          factor;              // +0x20
    unsigned short flags;               // +0x24 (1: 0x3B on, 2: stage bit, 0x20: 0x93 off, 0x200: scroll
                                        //  about the fraction)
};

struct SRgba { float x, y, z, w; };

// FUNCTION: 0x0003a3c0 ?SetTypeB@CLightVolume@@QAEXPAH@Z
// Binds the vertex/pixel shaders, pixel-shader constant, texture and render state for a light-volume
// type record (sibling of SetType). The scroll constant must be built and sent in each arm of the flag test.
void CLightVolume::SetTypeB(int *typeRecord)
{
    SLightTypeB *rec = (SLightTypeB *)typeRecord;
    type = typeRecord;
    RwXbSetRenderState(0x43, 0x10101);
    switch (*typeRecord) {
    case 4:
        RwXbSetVertexShader(g_graphicsManager.m_trackAdditiveVS);
        RwXbSetPixelShader(g_graphicsManager.m_trackAdditivePS);
        RwXbSetRenderStateOOL(0x97, 1);
        RwXbSetRenderStateOOL(0x3B, 1);
        g_2dBoundTexture = NULL;
        return;
    case 10: {
        CVec4 envColor = g_environment.m_lightColour;
        CVec4 psConst;
        psConst.x = envColor.x;
        psConst.y = envColor.y;
        psConst.z = envColor.z;
        psConst.w = rec->factor;
        RwXbSetVertexShader(g_graphicsManager.m_trackVS);
        RwXbSetPixelShader(g_graphicsManager.m_trackKind10PS);
        RwXbSetRenderStateOOL(0x43, 0x1010101);
        D3DDevice_SetPixelShaderConstant(0, &psConst, 1);
        break;
    }
    case 3:
        RwXbSetVertexShader(g_graphicsManager.m_trackVS);
        RwXbSetPixelShader(g_graphicsManager.m_trackPS);
        break;
    case 6: {
        CVec4 psConst;
        psConst.x = 0.0f;
        psConst.y = 0.0f;
        psConst.z = 0.0f;
        psConst.w = rec->factor;
        RwXbSetVertexShader(g_graphicsManager.m_trackVS);
        RwXbSetPixelShader(g_graphicsManager.m_trackKind6PS);
        D3DDevice_SetPixelShaderConstant(0, &psConst, 1);
        break;
    }
    default: {
        CVec4 psConst;
        psConst.x = 0.0f;
        psConst.y = 0.0f;
        psConst.z = 0.0f;
        psConst.w = rec->factor;
        RwXbSetVertexShader(g_graphicsManager.m_trackVS);
        RwXbSetPixelShader(g_graphicsManager.m_trackPS);
        D3DDevice_SetPixelShaderConstant(0, &psConst, 1);
        break;
    }
    }
    if (rec->textures)
        g_2dBoundTexture = rec->textures[rec->texIndex];
    else
        g_2dBoundTexture = NULL;
    RwXbSetRenderState(0x40, 1);
    RwXbSetRenderState(0x97, 0);
    if (rec->flags & 1)
        RwXbSetRenderState(0x3B, 1);
    else
        RwXbSetRenderState(0x3B, 0);
    RwXbSetStageState(0, 0xB, (rec->flags & 2) << 1);
    if (rec->flags & 0x20)
        RwXbSetRenderState(0x93, 0);
    else
        RwXbSetRenderState(0x93, g_graphicsManager.m_rsDefault93);
    if (rec->flags & 0x200) {
        CVec4 scrollConst;
        scrollConst.x = 1.0f - (rec->scroll - floor(rec->scroll));
        scrollConst.y = 0.0f;
        scrollConst.z = 0.0f;
        D3DDevice_SetVertexShaderConstant1(0x63, &scrollConst);
    } else {
        CVec4 scrollConst;
        scrollConst.x = 0.0f;
        scrollConst.y = 0.0f;
        scrollConst.z = 0.0f;
        D3DDevice_SetVertexShaderConstant1(0x63, &scrollConst);
    }
}

// FUNCTION: 0x0003a740
// Sets the volume up for one draw: geometry, range test, an optional spin about z driven by the
// world clock (`turnsPerSecond` turns per second), the type's state, and the vertex stream.
void CLightVolume::Setup(void *vb, int mode, const CLightBox &box, int *type, float nearDist,
                         float farDist, float turnsPerSecond, bool rotate)
{
    vertexBuffer = vb;
    rangeMode = mode;
    nearSq = nearDist;
    farSq = farDist;
    hasMatrix = rotate;
    SetBox(box);
    if (rotate) {
        CVec4 axis;
        axis.x = 0.0f;
        axis.y = 0.0f;
        axis.z = 1.0f;
        float radians = g_worldTime * turnsPerSecond * 6.2831855f;
        matrix = CMatrix::Rotation(axis, radians * kRadToDeg);
    }
    SetType(type);
    if (*this->type == 9)
        D3DDevice_SetStreamSource(0, (D3DVertexBuffer *)vertexBuffer, 24);
    else
        D3DDevice_SetStreamSource(0, (D3DVertexBuffer *)vertexBuffer, 20);
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
D3DResource *g_blurPassResource = 0;                               // 0x004A1D10
CLightVolume g_lightVolume;                              // 0x00549E50
// ==== end of data ====
