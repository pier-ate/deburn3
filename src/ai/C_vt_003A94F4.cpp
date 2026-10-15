// A per-player flow state (vtable 0x3A94F4, config/tu_split.csv tu 455, 0x168FC0-0x169490).
// Only 0x169390 is decompiled here. Names are placeholders.
#include "ai/C_vt_003A94F4.h"
#include "core/rdataconst.h"            // g_k3925A4
#include "game/racers.h"
#include "core/random.h"
#include <xtl.h>

// Raw views of CPlayerFlow padding (TODO(merge): include/race/playerflow.h).
static inline unsigned char &FlowByte(CPlayerFlow *f, int off) { return *(unsigned char *)((char *)f + off); }
static inline int &FlowInt(CPlayerFlow *f, int off)             { return *(int *)((char *)f + off); }
static inline float &FlowFloat(CPlayerFlow *f, int off)         { return *(float *)((char *)f + off); }

// TODO(merge): CRaceObj +0x2E210 (include/game/raceobj.h).
extern float g_raceFrameTime;           // 0x004D53B0

// FUNCTION: 0x00169390
// Caller 0x168FF9 (state 0 of OnMessage). Picks a random camera variant for the flow and starts
// the partner flow's sub-state 10 (the one at flow+0xA80).
void EnterCrash(CPlayerFlow *flow, C_vt_003A94F4 *self)
{
    __declspec(align(8)) LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    CRandom rnd;
    rnd.a = ~now.LowPart;
    rnd.b = now.LowPart;
    self->m_racer = g_raceState.racers[flow->m_racer];
    unsigned char pick = (unsigned char)(rnd.Int() % 12);
    FlowByte(flow, 0x408) = pick;
    FlowByte(flow, 0x448) = pick;
    FlowByte(flow, 0x488) = pick;
    flow->Func_167CE0(0x11);
    CPlayerFlow *other = *(CPlayerFlow **)((char *)flow + 0xA80);
    FlowInt(flow, 0xA90) = 0x11;
    FlowInt(flow, 0xA94) = 0x12;
    FlowInt(flow, 0xAA0) = 3;
    FlowInt(flow, 0xAA4) = 1;
    FlowFloat(flow, 0xA88) = g_k3925A4;
    FlowInt(flow, 0xA84) = *(int *)((char *)other + 0xC2C);
    other->m_flags &= ~(unsigned __int64)0x20000;
    other = *(CPlayerFlow **)((char *)flow + 0xA80);
    if (other->m_c44)
        other->m_states[10]->Enter(other->m_context);
    other->m_flags |= PLAYERFLOW_FLAG_400;
}

// FUNCTION: 0x00168FC0 (NONMATCHING Update tail only: m_flags hi-dword load hoisted above the lo store, pop ebx placement; tried: m_1c store before/between/after the flags or, `x = x | k`, 64-bit literal, re-read flow+0xA80; suspect: aliasing/scheduling of the shared tail; best score 12)
void C_vt_003A94F4::OnMessage(int msg, int context, int a, int b)
{
    CPlayerFlow *flow = (CPlayerFlow *)context;
    switch (msg)
    {
    case STATEMSG_INIT:
        FlowByte(flow, 0x408) = 12;
        m_1c = -1.0f;
        return;
    case STATEMSG_ENTER:
        EnterCrash(flow, this);
        return;
    case STATEMSG_NOTIFY:
        switch (a)
        {
        case 0x11:
        {
            int mode = FlowInt(flow, 0xC3C);
            if (mode != 2)
            {
                FlowInt(flow, 0xA94) = mode;
                FlowInt(flow, 0xAA0) = 1;
                FlowInt(flow, 0xAA4) = 1;
                CPlayerFlow *other = *(CPlayerFlow **)((char *)flow + 0xA80);
                FlowInt(flow, 0xA90) = 2;
                FlowFloat(flow, 0xA88) = 0.5f;
                FlowInt(flow, 0xA84) = *(int *)((char *)other + 0xC2C);
                other->m_flags &= ~(unsigned __int64)4;
                other = *(CPlayerFlow **)((char *)flow + 0xA80);
                if (other->m_c44)
                    other->m_states[10]->Enter(other->m_context);
                other->m_flags |= PLAYERFLOW_FLAG_400;
            }
            flow->SetState(0xBA38E6DCA6D42A7Fui64, 0);
            return;
        }
        case 0xF:
            flow->SetState(0xBA38E6DCF8C737FFui64, 0);
            return;
        case 0x14:
            flow->SetState(0xBA38E82B9CC11F7Fui64, 0);
            return;
        case 0x16:
            flow->SetState(0xBA38E63A96099FBFui64, b);
            return;
        case 0xE:
            flow->SetState(0xBA38E6DC828A38A1ui64, b);
            return;
        case 0x10:
            EnterCrash(flow, this);
            return;
        }
        return;
    case STATEMSG_UPDATE:
        if ((flow->m_flags & 0x400) == 0 && FlowInt(flow, 0xA94) == 0x12 && m_1c == -1.0f)
        {
            m_1c = 0.1f;
            return;
        }
        if (!flow->TestFlag(10) && FlowInt(flow, 0xA94) == 0x13 && m_1c == -1.0f)
        {
            m_1c = 0.1f;
            return;
        }
        if (!flow->TestFlag(10) && FlowInt(flow, 0xA94) == 0x12 && m_1c <= 0.0f)
        {
            flow->Func_167CE0(0x12);
            CPlayerFlow *other = *(CPlayerFlow **)((char *)flow + 0xA80);
            FlowInt(flow, 0xA90) = 0x12;
            FlowInt(flow, 0xA94) = 0x13;
            FlowInt(flow, 0xAA0) = 3;
            FlowInt(flow, 0xAA4) = 1;
            FlowFloat(flow, 0xA88) = g_k3925A4;
            FlowInt(flow, 0xA84) = *(int *)((char *)other + 0xC2C);
            other->m_flags &= ~(unsigned __int64)0x40000;
        }
        else if (!flow->TestFlag(10) && FlowInt(flow, 0xA94) == 0x13 && m_1c <= 0.0f)
        {
            CPlayerFlow *other = *(CPlayerFlow **)((char *)flow + 0xA80);
            FlowInt(flow, 0xA90) = 0x13;
            FlowInt(flow, 0xA94) = 2;
            FlowInt(flow, 0xAA0) = 3;
            FlowInt(flow, 0xAA4) = 1;
            FlowFloat(flow, 0xA88) = 1.0f;
            FlowInt(flow, 0xA84) = *(int *)((char *)other + 0xC2C);
            other->m_flags &= ~(unsigned __int64)0x80000;
        }
        else
        {
            if (m_1c > 0.0f)
                m_1c -= g_raceFrameTime;
            return;
        }
        {
            CPlayerFlow *other = *(CPlayerFlow **)((char *)flow + 0xA80);
            if (other->m_c44)
                other->m_states[10]->Enter(other->m_context);
            other->m_flags |= PLAYERFLOW_FLAG_400;
            m_1c = -1.0f;
        }
        return;
    }
}
