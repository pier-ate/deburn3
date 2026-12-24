// Replay car alarms (provisional; config/tu_split.csv tu 411, 0x151EC0-0x1521C0, .CRT$XCU segment
// 392; header blocks H1 H2 H3 H4 H5).
#include "core/hconst/h1.h"
#include "core/hconst/h2.h"
#include "core/hconst/h3.h"
#include "core/hconst/h4.h"
#include "core/hconst/h5.h"
#include "audio/trackaudio.h"
#include "audio/soundmgr.h"
#include "game/raceobj.h"
#include "core/conv.h"

static const CgsID kCarAlarm = 0x5950493B04D7AF00ui64;     // "CARALARMLP" (0x0039CBE8)

// FUNCTION: 0x00151ec0
// In replays, every eighth hit sets off an alarm on the car (up to four cars).
void CTrackAudio::AddCarAlarm(CCarEntity *car)
{
    CONV_STACK_THIS();                  // the game passes `this` on the stack
    if (!g_game.IsShowingReplay() || m_numAlarms >= kMaxCarAlarms)
        return;
    for (int i = 0; i < kMaxCarAlarms; i++)
        if (car == m_alarmCars[i])
            return;
    CSoundParams params;
    params.m_volume = 0.55f;
    params.m_looped = true;
    CVec4 pos = car->GetPosition();
    params.m_x = pos.x;
    params.m_y = pos.y;
    params.m_z = pos.z;
    if (++m_alarmTick % 8 != 0)
        return;
    m_randA = (m_randA << 16) + (m_randA >> 16);
    m_randA += m_randB;
    m_randB += m_randA;
    if (!(m_randA & 1))
        params.m_sound = FindBankSound(m_bank, &kCarAlarm, 1);
    else
        params.m_sound = m_alarmSoundB;
    params.m_priority = 3;
    m_alarmVoices[m_numAlarms] = g_soundMgr.m_player.Play(&params);
    m_alarmPos[m_numAlarms] = params.m_pos;
    m_alarmCars[m_numAlarms] = car;
    m_numAlarms++;
}

// FUNCTION: 0x001520d0
// Keeps the alarm voices at the cars' positions. The game's frame is 16-byte aligned although
// nothing aligned survives: an unused CVec4 reproduces that (the original probably built one).
void CTrackAudio::UpdateCarAlarms()
{
    for (unsigned char i = 0; i < m_numAlarms; i++) {
        CSoundParams params;
        CVec4 unused;
        params.m_pos = m_alarmPos[i];
        params.m_looped = true;
        params.m_volume = 0.55f;
        m_alarmVoices[i]->SetParams(&params);
    }
}
