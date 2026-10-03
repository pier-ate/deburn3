// A per-player flow state (vtable 0x3A94F4, config/tu_split.csv tu 455, 0x168FC0-0x169490).
// Only 0x169390 is decompiled here. Names are placeholders.
#include "ai/C_vt_003A94F4.h"
#include "game/racers.h"
#include "core/random.h"
#include <xtl.h>

// Raw views of CPlayerFlow padding (TODO(merge): include/race/playerflow.h).
static inline unsigned char &FlowByte(CPlayerFlow *f, int off) { return *(unsigned char *)((char *)f + off); }
static inline int &FlowInt(CPlayerFlow *f, int off)             { return *(int *)((char *)f + off); }
static inline float &FlowFloat(CPlayerFlow *f, int off)         { return *(float *)((char *)f + off); }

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
    FlowFloat(flow, 0xA88) = 1.4f;
    FlowInt(flow, 0xA84) = *(int *)((char *)other + 0xC2C);
    other->m_flags &= ~(unsigned __int64)0x20000;
    other = *(CPlayerFlow **)((char *)flow + 0xA80);
    if (other->m_c44)
        other->m_states[10]->Enter(other->m_context);
    other->m_flags |= PLAYERFLOW_FLAG_400;
}
