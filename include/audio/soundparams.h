// One-shot 3D sound request passed to the audio engine core (0x1C9600-0x1CE1F0), as built on
// the stack by 0x156300. Layout from its stores and from the reads in Play (0x1CD8D0).
// The constructor's defaults are those of the plain users (0x1419F0, 0x141B00, 0x141D20, 0x142020,
// 0x142200, 0x159060, 0x159330); 0x156300 sets max distance 64 and priority 10 itself.
// Store order: written in field order, the scheduler gives the game's order (0x141B00 matches).
// The game keeps the dead `m_sound = 0` store and never hoists the sound's loads above the later
// field stores because Play/PlayLooped let the block's address escape (to 0x1CC910); harness
// stand-ins must do the same (harness/audio/soundcore.standins.h).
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

struct CSoundParams;

struct CVec3f
{
    float x, y, z;
};

// A playing voice as returned by CSoundPlayer::Play (flags at +0x31/+0x37; placeholder).
// TODO(merge): audio/sound3d.h's CSound3D is the same object (IsPlaying/SetParams).
struct CVoice
{
    char          pad00[0x14];
    int           m_id;                 // +0x14 changes when the voice is reused
    char          pad18[0x24 - 0x18];
    float         m_fadeA;              // +0x24 (0.125 when released by 0x13E640)
    float         m_fadeB;              // +0x28
    char          pad2C[0x31 - 0x2C];
    unsigned char flags31;              // +0x31
    char          pad32[0x37 - 0x32];
    unsigned char flags37;              // +0x37 bit 2: release, bit 4: owned by a cue

    bool IsPlaying();                               // 0x001CCDD0 (this=EAX, ret AL)
    void Stop();                                    // 0x001CCDA0 (this=ESI)
    // 0x001CD0D0 (this=ESI, ret 0x1C): per-channel mix levels.
    void SetMixLevels(float a, float b, float c, float d, float e, float f, int flag);
    void SetParams(const CSoundParams *params);     // 0x001CC3E0 (this=EAX, params=EDI)
    void Func_1CC700(float d);                      // 0x001CC700 (this=EAX, d on the stack, ret 4; p112_aud, not decompiled)
};

// 0x001C99D0 (id=EAX, bank and flags on the stack, ret 8): looks a sound up in a bank.
CSound *__stdcall FindBankSound(const CgsID *id, void *bank, int flags);

struct CSoundParams
{
    union {
        struct { float m_x, m_y, m_z; };
        CVec3f     m_pos;               // +0x00 position (copied whole by 0x152330/0x152400)
    };
    float          m_vx, m_vy, m_vz;    // +0x0C velocity
    CSound        *m_sound;             // +0x18
    float          m_volume;            // +0x1C
    float          m_20;                // +0x20
    float          m_frequency;         // +0x24 (Hz; -1 = sound's own rate)
    float          m_pan;               // +0x28 -1 left .. 1 right (FLT_MIN = centred/unset)
    float          m_2c;
    float          m_30;
    float          m_34;                // +0x34
    float          m_maxDistance;       // +0x38
    float          m_minDistance;       // +0x3C
    unsigned int   m_voice;             // +0x40 start offset in samples (-1 = none); unsigned: 0x13E7B0 converts with _ftol2
    unsigned char  m_priority;          // +0x44
    bool           m_looped;            // +0x45 set by UI cues: Play (0x1CD8D0) skips its volume/range cull
    bool           m_46;

    // 0x00150AF0 (r1_audio; this=ECX, pos=EAX, four stack arguments, ret 0x10): fades the voice in
    // *slot out over `duration` from `start`; stops it when the level reaches zero.
    void UpdateFade(const CVec3f *pos, CVoice **slot, float start, float duration, float volume);

    CSoundParams()
    {
        m_z = m_y = m_x = 1.175494351e-38f;
        m_vx = 0.0f;
        m_vy = 0.0f;
        m_vz = 0.0f;
        m_sound = 0;
        m_volume = -1.0f;
        m_20 = -1.0f;
        m_frequency = -1.0f;
        m_pan = 1.175494351e-38f;
        m_34 = 0.0f;
        m_maxDistance = 50.0f;
        m_minDistance = 15.0f;
        m_voice = -1;
        m_priority = 0;
        m_looped = false;
        m_46 = false;
    }

protected:
    // Leaves the block unset: only for CgsSoundParams, whose own plain constructor writes the defaults.
    struct NoInit {};
    explicit CSoundParams(NoInit) {}
};

// The same block built by the audio engine's own constructor: a plain (not inline) function,
// 0x001CD180 in src/cg1/audio/audioengine.cpp (this=EAX), with the same defaults as the inline
// CSoundParams() above. Under /Ob1 a plain function is never inlined across files, so every
// `CgsSoundParams params;` is an out-of-line `call 0x1CD180`, and since it is an ordinary LTCG
// function (not a COMDAT copy of a header inline) callers know its exact clobbers (EAX, ECX,
// XMM0-XMM2): they keep EDX/XMM3+ live across it (0x152330, 0x150480). Callers that expand the
// defaults inline (~110 functions) use CSoundParams; callers that `call 0x1CD180` (17 sites in 16
// functions, never mixed within one function) use this type (esc39, ltcg-matching.md).
// Harnesses whose targets construct one link harness/common/cgssoundparams.h.
struct CgsSoundParams : CSoundParams
{
    CgsSoundParams();
};

// Sound manager sub-objects: CSoundMgr::m_banks (+0x4E4, 0x0040B7F4) and CSoundMgr::m_player
// (+0x534, 0x0040B844), include/audio/soundmgr.h.
struct CSoundBankList
{
    // 0x1C9B30 (this EDI, a EAX, effects ECX, table EDX): sets up the bank list.
    void Init(int a, void *effects, const void *table);
    CSound *FindSound(const CgsID *id, int flags);     // 0x1C9E50 (this EAX, id EBX, ret 4)
    void Unload(void *bank);                            // 0x1C9DE0 (this EBX, bank EAX)
    // 0x1C9C80 (this and all arguments on the stack, ret 0x10): loads a bank file, 0 on failure.
    void *Load(const char *name, int flags, int size);
    char m_pad[0x50];
};

struct CSoundPlayer
{
    // 0x1CD8D0 (this ESI, params EDI): plays and returns the voice (0 if none).
    // 0x1CD200 (init EAX, this on the stack, ret 4): attaches the effects and listener set.
    void Init(struct SPlayerInit *init);
    struct CVoice *Play(const CSoundParams *params);
    // 0x1CD9F0 (this EAX, params on the stack, ret 4): the same for a looped/streamed voice.
    struct CVoice *PlayLooped(const CSoundParams *params);
    // 0x1CD760 (this on the stack, ret 4): stops every voice.
    void StopAll();
    // 0x1CD620 (this EDI, b XMM0, three stack arguments, ret 0xC; p21_aud)
    void Update(float b, float sfxVolume, float time, float d);
    void Func_1CDBC0(float d);          // 0x1CDBC0 (this EAX, d XMM0; p112_aud, not decompiled)
    char m_pad[0x2890];
};

#endif
