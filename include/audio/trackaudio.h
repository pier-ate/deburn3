// Track (world) audio: the object at 0x0040F270, owner of the ambience loops, car alarms, crash
// streams and per-track sound banks (trackaudio.cpp, caralarms.cpp, layeredloop.cpp).
#ifndef AUDIO_TRACKAUDIO_H
#define AUDIO_TRACKAUDIO_H

#include "core/inobject.h"
#include "audio/layeredloop.h"
#include "vehicle/carentity.h"

enum { kMaxCarAlarms = 4 };

// A listener pose of the track audio object (0x40 bytes apart at CTrackAudio +0x270).
struct CListener
{
    CVec4 dir;                          // +0x00
    CVec4 pos;                          // +0x10
    char  pad20[0x20];
};

// A world sound cue (0x30 bytes): a position, a time and two emitter references (0x14E960 picks the
// sound by their types).
struct CCueCar
{
    char     pad000[0x194];
    float    m_194;                     // +0x194 time
    char     pad198[0x204 - 0x198];
    CMatrix *m_matrix;                  // +0x204 world matrix (row 3 = position)
    char     pad208[0x220 - 0x208];
    unsigned char *m_220;               // +0x220 record whose byte +2 indexes g_cueTable (0x0073767C)
    char     pad224[0x2B8 - 0x224];
    short    m_2B8;                     // +0x2B8 cue type
    bool     m_2BA;                     // +0x2BA
};
struct CCueEmitter
{
    signed char m_type;                 // +0x00 0-4 and 5-6 and 7 (a car)
    char        pad01[0x0C - 0x01];
    CCueCar    *m_car;                  // +0x0C
};
struct CTrackCue
{
    CVec4        m_pos;                 // +0x00
    char         pad10[0x20 - 0x10];
    float        m_t;                   // +0x20
    CCueEmitter *m_a;                   // +0x24
    CCueEmitter *m_b;                   // +0x28
};
#define g_cueTable IN_OBJECT(g_world, 0x128c7c, const unsigned char **)  // 0x0073767C

// The sounds of the world around the player: crashes, scrapes, crash streams, car alarms and the track's ambience.
struct CTrackAudio
{
    char          pad000[0x10];
    CLayeredLoop  m_loops[6];               // +0x010 (updated by 0x14C930)
    char          pad190[0x520 - 0x190];
    int           m_randA;                  // +0x520 alarm sound picker (additive generator)
    int           m_randB;                  // +0x524
    char          pad528[0x84C - 0x528];
    CSound       *m_hornSound;            // +0x84C the second car alarm
    char          pad850[0x864 - 0x850];
    CVoice       *m_glassDebrisVoice;               // +0x864
    char          pad868[0x880 - 0x868];
    void         *m_bank;                   // +0x880 per-track bank
    char          pad884[0x8EC - 0x884];
    CVec3f        m_alarmPos[kMaxCarAlarms];        // +0x8EC
    CVoice       *m_alarmVoices[kMaxCarAlarms];     // +0x91C
    CCarEntity   *m_alarmCars[kMaxCarAlarms];       // +0x92C
    unsigned char m_alarmTick;              // +0x93C
    unsigned char m_numAlarms;              // +0x93D

    float Jitter(float amount);             // 0x0014A6B0 (this=EAX, amount on the stack, ret 4)
    void StopGlassDebris();                    // 0x00150620 (this=EDI)
    void AddCarAlarm(CCarEntity *car);      // 0x00151EC0 (this and car on the stack, ret 8)
    void UpdateCarAlarms();                 // 0x001520D0 (this=ESI)

