// Data and a callee of CAudioGame1150::Func_14B600 (0x14B600), with their real types.
#include "audio/ambientaudio.h"
#include "common/conv.h"
#include "common/align.h"

bool g_752D80;                                          // 0x00752D80 (written by the game modes)
void *volatile harness_escape_trk[] = { &g_752D80 };
// The prop group names and the crash stream name: pointers the game only reads (not escaped).
const char *g_trkPropGroup3EC388 = "Sound/Prop/Cone/";
const char *g_trkPropGroup3EC38C = "Sound/Prop/Card Box/";
const char *g_trkPropGroup3EC390 = "Sound/Prop/Metal Box/";
const char *g_trkPropGroup3EC394 = "Sound/Prop/Woodbox/";
const char *g_trkPropGroup3EC398 = "Sound/Prop/Signpost/";
const char *g_trkPropGroup3EC39C = "Sound/Prop/Barrier/";
const char *g_trkPropGroup3EC3A0 = "Sound/Prop/Metal Barrier/";
const char *g_trkStreamName3EC3C8 = "crash3.rws";
// Sound ids in .rdata (only their addresses are used here).
extern const CgsID kTrkAlarmId39CB30 = 1;
extern const CgsID kTrkSoundId39CB40 = 2;
extern const CgsID kTrkSoundId39CB48 = 3;
extern const CgsID kTrkSoundId39CB50 = 4;
extern const CgsID kTrkSoundId39CB60 = 5;
extern const CgsID kTrkLoopId39CB80 = 6;

// 0x1C9C80 CSoundBankList::Load: this, name, flags and size on the stack, ret 0x10 (as in audio_014's stand-in).
static void (*volatile g_trkFp)();
static volatile int g_trkSink;
void *CSoundBankList::Load(const char *name, int flags, int size)
{
    CONV_STACK_THIS();
    CONV_STACK(name);
    CONV_STACK(flags);
    CONV_STACK(size);
    ALIGN_NEED();
    g_trkSink = (int)name + flags + size;
    g_trkFp();
    return (void *)m_pad[0];
}

// 0x1521C0 CAmbientAudio::Reset (this=ESI): the real body (audio/audio_017).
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
