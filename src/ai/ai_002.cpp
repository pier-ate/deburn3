// AI behaviour start (config/tu_split.csv tu 456, 0x169490-0x169540). Names are placeholders.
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
    // matching (permuter_near1103b, XMM tie between duration and now; each piece below was needed, a plain
    // `now = g_worldTime; m_endTime = duration + now` scores 4): `now` is a two-definition variable (first the
    // delay, then the clock), the clock goes through a two-float array, and the sum adds a `t += 0` copy
    float t;
    m_owner = owner;
    Reset();
    float now = g_aiTuning.m_aggressionStartDelay;
    float duration = g_aiTuning.m_aggressionStartDelay;
    m_state = 5;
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

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
CRandom g_aiRandom;                                      // 0x0047A138
// (q38x) The basis of a Hermite curve, as g_hermiteK (0x00414B00); nothing reads this one.
#include "core/vec4init.h"
CVec4F g_aiHermiteK[4] = {                               // 0x004155C0
    CVec4F(2.0f, -2.0f, 1.0f, 1.0f), CVec4F(-3.0f, 3.0f, -2.0f, -1.0f), CVec4F(0.0f, 0.0f, 1.0f, 0.0f), CVec4F(1.0f, 0.0f, 0.0f, 0.0f),
};
// ==== end of data ====
