// Harness driver for src/render/blursetup.cpp: call sites shaped like those in 0x459C0.
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"
#include "render/carmeshdraw.h"
#include "core/matrix.h"
#include "app/racetask.h"
#include "audio/soundmgr.h"
#include "world/entitymgr.h"
#include "race/playerflow.h"
#include "game/racers.h"
#include "hud/playercars.h"
#include "render/viewrender.h"
#include "common/conv.h"
#include "common/align.h"
#pragma inline_depth(0)
#include "../../src/core/vec4.cpp"
#include "common/quatpos_opaque.h"        // esc517: memory-opaque ToMatrix (game 0x13E50 calls COMDAT 0x13D10)
#include "../../src/render/flarevertices.cpp"
#pragma inline_depth()

CVec4 g_blurDir;                        // 0x0054F230
CVec4 g_vecs[4];
float g_sink;

float LengthV(const CVec4 &v);          // stand-in for 0x13C10 (v in EAX, result in XMM0)
float LengthV(const CVec4 &v)
{
    return v.x * v.x + v.y * v.y + v.z * v.z;
}

extern "C" __declspec(dllexport) float HarnessEntry(float s, float t)
{
    // 0x45AC0: k = g_blurDir * t; c = CosV(k); the result is used straight away.
    CVec4 k;
    float tt = t;
    k.v = _mm_mul_ps(g_blurDir.v, _mm_load1_ps(&tt));
    CVec4 c = CosV(k);
    g_vecs[1] = c;

    // 0x45CB8: v.z -= 10; v /= s; LengthV(v)
    CVec4 v = g_vecs[0];
    v.z -= 10.0f;
    CVec4 r = v /= s;
    g_vecs[2] = r;
    return LengthV(v);
}

// ---- 0x459C0 (BlurSetup) ----
// score/boostfx.cpp's, which BlurSetup contains.
extern __forceinline float BoostBlurStrength(float carried, float onsetPulse)
{
    float b = onsetPulse - 1.0f;
    float a = carried - 1.0f;
    return (1.0f - a * a) * (1.0f - b * b) * 0.65f;
}
struct SBlurParams;
bool BlurSetup(int player, SBlurParams *p);
CVec4 g_blurOne;                        // 0x003FC750
CGraphicsManager g_graphicsManager;     // 0x004D6170 (tools/partmember.py)
void *volatile harness_escape_g_graphicsManager[] = { &g_graphicsManager };
void *volatile g_viewEscape[] = { &g_graphicsManager.m_currentView };     // i9b: escaped, as in the whole-program link (0x459C0 122 -> 114, the link's score)
extern "C" char g_playerFlowsStorage[0xC50 * 2];
char g_playerFlowsStorage[0xC50 * 2];
#pragma comment(linker, "/alternatename:?g_playerFlows@@3PAUCB3PlayerCameraManager@@A=_g_playerFlowsStorage")
bool CB3PlayerCameraManager::TestFlag(int bit) const
{
    return (m_flags & ((unsigned __int64)1 << bit)) != 0;
}
static void (*volatile g_fp)();
static void *volatile g_normEscape;
void __stdcall InvertRigid(CMatrix *m) { CONV_STACK(m); ALIGN_NEED(); g_normEscape = m; g_fp(); }
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_blurDir
void *volatile harness_escape[] = { &g_blurOne, &g_audioTime, &g_worldTime, &g_raceState, g_playerFlowsStorage };
extern "C" __declspec(dllexport) bool HarnessBlur(SBlurParams *p, int player)
{
    return BlurSetup(player, p);
}
