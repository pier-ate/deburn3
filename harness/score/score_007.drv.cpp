// Harness driver for src/score/score_007.cpp: call sites shaped like the originals.
#include "score/scoreshadow.h"
#include "game/racers.h"
#include "render/graphicsmgr.h"
#include "world/environment.h"
#include "core/conv.h"

CRaceState g_raceState;
CGraphicsManager g_graphicsManager;
CEnvironment g_environment;
CScoreShadowView g_scoreView;
static void (*volatile g_fp)();
static volatile int g_s;
CVec4 *volatile g_esc;

void *volatile harness_escape_s7[] = { &g_raceState, &g_graphicsManager, &g_environment, &g_scoreView };

// 0x43350: no arguments, clobbers.
void ShadowBeginState() { g_fp(); }
// 0x43850.
void SetAlphaBlendStages() { g_s = 0x43850; g_fp(); }   // distinct from ShadowBeginState (no ICF fold)
// 0x43570: first pointer (seg1) = ECX, second (seg2) = EAX, four stack arguments, caller-pop; a realigned (8-aligned frame) callee.
void ShadowDrawSegments(const CMoveSegment *seg1, const CMoveSegment *seg2, const CMatrix *m, float a, float b, float c)
{
    CONV_STACK(m); CONV_STACK(a); CONV_STACK(b); CONV_STACK(c);
    g_s = (int)seg2;
    g_s = (int)seg1;
    g_fp();
    g_s = (int)m;
}
// 0x11A720: fwd=EAX, up=ECX, hidden return pointer on the stack.
CMatrix LookAt(const CVec4 &fwd, const CVec4 &up)
{
    CMatrix r;
    g_s = (int)&fwd;
    g_s = (int)&up;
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
#include "game/raceobj.h"
#include "race/playerflow.h"
#include "world/trafficnet.h"
#include "world/worldstream.h"
CB3Game g_game;
CB3TrafficSystem g_trafficSystem;
CWorldStream g_worldStreams[2];
struct CHudCar;
int g_hudCarCount;
CHudCar *g_hudCars[8];
void *volatile harness_escape_blob[] = { &g_game, &g_trafficSystem, &g_worldStreams, &g_hudCarCount, &g_hudCars };
// 0x15D6C0 (this=ECX): the real body (src/camera/C_vt_003AA0C4.cpp).
float CFlowTimer::Elapsed()
{
    float t;
    switch (mode) {
    case 0:  t = *(float *)(owner + 0xC28); break;
    case 1:  t = *(float *)(owner + 0xC2C); break;
    case 2:  t = f16C; break;
    }
    return t - f164;
}
// 0x167BF0 (this=ESI): the real body (src/race/race_003.cpp).
bool CPlayerFlow::CanContinue()
{
    unsigned __int64 flags = m_flags;
    if (!(flags & 0x10) && !(flags & 0x20)) {
        bool ok = true;
        if (flags & PLAYERFLOW_FLAG_400) {
            float margin = 0.2f;
            if (m_timer.i170 == 5 || m_timer.i170 == 4) {
                if (m_timer.Elapsed() < margin)
                    ok = false;
            }
            if (m_timer.i174 == 5 || m_timer.i174 == 4) {
                if (m_timer.f168 - m_timer.Elapsed() < margin)
                    return false;
            }
        }
        return ok;
    }
    return false;
}

// 0x1ae9fe: mov ecx,edi; mov eax,0x60e680; call
extern "C" __declspec(dllexport) void HarnessEntry(int idx)
{
    DrawBlobShadows((CScoreShadowView *)((char *)&g_environment + 0x640), idx);   // 0x1AE4B9 (push view idx, push 0x60e680)
    SetupScoreShadow(&g_scoreView, idx);
    DrawCaller((float)idx);
}
