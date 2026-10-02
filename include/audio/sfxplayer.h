// The sound-effect player at 0x00411560 (placeholder names). Also the front end's sound object
// (was include/frontend/fecommon.h's CFe411560 / g_fe411560).
#ifndef AUDIO_SFXPLAYER_H
#define AUDIO_SFXPLAYER_H

#include "core/defs.h"                  // CgsID

struct RwSound;                         // RenderWare audio voice handle

// A playing looped voice (+0x04 of the player).
struct CSfxVoice
{
    char          pad00[0x0C];
    RwSound      *sound;                // +0x0C
    char          pad10[0x30 - 0x10];
    float         level;                // +0x30
    bool          active;               // +0x34
    char          pad35[2];
    unsigned char flags;                // +0x37 bit 0 kept on stop
};

// RenderWare audio (cdecl, outside LTCG; placeholder names).
extern "C" void RwSoundStop(RwSound *sound, int flags);        // 0x001FB100
extern "C" void RwSoundSetCallback(RwSound *sound, void *cb);  // 0x001FB140

// Stops a voice, detaches it and clears the owner's pointer (inlined at 0x142160, 0x1521C0).
inline void ReleaseVoice(CSfxVoice *&voice)
{
    CSfxVoice *v = voice;
    if (v) {
        RwSoundStop(v->sound, 0);
        RwSoundSetCallback(v->sound, 0);
        v->active = false;
        v->level = 0.0f;
        v->flags &= 1;
        voice = 0;
    }
}

struct CSfxPlayer
{
    bool       m_enabled;               // +0x00
    char       pad01[3];
    CSfxVoice *m_voice;                 // +0x04
    char       pad08[0x11 - 0x08];
    bool       m_started;               // +0x11 front-end start cue played once (0x411571)
    bool       m_backStarted;           // +0x12 front-end back cue played once (0x411572)
    char       pad13[0x50 - 0x13];
    int        m_cooldown;              // +0x50 frames before 0x141F90 may play again
    char       pad54[0x68 - 0x54];
    char       m_68;                    // +0x68
    char       m_busy;                  // +0x69 nonzero while a one-shot cue is playing
    char       pad6A[0x78 - 0x6A];
    int        m_channelA;              // +0x78
    int        m_channelB;              // +0x7C

    // 0x00141010: plays a sound id on a channel (channel=EAX; `this` unused; ret 0x18).
    void Play(int channel, CgsID id, float volume, float pitch, bool loop, float fade);

    void Func_141400();                 // 0x00141400 (this=EAX; front end)
    void Func_141440();                 // 0x00141440 (this=EAX; front end)
    void Func_141F90(float volume, float pitch);    // 0x00141F90 (this=ESI, ret 8)
    void Func_141FF0();                 // 0x00141FF0 (this=ESI)
    void StopVoice();                   // 0x00142160 (this=EDI)
    void Func_1421A0();                 // 0x001421A0 (this=ESI)
    void Func_1421D0();                 // 0x001421D0 (this=EAX)
    void Func_1423C0();                 // 0x001423C0 (this=EAX)
    void Func_1423F0();                 // 0x001423F0 (this=EAX)
    void Func_142420();                 // 0x00142420 (this=EAX)
    void Func_142450();                 // 0x00142450 (this=ESI)
    void Func_142480();                 // 0x00142480 (this=EAX)
    void PlayCountdown(int step);       // 0x001424B0 (this=EAX, step=ECX)
};

extern CSfxPlayer g_sfx;                // 0x00411560

#endif
