// Sound cues (provisional; config/tu_split.csv tu 406, 0x1423C0-0x1424B0, .CRT$XCU segment 387;
// header blocks H1 H2 H3 H5 H4).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "audio/sfxplayer.h"

// FUNCTION: 0x001423c0
void CSfxPlayer::Func_1423C0()
{
    Play(m_channelB, 0xA8C02E2F34AC8000ui64, 1.0f, 1.0f, false, 0.2f);
}

// FUNCTION: 0x001423f0
void CSfxPlayer::Func_1423F0()
{
    Play(m_channelB, 0xBEBB1CDB8DB40000ui64, 0.45f, 1.0f, false, 0.0f);
}

// FUNCTION: 0x00142420
void CSfxPlayer::Func_142420()
{
    Play(m_channelB, 0x6048D35D03000000ui64, 0.7f, 1.0f, false, 0.0f);
}

// FUNCTION: 0x00142450
void CSfxPlayer::Func_142450()
{
    if (!m_busy) {
        Play(m_channelB, 0xA4F3B88CE6900000ui64, 1.0f, 1.0f, false, 0.0f);
        m_busy = 8;
        m_68 = 0x10;
    }
}

// FUNCTION: 0x00142480
void CSfxPlayer::Func_142480()
{
    Play(m_channelB, 0xBD608E178EA1C000ui64, 1.0f, 1.0f, false, 0.0f);
}
