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
void SetAlphaBlendStages() { g_fp(); }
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

// 0x1ae9fe: mov ecx,edi; mov eax,0x60e680; call
extern "C" __declspec(dllexport) void HarnessEntry(int idx)
{
    SetupScoreShadow(&g_scoreView, idx);
    DrawCaller((float)idx);
}
