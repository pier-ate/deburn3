// render_009 (config/tu_split.csv tu 67, 0x38C60-0x3A840, .CRT$XCU segment 61).
// Projected-light volumes (include/render/lightvolume.h).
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
#include "core/rdataconst.h"            // g_k395D78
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

// The file's own constants, in the game's order (row 72 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krLightVolumeScale = 0.75f;                                 // nothing in our source reads the first and the third
const float krBlurDepthScale   = 16777200.0f;                           // the largest depth written, one step of 16 below 2^24
const float krLightVolumeFade  = 0.9f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants72(float r) { return r * krLightVolumeScale + r * krLightVolumeFade; }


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

// The negated colour of an environment entry.
static inline CVec4 NegatedColour(const CVec4 &c)
{
    CVec4 n = -c;
    return n;
}


// FUNCTION: 0x00038d10 Render_Begin
// f13c MATCH (174 -> 0, harness): the frame (0x64, no slot shared) and the dirty-list count kept in ESI across
// the SetVertexShaderConstant1 call both came from the harness stand-in of 0x34F840, not from this source
// (harness/render/render_009.d3d.cpp: keeps the data pointer, direct stores only, writes EAX/ECX); here only
// `m2` moved in front of `fog` (the game stores -2.0 before the fog constant). History: esc411 and earlier
// tried six declaration orders and three negation forms against the 0x54 frame.
// Sets the frame's fog and light vertex-shader constants (0x78, 0x61, 0x60, 0x70) from the current
// environment entry, programs the fog render states and puts stage 0 back to the draw defaults.
void Render_Begin()
{
    CVec4 col = g_environment.m_entries[g_environment.m_130].m_sunDir;      // the sun's direction (esc656: the field was named m_color)
    CVec4 negCol = NegatedColour(col);
    const SEnvFogView &e = *(const SEnvFogView *)((char *) & g_environment.m_entries[g_environment.m_130] + 0x10);
    CVec4 lightB = *(CVec4 *)(0x660 + (char *) & g_graphicsManager);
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
    D3DDevice_SetVertexShaderConstant4(0x70, (char *) & g_graphicsManager + 0x5C0);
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
    if (g_4A1D10) {
        D3DResource_Release(g_4A1D10);
        g_4A1D10 = NULL;
    }
}

static inline DWORD GmShader(int off) { return *(DWORD *)((char *)&g_graphicsManager + off); }

