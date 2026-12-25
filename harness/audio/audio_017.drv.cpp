// Harness driver for src/audio/audio_017.cpp.
#include "common/conv.h"
#include "common/pin.h"
#include "audio/ambientaudio.h"

static void (*volatile g_fp)();
volatile int g_audioSink;

void *g_ambientBank;
extern const CgsID kAmbientSoundB;  extern const CgsID kAmbientSoundA;
void *volatile harness_escape = &g_ambientBank;

extern "C" void RwSoundStop(RwSound *sound, int flags) { g_audioSink = flags; g_fp(); }
extern "C" void RwSoundSetCallback(RwSound *sound, void *cb) { g_audioSink = (int)cb + 1; g_fp(); g_audioSink = 2; }
PIN_FUNC(RwSoundStop);
PIN_FUNC(RwSoundSetCallback);

// 0x1C99D0: id=EAX, bank/flags on the stack, ret 8.
CSound *__stdcall FindBankSound(void *bank, const CgsID *id, int flags)
{
    CONV_STACK(bank);
    CONV_STACK(flags);
    g_audioSink = (int)*id;
    g_fp();
    return (CSound *)((char *)bank + flags);
}

CAmbientAudio g_ambient;
int g_sink;
extern "C" __declspec(dllexport) void HarnessEntry(CAmbientAudio *a)
{
    if (a->Reset())                     // 0x14C1D8
        g_sink++;
}
