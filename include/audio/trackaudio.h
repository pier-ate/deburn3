// Track (world) audio: the object at 0x0040F270, owner of the ambience loops, car alarms, crash
// streams and per-track sound banks (audio_015.cpp, audio_016.cpp, audio_018.cpp; placeholder
// names, partial layout).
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

// A world sound cue (0x30 bytes): a position, a time and two emitter references (0x14E960 dispatches on
// their types; placeholder names).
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

struct CTrackAudio
{
    char          pad000[0x10];
    CLayeredLoop  m_loops[6];               // +0x010 (updated by 0x14C930)
    char          pad190[0x520 - 0x190];
    int           m_randA;                  // +0x520 alarm sound picker (additive generator)
    int           m_randB;                  // +0x524
    char          pad528[0x84C - 0x528];
    CSound       *m_alarmSoundB;            // +0x84C the second car alarm
    char          pad850[0x864 - 0x850];
    CVoice       *m_voice864;               // +0x864
    char          pad868[0x880 - 0x868];
    void         *m_bank;                   // +0x880 per-track bank
    char          pad884[0x8EC - 0x884];
    CVec3f        m_alarmPos[kMaxCarAlarms];        // +0x8EC
    CVoice       *m_alarmVoices[kMaxCarAlarms];     // +0x91C
    CCarEntity   *m_alarmCars[kMaxCarAlarms];       // +0x92C
    unsigned char m_alarmTick;              // +0x93C
    unsigned char m_numAlarms;              // +0x93D

    float Jitter(float amount);             // 0x0014A6B0 (this=EAX, amount on the stack, ret 4)
    void StopVoice864();                    // 0x00150620 (this=EDI)
    void AddCarAlarm(CCarEntity *car);      // 0x00151EC0 (this and car on the stack, ret 8)
    void UpdateCarAlarms();                 // 0x001520D0 (this=ESI)

    // r1_audio additions (audio_015.cpp). Names are placeholders; `pos` is a car's world position
    // (&car->m_matrix->row[3]).
    void Func_14D580(CCarEntity *car);                          // this=ECX, car=ESI
    void Func_14EAC0(const CVec4 *pos, float t);                // this=ESI, pos=EDI, ret 4
    void Func_14E780(char flag, int type, const CVec4 *pos, float t);   // this on the stack, flag=ECX, type=EDX, ret 0xC
    void Update();                                              // 0x0014C880 (this=EBX): per-frame update
    void Func_151990();                                         // this=ESI
    void Func_150670();                                         // this on the stack, ret 4
    void Func_14C4E0();                                         // this=EBX: sets the set index at +0x8C1 from the race id
    void Func_151B70();                                         // this=ESI
    void Func_151D30();                                         // this=ESI
    void Func_150B90();                                         // this on the stack, ret 4
    void Func_150E80(bool active);                              // this and active on the stack, ret 8
    void Func_150D40(const CVec4 *pos);                         // this=EBX, pos=EAX
    void Func_14CDF0();                                         // this=EDI: releases the two crash streams
    void Func_1513E0(char *buf);                                // this unused, buf=EAX: "tracks\xx\yy_v1\\"
    void Func_151490(const CVec3f *pos, float t, bool flag);    // 0x151490 pos=EAX, flag=CL, this and t on the stack, ret 8
    void Func_1512C0();                                         // this on the stack, ret 4
    void Func_1516C0(const CVec4 *pos);                         // 0x1516C0 this and pos on the stack, ret 8: replay count cue
    bool Func_1518F0(int idx, const CVec4 *pos, float cosLimit);    // idx=EAX, this=ECX, ret 8
    void Func_1509F0(const CVec3f *pos, CSound *sound, float volume, CSoundParams *params,
                     CVoice **voiceOut, float *timeOut);        // pos=EAX, sound=ECX, this on the stack, ret 0x14
    void Func_14FC30(int type, const CVec4 *pos, float t);      // this=EAX, type=ECX, ret 8
    // Raw field access (TODO(merge): real members; the pad ranges above hide them).
    template <class T> T &At(int offset) { return *(T *)((char *)this + offset); }
    // Callees of those (other TUs' code in the game; harness stand-ins in audio_015.callees.cpp).
    void Func_14D5F0(const CVec4 *pos, float t, bool zero);      // this=EAX, ret 0xC
    void Func_14DB50(const CVec4 *pos, void *x, bool flag);      // this=EAX, ret 0xC
    void Func_14D8A0(const CVec4 *pos, void *x, bool zero);      // this=EAX, ret 0xC
    void Func_14EB00(const CVec4 *pos, float t);                // this=EAX, pos=EDX, t=XMM0
    // 0x0014E960 (this=EAX, cue=ECX): starts the sound for a cue from its two emitter types.
    void Func_14E960(const CTrackCue *cue);
    // 0x0014E7D0 (this and t on the stack, ret 8; cue=ESI, pos=EDI; realigns the stack; not decompiled).
    void Func_14E7D0(const CVec4 *pos, const CTrackCue *cue, float t);
    // 0x00150480 (this=EAX, pos=EDX, t=XMM0, flag on the stack, ret 4; h2b: flag declared first, the callers push it last).
    void Func_150480(bool flag, const CVec4 *pos, float t);
    void Func_14F690(const CVec4 *pos, float t);                // 0x14F690 pos=EAX, this and t on the stack, ret 8 (p155_aud, not decompiled)
    void Func_14F3E0(const CVec4 *pos, float t);                // 0x14F3E0 pos=EAX, this=ECX, t=XMM0 (p155_aud, not decompiled)
    void Func_14E510(int idx, const CVec4 *pos, bool one, float f);   // 0x14E510 pos=EAX, idx=ECX, this on the stack, ret 0xC
    void Func_14ECB0(const CVec4 *pos, float t);                // this=EAX, pos=EBX, t=XMM0 (play at pos; physics_002 callers)
    void Func_14FC80(const CVec4 *pos, float t);                // this=EAX, pos=EBX, t=XMM0
    void Func_14FE60(const CVec4 *pos, float t);                // this=EAX, pos=EBX, t=XMM0
    void Func_150040(const CVec4 *pos, float t, char flag);     // this=EAX, pos=EBX, t=XMM0, ret 4
    void Func_150260(const CVec4 *pos, float t, char flag);     // this=EAX, pos=EBX, t=XMM0, ret 4
    // p157_aud (not decompiled: stand-ins in harness/audio/audio_015.callees.cpp).
    void Func_14F130(const CVec4 *pos, float t, bool zero);      // 0x14F130 this=EAX, three stack args, ret 0xC
    void Func_14EEA0(const CVec4 *pos, float t);                // 0x14EEA0 this=ECX, pos=EAX, t=XMM0
    void Func_14DDF0(CCarEntity *car, float t);                  // 0x14DDF0 this=EAX, car on the stack, t=XMM0, ret 4 (p326)
    void Func_14D2C0(CCarEntity *car);                          // 0x14D2C0 this=ECX, car=EAX (p266): one-shot crash cue at the car
};

