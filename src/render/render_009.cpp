// render_009 (config/tu_split.csv tu 67, 0x38C60-0x3A840, .CRT$XCU segment 61).
// Projected-light volumes (include/render/lightvolume.h).
#include "core/rdataconst.h"            // g_k395D78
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
    SConst4 t(16777200.0f, 0.0f, 0.5f, -0.5f);  // esc62: the game's 0x4B7FFFF0 (0x386FD8), not 2^24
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
        matrix = CMatrix::Rotation(axis, radians * g_k395D78);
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
    unsigned short flags;               // +0x24 (1: 0x3B on, 2: stage bit, 0x20: 0x93 off, 0x200: scroll
                                        //  about the fraction; one word, as SLightTypeA's: esc124)
};

struct SRgba { float x, y, z, w; };

static inline DWORD GmShader(int off) { return *(DWORD *)((char *)&g_graphicsManager + off); }

// FUNCTION: 0x0003a3c0 ?SetTypeB@CLightVolume@@QAEXPAH@Z (NONMATCHING only `mov ecx,0x63` follows `lea edx` (game: before; the game's other 0x34F840 sites set EDX first); esc124: flags is one unsigned short (the scroll test `flags & 0x200`, not a byte flags2) fixed the stage-state block's ECX/EDX, 17 -> 6; esc124 also tried: the D3DDevice_SetVertexShaderConstant(3,&v,1) dispatcher with a NotInline stand-in (10), v.y before v.z (8), float x local (17), pointer/INT locals for the args (6); earlier: CVec4 col/c/v locals per arm, stage value in a local, value as *2 / ?4:0 / ((f>>1)&1)<<2, (f2>>1)&1, (f&1)==1, v.y=v.z=0, D3DDevice_SetVertexShaderConstant(3,&v,1) inline (NotInline unresolved in harness); suspect: the game has one more integer use of constant 1 (EBX): permuter's wrong `flags2 & (bool)2` (test [esi+0x25],bl) fixes the whole stage block, score 11; esc187: (float)floor as SetType (6), the 0x93 ternary (65), SetType's whole tail (67), a second driver site through a table entry as 0x1AD66D (46); SetType 0x393C0 has the same join block and gets the order right; best score 6)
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
    if (ty->flags & 0x200)
        v.x = 1.0f - (ty->scroll - floor(ty->scroll));
    else
        v.x = 0.0f;
    v.z = 0.0f;
    v.y = 0.0f;
    D3DDevice_SetVertexShaderConstant1(0x63, &v);
}

// ---- 0x393C0 CLightVolume::SetType (first drafted from the disassembly in mvp_loop18) ----
// this=EAX, type=ESI in the original. Binds the shaders/constants/states of a light-volume type for
// the track's lit stream (DrawLightChainA 0x1AD510, CMeshRenderer::RenderGroup 0x1AD050). As a trap,
// every track batch drew with whatever shaders were bound last. Kinds (jump table 0x39D34):
// 1/7 tinted (VS +0x3F4, +0x3F8 if flags&0x40), 2 camera-relative (+0x3FC/+0x414), 3 screen-space
// (+0x484/+0x488, stage 1 = the off-screen scene), 4 additive (+0x418/+0x41C, returns early),
// 5 nothing, 6/9/10/default the plain lit shaders. Field names follow SLightTypeB.
class CViewCamera;
extern CViewCamera *g_currentView;      // 0x004D6520 (app/racetask.h)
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

