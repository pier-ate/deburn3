// CInstancedMesh (include/render/instancedmesh.h): sets the shaders, constants and render states for a mesh of the track by the
// type of its material. Also the states before and after the track is drawn and those of the water's two passes. The class name
// is ours: the meshes are the road and ordinary scenery, some of it drawn many times.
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
#include "render/instancedmesh.h"
#include "render/graphicsmgr.h"
#include "rw/rwcore.h"
#include "cg1/twod.h"                     // g_2dBoundTexture
#include "world/environment.h"            // g_environment
#include "game/gameobj.h"                  // RwXbSetRenderStateOOL
#include <math.h>
#include "world/texanim.h"                 // g_graphicsManager.m_waterFrame
#include "cg1/viewcamera.h"

// The file's own constants, in the game's order.
const float krLightVolumeScale = 0.75f;                                 // nothing in our source reads the first and the third
const float krFarthestDepth   = 16777200.0f;                           // the largest depth written, one step of 16 below 2^24
const float krLightVolumeFade  = 0.9f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants72(float r) { return r * krLightVolumeScale + r * krLightVolumeFade; }


// FUNCTION: 0x00038c60
// Must stay an inline function of the header (include/render/instancedmesh.h) that Setup calls.
HEADER_INLINE(void CInstancedMesh::SetBox(const SMeshBox &box))

extern D3DResource *g_blurPassResource;           // 0x004A1D10 (a D3D resource released by 0x39140)

// The three colours without the alpha channel, for D3DRS_COLORWRITEENABLE.
#define COLORWRITE_RGB (D3DCOLORWRITEENABLE_RED | D3DCOLORWRITEENABLE_GREEN | D3DCOLORWRITEENABLE_BLUE)

// Four floats built from four arguments (an unaligned vector constant for the vertex shader).
struct SConst4
{
    float x, y, z, w;
    SConst4(float a, float b, float c, float d) : x(a), y(b), z(c), w(d) {}
};

// A vector negated (Render_Begin: the direction from the sun).
static inline CVec4 Negated(const CVec4 &c)
{
    CVec4 n = -c;
    return n;
}


