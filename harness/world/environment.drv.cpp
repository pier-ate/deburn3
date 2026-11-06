// Harness driver for src/world/environment.cpp.
#include "common/pin.h"
extern const float g_k3A2928 = 100.0f;  // 0x003A2928 (rdataconst.h)
#include "common/xmmparam.h"
#include "core/conv.h"
#include "world/environment.h"
#include "world/envlight.h"
#include "assets/idlist.h"
#include "game/racers.h"
#include "race/playerflow.h"
#include "render/graphicsmgr.h"
#include "common/align.h"
#include "audio/soundmgr.h"
#include "game/statustable.h"
#include "game/raceobj.h"               // g_race.trackList
#include "frontend/screenload.h"
#include "track/texdict.h"
#include "render/flare.h"

static void (*volatile g_fp)();
volatile int g_sink, g_sink2, g_sink3;

#include "cg1/packedtexture.h"
void CPackedTexture::Fixup() { g_fp(); g_sink = (int)this; }
typedef void (CPackedTexture::*PFN_Fixup)();
PIN_METHOD(CPackedTexture, Fixup, PFN_Fixup);

// 0x32DC0 = SetupFlareA (src/render/render_006.cpp): colour in EAX (copied to ESI, read as __m128 and scaled
// by 128 only when the sun is in front), dir in EDI (transformed by the view matrix first, then crossed for the
// quad), height and size on the stack. esc226: a copy of the real body with the globals made local to the driver.
// The old stand-in (two blocks read as dwords around opaque calls) scored the four callers 41/39/31/35; a minimal
// one (out-of-line transform of dir, colour*height stored when r.z > 0.01) 17/17/17/34; this copy MATCHes all four.
#include "core/matrix.h"
static bool  s_flareBehind;
static float s_flareSizeX, s_flareSizeY, s_flareAspect, s_flareInvFov, s_flareScreenW, s_flareScreenH;
static float s_flareProjX, s_flareProjY;
static int   s_flareWidth, s_flareHeight;
static CVec4 s_flareSunA, s_flareSunB;
static float s_flareQuad[4][6];
static __forceinline void SetFlareXYZ(float *q, const CVec4 &v) { q[0] = v.x; q[1] = v.y; q[2] = v.z; }
static __forceinline CVec4 FlareRight(const CVec4 &p)
{
    CVec4 up;
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    CVec4 right = Vec4Cross(p, up);
    right.Normalise();
    return right;
}
static inline int   GmInt(int off)   { return *(int *)((char *)&g_graphicsManager + off); }
static inline float GmFloat(int off) { return *(float *)((char *)&g_graphicsManager + off); }
// The game calls TransformDirection out of line (0x31330: cdecl, matrix and vector pushed, slot in EAX).
__declspec(noinline) CVec4 FlareXformDir(const CMatrix &m, const CVec4 &p) { return TransformDirection(m, p); }
void SetupFlareA(const CVec4 *p, const CVec4 *a, float height, float size)   // esc230: was SpawnFlare
{
    CVec4 r;
    r = FlareXformDir(*(const CMatrix *)((char *)&g_graphicsManager + 0x620), *p);
    if (r.z <= 0.01f) {
        s_flareBehind = true;
    } else {
        int w = GmInt(0x998);
        int h = GmInt(0x99C);
        s_flareSizeX = size * 2.0f;
        s_flareSunA = *a * 128.0f;
        s_flareSunB = *a * 128.0f;
        s_flareScreenW = (float)w;
        s_flareScreenH = (float)h;
        float aspect = s_flareScreenH / s_flareScreenW;
        float k = 1.0f / GmFloat(0x9A4);
        aspect = aspect * k;
        float fov = GmFloat(0x9A0);
        s_flareAspect = aspect * fov;
        s_flareInvFov = 1.0f / fov;
        s_flareSizeY = s_flareInvFov * height;
        float inv = 1.0f / r.z;
        s_flareProjX = inv * r.x;
        s_flareProjY = r.y * inv;
        s_flareBehind = false;
        s_flareWidth = w;
        s_flareHeight = h;
    }
    CVec4 right = FlareRight(*p);
    CVec4 upv = Vec4Cross(*p, right);
    upv.Normalise();
    CVec4 c = *(const CVec4 *)((char *)&g_graphicsManager + 0x660);
    CVec4 far8 = *p * 8000.0f;
    right *= 6000.0f;
    upv *= 6000.0f;
    SetFlareXYZ(s_flareQuad[0], Vec4Add(Vec4Add(Vec4Add(right, upv), c), far8));
    SetFlareXYZ(s_flareQuad[1], Vec4Add(Vec4Add(Vec4Add(-right, upv), c), far8));
    SetFlareXYZ(s_flareQuad[2], Vec4Add(Vec4Add(Vec4Sub(-right, upv), c), far8));
    SetFlareXYZ(s_flareQuad[3], Vec4Add(Vec4Add(Vec4Sub(right, upv), c), far8));
}
void *volatile harness_escape_flare[] = { &s_flareBehind, &s_flareSizeX, &s_flareSizeY, &s_flareAspect,
    &s_flareInvFov, &s_flareScreenW, &s_flareScreenH, &s_flareProjX, &s_flareProjY, &s_flareWidth,
    &s_flareHeight, &s_flareSunA, &s_flareSunB, s_flareQuad };

