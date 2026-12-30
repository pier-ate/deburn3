// How a sound is played: CSoundParams says which sound, where, how loud and at what pitch; CSoundPlayer::Play takes it and
// returns the voice (CVoice) that plays it. The audio engine is src/cg1/audio/.
#ifndef AUDIO_SOUNDPARAMS_H
#define AUDIO_SOUNDPARAMS_H

#include "core/defs.h"                // CgsID

// How the samples of a recording are stored (28 bytes).
struct CSoundFormat
{
    unsigned      m_sampleRate;         // +0x00
    unsigned      m_pad04;
    unsigned      m_size;               // +0x08 in bytes
    unsigned char m_bits;               // +0x0C bits of a sample
    char          m_pad0D[0x1C - 0x0D];
};

// The recording of a sound.
struct CSoundData
{
    char         m_pad[4];
    const char  *m_name;                // +0x04
    char         m_pad08[8];
    union {
        unsigned int m_sampleRate;      // +0x10 (converted as unsigned: fild + 2^32 fix-up)
        CSoundFormat m_format;
    };
    char          m_pad2C[0x54 - 0x2C];
    unsigned char m_flags;              // +0x54 bit 1: the sound has a place, and is not started far from the listener
};

// A sound in a bank.
struct CSound
{
    char        m_pad[8];
    CSoundData *m_data;                 // +0x08
};

struct CSoundParams;

// The audio code's position or direction in the world: three plain floats.
struct CVec3f
{
    float x, y, z;
};

// RenderWare Audio's sound behind a voice: only its two priority bytes (renderware/audio/rwasound.h has the class). When
// the hardware voices run out, the sounds with the lowest priority lose theirs.
struct RwSound
{
    char          pad00[0x84];
    unsigned char m_priority;           // +0x84
    char          pad85[2];
    unsigned char m_priorityWeight;     // +0x87
};

// What a voice (CVoice +0x34) or a channel (CPlayerChannel::state) does; the fades take five frames each.
enum EVoiceState
{
    VOICESTATE_PLAYING  = 0,            // or silent, when it has nothing to play
    VOICESTATE_FADE_OUT = 1,            // before a pause
    VOICESTATE_PAUSED   = 2,
    VOICESTATE_FADE_IN  = 3             // after a pause
};

// CVoice::flags37 and flags31, CPlayerChannel::flags.
enum
{
    VOICEF_TAKEN       = 0x01,          // somebody has reserved it
    VOICEF_DELAYED     = 0x02,          // starts when CSoundParams::m_startDelay is over
    VOICEF_RELEASE     = 0x04,          // fades out over m_fadeA seconds, then it is free
    VOICEF_HELD        = 0x08,          // it was playing when it was paused, and goes on afterwards
    VOICEF_NO_SLOWDOWN = 0x10           // slow motion (g_soundPitchScale) does not lower its pitch
};

// A playing voice as returned by CSoundPlayer::Play. audio/sound3d.h's CSound3D is the same object.
struct CVoice
{
    char          pad00[0x0C];
    RwSound      *m_rwSound;            // +0x0C
    char          pad10[4];
    int           m_id;                 // +0x14 changes when the voice is reused
    char          pad18[0x24 - 0x18];
    float         m_fadeA;              // +0x24 (0.125 when released by 0x13E640)
    float         m_fadeB;              // +0x28
    char          pad2C[0x31 - 0x2C];
    unsigned char flags31;              // +0x31
    char          pad32[0x37 - 0x32];
    unsigned char flags37;              // +0x37 VOICEF_*

    bool IsPlaying();                               // 0x001CCDD0 (this=EAX, ret AL)
    void Stop();                                    // 0x001CCDA0 (this=ESI)
    // 0x001CD0D0 (this=ESI, ret 0x1C): per-channel mix levels.
    void SetMixLevels(float frontLeft, float frontRight, float centre, float low, float rearLeft, float rearRight, int flag);
    void SetParams(const CSoundParams *params);     // 0x001CC3E0 (this=EAX, params=EDI)
    void Update(float d);                      // 0x001CC700 (this=EAX, d on the stack, ret 4)
};

// 0x001C99D0 (id=EAX, bank and flags on the stack, ret 8): looks a sound up in a bank.
CSound *__stdcall FindBankSound(void *bank, const CgsID *id, int flags);

// A request to play a sound, or new settings for one that plays. Built on the stack; the constructor's defaults mean "not
// given". Must keep the order of the stores in the constructor.
struct CSoundParams
{
    union {
        struct { float m_x, m_y, m_z; };
        CVec3f     m_pos;               // +0x00 position (copied whole by 0x152330/0x152400)
    };
    float          m_vx, m_vy, m_vz;    // +0x0C velocity
    CSound        *m_sound;             // +0x18
    float          m_volume;            // +0x1C
    float          m_pitch;                // +0x20 trackaudio.cpp sets it to 1, no reader found: m_frequency is what counts
    float          m_frequency;         // +0x24 (Hz; -1 = sound's own rate)
    float          m_pan;               // +0x28 -1 left .. 1 right (FLT_MIN = centred/unset)
    float          m_channelPan;        // +0x2C between the two engine filters (CEngineDsp): -1 only the first, 1 only the second
    float          m_gain;              // +0x30 a volume of which 0.375 is played, before m_volume; only the channels of PlayOnStream read it
    float          m_startDelay;                // +0x34 seconds to wait before the sound starts (not a fade: 0x1CC700)
    float          m_maxDistance;       // +0x38
    float          m_minDistance;       // +0x3C
    unsigned int   m_startSample;             // +0x40 start offset in samples (-1 = none); must stay unsigned
    unsigned char  m_group;          // +0x44 an index of g_streamGroupLevels (0x1CC910)
    bool           m_looped;            // +0x45 repeats; Play (0x1CD8D0) then starts it even when silent or far away
    bool           m_ignoreVolumeOption; // +0x46 the player's volume for the effects does not apply

