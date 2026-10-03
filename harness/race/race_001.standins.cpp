// Stand-ins for race_001's callees outside the TU.
#include "race/flowrecord.h"
#include "race/playerflow.h"
#include "game/raceobj.h"
#include "common/pin.h"
#include "common/conv.h"
#include "common/align.h"

#include "core/vec4.h"
#include "core/vec2.h"
static void (*volatile g_fp)();
CVec4 *volatile g_vecEsc;
CVec2 *volatile g_vec2Esc;
volatile int g_sink2;
volatile float g_fsink, g_fsinkA;
int (*volatile g_replayModeSlot)(void *mode);

// 0x17310 CRaceObj::IsShowingReplay: this=EAX, ret AL.
bool CRaceObj::IsShowingReplay()
{
    ALIGN_NEED();
    CLink *cur = current;
    if (!cur)
        return false;
    CGameMode *m = cur->mode;
    if (!m)
        return false;
    if (g_replayModeSlot(m) == 6)
        return true;
    if (g_replayModeSlot(m) == 3)
        return true;
    if (g_replayModeSlot(m) == 4)
        return true;
    if (g_replayModeSlot(m) == 5)
        return true;
    return false;
}

// 0x162440: plain cdecl, two stack args.
void Func_162440(void *p, int v)
{
    g_sink2 = (int)p;
    g_sink2 = v;
    g_fp();
}
PIN_FUNC(Func_162440);

// 0x175570: ECX unused, id in EDX, idx and ctx on the stack, ret 8 (a plain __fastcall: pinned).
CKeyHandle * __fastcall KeyLookupP(unsigned short *idxHint, unsigned id, unsigned short *idx, CKeyCtx *ctx)
{
    *idx = (unsigned short)id;
    g_sink2 = (int)ctx;
    g_fp();
    return (CKeyHandle *)ctx;
}
PIN_FUNC(KeyLookupP);

// 0x164080: this=EDI, car on the stack, ret 4.
void CFlowRecord::Func_164080(CFlowCar *car)
{
    CONV_STACK(car);
    int k = g_sink2;
    g_fp();
    g_sink2 = k + m_slot;
    g_fp();
    g_sink2 = k + m_numEntries;
    g_fp();
    g_sink2 = k + car->m_slot;
}

// 0x164920: this=ECX, leaves ECX and EAX-only result.
CFlowNode *CFlowRecord::Func_164920()
{
    return (CFlowNode *)m_1034;
}
typedef CFlowNode *(CFlowRecord::*PFN_Func164920)();
PIN_METHOD(CFlowRecord, Func_164920, PFN_Func164920);

// 0x1659A0: this=ESI, dt on the stack, ret 4.
void CFlowPartState::Func_1659A0(float dt)
{
    CONV_STACK(dt);
    CVec2 v(1.0f, 2.0f);
    g_vec2Esc = &v;
    g_fp();
    g_fsinkA = dt + m_18;
    g_fp();
    g_fsinkA = m_1C;
}

// 0x165FA0: this=EDI, dt on the stack, ret 4.
void CFlowPartState::Func_165FA0(float dt)
{
    CONV_STACK(dt);
    ALIGN_NEED();
    int k = g_sink2;
    g_fp();
    g_sink2 = k + 1;
    g_fp();
    g_sink2 = k + 2;
    g_fsink = dt + m_18 + k;
    g_fp();
    g_fsink = m_1C + k;
    g_fp();
    g_sink2 = k + m_24;
}

// 0x165750: this=EDI (the snapshot), part and leaf on the stack, ret 8.
void CFlowSnapshot::Build(CFlowPartState *part, CFlowLeaf *leaf)
{
    CONV_STACK(part);
    CONV_STACK(leaf);
    int k = g_sink2;
    g_fp();
    g_sink2 = k + data[0] + part->m_24;
    g_fp();
    g_sink2 = k + data[1] + (int)leaf;
    g_fp();
    g_sink2 = k + data[2];
}

// 0x15B170: dst=EAX, snapshot=ECX; keeps EAX.
void CFlowSnapshot::Apply(void *dst)
{
    *(int *)dst = 0;
    g_sink2 = 1 << (int)this;
}

// 0x167CE0: this in ESI, what on the stack, ret 4.
void CPlayerFlow::Func_167CE0(int what)
{
    CONV_STACK(what);
    g_fp();
    g_sink2 = m_b70;
    g_sink2 = m_b80 + what;
}
