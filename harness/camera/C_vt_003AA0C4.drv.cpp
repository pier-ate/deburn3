// Harness driver for src/camera/C_vt_003AA0C4.cpp.
#include "race/playerflow.h"
#include "common/pin.h"

static void (*volatile g_fp)();
volatile int g_sink;

void CFlowState::v0() {}
void CFlowState::v1() {}
void CFlowState::Enter(void *context) { g_sink = (int)context; g_fp(); }
void CFlowState::Leave(int arg) { g_sink = arg; }
// 0x15D170 is slot 2 of vtable 0x3AA0C4: only reached through the vtable, so it keeps this=ECX.
typedef bool (CFlowTimer::*PFN_CFlowTimer_Apply)(const CCamOut *);
PIN_METHOD(CFlowTimer, Apply, PFN_CFlowTimer_Apply);
extern "C" __declspec(dllexport) void HarnessEntry(CFlowTimer *t, int active, float len)
{
    // 0x16720c: Start(active ? 0 : 2, 0xB, len, 0xC, flag) on the flow's timer.
    t->Start(active ? 0 : 2, 0xB, len, 0xC, active != 3);
    // 0x167c44: CanContinue.
    if (t->Elapsed() < 0.2f)
        g_sink = 1;
    // 0x165a11: Progress.
    if (t->Progress() > 0.5f)
        g_sink = 2;
}
