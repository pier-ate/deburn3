// Harness driver for src/camera/camera_007.cpp.
#include "camera/emitterspec.h"
#include "vehicle/carentity.h"

static void (*volatile g_fp)();
CPlayerSlot g_playerSlots[4];
int IsVoiceActive(const SVoice *voice) { g_fp(); return (int)voice->m_handle; }
void PlaceVoice(SVoice *voice, const SEmitterPlace *place) { g_fp(); g_fp = (void (*)())voice; g_fp = (void (*)())place; }

CEngineEmitterPlayer g_player;
SBalance g_bal;
volatile int g_sink;

extern "C" __declspec(dllexport) void HarnessEntry(SVoice **voices, float a, float b, int n)
{
    for (int i = 0; i < n; i++)
        g_player.PlaceEmitter(voices[i], a, b, &g_bal);
}
