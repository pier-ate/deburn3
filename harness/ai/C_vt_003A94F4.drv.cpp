// Harness driver for src/ai/C_vt_003A94F4.cpp.
#include "ai/C_vt_003A94F4.h"
#include "game/racers.h"
#include "common/conv.h"
#include "common/pin.h"
#include <xtl.h>

static void (*volatile g_fp)();
volatile int g_sink;
const void *volatile g_esc;
CRaceState g_raceState;                 // 0x0073A184
void *volatile g_pins[] = { &g_raceState };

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
void CPlayerFlow::Func_167CE0(int what)
{
    CONV_STACK(what);
    g_fp();
    g_sink = m_b70;
    g_sink = m_b80 + what;
}

void CFlowState::v0() {}
void CFlowState::v1() {}
void CFlowState::Leave(int) {}
void CFlowState::Enter(void *context) { g_esc = context; g_fp(); }
CFlowState g_stub;

void C_vt_003A94F4::OnMessage(int, int, int, int) {}
C_vt_003A94F4 g_state;

extern "C" __declspec(dllexport) void HarnessEntry(CPlayerFlow *flow, C_vt_003A94F4 *st)
{
    EnterCrash(flow, st);
}
