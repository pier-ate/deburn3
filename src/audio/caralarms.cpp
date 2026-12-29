// Car alarms that go off in crash events (CTrackAudio).
#include "audio/trackaudio.h"
#include "audio/soundmgr.h"
#include "game/b3game.h"
#include "core/conv.h"

extern const CgsID kCarAlarm;           // 0x0039CBE8 "CARALARMLP" (trackaudio.cpp)

// FUNCTION: 0x00151ec0
// Called in every step for every wreck that lies still, but the player's (CrashStep in playercarphysics.cpp). In a crash event every
// eighth such call sets off an alarm on its car, on four cars at most: half the time the alarm sound, else the horn. It goes on at
// the place where the car came to rest.
void CTrackAudio::AddCarAlarm(CCarEntity *car)
{
    CONV_STACK_THIS();
    if (!g_game.IsCrashMode() || m_numAlarms >= kMaxCarAlarms)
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
        params.m_sound = m_hornSound;
    params.m_group = 3;
    m_alarmVoices[m_numAlarms] = g_soundMgr.m_player.Play(&params);
    m_alarmPos[m_numAlarms] = params.m_pos;
    m_alarmCars[m_numAlarms] = car;
    m_numAlarms++;
}

// FUNCTION: 0x001520d0
// Keeps the alarm voices at the places where the alarms began. The game's frame is 16-byte aligned although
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
