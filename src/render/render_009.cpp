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
#include "world/texanim.h"                 // g_texAnimPhase

extern float g_worldTime;               // 0x0060EA20 (debug/entitymgr.h)

// FUNCTION: 0x00038c60
// A header inline (include/render/lightvolume.h): the game's Setup (0x3A740) keeps `rotate` in BL
// across the call, which needs the callee to be an out-of-line COMDAT copy (esc31).
HEADER_INLINE(void CLightVolume::SetBox(const CLightBox &box))

extern D3DResource *g_4A1D10;           // 0x004A1D10 (a D3D resource released by 0x39140)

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

extern float g_549E08;                  // 0x00549E08 (x of the fog vertex-shader constant)

// FUNCTION: 0x00038d10 Render_Begin (NONMATCHING frame is 0x54 not 0x64: our neg temp shares a slot with lightB (game keeps 5 vec slots, lightB lowest, temp highest), fog fields addressed off entry base not entry+0x10; tried: local declaration orders x6, entry view at +0x0/+0x10)
// Sets the frame's fog and light vertex-shader constants (0x78, 0x61, 0x60, 0x70) from the current
// environment entry, programs the fog render states and puts stage 0 back to the draw defaults.
void Render_Begin()
{
    CVec4 col = g_environment.m_entries[g_environment.m_130].m_color;
    CVec4 negCol = -col;
    const SEnvFogView &e = *(const SEnvFogView *)((char *)&g_environment.m_entries[g_environment.m_130] + 0x10);
    float m2 = -2.0f;
    CVec4 lightB = *(CVec4 *)((char *)&g_graphicsManager + 0x660);
    SConst4 fog(g_549E08, 0.0f, e.m_fogEnd, 0.0f);
    if (e.m_fogRange > 0.0f) {
        float a = e.m_fogEnd * 0.05f;
        float b = (e.m_fogEnd - a) / e.m_fogRange + a;
        int r = (int)(e.m_fogRGB[0] * 127.5f);
        int g = (int)(e.m_fogRGB[1] * 127.5f);
        int bl = (int)(e.m_fogRGB[2] * 127.5f);
        unsigned rgb = (((r | 0xFFFFFF00) << 8 | (g & 0xFF)) << 8) | (bl & 0xFF);
        RwXbSetRenderState(0x8A, rgb);
        RwXbSetRenderState(0x5E, *(RwUInt32 *)&a);
        RwXbSetRenderState(0x5F, *(RwUInt32 *)&b);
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
    RwXbSetStageState(0, 6, *(RwUInt32 *)&m2);
    RwXbSetStageState(0, 3, 2);
    RwXbSetStageState(0, 4, 2);
    RwXbSetStageState(0, 5, 2);
    D3DDevice_SetVertexShaderConstant4(0x70, (char *)&g_graphicsManager + 0x5C0);
    D3DDevice_SetVertexShaderConstant1(0x61, &negCol);
    D3DDevice_SetVertexShaderConstant1(0x60, &lightB);
}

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

// Words of CGraphicsManager that include/render/graphicsmgr.h still holds as padding (an array of
// shader handles at 0x468 and the trail textures at 0x4AC); read through the object's address.
#define GM_WORD(off) (*(DWORD *)((char *)&g_graphicsManager + (off)))

// FUNCTION: 0x00039f60
// Sets up the trail pass's draw state: the vertex-shader constant, the shaders, the render states
// and the stage states of two stages (stage 0 reading the trail texture, stage 1 a bump matrix).
void SetTrailPassStates()
{
    SConst4 t(0.0f, 0.0f, 0.5f, -0.5f);
    SConst4 c = t;
    D3DDevice_SetVertexShaderConstant1(100, &c);
    RwXbSetRenderState(0x40, 1);
    RwXbSetRenderState(0x3B, 1);
    RwXbSetRenderState(0x43, 0x01010101);
    RwXbSetRenderState(0x93, 0);
    RwXbSetRenderState(0x3C, 0);
    RwXbSetVertexShader(GM_WORD(0x468));
    RwXbSetPixelShader(GM_WORD(0x46C));
    g_rwXbStageTexture[0] = (void *)((DWORD *)((char *)&g_graphicsManager + 0x4AC))[g_texAnimPhase];
    RwXbSetStageState(0, 5, 2);
    RwXbSetStageState(0, 10, 0xE0000000);
    RwXbSetStageState(0, 11, 0);
    RwXbSetStageState(0, 3, 3);
    RwXbSetStageState(0, 4, 3);
    RwXbSetStageState(0, 0, 1);
    RwXbSetStageState(0, 1, 1);
    float m1 = -1.0f;
    RwXbSetStageState(0, 6, *(RwUInt32 *)&m1);
    g_rwXbStageTexture[1] = (void *)GM_WORD(0x4A8);
    RwXbSetStageState(1, 0, 3);
    RwXbSetStageState(1, 1, 3);
    RwXbSetStageState(1, 0x16, 0);
    RwXbSetStageState(1, 0x17, 0);
    RwXbSetStageState(1, 0x19, 0);
    RwXbSetStageState(1, 0x18, 0);
    float h = 0.5f;
    RwXbSetStageState(1, 0x16, *(RwUInt32 *)&h);
    RwXbSetStageState(1, 0x17, 0);
    RwXbSetStageState(1, 0x19, 0);
    RwXbSetStageState(1, 0x18, *(RwUInt32 *)&h);
}

// FUNCTION: 0x0003a740
// esc31: Rotation (0x11900) takes the axis in EAX and the return slot on the stack only when it calls
// Normalise out of line, i.e. with the game's inliner thresholds (driver HARNESS-LINK /d2:"-inlT56
// -inlfcsw20"); `rotate` arrives in BL because SetBox is an out-of-line copy of a header inline
// (a COMDAT callee clobbers all scratch registers as far as its callers know).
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