// FUNCTION: 0x00038d10 Render_Begin
// Before each part of the track is drawn: the vertex-shader constants for the fog (0x78), the direction from the sun (0x61),
// a point 5 above the camera (0x60) and the view (0x70), the fog's render states if the track has fog, and stage 0 back to the
// draw defaults (linear filters, sharper mipmaps).
// `mipBias` must be set before `fog`.
void Render_Begin()
{
    CVec4 toSun = g_environment.m_entries[g_environment.m_entry].m_sunDir;
    CVec4 fromSun = Negated(toSun);
    const SEnvFog &e = g_environment.m_entries[g_environment.m_entry].m_fog;
    CVec4 aboveEye = *(CVec4 *)g_graphicsManager.m_eye;
    float mipBias = -2.0f;
    SConst4 fog(krOneOverFarDistance, 0.0f, e.m_end, 0.0f);
    float fogEnd;
    if (0.0f < e.m_range) {
        float fogStart = e.m_end * 0.05f;
        fogEnd = (e.m_end - fogStart) / e.m_range + fogStart;
        RwXbSetRenderState(D3DRS_FOGCOLOR,((((((int)(127.5f * e.m_colour.x)) | 0xFFFFFF00) << 8 | (((int)(e.m_colour.y * 127.5f)) & 0xFF)) << 8) | (((int)(e.m_colour.z * 127.5f)) & 0xFF)));
        RwXbSetRenderState(D3DRS_FOGSTART, *(RwUInt32 *) & fogStart);
        RwXbSetRenderState(D3DRS_FOGEND, *(RwUInt32 *) & fogEnd);
        RwXbSetRenderState(D3DRS_FOGTABLEMODE, D3DFOG_LINEAR);
        RwXbSetRenderState(D3DRS_FOGENABLE, TRUE);
    }
    D3DDevice_SetVertexShaderConstant1(0x78, &fog);
    aboveEye.y += 5.0f;
    RwXbSetRenderState(D3DRS_ZWRITEENABLE, TRUE);
    RwXbSetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
    RwXbSetRenderState(D3DRS_ALPHAREF, 0x40);
    RwXbSetRenderState(D3DRS_ALPHAFUNC, D3DCMP_GREATER);
    RwXbSetRenderState(D3DRS_LINEWIDTH, 0x3F666666);        // 0.9f
    RwXbSetStageState(0, D3DTSS_MIPMAPLODBIAS, *(RwUInt32 *) & mipBias);
    RwXbSetStageState(0, D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
    RwXbSetStageState(0, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
    RwXbSetStageState(0, D3DTSS_MIPFILTER, D3DTEXF_LINEAR);
    D3DDevice_SetVertexShaderConstant4(0x70, g_graphicsManager.m_viewProjTransposed);
    D3DDevice_SetVertexShaderConstant1(0x61, &fromSun);
    D3DDevice_SetVertexShaderConstant1(0x60, &aboveEye);
}

// FUNCTION: 0x00039140
// The end of what Render_Begin starts: restores the default render and texture-stage states after a part of the track (via the
// RenderWare Xbox driver's deferred state queues), unbinds the vertex stream and releases the held resource.
void ResetTrackPassStates()
{
    RwXbSetRenderState(D3DRS_CULLMODE, D3DCULL_CW);
    RwXbSetRenderState(D3DRS_COLORWRITEENABLE, D3DCOLORWRITEENABLE_ALL);
    RwXbSetRenderState(D3DRS_FOGENABLE, FALSE);
    RwXbSetRenderState(D3DRS_EDGEANTIALIAS, FALSE);
    RwXbSetStageState(0, D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
    RwXbSetStageState(0, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
    RwXbSetStageState(0, D3DTSS_MIPFILTER, D3DTEXF_POINT);
    RwXbSetStageState(0, D3DTSS_ALPHAKILL, D3DTALPHAKILL_DISABLE);
    RwXbSetStageState(0, D3DTSS_COLORSIGN, 0);
    RwXbSetStageState(0, D3DTSS_MIPMAPLODBIAS, 0);
    RwXbSetStageState(1, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
    RwXbSetStageState(1, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
    RwXbSetStageState(2, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
    RwXbSetStageState(2, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
    g_rwXbStageTexture[1] = NULL;
    D3DDevice_SetStreamSource(0, NULL, 0);
    if (g_blurPassResource) {
        D3DResource_Release(g_blurPassResource);
        g_blurPassResource = NULL;
    }
}

class CViewCamera;
// A type record as SetType 0x393C0 reads it: kind = which shaders, flags = render states.
struct STrackMaterialA
{
    int            kind;                // +0x00
    float          a;                   // +0x04 (tint scale)
    float          b;                   // +0x08
    C2DTexture   **textures;            // +0x0C
    signed char    texIndex;            // +0x10
    char           pad11[0x0B];
    float          scroll;              // +0x1C
    float          factor;              // +0x20
    unsigned short flags;               // +0x24 TRACKMATERIALF_; 0x18, 0x40 and 0x80 choose between shaders
};

// FUNCTION: 0x000393c0 ?SetType@CInstancedMesh@@QAEXPAH@Z
// Binds the shaders, constants, texture and render states of a type for the track's meshes (DrawMeshPartsA 0x1AD510,
// CMeshRenderer::RenderGroup 0x1AD050). ETrackMaterial says what the kinds look like.
// Must stay: each case and each arm sends its constant itself, and `target` in the camera's case comes first.
void CInstancedMesh::SetType(int *t)
{
    STrackMaterialA *ty = (STrackMaterialA *)t;
    type = t;
    const CVec4 &env = g_environment.m_lightColour;
    switch (*t) {
    case TRACKMATERIAL_TINTED_FLAT: {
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
    case TRACKMATERIAL_TINTED: {
        CVec4 vc, pc;
        vc.x = 1.0f; vc.y = 0.0f; vc.z = 0.0f; vc.w = ty->b;
        CVec4 e = env * ty->a;
        pc.x = e.x; pc.y = e.y; pc.z = e.z; pc.w = ty->factor;
        if (ty->flags & 0x40)
            RwXbSetVertexShader(g_graphicsManager.m_trackTintFlag40VS);
        else
            RwXbSetVertexShader(g_graphicsManager.m_trackTintVS);
        RwXbSetPixelShader(g_graphicsManager.m_trackKind1PS);
        if (ty->flags & TRACKMATERIALF_ALPHA_TEST)
            RwXbSetRenderStateOOL(D3DRS_ALPHAREF, 4);
        D3DDevice_SetVertexShaderConstant1(0x62, &vc);
        D3DDevice_SetPixelShaderConstant(0, &pc, 1);
        break;
    }
    case TRACKMATERIAL_SCREEN: {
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
    case TRACKMATERIAL_TEXTURE_LIGHT: {
        CVec4 pc;
        CVec4 e = env;
        pc.x = e.x; pc.y = e.y; pc.z = e.z; pc.w = ty->factor;
        RwXbSetVertexShader(g_graphicsManager.m_trackVS);
        RwXbSetPixelShader(g_graphicsManager.m_trackKind10PS);
        D3DDevice_SetPixelShaderConstant(0, &pc, 1);
        break;
    }
    case TRACKMATERIAL_TEXTURE_ALPHA: {
        CVec4 pc;
        pc.x = 0.0f; pc.y = 0.0f; pc.z = 0.0f; pc.w = ty->factor;
        RwXbSetVertexShader(g_graphicsManager.m_trackVS);
        RwXbSetPixelShader(g_graphicsManager.m_trackKind6PS);
        D3DDevice_SetPixelShaderConstant(0, &pc, 1);
        break;
    }
    case TRACKMATERIAL_LINES:
        RwXbSetVertexShader(g_graphicsManager.m_trackLineVS);
        RwXbSetPixelShader(g_graphicsManager.m_trackLinePS);
        RwXbSetRenderStateOOL(D3DRS_EDGEANTIALIAS, TRUE);
        RwXbSetRenderStateOOL(D3DRS_ALPHABLENDENABLE, TRUE);
        RwXbSetRenderStateOOL(D3DRS_COLORWRITEENABLE, D3DCOLORWRITEENABLE_ALL);
        RwXbSetRenderStateOOL(D3DRS_ZWRITEENABLE, FALSE);
        g_2dBoundTexture = NULL;
        return;
    case TRACKMATERIAL_NONE:
        return;
    case TRACKMATERIAL_INSTANCE_COLOUR: {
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
    case TRACKMATERIAL_24_BYTE: {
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
    case TRACKMATERIAL_CAMERA_TINTED: {
        CVec4 c40, c30, c10, pc;
        CViewTarget *target = g_graphicsManager.m_currentView->m_target;
        c40.x = 0.5f; c40.y = ty->a; c40.z = 0.0f; c40.w = ty->b;
        c30.x = 1.0f; c30.y = 1.0f; c30.z = 1.0f; c30.w = 1.0f;
        CVec4 e = env * ty->a;
        pc.x = e.x; pc.y = e.y; pc.z = e.z; pc.w = ty->factor;
        const CVec4 &left = target->m_placement.ToMatrix().row[0];
        c10.x = left.x; c10.y = left.y; c10.z = left.z; c10.w = 1.0f;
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
    // The textures, then the render states from the flags (bit 10 is TRACKMATERIALF_NO_Z_WRITE).
    if (ty->textures)
        g_2dBoundTexture = ty->textures[ty->texIndex];
    else
        g_2dBoundTexture = NULL;
    if (*t == TRACKMATERIAL_SCREEN) {
        RwXbSetStageState(1, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
        RwXbSetStageState(1, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
        g_rwXbStageTexture[1] = g_graphicsManager.m_blurSurfaces[0];
    } else {
        g_rwXbStageTexture[1] = 0;
    }
    g_rwXbStageTexture[2] = 0;
    RwXbSetStageState(0, D3DTSS_COLORSIGN, 0);
    RwXbSetRenderState(D3DRS_EDGEANTIALIAS, FALSE);
    RwXbSetRenderState(D3DRS_ZWRITEENABLE, ~(ty->flags >> 10) & 1);
    if (ty->flags & TRACKMATERIALF_BLEND) {
        RwXbSetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
        RwXbSetRenderState(D3DRS_COLORWRITEENABLE, COLORWRITE_RGB);
    } else {
        RwXbSetRenderState(D3DRS_COLORWRITEENABLE, D3DCOLORWRITEENABLE_ALL);
        RwXbSetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    }
    if (ty->flags & TRACKMATERIALF_ALPHA_TEST) {
        RwXbSetRenderState(D3DRS_ALPHATESTENABLE, TRUE);
        RwXbSetRenderState(D3DRS_COLORWRITEENABLE, COLORWRITE_RGB);
    } else {
        RwXbSetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
    }
    RwXbSetStageState(0, D3DTSS_ALPHAKILL, (ty->flags & TRACKMATERIALF_ALPHA_KILL) << 1);   // D3DTALPHAKILL_ENABLE
    if (ty->flags & TRACKMATERIALF_TWO_SIDED)
        RwXbSetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    else
        RwXbSetRenderState(D3DRS_CULLMODE, g_graphicsManager.m_cullMode);
    if (ty->flags & TRACKMATERIALF_SCROLLS) {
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
// The states of the water's first pass (CMeshRenderer::RenderWater 0x1AD120): the surface at the far depth, without writing
// depth, textured in screen space with the mirrored sky, which RenderWorldView has drawn into the 128x128 m_targetTextures[1].
// The reflected meshes and SetWaterPassStates' pass come on top. Nothing blurs here, in spite of the name blurConstants.
void SetMirroredSkyPassStates()
{
    SConst4 blurConstants(krFarthestDepth, 0.0f, 0.5f, -0.5f);
    SConst4 shaderConstant = blurConstants;
    D3DDevice_SetVertexShaderConstant1(100, &shaderConstant);
    RwXbSetVertexShader(g_graphicsManager.m_mirroredSkyVS);
    RwXbSetPixelShader(g_graphicsManager.m_mirroredSkyPS);
    RwXbSetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    RwXbSetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
    RwXbSetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    RwXbSetRenderState(D3DRS_COLORWRITEENABLE, D3DCOLORWRITEENABLE_ALL);
    RwXbSetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    g_rwXbStageTexture[0] = g_graphicsManager.m_targetTextures[1];
    RwXbSetStageState(0, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
    RwXbSetStageState(0, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
    RwXbSetStageState(0, D3DTSS_MAGFILTER, D3DTEXF_LINEAR);
    RwXbSetStageState(0, D3DTSS_MINFILTER, D3DTEXF_LINEAR);
}

// FUNCTION: 0x00039f60
// The states of the water's last pass, the waves over what it reflects: the vertex-shader constant, the shaders, the render states and
// the states of two texture stages (stage 0 the bump map of this moment, stage 1 "WaterFresnel" with a bump matrix).
void SetWaterPassStates()
{
    SConst4 constTemplate(0.0f, 0.0f, 0.5f, -0.5f);
    SConst4 shaderConst = constTemplate;
    D3DDevice_SetVertexShaderConstant1(100, &shaderConst);
    RwXbSetRenderState(D3DRS_ZWRITEENABLE, TRUE);
    RwXbSetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    RwXbSetRenderState(D3DRS_COLORWRITEENABLE, D3DCOLORWRITEENABLE_ALL);
    RwXbSetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    RwXbSetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
    RwXbSetVertexShader(g_graphicsManager.m_waterVS);
    RwXbSetPixelShader(g_graphicsManager.m_waterPS);
    g_rwXbStageTexture[0] = (&g_graphicsManager.m_waterTextures[1])[g_graphicsManager.m_waterFrame];
    RwXbSetStageState(0, D3DTSS_MIPFILTER, D3DTEXF_LINEAR);
    RwXbSetStageState(0, D3DTSS_COLORSIGN, D3DTSIGN_RSIGNED | D3DTSIGN_GSIGNED | D3DTSIGN_BSIGNED);
    RwXbSetStageState(0, D3DTSS_ALPHAKILL, D3DTALPHAKILL_DISABLE);
    RwXbSetStageState(0, D3DTSS_MAGFILTER, D3DTEXF_ANISOTROPIC);
    RwXbSetStageState(0, D3DTSS_MINFILTER, D3DTEXF_ANISOTROPIC);
    RwXbSetStageState(0, D3DTSS_ADDRESSU, D3DTADDRESS_WRAP);
    RwXbSetStageState(0, D3DTSS_ADDRESSV, D3DTADDRESS_WRAP);
    float minusOne = -1.0f;
    RwXbSetStageState(0, D3DTSS_MIPMAPLODBIAS, *(RwUInt32 *)&minusOne);
    g_rwXbStageTexture[1] = g_graphicsManager.m_waterTextures[0];
    RwXbSetStageState(1, D3DTSS_ADDRESSU, D3DTADDRESS_CLAMP);
    RwXbSetStageState(1, D3DTSS_ADDRESSV, D3DTADDRESS_CLAMP);
    RwXbSetStageState(1, D3DTSS_BUMPENVMAT00, 0);
    RwXbSetStageState(1, D3DTSS_BUMPENVMAT01, 0);
    RwXbSetStageState(1, D3DTSS_BUMPENVMAT10, 0);
    RwXbSetStageState(1, D3DTSS_BUMPENVMAT11, 0);
    float half = 0.5f;
    RwXbSetStageState(1, D3DTSS_BUMPENVMAT00, *(RwUInt32 *)&half);
    RwXbSetStageState(1, D3DTSS_BUMPENVMAT01, 0);
    RwXbSetStageState(1, D3DTSS_BUMPENVMAT10, 0);
    RwXbSetStageState(1, D3DTSS_BUMPENVMAT11, *(RwUInt32 *)&half);
}


// The same type record as SetTypeB 0x3A3C0 reads it.
struct STrackMaterialB
{
    int            kind;                // +0x00
    int            pad04[2];
    C2DTexture   **textures;            // +0x0C
    signed char    texIndex;            // +0x10
    char           pad11[0x0B];
    float          scroll;              // +0x1C
    float          factor;              // +0x20
    unsigned short flags;               // +0x24 TRACKMATERIALF_
};

struct SRgba { float x, y, z, w; };

// FUNCTION: 0x0003a3c0 ?SetTypeB@CInstancedMesh@@QAEXPAH@Z
// The simpler SetType, for the environment cube map and the garage: fewer kinds have shaders of their own, only
// TRACKMATERIAL_TEXTURE_LIGHT gets the colour of the light, and there is no alpha test. The scroll constant must be built and
// sent in each arm of the flag test.
void CInstancedMesh::SetTypeB(int *typeRecord)
{
    STrackMaterialB *rec = (STrackMaterialB *)typeRecord;
    type = typeRecord;
    RwXbSetRenderState(D3DRS_COLORWRITEENABLE, COLORWRITE_RGB);
    switch (*typeRecord) {
    case TRACKMATERIAL_LINES:
        RwXbSetVertexShader(g_graphicsManager.m_trackLineVS);
        RwXbSetPixelShader(g_graphicsManager.m_trackLinePS);
        RwXbSetRenderStateOOL(D3DRS_EDGEANTIALIAS, TRUE);
        RwXbSetRenderStateOOL(D3DRS_ALPHABLENDENABLE, TRUE);
        g_2dBoundTexture = NULL;
        return;
    case TRACKMATERIAL_TEXTURE_LIGHT: {
        CVec4 envColor = g_environment.m_lightColour;
        CVec4 psConst;
        psConst.x = envColor.x;
        psConst.y = envColor.y;
        psConst.z = envColor.z;
        psConst.w = rec->factor;
        RwXbSetVertexShader(g_graphicsManager.m_trackVS);
        RwXbSetPixelShader(g_graphicsManager.m_trackKind10PS);
        RwXbSetRenderStateOOL(D3DRS_COLORWRITEENABLE, D3DCOLORWRITEENABLE_ALL);
        D3DDevice_SetPixelShaderConstant(0, &psConst, 1);
        break;
    }
    case TRACKMATERIAL_SCREEN:
        RwXbSetVertexShader(g_graphicsManager.m_trackVS);
        RwXbSetPixelShader(g_graphicsManager.m_trackPS);
        break;
    case TRACKMATERIAL_TEXTURE_ALPHA: {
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
    RwXbSetRenderState(D3DRS_ZWRITEENABLE, TRUE);
    RwXbSetRenderState(D3DRS_EDGEANTIALIAS, FALSE);
    if (rec->flags & TRACKMATERIALF_BLEND)
        RwXbSetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    else
        RwXbSetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    RwXbSetStageState(0, D3DTSS_ALPHAKILL, (rec->flags & TRACKMATERIALF_ALPHA_KILL) << 1);  // D3DTALPHAKILL_ENABLE
    if (rec->flags & TRACKMATERIALF_TWO_SIDED)
        RwXbSetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    else
        RwXbSetRenderState(D3DRS_CULLMODE, g_graphicsManager.m_cullMode);
    if (rec->flags & TRACKMATERIALF_SCROLLS) {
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
// Sets the mesh up for one draw: geometry, range test, an optional spin about z driven by the
// world clock (`turnsPerSecond` turns per second), the type's state, and the vertex stream. nearDist and farDist are squares
// of the distances.
void CInstancedMesh::Setup(void *vb, int mode, const SMeshBox &box, int *type, float nearDist,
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
    if (*this->type == TRACKMATERIAL_24_BYTE)
        D3DDevice_SetStreamSource(0, (D3DVertexBuffer *)vertexBuffer, 24);
    else
        D3DDevice_SetStreamSource(0, (D3DVertexBuffer *)vertexBuffer, 20);
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
D3DResource *g_blurPassResource = 0;                               // 0x004A1D10
CInstancedMesh g_instancedMesh;                              // 0x00549E50
// ==== end of data ====
