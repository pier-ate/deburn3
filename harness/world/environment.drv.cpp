// Harness driver for src/world/environment.cpp.
#include "common/pin.h"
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

static void (*volatile g_fp)();
volatile int g_sink, g_sink2, g_sink3;

#include "cg1/packedtexture.h"
void CPackedTexture::Fixup() { g_fp(); g_sink = (int)this; }
typedef void (CPackedTexture::*PFN_Fixup)();
PIN_METHOD(CPackedTexture, Fixup, PFN_Fixup);

// 0x32DC0: position in EAX, colour in EDI (a local living across the calls takes ESI), size and
// id on the stack.
void SpawnFlare(const CVec4 *pos, const CVec4 *colour, float size, int id)
{
    CONV_STACK(size);
    CONV_STACK(id);
    g_sink = (int)pos;
    const int *c = (const int *)colour;
    int n = 1;
    g_fp();
    n += c[0];
    g_fp();
    n += c[1];
    g_fp();
    g_sink = n + c[2];
}

// g_environment: defined in src/world/environment.cpp (tools/datadefs.py)
CScreenFade g_screenFade;
CRaceState g_raceState;
CGraphicsManager g_graphicsManager;
CIdList g_trackList;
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
void SetVSConstant1(int reg, const void *data)
{
    ConstSink(reg, data);
    g_fp();
}
void BeginEffectPass() { g_fp(); }
void EndEffectPass() { g_fp(); g_sink = 1; }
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
// 0x189C40: to=EAX, from=ECX, entry=ESI, t=XMM3 (the game's body builds the colour in XMM0-XMM2
// first; XmmBusy3() reproduces t=XMM3, common/xmmparam.h, esc3).
static volatile float g_envT, g_envT2;
void BlendEnvSun(const float *from, const float *to, float t, CEnvEntry *entry)
{
    g_sink = (int)to;
    g_sink2 = (int)from;
    g_envT = t;
    XmmBusy3();
    g_envT2 = t;
    g_fp();
    entry->m_30 = 1.0f;
    entry->m_color.x = 2.0f;
}
// 0x189A90: pos=EAX, entry=ESI.
void EnvTintEU(const CVec4 *pos, CEnvEntry *entry)
{
    g_sink = (int)pos;
    g_fp();
    entry->m_30 = 1.0f;
    entry->m_color.x = 2.0f;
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

extern "C" __declspec(dllexport) void HarnessEntry(CEnvHeader *src, float dt)
{
    g_screenFade.Update();                  // 0x17FAF4: mov eax,ebx
    g_environment.ResetLighting();          // 0x14DED: mov edi, 0x60e040
    g_environment.Update(dt);               // 0x1AA7B7: push dt; mov ebx, 0x60e040
    g_environment.DrawEffect();             // 0x1AE46A
    // g_environment.DrawEffectsAndFlare(); // 0x1AE3E5: left out, its aligned frame re-homes the DrawEffectStrip EBX stand-in arg and regresses DrawEffect
    g_environment.SpawnFlareA();            // 0x1AE5E0
    g_environment.SpawnFlareB();            // 0x3FD2E
    *(CEnvHeader *)&g_environment = *src;   // 0x188A40: mov ecx,[ebx+0x148]; mov eax,ebx
    g_environment.FixupPointers();
    g_environment.SpawnSunFlare();
}