    // trackaudio.cpp; `pos` is a car's world position (&car->m_matrix->row[3]).
    void PlayGlassSideOrWindscreen(CCarEntity *car);                          // this=ECX, car=ESI
    void PlayBodyDeform(const CVec4 *pos, float t);                // this=ESI, pos=EDI, ret 4
    void PlayBodyPartHit(char flag, int type, const CVec4 *pos, float t);   // this on the stack, flag=ECX, type=EDX, ret 0xC
    void Update();                                              // 0x0014C880 (this=EBX): per-frame update
    void UpdateHornLoop();                                         // this=ESI
    void UpdateGlassDebris();                                         // this on the stack, ret 4
    void SelectTrackIndex();                                         // this=EBX: sets the set index at +0x8C1 from the race id
    void UpdateRadiatorSteam();                                         // this=ESI
    void UpdateFireLoop();                                         // this=ESI
    void PlayKerbBounces();                                         // this on the stack, ret 4
    void UpdateCrashStreams(bool active);                              // this and active on the stack, ret 8
    void StartCrashStream(const CVec4 *pos);                         // this=EBX, pos=EAX
    void ReleaseCrashStreams();                                         // this=EDI: releases the two crash streams
    void GetTrackSoundDir(char *buf);                                // this unused, buf=EAX: "tracks\xx\yy_v1\\"
    void PlayAirRam(const CVec3f *pos, float t, bool flag);    // 0x151490 pos=EAX, flag=CL, this and t on the stack, ret 8
    void StartHeartbeat();                                         // this on the stack, ret 4
    void PlayExplosion(const CVec4 *pos);                         // 0x1516C0 this and pos on the stack, ret 8: replay count cue
    bool IsInListenerCone(int idx, const CVec4 *pos, float cosLimit);    // idx=EAX, this=ECX, ret 8
    void StartLoop(const CVec3f *pos, CSound *sound, float volume, CSoundParams *params,
                     CVoice **voiceOut, float *timeOut);        // pos=EAX, sound=ECX, this on the stack, ret 0x14
    void PlayPartRemove(int type, const CVec4 *pos, float t);      // this=EAX, type=ECX, ret 8
    // A field by its offset, for those that have no name above.
    template <class T> T &At(int offset) { return *(T *)((char *)this + offset); }
    void PlayGlassFront(const CVec4 *pos, float t, bool zero);      // this=EAX, ret 0xC
    void PlayGlassWindscreen(const CVec4 *pos, void *x, bool flag);      // this=EAX, ret 0xC
    void PlayGlassSides(const CVec4 *pos, void *x, bool zero);      // this=EAX, ret 0xC
    void PlayLargePartDeform(const CVec4 *pos, float t);                // this=EAX, pos=EDX, t=XMM0
    // 0x0014E960 (this=EAX, cue=ECX): starts the sound for a cue from its two emitter types.
    void PlayCue(const CTrackCue *cue);
    // 0x0014E7D0 (this and t on the stack, ret 8; cue=ESI, pos=EDI).
    void PlayCarHit(const CVec4 *pos, const CTrackCue *cue, float t);
    // 0x00150480 (this=EAX, pos=EDX, t=XMM0, flag on the stack, ret 4). Must keep flag first: the callers push it last.
    void PlayWheelHit(bool flag, const CVec4 *pos, float t);
    void PlayCarCrash(const CVec4 *pos, float t);                // 0x14F690 pos=EAX, this and t on the stack, ret 8
    void PlayCarNudge(const CVec4 *pos, float t);                // 0x14F3E0 pos=EAX, this=ECX, t=XMM0
    void PlayPropHit(int idx, const CVec4 *pos, bool one, float f);   // 0x14E510 pos=EAX, idx=ECX, this on the stack, ret 0xC
    void PlaySmallPartDeform(const CVec4 *pos, float t);                // this=EAX, pos=EBX, t=XMM0 (play at pos; physics/partdamage callers)
    void PlayLargePartRemove(const CVec4 *pos, float t);                // this=EAX, pos=EBX, t=XMM0
    void PlaySmallPartRemove(const CVec4 *pos, float t);                // this=EAX, pos=EBX, t=XMM0
    void PlayLargeBodyPartHit(const CVec4 *pos, float t, char flag);     // this=EAX, pos=EBX, t=XMM0, ret 4
    void PlaySmallBodyPartHit(const CVec4 *pos, float t, char flag);     // this=EAX, pos=EBX, t=XMM0, ret 4
    void PlayWorldCrash(const CVec4 *pos, float t, bool zero);      // 0x14F130 this=EAX, three stack args, ret 0xC
    void PlayWorldNudge(const CVec4 *pos, float t);                // 0x14EEA0 this=ECX, pos=EAX, t=XMM0
    void PlayPayloadHit(CCarEntity *car, float t);                  // 0x14DDF0 this=EAX, car on the stack, t=XMM0, ret 4
    void PlayTrafficWorldHit(CCarEntity *car);                          // 0x14D2C0 this=ECX, car=EAX: one-shot crash cue at the car
};