    // 0x00150AF0 (this=ECX, pos=EAX, four stack arguments, ret 0x10): fades the voice in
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
        m_pitch = -1.0f;
        m_frequency = -1.0f;
        m_pan = 1.175494351e-38f;
        m_startDelay = 0.0f;
        m_maxDistance = 50.0f;
        m_minDistance = 15.0f;
        m_startSample = -1;
        m_group = 0;
        m_looped = false;
        m_ignoreVolumeOption = false;
    }

protected:
    // Leaves the block unset: only for CgsSoundParams, whose own plain constructor writes the defaults.
    struct NoInit {};
    explicit CSoundParams(NoInit) {}
};

// The same block built by the audio engine's own constructor, 0x001CD180 in src/cg1/audio/audioengine.cpp (this=EAX), with
// the same defaults as CSoundParams() above. Both must stay: about 110 functions of the game expand the inline constructor
// (use CSoundParams), 16 functions call 0x1CD180 (use this type, e.g. 0x152330, 0x150480), and none does both.
struct CgsSoundParams : CSoundParams
{
    CgsSoundParams();
};

// The loaded sound banks, CSoundMgr::m_banks (+0x4E4, 0x0040B7F4), and the player of their sounds,
// CSoundMgr::m_player (+0x534, 0x0040B844), include/audio/soundmgr.h.
struct CSoundBankList
{
    // 0x1C9B30 (this EDI, a EAX, effects ECX, table EDX): sets up the bank list.
    void Init(void *effects, int a, const void *table);
    CSound *FindSound(const CgsID *id, int flags);     // 0x1C9E50 (this EAX, id EBX, ret 4)
    void Unload(void *bank);                            // 0x1C9DE0 (this EBX, bank EAX)
    // 0x1C9C80 (this and all arguments on the stack, ret 0x10): loads a bank file, 0 on failure.
    void *Load(const char *name, int flags, int size);
    char m_pad[0x3C];
};

// Where a listener is and how it moves (RenderWare Audio's object).
struct CListenerData
{
    char     pad00[0x30];
    CVec3f   m_pos;                     // +0x30
    CVec3f   m_velocity;                // +0x3C
    CVec3f   m_up;                      // +0x48
    CVec3f   m_at;                      // +0x54 the way it looks
    CVec3f   m_left;                   // +0x60 m_up x m_at
    unsigned m_dirty;                   // +0x6C EListenerDirty
};

enum EListenerDirty
{
    LISTENER_MOVED         = 1,         // m_pos
    LISTENER_NEW_VELOCITY  = 2,
    LISTENER_NEW_AT        = 4,
    LISTENER_NEW_UP        = 8
};

struct CSoundListener;                  // audio/listener.h

// The ears of one player: a listener as the list below calls it. The objects are the CB3SoundListener ones (audio/listener.h).
struct CAudioListener
{
    virtual void Update();
    virtual void Init(int index);       // slot 1
};

// The listeners, CSoundMgr::m_listeners.
struct CListenerSet
{
    CAudioListener *m_listeners[2];     // +0x00
    unsigned        m_count;            // +0x08
    void           *m_effects;          // +0x0C
    CSoundListener *m_physListener;            // +0x10 not a mixer: the sound hardware's one listener, with the rolloff and Doppler factors
    // 0x001CA1E0 (this=EBX, count=EDI).
    bool SetCount(unsigned count);
    void Release();                     // 0x001CA220 (this=EBX)
    struct CListenerRef *Find(const float *pos);   // 0x001CA270 (pos=ECX, this=EDX): the listener nearest to pos
};

// Plays the short sounds from the sound banks (not the streamed music and speech): it owns their voices. There is one, in
// the sound manager (g_soundMgr.m_player).
struct CSoundPlayer
{
    // 0x1CD200 (init EAX, this on the stack, ret 4): attaches the effects and listener set.
    void Init(struct SPlayerInit *init);
    // 0x1CD8D0 (this ESI, params EDI): plays and returns the voice (0 if none).
    struct CVoice *Play(const CSoundParams *params);
    // 0x1CD9F0 (this EAX, params on the stack, ret 4): the same on one of its 16 channels (the sound need not loop).
    struct CVoice *PlayOnStream(const CSoundParams *params);
    // 0x1CD760 (this on the stack, ret 4): stops every voice.
    void StopAll();
    // 0x1CD620 (this EDI, b XMM0, three stack arguments, ret 0xC)
    void Update(float b, float sfxVolume, float time, float d);
    void UpdateGroupFades(float d);          // 0x1CDBC0 (this EAX, d XMM0)
    char m_pad[0x2890];
};

#endif
