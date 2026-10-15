// Harness driver for src/audio/audio_001.cpp.
#include "audio/soundmgr.h"
#include "common/pin.h"

CSoundMgr g_soundMgr;
float g_sfxVolumeScale, g_audio3EBFD0, g_audioTime, g_audio4AE1FC;
int   g_audio4D53AC;
volatile int g_sink;

// RW-side frame calls: plain cdecl, outside LTCG, so they clobber EAX/ECX/EDX. The call through
// a function pointer makes LTCG assume that too (a trivial body would let it keep values in them).
typedef void (*Hook)();
extern Hook volatile g_hook;            // audio_001.engine.cpp
extern "C" void AudioBeginFrame() { g_hook(); }
extern "C" void AudioEndFrame() { g_hook(); g_sink = 2; }     // distinct body: ICF folded it into AudioBeginFrame
PIN_FUNC(AudioBeginFrame);
PIN_FUNC(AudioEndFrame);

// The 0x1CA530 stand-in is in audio_001.engine.cpp.

// Other callers inline Service: the game loop (0x16E40, mov eax,0x40B310 on the constant) and the
// 30-iteration flush loop in 0x135500 (manager in ESI, counter in EDI).
void FlushAudio(CSoundMgr *mgr)
{
    for (int i = 30; i != 0; i--)
        mgr->Service();
    g_sink = 3;
}

void GameLoopAudio()
{
    g_soundMgr.Service();
    g_sink = 4;
}

#pragma inline_depth(0)
extern "C" __declspec(dllexport) void HarnessEntry()
{
    // 0x169D0: mov esi,0x40B310; call 0x1354A0
    g_soundMgr.Service();
    FlushAudio(&g_soundMgr);
    GameLoopAudio();
}
#pragma inline_depth()

// The manager is written all over the game; escape it so LTCG can't constant-fold its fields.
void *volatile g_escapeSoundMgr = &g_soundMgr;

// CSoundMgr's virtuals (vtable 0x3AD174), owned by other TUs.
void CSoundMgr::Slot0() { g_sink = 10; }
void CSoundMgr::Slot1() { g_sink = 11; }
bool CSoundMgr::Slot2() { g_sink = 12; return false; }
void CSoundMgr::LoadEffects() { g_sink = 13; }
void CSoundMgr::DisableEffects() { m_effectsOn = false; }
