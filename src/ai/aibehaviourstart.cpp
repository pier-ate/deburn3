// CAIBehaviour: the start of an AI driver's attack behaviour, when the race is prepared (CAIPlanner::Prepare). The rest is in
// aibehaviour.cpp.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "ai/aibehaviour.h"
#include "ai/aituning.h"

#include "world/entitymgr.h"           // g_worldTime


inline void CAIBehaviour::Reset()
{
    m_state = ATTACKSTATE_IDLE;
    m_aimPoint.v = _mm_setzero_ps();
    m_startTime = -1.0f;
    m_aimAtTarget = false;
    m_attacking = false;
    m_matchSpeed = false;
    m_hit = false;
    m_endTime = -1.0f;
    m_mayHitThings = true;
    m_28 = -1.0f;
    m_side = 0.0f;
    // Reseeds the AI random generator (b first, as in ai/aiarbitrator).
    g_aiRandom.b = 0x02B9D6F8;
    g_aiRandom.a = 0xFD462907;
    m_hornPattern = 0;
    m_target = 0;
    m_hornSignal = false;
    m_linedUp = false;
    m_canBlock = false;
    m_canMatchSpeed = false;
    m_hornTime = 0.0f;
    m_hornStep = 0.0f;
    m_sideGap = 0.0f;
    m_aheadGap = 0.0f;
}

// FUNCTION: 0x00169490
// Starts by cooling down for g_aiTuning.m_aggressionStartDelay seconds (for ever if -1): no attack before that.
bool CAIBehaviour::Start(CRacer *owner)
{
    // ONLY-MATCHING: the double use of `now`, the array and `t += 0` do nothing; all are needed.
    // It means m_startTime = g_worldTime; m_endTime = duration + m_startTime.
    float t;
    m_owner = owner;
    Reset();
    float now = g_aiTuning.m_aggressionStartDelay;
    float duration = g_aiTuning.m_aggressionStartDelay;
    m_state = ATTACKSTATE_COOL_DOWN;
    {
        float nowSlot[2];
        nowSlot[0] = now = g_worldTime;
        m_startTime = nowSlot[0];
        if (duration != -1.0f) {
            t = now;
            t += 0;
            m_endTime = duration + t;
        } else
            m_endTime = -1.0f;
    }
    return true;
}

// ==== data this file owns ====
CRandom g_aiRandom;                                      // 0x0047A138
// The basis of a Hermite curve, as g_hermiteK (0x00414B00); nothing reads this one.
#include "core/vec4init.h"
CVec4F g_aiHermiteK[4] = {                               // 0x004155C0
    CVec4F(2.0f, -2.0f, 1.0f, 1.0f), CVec4F(-3.0f, 3.0f, -2.0f, -1.0f), CVec4F(0.0f, 0.0f, 1.0f, 0.0f), CVec4F(1.0f, 0.0f, 0.0f, 0.0f),
};
// ==== end of data ====
