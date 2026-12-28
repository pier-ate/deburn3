// Harness driver for src/score/scoreshadow.cpp: call sites shaped like the originals.
#include "core/inobject.h"
#include "score/scoreshadow.h"
#include "game/racers.h"
#include "render/graphicsmgr.h"
#include "world/environment.h"
#include "core/conv.h"

CGraphicsManager g_graphicsManager;
CEnvironment g_environment;
CScoreShadowView g_scoreView;
static void (*volatile g_fp)();
static volatile int g_s;
CVec4 *volatile g_esc;

void *volatile harness_escape_s7[] = { &g_raceState, &g_graphicsManager, &g_environment, &g_scoreView };

// 0x43350 SetupBlobShadow: the real body (src/render/shadow.cpp, scoreshadow.shadow.cpp).
// 0x43850 SetAlphaBlendStages and 0x43570 ShadowDrawSegments: the real bodies (src/render/shadow.cpp), linked by
// scoreshadow.shadow.cpp (esc673). The old ShadowDrawSegments stand-in stored its pointer arguments into a global,
// which made the callers' segment/matrix locals escape (0x19A7C0 scored 27 here while matching in ltcgfull).
// 0x11A720: up=EAX, fwd=ECX, hidden return pointer on the stack.
CMatrix LookAt(const CVec4 &up, const CVec4 &fwd)
{
    CMatrix r;
    g_s = (int)&up;
    g_s = (int)&fwd;
    g_esc = &r.row[0];
    g_fp();
    return r;
}

// 0x19a6d2: this=EAX (caster), a CVec4 copy, the height and 0.06f on the stack.
CScoreShadowCaster g_caster;
CVec4 g_fwdVec;
static __declspec(noinline) void DrawCaller(float h)
{
    CVec4 v = g_fwdVec;
    g_caster.DrawShadow(&v, h, 0.06f);
}
void *volatile harness_escape_p226c[] = { &g_caster, &g_fwdVec };

// DrawBlobShadows (0x19A580): racer flows, traffic world, world streams and the HUD car list.
#include "game/b3game.h"
#include "race/playerflow.h"
#include "world/trafficnet.h"
#include "world/worldstream.h"
CB3Game g_game;
#define g_worldStreams IN_OBJECT(g_world, 0x12adc8, CWorldStream (*)[2])  // 0x007397C8
struct CHudCar;
#define g_numCrashedTraffic IN_OBJECT(g_world, 0x12359c, int *)  // 0x00731F9C
#define g_flowCarTags IN_OBJECT(g_world, 0x123490, CHudCar *(*)[8])  // 0x00731E90
void *volatile harness_escape_blob[] = { &g_game, &g_trafficSystem, &g_worldStreams, &g_numCrashedTraffic, &g_flowCarTags };
// 0x15D6C0 (this=ECX): the real body (src/camera/blendcamera.cpp).
float CFlowTimer::Elapsed()
{
    float t;
    switch (mode) {
    case 0:  t = *(float *)(owner + 0xC28); break;
    case 1:  t = *(float *)(owner + 0xC2C); break;
    case 2:  t = ownTime; break;
    }
    return t - startTime;
}
// 0x167BF0 (this=ESI): the real body (src/race/playerflow.cpp).
bool CB3PlayerCameraManager::IsPlayerVisible()
{
    unsigned __int64 flags = m_flags;
    bool ok;
    if (!(flags & 0x10) && !(flags & 0x20)) {
        ok = true;
        if (flags & PLAYERFLOW_FLAG_400) {
            float margin = 0.2f;
            if (m_timer.fromState == 5 || m_timer.fromState == 4) {
                if (m_timer.Elapsed() < margin)
                    ok = false;
            }
            if (m_timer.toState == 5 || m_timer.toState == 4) {
                if (m_timer.duration - m_timer.Elapsed() < margin)
                    ok = false;
            }
        }
    } else {
        ok = false;
    }
    return ok;
}

// 0x1ae9fe: mov ecx,edi; mov eax,0x60e680; call
extern "C" __declspec(dllexport) void HarnessEntry(int idx)
{
    DrawBlobShadows((CScoreShadowView *)((char *)&g_environment + 0x640), idx);   // 0x1AE4B9 (push view idx, push 0x60e680)
    SetupScoreShadow(&g_scoreView, idx);
    DrawCaller((float)idx);
}
