// Callee stand-ins of C_vt_003AC13C::OnMessage (0x66C40) with the game's conventions (esc480). Before, all of them
// were unresolved (/FORCE:UNRESOLVED opaque cdecl calls): FindState this=EBX, FindEvent key=ESI (read-only, so
// the caller keeps g_eventRequest+0x118 in EBP across it), SelectedId this=EAX, Func_1E5C0 record=EAX skip=EDI,
// SetName this=EAX name=ECX, Func_74940 this and three arguments on the stack (ret 0x10).
#include "frontend/flow.h"
#include "frontend/menuflow.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/C_vt_003AB4D0.h"
#include "game/eventrequest.h"
#include "game/gameobj.h"
#include "game/savegame.h"
#include "cg1/statemachine.h"
#include "common/conv.h"
#include "../../assets/assets_006.cgsid.cpp"   // the real CgsIDToString (buf=EDI) / CgsIDFromString (name=EAX)

static void (*volatile g_c004)();
static volatile int g_s004[8];

// 0x1B4260 (this=EBX, ret 8): the real search.
CState *CStateMachine::FindState(CgsID id)
{
    for (const CStateEntry *e = m_table; e->m_id != 0; e++) {
        if (e->m_id == id)
            return reinterpret_cast<CState *>(reinterpret_cast<char *>(this) + e->m_offset);
    }
    return 0;
}

// 0x146E0 (this and id on the stack, arg=EDI, ret 0xC): harness/ai/ai_001.statemachine.cpp's copy.
void CStateMachine::SetState(CgsID id, int arg)
{
    CONV_STACK_THIS();
    CONV_STACK(id);
    CState *next = FindState(id);
    if (m_current == next)
        return;
    OnLeave(next, arg);
    CState *prev = m_current;
    m_current = next;
    if (m_clock) {
        m_enterTime = m_clock->m_time;
        if (next)
            next->m_enterTime = m_clock->m_time;
    }
    OnEnter(prev, arg);
}

// 0x5EBE0 (key=ESI): the real body (src/game/eventrecords.cpp), a read-only leaf.
SEventList *g_eventList;
SEventEntry *FindEvent(const SEventKey *key)
{
    SEventEntry *e = g_eventList->m_entries;
    for (int i = 0; i < g_eventList->m_count; e++, i++) {
        if (e->m_track == key->m_track && e->m_event == key->m_event)
            return e;
    }
    return 0;
}

// 0xE27E0 (this=EAX): a read-only leaf returning a CgsID in EDX:EAX.
static CgsID g_ids004[4];
CgsID CB3SatNavComponent::SelectedId()
{
    return g_ids004[*(int *)((char *)this + 0x10) & 3];
}

// 0x1E3D0 stand-in (flag=EAX, record=EBX, region on the stack, ret 4 in the game). esc606: the old form
// (flag + region summed, record stored before one call) came out flag=AL, region=ECX, record on the stack,
// so Func_1E5C0 took record direct in EDI (game: EAX copied to EBX, R3f). Three values live across two
// calls, as loadscreen's and C_vt_003AC0D8's stand-ins, home record in EBX.
static __declspec(noinline) bool __stdcall Func_1E3D0_(bool flag, SProfileRecord *record, int region)
{
    CONV_STACK(region);
    g_s004[0] = flag;
    int x = g_s004[5], y = g_s004[6];
    g_c004();
    ((int *)record)[0] = region + x + y;
    g_c004();
    g_s004[5] = x + 1; g_s004[6] = y + 2; g_s004[7] = x * y;
    return ((int *)record)[1] != 0;
}
// 0x1E5C0 (record=EAX, skip=EDI): the real body (src/profile/profile_001.cpp).
bool Func_1E5C0(SProfileRecord *record, int skip)
{
    for (int i = 0; i < 3; i++) {
        if (i != skip) {
            bool flag = !*((char *)record + 0x49A);
            if (Func_1E3D0_(flag, record, i))
                return true;
        }
    }
    return false;
}

// 0x15530 (this=EAX, name=ECX).
void CViewSlot::SetName(const UTF16 *name)
{
    g_s004[3] = (int)this;
    g_s004[4] = (int)name;
    g_c004();
}

// 0x74940 (this and three arguments on the stack, ret 0x10).
bool C_vt_003AC0D8::Func_74940(int a, int mode, int b)
{
    CONV_STACK_THIS();
    CONV_STACK(a);
    CONV_STACK(mode);
    CONV_STACK(b);
    g_s004[5] = a + mode * 3 + b;
    g_c004();
    return true;
}
