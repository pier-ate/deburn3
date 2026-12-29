// Shared stand-ins for the audio engine core (0x1C9600-0x1CE1F0) used by the wave-3 audio TUs.
// Include once per harness case (it defines g_soundMgr and the callee bodies).
#include "common/conv.h"
#include "common/pin.h"
#include "audio/soundparams.h"
#include "audio/soundmgr.h"
#include "gamemodes/memorymanagerxbox.h"

static void (*volatile g_coreFp)();
volatile int g_coreSink;

#ifndef SOUNDCORE_OWN_MANAGER
#include "common/soundmgrstorage.h"
#endif
void *volatile harness_escape_soundmgr = &g_soundMgr;
#ifndef SOUNDCORE_OWN_VSLOTS
void CSoundMgr::PauseAll() { g_coreSink = 1; }
void CSoundMgr::UnpauseAll() { g_coreSink = 2; }
#endif
bool CSoundMgr::IsPaused() { g_coreSink = 3; return false; }
void CSoundMgr::LoadEffects() { g_coreSink = 4; }
#ifndef SOUNDCORE_OWN_DISABLEFX
void CSoundMgr::DisableEffects() { m_effectsOn = false; }
#endif

#ifdef SOUNDCORE_FINDBANK_NOGL
extern "C" void __cdecl SoundcoreNoglCall();
#endif
// 0x1C99D0: id=EAX, bank and flags on the stack, ret 8.
CSound *__stdcall FindBankSound(void *bank, const CgsID *id, int flags)
{
    CONV_STACK(bank);
    CONV_STACK(flags);
    g_coreSink = (int)*id;
#ifdef SOUNDCORE_FINDBANK_NOGL
    // The real body calls 0x244A20 (outside LTCG).
    SoundcoreNoglCall();
#else
    g_coreFp();
#endif
    return (CSound *)((char *)bank + flags);
}

// 0x1C9E50: this=EAX, id=EBX, flags on the stack, ret 4. The real body walks the bank list
// (node in ESI, flags in EDI, id in EBX).
struct CSoundBankNode
{
    CSoundBankNode *next;
    char            pad04[4];
    char            bank[0x3B2 - 8];    // +0x08 handed to FindBankSound
    bool            loaded;             // +0x3B2
};
#ifndef SOUNDCORE_OWN_FINDSOUND
CSound *CSoundBankList::FindSound(const CgsID *id, int flags)
{
    CONV_STACK(flags);
    for (CSoundBankNode *node = *(CSoundBankNode **)&m_pad[0x34]; node; node = node->next) {
        if (node->loaded) {
            CSound *sound = FindBankSound(node->bank, id, flags);
            if (sound)
                return sound;
        }
    }
    return 0;
}
#endif

// 0x1CD8D0: this=ESI, params=EDI (both preserved). A plain member gets them the other way round
// (reverse declaration order); a tail call to a helper declared (params, player) gives the
// game's registers.
// The real Play hands params on to 0x1CC910, so the pointer escapes: without that LTCG lets the
// callers drop the parameter block's dead default stores and reorder its stores.
const CSoundParams *volatile g_coreEscape;
static CVoice *PlayImpl(const CSoundParams *params, const CSoundPlayer *player)
{
    g_coreFp();
#ifndef SOUNDCORE_PLAY_NOESCAPE
    g_coreEscape = params;
#endif
    g_coreSink = params->m_startSample + player->m_pad[1];
    g_coreFp();
    g_coreSink = player->m_pad[4] + player->m_pad[5];
    g_coreFp();
    g_coreSink = params->m_group + player->m_pad[2];
    return (CVoice *)(params->m_sound + player->m_pad[3]);
}
CVoice *CSoundPlayer::Play(const CSoundParams *params)
{
    return PlayImpl(params, this);
}

// 0x1CD9F0: this=EAX, params on the stack, ret 4.
CVoice *CSoundPlayer::PlayOnStream(const CSoundParams *params)
{
    CONV_STACK(params);
#ifndef SOUNDCORE_PLAY_NOESCAPE
    g_coreEscape = params;
#endif
    g_coreSink = m_pad[0];
    g_coreFp();
    return (CVoice *)params->m_sound;
}

// 0x1CCDD0: this=EAX, returns AL; a jump-table leaf over the voice state (clobbers ECX/EDX).
// i5a: SOUNDCORE_REAL_ISPLAYING links the game's own body (a leaf that touches no XMM register, so callers keep floats across
// the call); the stand-in's opaque call hides that.
#ifdef SOUNDCORE_REAL_ISPLAYING
bool CVoice::IsPlaying()
{
    struct Owner { char pad[0x8A]; unsigned char flags; };
    struct Raw { char started; char pad01[0xB]; Owner *owner; char pad10[0x24]; unsigned char type; char pad35[2]; unsigned char flags; };
    Raw *r = (Raw *)this;
    switch (r->type) {
    case 0:
    case 1:
    case 3: {
        unsigned char fl = r->flags;
        if (fl & 0x40) {
            fl &= 0x80;
            if (fl) {
                if (!(r->owner->flags & 2) && r->type == 0)
                    r->started = 1;
            }
            return fl > 0;
        }
        return (r->owner->flags >> 1) & 1;
    }
    case 2:
        return (r->flags & 8) > 0;
    }
    return false;
}
#else
bool CVoice::IsPlaying()
{
    unsigned char state = flags31;
    unsigned char flags = flags37;
    g_coreFp();
    if (state == 3)
        return (flags & 0x40) != 0;
    return state != 0;
}
#endif

