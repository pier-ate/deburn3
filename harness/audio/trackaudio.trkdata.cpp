// Data and a callee of CAudioGame1150::Func_14B600 (0x14B600), with their real types.
#include "core/inobject.h"
#include "audio/ambientaudio.h"
#include "common/conv.h"
#include "common/align.h"

#define g_752D80 IN_OBJECT(g_world, 0x144380, bool *)  // 0x00752D80 (written by the game modes)
void *volatile harness_escape_trk[] = { &g_752D80 };
// The prop group names and the crash stream name: pointers the game only reads (not escaped).
extern const char *g_trkPropGroup3EC388;
extern const char *g_trkPropGroup3EC38C;
extern const char *g_trkPropGroup3EC390;
extern const char *g_trkPropGroup3EC394;
extern const char *g_trkPropGroup3EC398;
extern const char *g_trkPropGroup3EC39C;
extern const char *g_trkPropGroup3EC3A0;
extern const char *g_trkStreamName3EC3C8;
// Sound ids in .rdata (only their addresses are used here).
extern const CgsID kTrkAlarmId39CB30;
extern const CgsID kTrkSoundId39CB40;
extern const CgsID kTrkSoundId39CB48;
extern const CgsID kTrkSoundId39CB50;
extern const CgsID kTrkSoundId39CB60;
extern const CgsID kTrkLoopId39CB80;

// 0x1C9C80 CSoundBankList::Load: this, name, flags and size on the stack, ret 0x10 (as in audio/trafficaudio's stand-in).
static void (*volatile g_trkFp)();
static volatile int g_trkSink;
void *CSoundBankList::Load(const char *name, int flags, int size)
{
    CONV_STACK_THIS();
    CONV_STACK(name);
    CONV_STACK(flags);
    CONV_STACK(size);
    g_trkSink = (int)name + flags + size;
    g_trkFp();
    return (void *)m_pad[0];
}

// 0x1521C0 CAmbientAudio::Reset (this=ESI): the real body (audio/ambientreset).
bool CAmbientAudio::Reset()
{
    ReleaseVoice(voiceA);
    ReleaseVoice(voiceB);
    idA = -1;
    idB = -1;
    levelA = 0.0f;
    levelB = 0.0f;
    if (!soundA)
        soundA = FindBankSound(g_ambientBank, &kCarScrapeLowSound, 0);
    if (!soundB)
        soundB = FindBankSound(g_ambientBank, &kCarScrapeHighSound, 0);
    time = 0.0f;
    return true;
}