#define g_trackAudio IN_OBJECT(g_soundMgr, 0x3f60, CTrackAudio *)  // 0x0040F270
extern float g_carFireVolume;                 // 0x003EC410 (0.8f: volume of the track loops)

// A voice that plays a stream from disc; CTrackAudio +0x884/+0x888 are the two for crashes.
struct CStreamVoice
{
    char          pad000[0x15C];
    float         volume;               // +0x15C
    char          pad160[0x16C - 0x160];
    int           handle;               // +0x16C RenderWare audio stream handle
    int           state;                // +0x170 4 and 5 = stopping, 6 = faded out
    char          pad174[0x18C - 0x174];
    unsigned char m_streamGroup;                // +0x18C
    unsigned char flags18D;             // +0x18D bit 4
    char          pad18E[0x195 - 0x18E];
    char          m_195;                // +0x195
    char          m_196;                // +0x196
    bool Close();                // 0x1CB900 (this=ESI) returns true
    void Update();                 // 0x1CB7E0 (this=EAX): per-frame update of one voice
    void Release();                 // 0x1CB970 (this=EDI): releases the stream
    bool GetPlayingInfo(float *level, int *value);     // 0x1CBB50 (this=ESI, ret 8): reads the playing info
    void ApplyVolume();                 // this=ESI
    void RequestData(unsigned remaining, int value);   // 0x1CBBC0 (this=ESI, remaining=EAX, value on the stack, ret 4)
    void SetMixLevels(int a, float b, float c, float d, float e);   // this=EDI, a=ECX (-1), ret 0x10
    void AttachVoices(int a);                                        // 0x1CBD50 (this=ECX, a=EAX)
    bool OpenFile(const char *path, int b);                      // 0x1CB5B0 (this=ESI, ret 8): starts the stream file
};

// The car record as 0x14D0F0 reads it (the same object as CCarEntity/CVehicle), and its racer.
struct CTrackCar
{
    char     pad000[0xBC];
    float    m_speed;                   // +0x0BC
    char     pad0C0[0x1F0 - 0xC0];
    float    m_mass;                     // +0x1F0 divisor of the frame time
    char     pad1F4[0x204 - 0x1F4];
    CMatrix *m_matrix;                  // +0x204 world matrix (row 3 = position)
    char     pad208[0x210 - 0x208];
    bool     m_crashed;                     // +0x210
    char     pad211;
    bool     m_touching;                     // +0x212
    char     pad213[0x13F4 - 0x213];
    struct CTrackCarRacer *m_racer;     // +0x13F4
    char     pad13F8[0x1540 - 0x13F8];
    bool     m_1540;                    // +0x1540
    // 0x0014D0F0 (this=ESI, `ta` and `t` on the stack, ret 8): feeds the car's
    // position to the track audio (loop slot of the opponent's racer, one-shots, fades).
    void PlayWorldContact(CTrackAudio *ta, float t);
};
struct CTrackCarRacer
{
    char     pad0000[0x1920];
    int      m_kind;                    // +0x1920 (CRacer: kind)
    char     pad1924[0x19BC - 0x1924];
    signed char m_slot;                 // +0x19BC (CRacer: slot)
};

// RenderWare audio stream calls (cdecl).
extern "C" void RwStreamCmd_1F9310(int handle, int arg);        // 0x001F9310
extern "C" void RwStreamSetState(int handle, int state);        // 0x001F93C0

// Clamped dot product of two unit vectors (a=EAX, b=ECX, result in XMM0; not inlined).
float ClampedDot(const CVec4 &a, const CVec4 &b);               // 0x000FF0E0
// The same function with its parameters the other way round. Must stay: at 4 of the 5 calls
// a is set up before b, which needs a as the last parameter.
float ClampedDotR(const CVec4 &b, const CVec4 &a);              // 0x000FF0E0

#endif
