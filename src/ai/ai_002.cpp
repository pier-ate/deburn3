// AI behaviour start (config/tu_split.csv tu 456, 0x169490-0x169540). Names are placeholders.
#include "ai/aibehaviour.h"
#include "ai/aituning.h"

extern float g_worldTime;               // 0x0060EA20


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
    // 0x02B9D6F8FD462907, stored high half first (as in ai_005); a plain 64-bit assignment
    // stores the low half first.
    ((unsigned *)&g_aiEventId)[1] = 0x02B9D6F8;
    ((unsigned *)&g_aiEventId)[0] = 0xFD462907;
    m_54 = 0;
    m_48 = 0;
    m_58 = false;
    m_40 = false;
    m_41 = false;
    m_42 = false;
    m_4c = 0.0f;
    m_50 = 0.0f;
    m_38 = 0.0f;
    m_3c = 0.0f;
}

// FUNCTION: 0x00169490  (NONMATCHING: XMM0/XMM2 swapped between duration and now; everything else matches)
// Caller 0x175A25. Starts the timer: it runs out g_aiTuning.m_e8 seconds from now (never if -1).
bool CAIBehaviour::Start(void *owner)
{
    m_owner = owner;
    Reset();
    // Read before the stores below: g_aiTuning may alias them, so the load stays here and the
    // m_state = 0 store in Reset isn't dead.
    float duration = g_aiTuning.m_e8;
    m_state = 5;
    float now = g_worldTime;
    m_startTime = now;
    if (duration != -1.0f)
        m_endTime = duration + now;
    else
        m_endTime = -1.0f;
    return true;
}
