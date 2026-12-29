// Harness driver for src/audio/engineemitter.cpp.
#include "audio/engineemitter.h"
#include "vehicle/carentity.h"
#include "common/conv.h"
#include "common/pin.h"

static void (*volatile g_fp)();
volatile int g_sink;
// RenderWare (not LTCG, cdecl): esc508 behaviour fix, the game passes voice->m_handle (0x159083), not the voice.
extern "C" int RwVoiceIsPlaying(void *h) { g_fp(); return (int)h; }
PIN_FUNC(RwVoiceIsPlaying);
// The real 0x1CA9A0 reads the block and keeps its address (callers keep the overwritten defaults, esc21).
const void *volatile g_escPlace;
// esc362: CONV_STACK on both (esc358: an unpinned __stdcall is re-conventioned; voice had gone to ESI, ret 4).
void __stdcall PlaceVoice(CPlayerChannel *voice, const CSoundParams *place) { CONV_STACK(voice); CONV_STACK(place); g_escPlace = place; g_fp(); g_fp = (void (*)())voice; g_sink = place->m_startSample + (int)place->m_sound + (int)place->m_x; }

CEngineEmitterPlayer g_player;
SEngineVoiceLevels g_bal;

extern "C" __declspec(dllexport) void HarnessEntry(CPlayerChannel **voices, float a, float b, int n)
{
    for (int i = 0; i < n; i++)
        g_bal.PlaceEmitter(voices[i], &g_player, a, b);
}
