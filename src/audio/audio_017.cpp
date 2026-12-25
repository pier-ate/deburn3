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
        soundA = FindBankSound(g_ambientBank, &kAmbientSoundA, 0);
    if (!soundB)
        soundB = FindBankSound(g_ambientBank, &kAmbientSoundB, 0);
    time = 0.0f;
    return true;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
extern const CgsID kAmbientSoundA = 0x5950B33D534E58C0ui64; // 0x0039D158
extern const CgsID kAmbientSoundB = 0x5950B33D534A4B40ui64; // 0x0039D160
// ==== end of data ====
