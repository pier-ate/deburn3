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

// FUNCTION: 0x00169490
// Caller 0x175A25. Starts the timer: it runs out g_aiTuning.m_aggressionStartDelay seconds from now (never if -1).
bool CAIBehaviour::Start(CAIOwner *owner)
{
    float tmp0;
    {
        m_owner = owner;
    }
    Reset();
    float tmp1 = g_aiTuning.m_aggressionStartDelay;
    float duration = g_aiTuning.m_aggressionStartDelay;
    m_state = 5;
    {
        float pad0[2];
        pad0[0] = tmp1 = g_worldTime;
        m_startTime = pad0[0];
        if (duration != -1.0f) {
            tmp0 = tmp1;
            tmp0 += 0;
            m_endTime = duration + tmp0;
        } else
            m_endTime = -1.0f;
    }
    return true;
}
