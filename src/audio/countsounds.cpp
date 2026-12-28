// The four sounds of the rows of the takedown summary (sound names "TAKE1" to "TAKE4").
#include "core/consts/barrier.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "audio/sfxplayer.h"

// FUNCTION: 0x001424b0
// The sound of row 1 to 4 of the takedown summary after an event (postevent.cpp), each louder than the one before. No
// countdown.
void CSfxPlayer::PlayTakedownRow(int step)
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
