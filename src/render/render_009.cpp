// render_009 (config/tu_split.csv tu 67, 0x38C60-0x3A840, .CRT$XCU segment 61).
// Projected-light volumes (include/render/lightvolume.h).
#include "core/hconst/h1.h"
#include "core/hconst/h2.h"
#include "core/hconst/h3.h"
#include "core/hconst/h4.h"
#include "core/hconst/h5.h"
#include <xtl.h>
#include "render/lightvolume.h"
#include "render/graphicsmgr.h"
#include "rw/rwcore.h"
#include "cg1/twod.h"                     // g_2dBoundTexture
#include "world/environment.h"            // g_environment
#include "game/gameobj.h"                  // RwXbSetRenderStateOOL
#include <math.h>

extern float g_worldTime;               // 0x0060EA20 (debug/entitymgr.h)

// FUNCTION: 0x00038c60
// The box's eight corners: the bottom face min, +z, +x+z, +x, then the top face (+y).
void CLightVolume::SetBox(const CLightBox &box)
{
    CVec4 size = Vec4Sub(box.max, box.min);
    __m128 zero = _mm_setzero_ps();
    corners[0] = box.min;
    CVec4 dx(zero);
    CVec4 dz(zero);
    CVec4 dy(zero);
    dx.x = size.x;
    dy.y = size.y;
    dz.z = size.z;
    corners[1] = Vec4Add(box.min, dz);
    corners[3] = Vec4Add(box.min, dx);
    corners[2] = Vec4Add(corners[1], dx);
    corners[4] = Vec4Add(corners[0], dy);
    corners[5] = Vec4Add(corners[1], dy);
    corners[6] = Vec4Add(corners[2], dy);
    corners[7] = Vec4Add(corners[3], dy);
}

extern D3DResource *g_4A1D10;           // 0x004A1D10 (a D3D resource released by 0x39140)

// Four floats built from four arguments (an unaligned vector constant for the vertex shader).
struct SConst4
{
    float x, y, z, w;
    SConst4(float a, float b, float c, float d) : x(a), y(b), z(c), w(d) {}
};

// FUNCTION: 0x00039140
// Puts the render and texture-stage states of the blur passes back to their defaults through the
// RenderWare Xbox driver's deferred state queues, unbinds the stream and drops the held resource.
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
    if (g_4A1D10) {
        D3DResource_Release(g_4A1D10);
        g_4A1D10 = NULL;
    }
}

// FUNCTION: 0x00039d60
// Sets up the blur quad's draw state: the vertex-shader constant, the manager's blur shaders, the
// render states and stage 0 reading the second blur texture.
void SetBlurPassStates()
{
    SConst4 t(16777216.0f, 0.0f, 0.5f, -0.5f);
    SConst4 c = t;
    D3DDevice_SetVertexShaderConstant1(100, &c);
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

// FUNCTION: 0x0003a740  (NONMATCHING: CMatrix::Rotation (0x11900: axis=EAX, ret slot pushed) has another convention here (header inline outlined with slot in EAX, axis in ECX), and `rotate` lands in DL not BL; real d3d8ltcg now linked and SetStreamSource matches (address-taken in driver); tried: inline_depth(0), row-wise matrix copy)
// In the game the Rotation copy (0x11900) takes the return slot on the stack and the axis in EAX;
// the harness builds it with the slot in EAX and the axis in ECX. `rotate` arrives in BL in the
// game (the caller copies it there) but in DL here, since SetBox leaves EDX alone.
// Sets the volume up for one draw: geometry, range test, an optional spin about z driven by the
// world clock (`spin` turns per second), the type's state, and the vertex stream.
void CLightVolume::Setup(void *vb, int mode, const CLightBox &box, int *type, float nearDist,
                         float farDist, float spin, bool rotate)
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
        float radians = g_worldTime * spin * 6.2831855f;
        matrix = CMatrix::Rotation(axis, radians * 57.29578f);
    }
    SetType(type);
    if (*this->type == 9)
        D3DDevice_SetStreamSource(0, (D3DVertexBuffer *)vertexBuffer, 24);
    else
        D3DDevice_SetStreamSource(0, (D3DVertexBuffer *)vertexBuffer, 20);
}

