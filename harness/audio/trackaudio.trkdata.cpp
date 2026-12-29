// Data and a callee of CTrackAudioPlace::Prepare (0x14B600), with their real types.
#include "core/inobject.h"
#include "audio/carscrape.h"
#include "common/conv.h"
#include "common/align.h"

#define g_crashSceneActive IN_OBJECT(g_world, 0x144380, bool *)  // 0x00752D80 (written by the game modes)
void *volatile harness_escape_trk[] = { &g_crashSceneActive };
// The prop group names and the crash stream name: pointers the game only reads (not escaped).
extern const char *g_propConeGroup;
extern const char *g_propCardBoxGroup;
extern const char *g_propMetalBoxGroup;
extern const char *g_propWoodBoxGroup;
extern const char *g_propSignpostGroup;
extern const char *g_propBarrierGroup;
extern const char *g_propMetalBarrierGroup;
extern const char *g_crash3StreamName;
// Sound ids in .rdata (only their addresses are used here).
extern const CgsID kCrashHornSound;
extern const CgsID kAtmosSound;
extern const CgsID kCreakSound;
extern const CgsID kCarFireSound;
extern const CgsID kHeartSound;
extern const CgsID kGlassDebrisSound;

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

// 0x1521C0 CB3SoundScrape::Reset (this=ESI): the real body (audio/carscrape).
bool CB3SoundScrape::Reset()
{
    ReleaseVoice(voiceA);
    ReleaseVoice(voiceB);
    idA = -1;
    idB = -1;
    m_value = 0.0f;
    m_volume = 0.0f;
    if (!soundA)
        soundA = FindBankSound(g_ambientBank, &kCarScrapeLowSound, 0);
    if (!soundB)
        soundB = FindBankSound(g_ambientBank, &kCarScrapeHighSound, 0);
    m_fade = 0.0f;
    return true;
}
