// Harness driver for src/cg1/audio/audioengine.cpp (tu 559).
#include "common/conv.h"
#include "common/pin.h"
#include "cg1/audioengine.h"
#include "audio/musicplayerdata.h"
#include "audio/sfxplayer.h"

static void (*volatile g_fp)();
volatile int g_sink;
void *volatile g_esc;

extern "C" {
void RwSoundStop(RwSound *s, int f) { g_esc = s; g_sink = f; g_fp(); }
void RwSoundSetCallback(RwSound *s, void *cb) { g_esc = s; g_esc = cb; g_fp(); g_sink = 2; }
void RwSoundStopHandle(void *h, int f) { g_esc = h; g_sink = f; g_fp(); }
void RwSoundDetachHandle(void *h, int f) { g_esc = h; g_sink = f; g_fp(); g_sink = 3; }
int RwSoundHandleBusy(void *h) { g_esc = h; g_fp(); return g_sink; }
void AudioSetListenerMode(int m) { g_sink = m; g_fp(); }
}
PIN_FUNC(RwSoundStop); PIN_FUNC(RwSoundSetCallback); PIN_FUNC(RwSoundStopHandle);
PIN_FUNC(RwSoundDetachHandle); PIN_FUNC(RwSoundHandleBusy); PIN_FUNC(AudioSetListenerMode);

// 0x1C99D0: id=EAX, bank and flags on the stack, ret 8.
CSound *__stdcall FindBankSound(const CgsID *id, void *bank, int flags)
{
    CONV_STACK(bank);
    CONV_STACK(flags);
    g_sink = (int)*id;
    g_fp();
    return (CSound *)((char *)bank + flags);
}

void CListener::Slot0() { g_sink = 1; }
void CListener::Init(int i) { g_sink = i; }

CSoundBankList g_banks;
CBankSlots g_slots;
CListenerSet g_listeners;
CVoiceList g_voices;
CChannelLevels g_levels;
CSlotTable g_table;
CSoundHandle g_handle;
CVoice g_voice;
void *volatile harness_escape[] = {&g_banks, &g_slots, &g_listeners, &g_voices, &g_levels, &g_table, &g_handle, &g_voice};

extern "C" __declspec(dllexport) int HarnessEntry(int which, int a, int b, float f, char c, unsigned char *out, const CgsID *id)
{
    switch (which) {
    case 0: return (int)g_banks.FindSound(id, a);
    case 1: return g_slots.Mark(a);
    case 2: g_slots.Unmark(a); return 0;
    case 3: return g_listeners.SetCount(a);
    case 4: g_handle.Stop(); return 0;
    case 5: return g_handle.IsActive();
    case 6: g_levels.SetLevel(a, f); return 0;
    case 7: return g_table.Layout(a, b);
    case 8: return g_voices.CountKind1();
    case 9: return HexDigitValue(c, out);
    case 10: g_voice.Stop(); return 0;
    }
    return 0;
}