// 0x1CC3E0: this=EAX (copied to ESI), params=EDI (preserved). The block escapes (it is copied
// into the voice), like Play's. The loop at the end reuses ESI so `this` arrives in EAX.
const CSoundParams *volatile g_coreEscapeSet;
volatile int g_coreLoop;
void CVoice::SetParams(const CSoundParams *params)
{
    g_coreSink = m_id;
    g_coreFp();
#ifndef SOUNDCORE_SET_NOESCAPE
    g_coreEscapeSet = params;
#endif
    g_coreSink = m_id + params->m_startSample;
    g_coreFp();
    g_coreSink = m_id + params->m_group + flags37;
    g_coreFp();
    g_coreSink = params->m_startSample + m_id + (int)m_fadeA + (int)m_fadeB;
    for (int i = g_coreLoop; i != 0; i = g_coreLoop + i)
        g_coreFp();
}

#ifdef SOUNDCORE_MGR
// ---- Manager-level callees (only for the CSoundMgr TUs).
#ifndef SC_REAL_MGR_DATA        // the driver of vehicleaudiomgr.cpp, which has these two (q31x)
float g_sfxVolumeScale, g_soundPitchScale;
#endif
#ifndef SC_REAL_GAIN_C          // the driver of trackaudio.cpp
float g_sfxGainCScale;
#endif
float g_engineVolumeScale;
__declspec(align(16)) char g_statusTableStorage[0x9F8];   // 0x003F9CC0 (tools/partmember.py)
#pragma comment(linker, "/alternatename:?g_memoryManager@@3UCB3MemoryManagerXBox@@A=?g_statusTableStorage@@3PADA")
void *volatile harness_escape_g_statusTable[] = { &g_memoryManager };
// g_sfxGainCScale (0x3EC424, .data 0.3) is not escaped: the game never writes it or takes its address,
// so VC may hoist its load above member stores; escaped, it re-homed 0x135740's XMM registers (esc38).
void *volatile harness_escape_mgrglobals[] = {&g_sfxVolumeScale, &g_soundPitchScale, &g_audioTime,
    &g_timeStep, &g_engineVolumeScale, &g_lastStepFrames, &g_memoryManager.m_soundBanks.busy};

// RW audio side: cdecl, outside LTCG.
extern "C" void AudioBeginFrame() { g_coreFp(); }
extern "C" void AudioEndFrame() { g_coreFp(); g_coreSink = 5; }
PIN_FUNC(AudioBeginFrame);
PIN_FUNC(AudioEndFrame);

// 0x1CA530: this=EAX (moved to a callee-saved register), four stack floats, ret 0x10.
void CSoundMgr::UpdateEngine(float a, float b, float c, float d)
{
    CONV_STACK(a);
    CONV_STACK(b);
    CONV_STACK(c);
    CONV_STACK(d);
    g_coreSink = m_surround;
    g_coreFp();
    g_coreSink = (int)m_effects + (int)a + (int)b;
    g_coreFp();
    g_coreSink = (int)m_effects + (int)c + (int)d + m_sfxVolume;
    for (int i = g_coreLoop; i != 0; i = g_coreLoop + i)
        g_coreFp();
}

// 0x153310 (this=EBX): the music player's stop.
volatile int g_musicA, g_musicB;
void CMusicPlayer::Stop()
{
    CMusicPlayer *player = this;
    int a = g_musicA, b = g_musicB;
    g_coreFp();
    g_coreSink = ((int *)player)[0] + a + b;
    g_coreFp();
    g_coreSink = ((int *)player)[1] + a + b;
    g_coreFp();
    g_coreSink = ((int *)player)[2] + a + b;
}

// 0x1CD760: this on the stack, ret 4.
void CSoundPlayer::StopAll()
{
    CONV_STACK_THIS();
    g_coreFp();
    g_coreSink = m_pad[0];
}

// 0x1CC0C0: this=EAX.
void CVoicePool::StopAll()
{
    g_coreSink = *(char *)this;
    g_coreFp();
}

// 0x1CE1F0: this=EBX.
volatile int g_strA, g_strB;
void CSoundStreams::StopAll()
{
    int a = g_strA, b = g_strB;
    g_coreFp();
    g_coreSink = ((char *)this)[0] + a + b;
    g_coreFp();
    g_coreSink = ((char *)this)[1] + a + b;
    g_coreFp();
    g_coreSink = ((char *)this)[2] + a + b;
}

// 0x1C9DE0: this=EBX, bank=EAX.
void CSoundBankList::Unload(void *bank)
{
    g_coreSink = (int)bank;
    int a = g_strA, b = g_strB;
    g_coreFp();
    g_coreSink = m_pad[0] + a + b;
    g_coreFp();
    g_coreSink = m_pad[1] + a + b;
    g_coreFp();
    g_coreSink = m_pad[2] + a + b;
}

// 0x1CA5A0: this=ESI, returns AL.
bool CSoundMgr::ReleaseSlots()
{
    g_coreFp();
    g_coreSink = m_bankMemory;
    g_coreFp();
    return m_voiceMemory != 0 && m_6b5c != 0;
}

// 0x1CA680 / 0x1CA710: this=ECX (preserved... clobbers scratch).
// They are CAudioMgrBase's own virtual slots 0/1 (esc56): thiscall without a pin.
void CAudioMgrBase::Pause() { g_coreSink = ((CSoundMgr *)this)->m_6b60; g_coreFp(); }
void CAudioMgrBase::Resume() { g_coreSink = ((CSoundMgr *)this)->m_6b5c; g_coreFp(); }
typedef void (CAudioMgrBase::*PFN_CAudioMgrBase_Voices)();
PIN_METHOD(CAudioMgrBase, Pause, PFN_CAudioMgrBase_Voices);
PIN_METHOD(CAudioMgrBase, Resume, PFN_CAudioMgrBase_Voices);
#endif