#define g_trackAudio IN_OBJECT(g_soundMgr, 0x3f60, CTrackAudio *)  // 0x0040F270
extern float g_audio3EC410;                 // 0x003EC410 (0.8f: volume of the track loops; p155_aud)

// Crash stream voice (placeholder; the object behind CTrackAudio +0x884/+0x888, audio engine core).
struct CStreamVoice
{
    char          pad000[0x16C];
    int           handle;               // +0x16C RenderWare audio stream handle
    int           state;                // +0x170 4 and 5 = stopping, 6 = faded out
    char          pad174[0x18C - 0x174];
    unsigned char m_18C;                // +0x18C
    unsigned char flags18D;             // +0x18D bit 4
    char          pad18E[0x195 - 0x18E];
    char          m_195;                // +0x195
    char          m_196;                // +0x196
    bool Func_1CB900b();                // 0x1CB900 (this=ESI) returns true (the void Func_1CB900 view merged into it: esc53)
    void Func_1CB7E0();                 // 0x1CB7E0 (this=EAX): per-frame update of one engine voice (p21_aud)
    void Func_1CB970();                 // 0x1CB970 (this=EDI): releases the stream
    bool Func_1CBB50(float *level, int *value);     // 0x1CBB50 (this=ESI, ret 8): reads the playing info
    void Func_1CBA60();                 // this=ESI
    void Func_1CBBC0(unsigned remaining, int value);   // 0x1CBBC0 (this=ESI, remaining=EAX, value on the stack, ret 4)
    void Func_1CBCA0(int a, float b, float c, float d, float e);   // this=EDI, a=ECX (-1), ret 0x10
    void Func_1CBD50(int a);                                        // 0x1CBD50 (this=ECX, a=EAX)
    bool Func_1CB5B0(const char *path, int b);                      // 0x1CB5B0 (this=ESI, ret 8): starts the stream file (p109_aud)
};

// The car record as 0x14D0F0 reads it (the same object as CCarEntity/CVehicle; placeholder names).
struct CTrackCar
{
    char     pad000[0xBC];
    float    m_speed;                   // +0x0BC
    char     pad0C0[0x1F0 - 0xC0];
    float    m_1F0;                     // +0x1F0 divisor of the frame time
    char     pad1F4[0x204 - 0x1F4];
    CMatrix *m_matrix;                  // +0x204 world matrix (row 3 = position)
    char     pad208[0x210 - 0x208];
    bool     m_210;                     // +0x210
    char     pad211;
    bool     m_212;                     // +0x212
    char     pad213[0x13F4 - 0x213];
    struct CTrackCarRacer *m_racer;     // +0x13F4
    char     pad13F8[0x1540 - 0x13F8];
    bool     m_1540;                    // +0x1540
    // 0x0014D0F0 (this=ESI, `ta` and `t` on the stack, ret 8; realigns the stack): feeds the car's
    // position to the track audio (loop slot of the opponent's racer, one-shots, fades).
    void Func_14D0F0(CTrackAudio *ta, float t);
};
struct CTrackCarRacer
{
    char     pad0000[0x1920];
    int      m_kind;                    // +0x1920 (CRacer: kind)
    char     pad1924[0x19BC - 0x1924];
    signed char m_slot;                 // +0x19BC (CRacer: slot)
};

// RenderWare audio stream calls (cdecl, outside LTCG; placeholder names).
extern "C" void RwStreamCmd_1F9310(int handle, int arg);        // 0x001F9310
extern "C" void RwStreamSetState(int handle, int state);        // 0x001F93C0

// Clamped dot product of two unit vectors (a=EAX, b=ECX, result in XMM0; not inlined).
float ClampedDot(const CVec4 &a, const CVec4 &b);               // 0x000FF0E0
// The same function (a=EAX, b=ECX) declared with the EAX operand last (match_m36): the game sets a (EAX) up
// BEFORE b (ECX) at 4 of its 5 call sites, and the register arguments are set up last-parameter-first.
float ClampedDotR(const CVec4 &b, const CVec4 &a);              // 0x000FF0E0

#endif
