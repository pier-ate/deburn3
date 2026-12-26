// Countdown sound (provisional; config/tu_split.csv tu 407, 0x1424B0-0x142550, .CRT$XCU segment
// 388; header blocks H1 H2 H3).
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "audio/sfxplayer.h"

// FUNCTION: 0x001424b0
// One tone per countdown step, rising in volume.
void CSfxPlayer::PlayCountdown(int step)
{
    if (step == 1) {
        Play(m_channelB, 0xBC3DD2765F800000ui64, 0.4f, 1.0f, false, 0.0f);
        return;
    }
    if (step == 2) {
        Play(m_channelB, 0xBC3DD29C85200000ui64, 0.5f, 1.0f, false, 0.0f);
        return;
    }
    if (step == 3) {
        Play(m_channelB, 0xBC3DD2C2AAC00000ui64, 0.6f, 1.0f, false, 0.0f);
        return;
    }
    if (step == 4)
        Play(m_channelB, 0xBC3DD2E8D0600000ui64, 0.75f, 1.0f, false, 0.0f);
}
