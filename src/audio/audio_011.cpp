// Front-end cues (provisional; config/tu_split.csv tu 405, 0x142200-0x1423C0, .CRT$XCU segment
// 386; header blocks H1 H2 H3 H5 H4).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "audio/sfxplayer.h"
#include "audio/soundparams.h"
#include "audio/soundmgr.h"

static const CgsID kIntroL = 0xA8BC4BF8DD0E6000ui64;       // "P_INTRO_L" (0x0039C348)
static const CgsID kIntroR = 0xA8BC4BF8DD143C00ui64;       // "P_INTRO_R" (0x0039C350)

// FUNCTION: 0x00142200
// The stereo intro sting: the left half panned left, then the same block re-used for the right.
void CSfxPlayer::PlayIntro()
{
    if (!m_busy) {
        CSoundParams params;
        params.m_sound = FindBankSound(&kIntroL, (void *)m_channelB, 0);
        if (params.m_sound) {
            params.m_volume = 0.5f;
            params.m_frequency = (float)params.m_sound->m_data->m_sampleRate;
            params.m_priority = 1;
            params.m_pan = -1.0f;
            g_soundMgr.m_player.Play(&params);
        }
        params.m_sound = FindBankSound(&kIntroR, (void *)m_channelB, 0);
        if (params.m_sound) {
            params.m_pan = 1.0f;
            g_soundMgr.m_player.Play(&params);
        }
        m_busy = 20;
    }
}

// FUNCTION: 0x00142340
void CSfxPlayer::PlaySwoosh()
{
    if (m_swooshAlt)
        Play(m_channelB, 0xA8C5D19D149A0000ui64, 1.0f, 1.0f, true, 0.15f);    // "P_SWSH1"
    else
        Play(m_channelB, 0xA8C5D19D1AB48000ui64, 1.0f, 1.0f, true, 0.15f);    // "P_SWSH2"
    m_swooshAlt = !m_swooshAlt;
}

// FUNCTION: 0x00142390
void CSfxPlayer::PlayCash()
{
    Play(m_channelB, 0xA8B667C926300000ui64, 1.0f, 1.0f, false, 0.2f);         // "P_CASH"
}
