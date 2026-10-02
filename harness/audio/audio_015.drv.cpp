// Harness driver for src/audio/audio_015.cpp.
#define SOUNDCORE_MGR
#define SOUNDCORE_OWN_DISABLEFX
#include "soundcore.standins.h"
#include "sfxplayer.standins.h"
#include "audio/trackaudio.h"

CTrackAudio g_trackAudio;
void *volatile harness_escape_ta[] = {&g_trackAudio};

float g_sinkF;
extern "C" __declspec(dllexport) void HarnessEntry(CTrackAudio *ta, CSoundMgr *mgr)
{
    g_sinkF = ta->Jitter(0.1f);                 // 0x14D498: push 0x3dcccccd; mov eax,esi; fstp
    ta->StopVoice864();                         // 0x1509E3: mov edi,ebp
    mgr->DisableEffects();                      // virtual slot 4 (0x16D57)
}
