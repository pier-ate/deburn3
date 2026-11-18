// esc350: callees of 0x168380 that were unresolved in this TU's link (tools/unresaudit.py MISSING; esc335 listed
// them). An unresolved callee is an opaque cdecl call to the image base, so each register param below had gone
// on the stack. Conventions from the game's call sites in 0x168380 (tools/unresaudit.py game_conv column).
// esc362 (reverted, 0x168380 1045 -> 1065): SetState as the real body (ChangeState + a FindState copy) is SAME
// (arg=EDI) but costs +20; StartTakeLoop as the real body (C_vt_003AD188.cpp) and Setup in the game's shape
// (member stores, slot table, mode tests) stay this=ESI / this=ESI mode=ECX: the caller decides those (its own
// EBX/EDI use differs from the game's), neutral. Re-test once 0x168380's register use is closer.
#include "race/playerflow.h"
#include "cg1/statemachine.h"
#include "camera/cameratuning.h"
#include "camera/flowblend.h"
#include "physics/corona.h"
#include "audio/audiogame.h"
#include "audio/ambientaudio.h"
#include "common/conv.h"

static void (*volatile g_u98Clob)();
static volatile int g_u98Sink[16];

// 0x36220 (this=ESI, bit=ECX): the matched body of src/render/render_007.cpp (as harness/ai/ai_018.drv.cpp).
bool CPlayerFlow::TestFlag(int bit) const
{
    return (m_flags & ((unsigned __int64)1 << bit)) != 0;
}
// 0x167C90: this=ESI, index=EDI (callee-saved, arriving directly), caller-pop (as camera/C_vt_003AA0C4.drv.cpp).
void CPlayerFlow::LeaveSubState(int index)
{
    g_u98Sink[1] = *(volatile int *)this;
    g_u98Sink[2] = index;
    g_u98Clob();
    g_u98Sink[0] = *(volatile int *)this;
    g_u98Sink[1] = index;
    g_u98Clob();
    g_u98Sink[2] = *(volatile int *)this + index;
}
// 0x146E0: this and id on the stack, arg=EDI (callee-saved), ret 0xC.
void CStateMachine::SetState(CgsID id, int arg)
{
    CONV_STACK_THIS();
    CONV_STACK(id);
    // esc526: arg is only read (the game pushes EDI as OnLeave/OnEnter's argument); a later local with more
    // uses takes ESI so arg lands in EDI (recipe 5).
    int next = g_u98Sink[14];
    g_u98Clob();
    g_u98Sink[3] = next;
    g_u98Sink[4] = (int)id + arg;
    g_u98Clob();
    g_u98Sink[5] = next + arg;
    g_u98Sink[14] = next;
}
// 0x15EF20: this=EBX, slot=EAX, mode=EDX, caller-pop. esc526: no shift by mode (it pinned ECX); this in EBX
// through recipe 5's loop between two uses.
void CChaseState::Setup(int slot, int mode)
{
    g_u98Sink[6] = slot;
    g_u98Sink[7] = mode;                    // (mode in ECX here, game EDX: a shift-count use sent it to the stack; w22b: a
                                            // shift by another value while mode is live sends it to the stack too, 436 -> 440)
    g_u98Clob();
    g_u98Sink[8] = (int)this;
    int *p = (int *)&g_u98Sink[0];
    for (int n = g_u98Sink[15]; n; n--, p++) {
        g_u98Clob();
        *p = n;
    }
    g_u98Sink[9] = (int)this;
}
// 0x15B690: this=EAX, mode=ECX, a=EDX (as race/race_003.drv.cpp).
void C_vt_003AA118::Start(int mode, int a)
{
    *(int *)this = mode;
    *((int *)this + 1) = a;
    g_u98Clob();
}
// 0x13F2C0: this=EDI.
void CAudioGame::StartTakeLoop()
{
    g_u98Clob();
    g_u98Sink[11] = (int)this;
    int v = g_u98Sink[10];
    g_u98Clob();
    g_u98Sink[10] = v;
    g_u98Sink[13] = v + 1;
    g_u98Clob();
    g_u98Sink[9] = v;
    g_u98Sink[12] = (int)this;
}
// 0x188720: t=EAX, a leaf (the real body, src/physics/corona.cpp).
void ArmTimer(SFxTimer *t)
{
    if (t->state == 0) {
        t->value = 0.0f;
        t->state = 2;
        t->limit = 0.8f;
    }
}
// 0x1419F0: no params.
void PlayMenuLoop() { g_u98Clob(); g_u98Sink[13] = 1; }
