// Harness driver for src/audio/audio_014.cpp.
#include "audio/audio014.h"

static int (*volatile g_abPick)();

extern "C" __declspec(dllexport) int HarnessEntry(CAmbientAudio *audio, CVehicleSoundBanks *banks, CAmbientLoop *loop)
{
    int r = 0;
    audio->ReleaseAll();                // 0x13F251 (this=EAX)
    if (audio->IsAnyAudible())          // 0x13F7B6
        r++;
    banks->Init();                      // 0x13E990 (this=EAX)
    loop->m_00 = g_abPick();            // 0x14266E: this in EDI across the call
    loop->StopVoice();
    r += loop->m_00;
    return r;
}
