// AI behaviour start (config/tu_split.csv tu 456, 0x169490-0x169540). Names are placeholders.
#include "ai/aibehaviour.h"
#include "ai/aituning.h"

#include "debug/entitymgr.h"           // g_worldTime


inline void CAIBehaviour::Reset()
{
    m_state = 0;
    m_10.v = _mm_setzero_ps();
    m_startTime = -1.0f;
    m_20 = false;
    m_21 = false;
    m_22 = false;
    m_24 = false;
    m_endTime = -1.0f;
    m_23 = true;
    m_28 = -1.0f;
    m_34 = 0.0f;
    // Reseeds the AI random generator (b first, as in ai_005).
    g_aiRandom.b = 0x02B9D6F8;
    g_aiRandom.a = 0xFD462907;
    m_flashPattern = 0;
    m_target = 0;
    m_flashing = false;
    m_40 = false;
    m_41 = false;
    m_42 = false;
    m_flashTime = 0.0f;
    m_flashStep = 0.0f;
    m_38 = 0.0f;
    m_3c = 0.0f;
}

// FUNCTION: 0x00169490  (NONMATCHING: XMM0/XMM2 swapped between duration and now; everything else matches; hk1_17: `!= -1.0f` vs `!(== -1.0f)` vs `-1.0f != duration` (4 each), const none (4), `now` before duration (8), bool timed flag (52), state store before duration load (23); sv65: ternary into duration (30), `{duration += now; m_endTime = duration;}` (4), end=-1 then if (20), named e with g_worldTime reload (6), m_startTime + duration readback forms (6), `m_endTime = duration; m_endTime += now` (4), inline SetTimer(b,state,dur) with e=-1 (19) / if-else (4), inline EndTime(now,dur) returning float (8-30), un-escaping g_aiTuning in the driver (39); esc11: with now read back through m_startTime (`m_startTime = g_worldTime; m_endTime = duration + m_startTime`) the registers match (duration XMM0, now XMM2) but the add goes `movaps xmm1,xmm2; addss xmm1,xmm0` instead of `addss xmm0,xmm2`; also tried now/duration in inner scopes, now read first, ternary, ==-1 first, += forms, end local; sv42: now+duration order (4), ai_003 `e` local form (30), ==-1 first (17), __forceinline SetTimer(state,dur) helper (4), duration+=now (18), reload g_worldTime in the add (11: regs right, sum lands in XMM1 = the -1 constant's reg); suspect: the sum is coalesced with the else arm's -1 store value; esc318 class: XMM register tie only (4 regalloc rows, no instruction/order/slot difference; g_worldTime 0x60EA20 = a g_raceClock field, already escaped); best score 4)
// Caller 0x175A25. Starts the timer: it runs out g_aiTuning.m_aggressionStartDelay seconds from now (never if -1).
bool CAIBehaviour::Start(CAIOwner *owner)
{
    m_owner = owner;
    Reset();
    float duration = g_aiTuning.m_aggressionStartDelay;
    m_state = 5;
    float now = g_worldTime;
    m_startTime = now;
    if (duration != -1.0f)
        m_endTime = duration + now;
    else
        m_endTime = -1.0f;
    return true;
}
