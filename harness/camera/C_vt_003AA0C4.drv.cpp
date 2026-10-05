// Harness driver for src/camera/C_vt_003AA0C4.cpp.
#include "race/playerflow.h"
#include "common/pin.h"
#include "core/vec4.h"
#include "camera/C_vt_003A93D0.h"

static void (*volatile g_fp)();
volatile int g_sink;
float g_camFollowGain = 1.0f;
float g_camFollowDamp = 15.0f;
void *volatile g_escape;
__declspec(noinline) void TrackCaller(CFlowTimer *t, float dt)   // 0x15d63e (the caller holds an aligned local)
{
    CVec4 p;
    g_escape = &p;
    t->TrackPose(&p, dt);
}
CVec4 g_poseA, g_poseB, g_poseOut;
__declspec(noinline) void SlerpCaller(float t) { g_poseOut = QuatSlerp(&g_poseA, &g_poseB, t); }   // 0x15d677

// 0x167C90: this=ESI, index=EDI (callee-saved, arriving directly), caller-pop.
volatile int g_sinkB, g_sinkC;
void CPlayerFlow::LeaveSubState(int index)
{
    g_sinkB = *(volatile int *)this;
    g_sinkC = index;
    g_fp();
    g_sink = *(volatile int *)this;
    g_sinkB = index;
    g_fp();
    g_sinkC = *(volatile int *)this + index;
}

void CFlowState::v0() {}
void CFlowState::v1() {}
void CFlowState::Enter(void *context) { g_sink = (int)context; g_fp(); }
void CFlowState::Leave(int arg) { g_sink = arg; }
// 0x15D170 is slot 2 of vtable 0x3AA0C4: only reached through the vtable, so it keeps this=ECX.
typedef bool (CFlowTimer::*PFN_CFlowTimer_Apply)(const CCamOut *);
PIN_METHOD(CFlowTimer, Apply, PFN_CFlowTimer_Apply);
typedef void (CFlowTimer::*PFN_CFlowTimer_Update)(CCamOut *, float);   // 0x15D340 is slot 4 of the same vtable
PIN_METHOD(CFlowTimer, Update, PFN_CFlowTimer_Update);
extern "C" __declspec(dllexport) void HarnessEntry(CFlowTimer *t, int active, float len)
{
    t->Update((CCamOut *)&g_poseOut, len);      // slot 4 (vtable 0x3AA0C4)
    // 0x16720c: Start(active ? 0 : 2, 0xB, len, 0xC, flag) on the flow's timer.
    t->Start(active ? 0 : 2, 0xB, len, 0xC, active != 3);
    // 0x167c44: CanContinue.
    if (t->Elapsed() < 0.2f)
        g_sink = 1;
    // 0x165a11: Progress.
    if (t->Progress() > 0.5f)
        g_sink = 2;
    TrackCaller(t, len);
    SlerpCaller(len);
}