extern DWORD g_rsDefault93;             // 0x004D6B34 (render state 0x93's default value)

// A type record as 0x3A3C0 reads it (placeholder names; *type = kind).
struct SLightTypeB
{
    int            kind;                // +0x00
    int            pad04[2];
    C2DTexture   **textures;            // +0x0C
    signed char    texIndex;            // +0x10
    char           pad11[0x0B];
    float          scroll;              // +0x1C
    float          factor;              // +0x20
    unsigned char  flags;               // +0x24 (1: 0x3B on, 2: stage bit, 0x20: 0x93 off)
    unsigned char  flags2;              // +0x25 (2: scroll about the fraction)
};

struct SRgba { float x, y, z, w; };

static inline DWORD GmShader(int off) { return *(DWORD *)((char *)&g_graphicsManager + off); }

// FUNCTION: 0x0003a3c0 ?SetTypeB@CLightVolume@@QAEXPAH@Z (NONMATCHING stage-state 0xB block takes EDX for the dirty flag/ECX for the value (game: ECX/EDX), 0x93 default load in EDX not EAX, and `mov ecx,0x63` follows `lea edx` (game: before); tried: CVec4 col/c/v locals per arm, stage value in a local)
// Binds the shaders, constants and render state a light-volume type needs (sibling of SetType).
void CLightVolume::SetTypeB(int *t)
{
    SLightTypeB *ty = (SLightTypeB *)t;
    type = t;
    RwXbSetRenderState(0x43, 0x10101);
    switch (*t) {
    case 4:
        RwXbSetVertexShader(GmShader(0x418));
        RwXbSetPixelShader(GmShader(0x41C));
        RwXbSetRenderStateOOL(0x97, 1);
        RwXbSetRenderStateOOL(0x3B, 1);
        g_2dBoundTexture = NULL;
        return;
    case 10: {
        CVec4 col = *(const CVec4 *)((char *)&g_environment + 0x60);
        CVec4 c;
        c.x = col.x;
        c.y = col.y;
        c.z = col.z;
        c.w = ty->factor;
        RwXbSetVertexShader(GmShader(0x3F0));
        RwXbSetPixelShader(GmShader(0x410));
        RwXbSetRenderStateOOL(0x43, 0x1010101);
        D3DDevice_SetPixelShaderConstant(0, &c, 1);
        break;
    }
    case 3:
        RwXbSetVertexShader(GmShader(0x3F0));
        RwXbSetPixelShader(GmShader(0x400));
        break;
    case 6: {
        CVec4 c;
        c.x = 0.0f;
        c.y = 0.0f;
        c.z = 0.0f;
        c.w = ty->factor;
        RwXbSetVertexShader(GmShader(0x3F0));
        RwXbSetPixelShader(GmShader(0x404));
        D3DDevice_SetPixelShaderConstant(0, &c, 1);
        break;
    }
    default: {
        CVec4 c;
        c.x = 0.0f;
        c.y = 0.0f;
        c.z = 0.0f;
        c.w = ty->factor;
        RwXbSetVertexShader(GmShader(0x3F0));
        RwXbSetPixelShader(GmShader(0x400));
        D3DDevice_SetPixelShaderConstant(0, &c, 1);
        break;
    }
    }
    if (ty->textures)
        g_2dBoundTexture = ty->textures[ty->texIndex];
    else
        g_2dBoundTexture = NULL;
    RwXbSetRenderState(0x40, 1);
    RwXbSetRenderState(0x97, 0);
    if (ty->flags & 1)
        RwXbSetRenderState(0x3B, 1);
    else
        RwXbSetRenderState(0x3B, 0);
    RwXbSetStageState(0, 0xB, (ty->flags & 2) << 1);
    if (ty->flags & 0x20)
        RwXbSetRenderState(0x93, 0);
    else
        RwXbSetRenderState(0x93, g_rsDefault93);
    CVec4 v;
    if (ty->flags2 & 2)
        v.x = 1.0f - (ty->scroll - floor(ty->scroll));
    else
        v.x = 0.0f;
    v.z = 0.0f;
    v.y = 0.0f;
    D3DDevice_SetVertexShaderConstant1(0x63, &v);
}
