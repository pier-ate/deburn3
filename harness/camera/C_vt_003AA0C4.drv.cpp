// Harness driver for src/camera/C_vt_003AA0C4.cpp.
extern const float g_k39A25C = 1.5707964f;  // 0x0039A25C (rdataconst.h)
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

// 0x13C10 as a plain function (src/app/app_001.cpp holds the header-inline twin)
// esc174: the three originals are out-of-line COMDAT copies of header inlines (Length 0x13C10, operator-
// 0x11570, Lerp 0x340E0), so the stand-ins are COMDATs too (`inline __declspec(noinline)`, emitted by
// EmitPlain), with the originals' bodies: full clobbers for the caller (R8) and the originals' conventions.
inline __declspec(noinline) float Vec4LengthPlain(const CVec4 &v) { return v.Length(); }
inline __declspec(noinline) CVec4 __stdcall Vec4NegPlain(const CVec4 &v)
{
    int sign = 0x80000000;
    CVec4 r;
    __asm {
        mov     esi, v
        movss   xmm0, sign
        shufps  xmm0, xmm0, 0
        xorps   xmm0, [esi]
        movaps  r, xmm0
    }
    return r;
}
inline __declspec(noinline) CVec4 Vec4LerpPlain(const CVec4 &a, const CVec4 &b, float t)
{
    CVec4 r;
    __asm {
        mov     esi, a
        mov     edi, b
        movaps  xmm0, [edi]
        subps   xmm0, [esi]
        movss   xmm1, t
        shufps  xmm1, xmm1, 0
        mulps   xmm0, xmm1
        addps   xmm0, [esi]
        movaps  r, xmm0
    }
    return r;
}
CVec4 g_plainVec[3];
float g_plainLen;
static __declspec(noinline) void EmitPlain()
{
    g_plainLen = Vec4LengthPlain(g_plainVec[0]);
    g_plainVec[1] = Vec4NegPlain(g_plainVec[0]);
    g_plainVec[2] = Vec4LerpPlain(g_plainVec[0], g_plainVec[1], g_plainLen);
}
void (*volatile g_emitPlain)() = &EmitPlain;