// g_environment: defined in src/world/environment.cpp (tools/datadefs.py)
CScreenFade g_screenFade;
CRaceState g_raceState;
CGraphicsManager g_graphicsManager;
CB3Game g_game;
int g_localOwnerId;
int g_3FA5E4, g_3FA66C, g_3FA65C;
float g_flareGreenLift = 0.3f;
// g_playerFlows holds polymorphic objects: raw storage under the symbol.
extern "C" char g_playerFlowsStorage[0xC50 * 2];
char g_playerFlowsStorage[0xC50 * 2];
#pragma comment(linker, "/alternatename:?g_playerFlows@@3PAUCPlayerFlow@@A=_g_playerFlowsStorage")
void *volatile harness_escape[] = { &g_environment, &g_screenFade, &g_audio4D53AC, &g_audio4AE1FC, &g_raceState, &g_graphicsManager, &g_playerFlowsStorage,
                                    &g_3FA5E4, &g_3FA66C, &g_3FA65C };

// 0x157630: this unused (ret 8), the id on the stack.
int CIdList::GetRegion(CgsID id)
{
    CONV_STACK(id);
    g_fp();
    return g_sink;
}

// 0x34F840 D3DDevice_SetVertexShaderConstant1 (register in ECX, data in EDX; LTCG).
static void __fastcall ConstSink(int a, const void *b) { g_sink = a + (int)b; }
PIN_FUNC(ConstSink);
extern "C" void __fastcall D3DDevice_SetVertexShaderConstant1(int reg, const void *data)   // esc230: was SetVSConstant1
{
    ConstSink(reg, data);
    g_fp();
}
__declspec(noinline) void BeginEffectPass() { g_fp(); }
__declspec(noinline) void EndEffectPass() { g_fp(); g_sink = 1; }
// 0x32580: mode in EBX.
void DrawEffectStrip(int mode)
{
    __asm { xor esi, esi }
    __asm { xor edi, edi }
    g_fp();
    g_sink = mode;
    g_fp();
    g_sink2 = mode;
    g_fp();
    g_sink3 = mode;
}
void FlushFlareA() { g_fp(); g_sink = 2; }
void FlushFlareB() { g_fp(); g_sink = 3; }
// 0x486E0 SinCosVec2 (src/render/C_vt_003AB368.cpp): hidden return slot in EAX, a and b on the stack.
// esc344: LEAF_CLOBBER (XMM0-7, ECX/EDX): the game's BlendEnvSun keeps `extra` in a stack slot across this call
// (callers treat SinCosVec2 as clobbering all XMM, esc186); LTCG tracks the exact XMM set a known callee writes, so
// a plain body let BlendEnvSun keep it in XMM2 (0x189C40 67 -> 13). An opaque g_fp() call instead moves the
// result slot to ESI.
#include "common/leafclob.h"
// esc516: `extern inline` (a COMDAT copy, as in src) replaces LEAF_CLOBBER(): callers treat a COMDAT as clobber-all.
extern inline __declspec(noinline) CVec4 SinCosVec2(float a, float b)
{
    CVec4 r;
    r.x = Sin(a);
    r.y = Cos(a);
    r.z = Sin(b);
    r.w = Cos(b);
    return r;
}
// 0x2FFE0 (this=EAX, ret 8): an 8-aligned frame in the original.
void CGraphicsManager::DrawScreenQuad(const CVec4 *colour, int mode)
{
    CONV_STACK(colour);
    CONV_STACK(mode);
    g_sink = (int)this;
    ALIGN_NEED();
    g_sink = (int)colour->x + mode;
    g_fp();
}
int g_audio4D53AC;
float g_audio4AE1FC;

