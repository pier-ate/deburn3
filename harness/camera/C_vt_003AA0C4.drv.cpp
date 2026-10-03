// Harness driver for src/camera/C_vt_003AA0C4.cpp.
#include "race/playerflow.h"

static void (*volatile g_fp)();
volatile int g_sink;

void CFlowState::v0() {}
void CFlowState::v1() {}
void CFlowState::Enter(void *context) { g_sink = (int)context; g_fp(); }
void CFlowState::Leave(int arg) { g_sink = arg; }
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
