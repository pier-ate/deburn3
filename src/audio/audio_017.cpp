// Ambience reset (provisional; config/tu_split.csv tu 412, 0x1521C0-0x152290, .CRT$XCU segment
// 393; header blocks H1 H2).
#include "core/hconst/h1.h"
#include "core/hconst/h2.h"
#include "audio/ambientaudio.h"

// FUNCTION: 0x001521c0
bool CAmbientAudio::Reset()
{
    ReleaseVoice(voiceA);
    ReleaseVoice(voiceB);
    idA = -1;
    idB = -1;
    levelA = 0.0f;
    levelB = 0.0f;
    if (!soundA)
        soundA = FindBankSound(&kAmbientSoundA, g_ambientBank, 0);
    if (!soundB)
        soundB = FindBankSound(&kAmbientSoundB, g_ambientBank, 0);
    time = 0.0f;
    return true;
}
