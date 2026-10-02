// Front-end effects test (provisional; config/tu_split.csv tu 401, 0x141D20-0x141F90, .CRT$XCU
// segment 382; header blocks H1 H2 H3 H4 H5).
#include "core/hconst/h1.h"
#include "core/hconst/h2.h"
#include "core/hconst/h3.h"
#include "core/hconst/h4.h"
#include "core/hconst/h5.h"
#include "audio/sfxplayer.h"
#include "audio/soundparams.h"
#include "audio/soundmgr.h"
#include "vehicle/carentity.h"

static const CgsID kBoostLoop = 0x5585572C77658800ui64;    // "BOOSTLOOP" (0x0039C338)
static const CgsID kFire      = 0x6BF0BC91E1000000ui64;    // "FIRE" (0x0039C340)

// FUNCTION: 0x00141d20
// Starts the boost loop and the fire sound at the player car for the sound options.
void CSfxPlayer::StartEffectsTest()
{
    if (!m_testVoiceA) {
        CSoundParams params;
        params.m_sound = g_soundMgr.m_banks.FindSound(&kBoostLoop, 0);
        if (params.m_sound) {
            params.m_volume = 1.0f;
            params.m_frequency = (float)params.m_sound->m_data->m_sampleRate;
            params.m_priority = 1;
            params.m_looped = true;
            const CVec4 &pos = g_playerCar->m_matrix->row[3];
            params.m_x = pos.x;
            params.m_y = pos.y;
            params.m_z = pos.z;
            m_testVoiceA = g_soundMgr.m_player.Play(&params);
            if (m_testVoiceA)
                m_testVoiceA->flags37 |= 0x10;
        }
        m_testLevel = 0.0f;
    }
    if (!m_testVoiceB) {
        CSoundParams params;
        params.m_sound = g_soundMgr.m_banks.FindSound(&kFire, 0);
        if (params.m_sound) {
            params.m_volume = 1.0f;
            params.m_frequency = (float)params.m_sound->m_data->m_sampleRate;
            params.m_priority = 1;
            params.m_looped = true;
            const CVec4 &pos = g_playerCar->m_matrix->row[3];
            params.m_x = pos.x;
            params.m_y = pos.y;
            params.m_z = pos.z;
            m_testVoiceB = g_soundMgr.m_player.Play(&params);
            if (m_testVoiceB)
                m_testVoiceB->flags37 |= 0x10;
        }
        m_testTimer = 3600;
    }
}
