// Harness driver for src/race/rollingstartcamerastate.cpp.
extern const float krBoardTextScale = 1.4f;        // g_k3925A40x003925A4 (rdataconst.h)
#include "core/inobject.h"
#include "race/rollingstartcamerastate.h"
#include "game/racers.h"
#include "common/conv.h"
#include "common/pin.h"
#include <xtl.h>

static void (*volatile g_fp)();
volatile int g_sink;
const void *volatile g_esc;
#define g_raceFrameTime IN_OBJECT(g_game, 0x2e210, float *)  // 0x004D53B0 (inside g_game)
void *volatile g_pins[] = { &g_raceFrameTime, &g_raceState };

// xapilib.lib: ordinary stdcall machine code.
BOOL WINAPI QueryPerformanceCounter(LARGE_INTEGER *c)
{
    g_esc = c;
    c->QuadPart = g_sink;
    g_fp();
    return TRUE;
}
PIN_FUNC(QueryPerformanceCounter);

// 0x167CE0: this=ESI, what on the stack, ret 4.
void CB3PlayerCameraManager::SetActiveBehaviour(int what)
{
    CONV_STACK(what);
    g_fp();
    g_sink = m_trackSideRacer;
    g_sink = m_trackSideMode + what;
}

void CFlowState::v0() {}
void CFlowState::v1() {}
void CFlowState::Leave(int) {}
void CFlowState::Enter(void *context) { g_esc = context; g_fp(); }
void CFlowState::Update(void *, float) {}
CFlowState g_stub;

CB3PlayerCameraStateRollingStart g_state;

extern "C" __declspec(dllexport) void HarnessEntry(CB3PlayerCameraManager *flow, CB3PlayerCameraStateRollingStart *st)
{
    BeginRollingStart(flow, st);
}
extern "C" __declspec(dllexport) void HarnessMsg(int msg, int ctx, int a, int b)
{
    CState *s = &g_state;
    s->OnMessage(msg, ctx, a, b);
}