// ---- 0x393C0 CLightVolume::SetType (first drafted from the disassembly in mvp_loop18) ----
// this=EAX, type=ESI in the original. Binds the shaders/constants/states of a light-volume type for
// the track's lit stream (DrawLightChainA 0x1AD510, CMeshRenderer::RenderGroup 0x1AD050). As a trap,
// every track batch drew with whatever shaders were bound last. Kinds (jump table 0x39D34):
// 1/7 tinted (VS +0x3F4, +0x3F8 if flags&0x40), 2 camera-relative (+0x3FC/+0x414), 3 screen-space
// (+0x484/+0x488, stage 1 = the off-screen scene), 4 additive (+0x418/+0x41C, returns early),
// 5 nothing, 6/9/10/default the plain lit shaders. Field names follow SLightTypeB.
class CViewCamera;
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
// FUNCTION: 0x000393c0 ?SetType@CLightVolume@@QAEXPAH@Z (MATCH i9b 12 -> 0: only the harness was wrong, its
// driver did not escape g_graphicsManager.m_currentView; the link matched already. The notes below about 12 are history)
// Each case sends its own pixel-shader constant (the game cross-jumps the calls' tails); the scroll
// constant is built per arm as in SetTypeB, which also puts every stack slot where the game has it.
// Case 8 sets pc.w in each arm (that places the pending pop after the w load, as the game does).
// Before i9b (score 12): only the load order at the top of case 2 differs: the game loads g_graphicsManager.m_currentView
// (ECX) and m_target (EAX) before the 0.5f / env loads, ours after them.
// f12b (108 -> 12): case 2 keeps the view target in a named local declared first and calls
// `target->m_placement.ToMatrix()`; that gives the game's ECX/EAX pair, which un-rotates the scratch
// registers of case 2 and the default case and restores the game's cross-jumps (cases 1/2/default join at
// `push ecx`). Tried after that: `const CQuatPos *place = &...->m_placement` (18: `add eax,0x20` before the
// push), a `CViewCamera *view` local as well (12, same code), `CVec4 e = env;` first with `e = e * ty->a`
// later (79).
// f15b (12, same code, unless noted): the target line after the c40 stores or before the CVec4 declarations,
// `target` declared at function scope, the env vector named in full in case 2 instead of through `env`: the
// three loads are placed by the scheduler, not by statement position. `CVec4 e = env;` after the target line
// with `e *= ty->a` later: 143.
// f38d (12, re-measured, no new build): cases 1/7 open with the same pair as case 2 (`movss xmm0,[const]`, then the
// env vector hoisted into XMM1 behind it), so the env load is a filler behind the first constant load in every case;
// in case 2 the game has the two view loads in front of that pair, ours behind it.
void CLightVolume::SetType(int *t)
{
    SLightTypeA *ty = (SLightTypeA *)t;
    type = t;
    const CVec4 &env = *(const CVec4 *)((char *)&g_environment + 0x60);
    switch (*t) {
    case 7: {
        CVec4 vc, pc;
        vc.x = 1.0f; vc.y = 0.0f; vc.z = 0.0f; vc.w = ty->b;
        CVec4 e = env * ty->a;
        pc.x = e.x; pc.y = e.y; pc.z = e.z; pc.w = ty->factor;
        if (ty->flags & 0x40)
            RwXbSetVertexShader(GmShader(0x3F8));
        else
            RwXbSetVertexShader(GmShader(0x3F4));
        RwXbSetPixelShader(GmShader(0x40C));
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
            RwXbSetVertexShader(GmShader(0x3F8));
        else
            RwXbSetVertexShader(GmShader(0x3F4));
        RwXbSetPixelShader(GmShader(0x408));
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
        RwXbSetVertexShader(GmShader(0x484));
        RwXbSetPixelShader(GmShader(0x488));
        D3DDevice_SetVertexShaderConstant1(0x64, &vc);
        D3DDevice_SetPixelShaderConstant(0, &pc, 1);
        break;
    }
    case 10: {
        CVec4 pc;
        CVec4 e = env;
        pc.x = e.x; pc.y = e.y; pc.z = e.z; pc.w = ty->factor;
        RwXbSetVertexShader(GmShader(0x3F0));
        RwXbSetPixelShader(GmShader(0x410));
        D3DDevice_SetPixelShaderConstant(0, &pc, 1);
        break;
    }
    case 6: {
        CVec4 pc;
        pc.x = 0.0f; pc.y = 0.0f; pc.z = 0.0f; pc.w = ty->factor;
        RwXbSetVertexShader(GmShader(0x3F0));
        RwXbSetPixelShader(GmShader(0x404));
        D3DDevice_SetPixelShaderConstant(0, &pc, 1);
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
        if (ty->flags & 0x18) {
            RwXbSetPixelShader(GmShader(0x42C));
            pc.x = 0.0f; pc.y = 0.0f; pc.z = 0.0f;
            pc.w = ty->factor;
        } else if (ty->flags & 0x80) {
            RwXbSetPixelShader(GmShader(0x430));
            CVec4 e = env;
            pc.x = e.x; pc.y = e.y; pc.z = e.z;
            pc.w = ty->factor;
        } else {
            RwXbSetPixelShader(GmShader(0x428));
            pc.x = 0.0f; pc.y = 0.0f; pc.z = 0.0f;
            pc.w = ty->factor;
        }
        D3DDevice_SetPixelShaderConstant(0, &pc, 1);
        break;
    }
    case 9: {
        CVec4 pc;
        pc.x = 0.0f; pc.y = 0.0f; pc.z = 0.0f; pc.w = ty->factor;
        RwXbSetVertexShader(GmShader(0x420));
        if (ty->flags & 0x18)
            RwXbSetPixelShader(GmShader(0x404));
        else
            RwXbSetPixelShader(GmShader(0x400));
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
        RwXbSetVertexShader(GmShader(0x3FC));
        RwXbSetPixelShader(GmShader(0x414));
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
        RwXbSetVertexShader(GmShader(0x3F0));
        RwXbSetPixelShader(GmShader(0x400));
        D3DDevice_SetPixelShaderConstant(0, &pc, 1);
        break;
    }
    }
    if (ty->textures)
        g_2dBoundTexture = ty->textures[ty->texIndex];
    else
        g_2dBoundTexture = NULL;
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
    SConst4 blurConstants(krBlurDepthScale, 0.0f, 0.5f, -0.5f);  // esc62: the game's 0x4B7FFFF0 (0x386FD8), not 2^24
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

// Words of CGraphicsManager that include/render/graphicsmgr.h still holds as padding (an array of
// shader handles at 0x468 and the trail textures at 0x4AC); read through the object's address.
#define GM_WORD(off) (*(DWORD *)((char *)&g_graphicsManager + (off)))

// FUNCTION: 0x00039f60
// Sets up the trail pass's draw state: the vertex-shader constant, the shaders, the render states
// and the stage states of two stages (stage 0 reading the trail texture, stage 1 a bump matrix).
void SetTrailPassStates()
{
    SConst4 constTemplate(0.0f, 0.0f, 0.5f, -0.5f);
    SConst4 shaderConst = constTemplate;
    D3DDevice_SetVertexShaderConstant1(100, &shaderConst);
    RwXbSetRenderState(0x40, 1);
    RwXbSetRenderState(0x3B, 1);
    RwXbSetRenderState(0x43, 0x01010101);
    RwXbSetRenderState(0x93, 0);
    RwXbSetRenderState(0x3C, 0);
    RwXbSetVertexShader(GM_WORD(0x468));
    RwXbSetPixelShader(GM_WORD(0x46C));
    g_rwXbStageTexture[0] = (void *)((DWORD *)((char *)&g_graphicsManager + 0x4AC))[g_graphicsManager.m_texAnimPhase];
    RwXbSetStageState(0, 5, 2);
    RwXbSetStageState(0, 10, 0xE0000000);
    RwXbSetStageState(0, 11, 0);
    RwXbSetStageState(0, 3, 3);
    RwXbSetStageState(0, 4, 3);
    RwXbSetStageState(0, 0, 1);
    RwXbSetStageState(0, 1, 1);
    float minusOne = -1.0f;
    RwXbSetStageState(0, 6, *(RwUInt32 *)&minusOne);
    g_rwXbStageTexture[1] = (void *)GM_WORD(0x4A8);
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

// FUNCTION: 0x0003a3c0 ?SetTypeB@CLightVolume@@QAEXPAH@Z
// Binds the vertex/pixel shaders, pixel-shader constant, texture and render state for a light-volume
// type record (sibling of SetType). The scroll constant is built and sent in each arm of the flag test
// (a CVec4 per arm): the tail-merged call puts `mov ecx,0x63` before `lea edx` as the game does.
void CLightVolume::SetTypeB(int *typeRecord)
{
    SLightTypeB *rec = (SLightTypeB *)typeRecord;
    type = typeRecord;
    RwXbSetRenderState(0x43, 0x10101);
    switch (*typeRecord) {
    case 4:
        RwXbSetVertexShader(GmShader(0x418));
        RwXbSetPixelShader(GmShader(0x41C));
        RwXbSetRenderStateOOL(0x97, 1);
        RwXbSetRenderStateOOL(0x3B, 1);
        g_2dBoundTexture = NULL;
        return;
    case 10: {
        CVec4 envColor = *(const CVec4 *)((char *)&g_environment + 0x60);
        CVec4 psConst;
        psConst.x = envColor.x;
        psConst.y = envColor.y;
        psConst.z = envColor.z;
        psConst.w = rec->factor;
        RwXbSetVertexShader(GmShader(0x3F0));
        RwXbSetPixelShader(GmShader(0x410));
        RwXbSetRenderStateOOL(0x43, 0x1010101);
        D3DDevice_SetPixelShaderConstant(0, &psConst, 1);
        break;
    }
    case 3:
        RwXbSetVertexShader(GmShader(0x3F0));
        RwXbSetPixelShader(GmShader(0x400));
        break;
    case 6: {
        CVec4 psConst;
        psConst.x = 0.0f;
        psConst.y = 0.0f;
        psConst.z = 0.0f;
        psConst.w = rec->factor;
        RwXbSetVertexShader(GmShader(0x3F0));
        RwXbSetPixelShader(GmShader(0x404));
        D3DDevice_SetPixelShaderConstant(0, &psConst, 1);
        break;
    }
    default: {
        CVec4 psConst;
        psConst.x = 0.0f;
        psConst.y = 0.0f;
        psConst.z = 0.0f;
        psConst.w = rec->factor;
        RwXbSetVertexShader(GmShader(0x3F0));
        RwXbSetPixelShader(GmShader(0x400));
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
        matrix = CMatrix::Rotation(axis, radians * g_k395D78);
    }
    SetType(type);
    if (*this->type == 9)
        D3DDevice_SetStreamSource(0, (D3DVertexBuffer *)vertexBuffer, 24);
    else
        D3DDevice_SetStreamSource(0, (D3DVertexBuffer *)vertexBuffer, 20);
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
extern const float g_k395D78 = 57.29578f;                // 0x00395D78
D3DResource *g_4A1D10;                                   // 0x004A1D10
CLightVolume g_lightVolume;                              // 0x00549E50
// ==== end of data ====