// Keeps an out-of-line CVec4::Normalise (0x11640) alive: the game's ResetLighting calls it.
CVec4 g_normVec;
#pragma inline_depth(0)
static void CallNormalise() { g_normVec.Normalise(); }
#pragma inline_depth()

void __stdcall EnvDirToAngle(float *angle, const float *dir, float *radial);
// ---- 0x1891F0 PrepareView callees and globals ----
#include "cg1/twod.h"
#include "world/worldenv.h"
D3DSurface *g_effectSavedTarget, *g_effectSavedDepth;
float g_envSkyBandVLo = 0.765625f, g_envSkyBandVHi = 1.015625f;
int g_pickupState[10];
CVec2 g_2dCorners[508], g_2dUVs[508];
C2DTexture *g_2dBoundTexture;
// esc553: the game stores g_2dBoundTexture before reading the texture's palette byte (+0x69) at 0x18927C, so in
// the game the global's address escapes (esc506); without this ours loads the byte first.
void *volatile g_escBoundTex = &g_2dBoundTexture;
unsigned int g_2dBatchCount;
// esc330: distinct sink addresses keep otherwise identical stand-ins apart: SetPalette = SetRenderTarget,
// Set2DMode = Set2DStateA and BeginEffectPass = PushEffectTarget = HudBeginBatch = HudEndBatch = Flush2D were each
// folded to one address (tools/foldaudit.py FOLD/CALL/icf, 0x1891F0).
static volatile int g_envFold[8];
extern "C" void __stdcall D3DDevice_SetPalette(unsigned long stage, D3DPalette *palette) { g_sink = (int)palette + stage; g_fp(); }
void WINAPI D3DDevice_SetRenderTarget(D3DSurface *target, D3DSurface *depth) { g_envFold[0] = (int)target + (int)depth; g_fp(); }
ULONG WINAPI D3DResource_Release(D3DResource *resource) { g_sink = (int)resource; g_fp(); return g_sink; }
void PushEffectTarget() { g_envFold[1] = 0; g_fp(); }
void HudBeginBatch() { g_envFold[2] = 0; g_fp(); }
void HudEndBatch() { g_envFold[3] = 0; g_fp(); }
void Flush2D() { g_envFold[4] = 0; g_fp(); }
PIN_FUNC(D3DDevice_SetPalette);
PIN_FUNC(D3DDevice_SetRenderTarget);
PIN_FUNC(D3DResource_Release);
static int g_sinkB;
void Set2DStateA(int index) { g_fp(); g_sink = index; g_fp(); g_sinkB = index; }     // index=ESI
void Set2DMode(int mode) { g_fp(); g_sink = mode; g_fp(); g_envFold[5] = mode; }    // mode=ESI
// 0x1C7430: corners=EAX, colour=ECX, origin/count/uvs on the stack; the game's declaration order (esc100).
void Draw2DRects(const C2DColour *colour, const CVec2 *origin, const CVec2 *corners, int count, const CVec2 *uvs)
{
    CONV_STACK(origin);
    CONV_STACK(count);
    CONV_STACK(uvs);
    g_sink = (int)corners << (int)colour;
    g_sink += (int)origin + count + (int)uvs;
    g_fp();
}
static float g_dirIn[3], g_angOut, g_radOut;
// LoadStep (0x1888F0) callees.
CTexDict *g_hudTextures;
int g_sunTexA, g_sunTexC, g_sunTexB;
__declspec(align(16)) char g_statusTableStorage[0x990];
#pragma comment(linker, "/ALTERNATENAME:?g_statusTable@@3UC_vt_003AAE48@@A=?g_statusTableStorage@@3PADA")
extern "C" char g_loadQueueStorage[0x800];
char g_loadQueueStorage[0x800];
#pragma comment(linker, "/alternatename:?g_loadQueue@@3VCLoadQueue@@A=_g_loadQueueStorage")
// esc336: g_sunTexB, g_sunTexC escaped again (esc305 had removed them as DIRECT-RW; 0x1888F0 went 225 -> 228 without them).
// esc567 (tools/escprune.py): g_sunTexB un-escaped again: 0x1888F0 86 -> 79 since esc509's arm fix, no MATCH lost
// (g_sunTexC alone changes nothing).
void *volatile harness_escape2[] = { g_statusTableStorage, g_loadQueueStorage, &g_hudTextures, &g_sunTexC, &g_game.trackList };

