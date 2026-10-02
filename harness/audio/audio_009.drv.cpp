// Harness driver for src/audio/audio_009.cpp.
#include "common/conv.h"
#include "common/pin.h"
#include "audio/ambientaudio.h"

static void (*volatile g_fp)();
volatile int g_audioSink;

CSoundMgr g_soundMgr;
void *volatile harness_escape = &g_soundMgr;
void CSoundMgr::Slot0() {}
void CSoundMgr::Slot1() {}
void CSoundMgr::Slot2() {}
void CSoundMgr::LoadEffects() {}
void CSoundMgr::DisableEffects() {}

// 0x1C9E50: this=EAX, id=EBX, flags on the stack, ret 4.
CSound *CSoundBankList::FindSound(const CgsID *id, int flags)
{
    CONV_STACK(flags);
    g_audioSink = (int)this;
    g_fp();
    g_audioSink = (int)*id;
    g_fp();
    return (CSound *)((char *)id + flags);
}
// 0x1CD8D0: this=ESI, params=EDI.
CVoice *CSoundPlayer::Play(const CSoundParams *params)
{
    g_fp();
    g_audioSink = params->m_voice + m_pad[0];
    g_fp();
    return (CVoice *)(params->m_sound + m_pad[1]);
}
// 0x1CD9F0: this=EAX, params on the stack, ret 4.
CVoice *CSoundPlayer::PlayLooped(const CSoundParams *params)
{
    CONV_STACK(params);
    g_audioSink = m_pad[0];
    g_fp();
    return (CVoice *)params->m_sound;
}

CRandom g_audioRandom;
const CgsID kStartSound = 3;
void *volatile harness_escape2 = &g_audioRandom;

CSound *__stdcall FindBankSound(const CgsID *id, void *bank, int flags)
{
    CONV_STACK(bank);
    CONV_STACK(flags);
    g_audioSink = (int)*id;
    g_fp();
    return (CSound *)((char *)bank + flags);
}

int g_sink;
extern "C" __declspec(dllexport) void HarnessEntry(CSfxVoiceOwner *o)
{
    o->PlayStart();                     // 0xC07CF
    g_sink++;
}
