// One-shot 3D sound request passed to the audio engine core (0x1C9600-0x1CE1F0), as built on
// the stack by 0x156300. Layout from its stores and from the reads in Play (0x1CD8D0).
// The constructor's defaults are those of the five plain users (0x1419F0, 0x141B00, 0x142020,
// 0x159060, 0x159330); 0x156300 sets max distance 64 and priority 10 itself.
// Names are placeholders. TODO(merge): belongs with the audio engine core headers.
#ifndef AUDIO_SOUNDPARAMS_H
#define AUDIO_SOUNDPARAMS_H

#include "core/defs.h"                // CgsID

struct CSoundData
{
    char         m_pad[0x10];
    unsigned int m_sampleRate;          // +0x10 (converted as unsigned: fild + 2^32 fix-up)
};

struct CSound
{
    char        m_pad[8];
    CSoundData *m_data;                 // +0x08
};

// A playing voice as returned by CSoundPlayer::Play (flags at +0x31/+0x37; placeholder).
struct CVoice
{
    char          pad00[0x31];
    unsigned char flags31;              // +0x31
    char          pad32[0x37 - 0x32];
    unsigned char flags37;              // +0x37
};

// 0x001C99D0 (id=EAX, bank and flags on the stack, ret 8): looks a sound up in a bank.
CSound *__stdcall FindBankSound(const CgsID *id, void *bank, int flags);

struct CSoundParams
{
    float          m_x, m_y, m_z;       // +0x00 position
    float          m_vx, m_vy, m_vz;    // +0x0C velocity
    CSound        *m_sound;             // +0x18
    float          m_volume;            // +0x1C
    float          m_20;                // +0x20
    float          m_frequency;         // +0x24 (Hz; -1 = sound's own rate)
    float          m_28;                // +0x28
    float          m_2c;
    float          m_30;
    float          m_34;                // +0x34
    float          m_maxDistance;       // +0x38
    float          m_minDistance;       // +0x3C
    int            m_voice;             // +0x40
    unsigned char  m_priority;          // +0x44
    bool           m_looped;            // +0x45 (Play bails out if set)
    bool           m_46;

    CSoundParams()
    {
        m_x = m_y = m_z = 1.175494351e-38f;
        m_volume = -1.0f;
        m_vx = 0.0f;
        m_vy = 0.0f;
        m_vz = 0.0f;
        m_sound = 0;
        m_20 = -1.0f;
        m_frequency = -1.0f;
        m_28 = 1.175494351e-38f;
        m_34 = 0.0f;
        m_maxDistance = 50.0f;
        m_minDistance = 15.0f;
        m_voice = -1;
        m_priority = 0;
        m_looped = false;
        m_46 = false;
    }
};

// Sound manager sub-objects: CSoundMgr::m_banks (+0x4E4, 0x0040B7F4) and CSoundMgr::m_player
// (+0x534, 0x0040B844), include/audio/soundmgr.h.
struct CSoundBankList
{
    CSound *FindSound(const CgsID *id, int flags);     // 0x1C9E50 (this EAX, id EBX, ret 4)
    char m_pad[0x50];
};

struct CSoundPlayer
{
    // 0x1CD8D0 (this ESI, params EDI): plays and returns the voice (0 if none).
    struct CVoice *Play(const CSoundParams *params);
    // 0x1CD9F0 (this EAX, params on the stack, ret 4): the same for a looped/streamed voice.
    struct CVoice *PlayLooped(const CSoundParams *params);
    char m_pad[0x2890];
};

#endif