// B3_MVP_CULL_WORKAROUND (mvp_loop19r) is OFF since mvploop24: with the camera following the car (round 20)
// and the physics fixes (round 22) the light chains draw with the original's CULLMODE; see the end of SetType.
// FUNCTION: 0x000393c0 ?SetType@CLightVolume@@QAEXPAH@Z NONMATCHING
// NONMATCHING: frame size (0x98), case order, jump table and the per-case code shapes agree; the
// stack slots of the per-case CVec4 locals differ (game: pc 0x10, vc 0x20, e 0x30, splat temp 0x5c;
// ours: vc 0x20, pc 0x30, splat 0x4c, e 0x50), so the tail (shared SetPixelShaderConstant push) is laid
// out differently. Tried: one function-scope pc, per-case block locals + ps pointer, case order from the
// jump table, if/else vertex-shader select (fixed the sbb/neg select), local declaration order.
void CLightVolume::SetType(int *t)
{
    SLightTypeA *ty = (SLightTypeA *)t;
    type = t;
    const CVec4 *ps;                     // pixel constant 0
    const CVec4 &env = *(const CVec4 *)((char *)&g_environment + 0x60);
    switch (*t) {
    case 7: {
        CVec4 pc, vc;
        vc.x = 1.0f; vc.y = 0.0f; vc.z = 0.0f; vc.w = ty->b;
        CVec4 e = env * ty->a;
        pc.x = e.x; pc.y = e.y; pc.z = e.z; pc.w = ty->factor;
        if (ty->flags & 0x40)
            RwXbSetVertexShader(GmShader(0x3F8));
        else
            RwXbSetVertexShader(GmShader(0x3F4));
        RwXbSetPixelShader(GmShader(0x40C));
        D3DDevice_SetVertexShaderConstant1(0x62, &vc);
        ps = &pc;
        break;
    }
    case 1: {
        CVec4 pc, vc;
        vc.x = 1.0f; vc.y = 0.0f; vc.z = 0.0f; vc.w = ty->b;
        CVec4 e = env * ty->a;
        pc.x = e.x; pc.y = e.y; pc.z = e.z; pc.w = ty->factor;
        if (ty->flags & 0x40)
            RwXbSetVertexShader(GmShader(0x3F8));
        else
            RwXbSetVertexShader(GmShader(0x3F4));
        RwXbSetPixelShader(GmShader(0x408));
        if (ty->flags & 0x10)
            RwXbSetRenderStateOOL(0x3D, 4);
        D3DDevice_SetVertexShaderConstant1(0x62, &vc);
        ps = &pc;
        break;
    }
    case 3: {
        CVec4 e = env;
        CVec4 vc, pc;
        vc.x = 0.5f; vc.y = 320.0f; vc.z = 240.0f; vc.w = -240.0f;
        pc.x = e.x; pc.y = e.y; pc.z = e.z; pc.w = ty->factor;
        RwXbSetVertexShader(GmShader(0x484));
        RwXbSetPixelShader(GmShader(0x488));
        D3DDevice_SetVertexShaderConstant1(0x64, &vc);
        ps = &pc;
        break;
    }
    case 10: {
        CVec4 pc;
        CVec4 e = env;
        pc.x = e.x; pc.y = e.y; pc.z = e.z; pc.w = ty->factor;
        RwXbSetVertexShader(GmShader(0x3F0));
        RwXbSetPixelShader(GmShader(0x410));
        ps = &pc;
        break;
    }
    case 6: {
        CVec4 pc;
        pc.x = 0.0f; pc.y = 0.0f; pc.z = 0.0f; pc.w = ty->factor;
        RwXbSetVertexShader(GmShader(0x3F0));
        RwXbSetPixelShader(GmShader(0x404));
        ps = &pc;
        break;
    }
    case 4:
        RwXbSetVertexShader(GmShader(0x418));
        RwXbSetPixelShader(GmShader(0x41C));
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
        RwXbSetVertexShader(GmShader(0x424));
        pc.x = 0.0f; pc.y = 0.0f; pc.z = 0.0f; pc.w = ty->factor;
        if (ty->flags & 0x18) {
            RwXbSetPixelShader(GmShader(0x42C));
        } else if (ty->flags & 0x80) {
            RwXbSetPixelShader(GmShader(0x430));
            pc.x = env.x; pc.y = env.y; pc.z = env.z;
        } else {
            RwXbSetPixelShader(GmShader(0x428));
        }
        ps = &pc;
        break;
    }
    case 9: {
        CVec4 pc;
        pc.x = 0.0f; pc.y = 0.0f; pc.z = 0.0f; pc.w = ty->factor;
        RwXbSetVertexShader(GmShader(0x420));
        RwXbSetPixelShader(GmShader((ty->flags & 0x18) ? 0x404 : 0x400));
        ps = &pc;
        break;
    }
    case 2: {
        CVec4 c40, c30, c10, pc;
        c40.x = 0.5f; c40.y = ty->a; c40.z = 0.0f; c40.w = ty->b;
        c30.x = 1.0f; c30.y = 1.0f; c30.z = 1.0f; c30.w = 1.0f;
        CVec4 e = env * ty->a;
        pc.x = e.x; pc.y = e.y; pc.z = e.z; pc.w = ty->factor;
        CMatrix m = ((const CQuatPos *)(*(char **)((char *)g_currentView + 0x68) + 0x20))->ToMatrix();
        const float *r = (const float *)&m;
        c10.x = r[0]; c10.y = r[1]; c10.z = r[2]; c10.w = 1.0f;
        RwXbSetVertexShader(GmShader(0x3FC));
        RwXbSetPixelShader(GmShader(0x414));
        D3DDevice_SetVertexShaderConstant1(0x64, &pc);
        D3DDevice_SetVertexShaderConstant1(0x65, &c40);
        D3DDevice_SetVertexShaderConstant1(0x67, &c10);
        D3DDevice_SetVertexShaderConstant1(0x68, &c30);
        ps = &pc;
        break;
    }
    default: {
        CVec4 pc;
        pc.x = 0.0f; pc.y = 0.0f; pc.z = 0.0f; pc.w = ty->factor;
        RwXbSetVertexShader(GmShader(0x3F0));
        RwXbSetPixelShader(GmShader(0x400));
        ps = &pc;
        break;
    }
    }
    D3DDevice_SetPixelShaderConstant(0, ps, 1);
    g_2dBoundTexture = ty->textures ? ty->textures[ty->texIndex] : NULL;
    if (*t == 3) {
        RwXbSetStageState(1, 0, 3);
        RwXbSetStageState(1, 1, 3);
        g_rwXbStageTexture[1] = (char *)&g_graphicsManager + 0x890;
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
    RwXbSetRenderState(0x93, (ty->flags & 0x20) ? 0 : g_rsDefault93);
    CVec4 v;
    if (ty->flags & 0x200)
        v.x = 1.0f - (ty->scroll - (float)floor(ty->scroll));
    else
        v.x = 0.0f;
    v.y = 0.0f;
    v.z = 0.0f;
    D3DDevice_SetVertexShaderConstant1(0x63, &v);
#ifdef B3_MVP_CULL_WORKAROUND
    // MVP WORKAROUND (mvp_loop19r r12/r13), not the original's behaviour: with D3DRS_CULLMODE (0x93) =
    // g_rsDefault93 (gm+0x9C4 = 0x900 CW after SetViewTransforms, as in the original) every light-chain
    // triangle (the road, the sky dome, the near scenery) is culled, so their winding reaches the GPU
    // flipped relative to the original. With culling off they draw with correct depth.
    // mvploop24: no longer needed and not defined. The flip came from the camera, not from this binder:
    // in round 19 the view still used the front end's car-show target. Now the D3D FRONTFACE/CULLMODE
    // values, the viewport, the view/proj matrices and the strip parity at DrawLightChainA all equal the
    // original's, and the road draws with culling on (mvploop24 r2/r6).
    RwXbSetRenderState(0x93, 0);
#endif
}
