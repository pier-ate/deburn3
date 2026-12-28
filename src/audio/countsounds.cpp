// The four tones of a count in steps (sound names "TAKE1" to "TAKE4").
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
        Play(m_frontEndBank, SOUND_TAKE1, 0.4f, 1.0f, false, 0.0f);
        return;
    }
    if (step == 2) {
        Play(m_frontEndBank, SOUND_TAKE2, 0.5f, 1.0f, false, 0.0f);
        return;
    }
    if (step == 3) {
        Play(m_frontEndBank, SOUND_TAKE3, 0.6f, 1.0f, false, 0.0f);
        return;
    }
    if (step == 4)
        Play(m_frontEndBank, SOUND_TAKE4, 0.75f, 1.0f, false, 0.0f);
}