// 0x1575F0: this=ECX, id on the stack, ret 8.
int CIdList::Find(CgsID id)
{
    CONV_STACK(id);
    g_sink = count;
    g_fp();
    return (int)id + g_sink;
}
typedef int (CIdList::*PFN_Find)(CgsID);
PIN_METHOD(CIdList, Find, PFN_Find);
// 0x1574F0: out=EAX, id on the stack, ret 8 (this dropped).
void CIdList::GetTrackPath(char *out, CgsID id)
{
    CONV_STACK(id);
    out[0] = 0;
    g_sink = (int)out;
    g_sink2 = (int)id;
    g_fp();
}
struct C_vt_003AAE48 : CStatusTable     // as src/world/environment.cpp declares it
{
    virtual int TryLock(int type, int index);
    virtual int GetValue(int type);
};
// 0x23870 / 0x23B00: this=ECX, args on the stack (ret 8 / ret 4).
int C_vt_003AAE48::TryLock(int type, int index)
{
    CONV_STACK(type);
    CONV_STACK(index);
    g_sink = (int)this;
    g_fp();
    return type + index;
}
int C_vt_003AAE48::GetValue(int type)
{
    CONV_STACK(type);
    g_sink = (int)this;
    g_fp();
    return type;
}
// 0x11240 CLoadQueue::Load: everything on the stack, ret 0x14.
int CLoadQueue::Load(const char *name, bool *done, void *buffer, int size)
{
    CONV_STACK_THIS();
    CONV_STACK(name);
    CONV_STACK(done);
    CONV_STACK(buffer);
    CONV_STACK(size);
    g_sink = (int)name;
    g_sink2 = (int)done;
    g_fp();
    return (int)buffer + size + (int)this;
}
// 0x2DDF0: this=ESI, name on the stack (ret 4).
CTexture *CTexDict::Find(const char *name)
{
    CONV_STACK(name);
    g_fp();
    g_sink = count;
    g_fp();
    g_sink2 = (int)entries + (int)name;
    return (CTexture *)g_sink;
}
// 0x32D80: tex=EAX, arg=ECX, tex2 on the stack (caller-pop).
bool SetFlareTextures(CTexture *tex, int arg, void *tex2)
{
    CONV_STACK(tex2);
    g_sink = (int)tex;
    g_sink2 = arg;
    g_sink3 = (int)tex2;
    g_fp();
    return true;
}

// 0x14DED: the game's ResetLighting caller 0x14D80 is in stack-alignment mode and aligns for the call
// (alignscan: caller 0x14D80 ALIGNED, at-this-call=A), so ResetLighting is AE and saves ESI at entry (esc160).
// This helper is NEED (a W leaf) and called from a provider, so it is AE too.
__declspec(noinline) void EnvResetFromAlignedCaller()
{
    g_environment.ResetLighting();          // 0x14DED: mov edi, 0x60e040
    AlignNeedLeaf0();
}
__declspec(noinline) void EnvResetProvider()
{
    ALIGN_PROVIDER();
    EnvResetFromAlignedCaller();
}

extern "C" __declspec(dllexport) void HarnessEntry(CEnvHeader *src, float dt)
{
    g_screenFade.Update();                  // 0x17FAF4: mov eax,ebx
    g_sink = g_environment.LoadStep();      // 0x149D8: mov ebx, 0x60e040
    EnvResetProvider();
    g_environment.Update(dt);               // 0x1AA7B7: push dt; mov ebx, 0x60e040
    g_environment.DrawEffect();             // 0x1AE46A
    g_environment.DrawEffectsAndFlare();    // 0x1AE3E5
    g_environment.SpawnFlareA();            // 0x1AE5E0
    g_environment.SpawnFlareB();            // 0x3FD2E
    *(CEnvHeader *)&g_environment = *src;   // 0x188A40: mov ecx,[ebx+0x148]; mov eax,ebx
    g_environment.FixupPointers();
    g_environment.SpawnSunFlare();
    g_environment.PrepareView();            // 0x1AE385: mov eax, 0x60e040
    EnvDirToAngle(&g_angOut, g_dirIn, &g_radOut);
}
