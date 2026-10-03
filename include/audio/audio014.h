// Objects of src/audio/audio_014.cpp (0x142550-0x14A4E0; provisional; placeholder names). These are
// overlays on audio/audiogame.h's m_pad regions, which the header owner has not filled in yet.
// TODO(merge): fold into CAudioGame1A90 / CVehicleSoundBanks.
#ifndef AUDIO_AUDIO014_H
#define AUDIO_AUDIO014_H

#include "audio/audiogame.h"
#include "audio/soundparams.h"

// A bank of sounds from a wave dictionary (0xC8 bytes; CVehicleSoundBanks +0x08 and the first
// member of each of the five slots).
struct CWaveBank
{
    void Init();                        // 0x00148C10 (this=EAX)

    char m_00[0x5E];
    bool m_5e;                          // +0x5E
    char m_5f[0x98 - 0x5F];
    int  m_98;                          // +0x98
    char m_9c[0xC8 - 0x9C];
};

// +0xD0, stride 0xD0, five of them.
struct CVehicleSoundSlot
{
    CWaveBank bank;                     // +0x00
    bool      m_c8;                     // +0xC8
    char      pad_c9[7];
};
typedef char CheckSize_CVehicleSoundSlot[sizeof(CVehicleSoundSlot) == 0xD0 ? 1 : -1];

// A looping ambient sound (0x5C bytes, sixteen at CAudioGame1A90 +0x13F0; its set-up is 0x142550).
struct CAmbientLoop
{
    void Release();                     // 0x00142890 (this=EAX)
    void StopVoice();                   // 0x00142C80 (this=EDI)

    int           m_00;                 // +0x00
    int           m_04;                 // +0x04
    char          m_08[0x18 - 0x08];
    CSfxVoice    *m_voice;              // +0x18
    int           m_1c;                 // +0x1C
    char          m_20[0x5C - 0x20];
};

// An ambient sound slot (0x130 bytes, sixteen at CAudioGame1A90 +0xF0).
struct CAmbientSlot
{
    void Release();                     // 0x00147700 (this=EDI)

    int           m_00;                 // +0x00
    char          m_04[0x10 - 0x04];
    CVoice       *m_voice;              // +0x10
    char          m_14;
    unsigned char m_15;                 // +0x15
    char          m_16[2];
    float         m_level;              // +0x18
    char          m_1c[0x130 - 0x1C];
};

// The same object as audio/audiogame.h's CAudioGame1A90 (+0x1A90 of the game audio object).
struct CAmbientAudio
{
    bool IsAnyAudible();                // 0x00146480 (this=EAX)
    void ReleaseAll();                  // 0x00146280 (this=EAX)

    char          m_00[0xF0];
    CAmbientSlot  m_slots[16];          // +0x0F0
    CAmbientLoop  m_loops[16];          // +0x13F0
};

#endif
