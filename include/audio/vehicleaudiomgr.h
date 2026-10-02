// Vehicle audio manager: the global at 0x0040E120 that owns every vehicle sound object
// (config/vtables.csv V282-V287; docs/research/classes.md section 3).
//
// Layout from the constructors 0x134F80 (container, this in ESI) and 0x134FE0 (the
// sub-object at +0x10, this in EAX). Class sizes are the array strides. Virtual method names
// are placeholders: only the argument bytes per slot are known (interfaces I16 and I17).
#ifndef AUDIO_VEHICLEAUDIOMGR_H
#define AUDIO_VEHICLEAUDIOMGR_H

// Interface shared by the engine sounds (I16: arg bytes 12/4/0/8/0/0). Never emitted: the
// constructors are inlined and the base vtable store is dead.
class CVehicleSound
{
public:
    virtual void Init(int a, int b, int c) = 0;
    virtual void Update(int a) = 0;
    virtual void Stop() = 0;
    virtual void Load(int a, int b) = 0;
    virtual void Release() = 0;
    virtual void Pause() = 0;
};

// Interface shared by the wave-dictionary sound sets (I17: 16/16/0/0/0).
class CVehicleSoundSet
{
public:
    virtual void Play(int a, int b, int c, int d) = 0;
    virtual void Set(int a, int b, int c, int d) = 0;
    virtual void Update() = 0;
    virtual void Stop() = 0;
    virtual void Release() = 0;
};

// Player-car engine/turbo sound (vtable 0x3AD130, 6 slots, I16: 12/4/0/8/0/0).
class CVehicleAudio : public CVehicleSound
{
public:

    virtual void Init(int a, int b, int c);         // 0x135F40
    virtual void Update(int a);                     // 0x136120
    virtual void Stop();                            // 0x136160
    virtual void Load(int a, int b);                // 0x136210 (VehicleAudio/%s.cfg)
    virtual void Release();                         // 0x136460
    virtual void Pause() {}                         // 0x20CD0 (ICF-folded empty body)

    char m_data[0x1A0 - 4];
};

struct CRacer;
struct CVoice;

// Engine sound layers shared by both vehicle sounds (+0x10; vehicleaudio.cpp).
struct CEngineLayers
{
    void Stop();                        // 0x0013E4F0 (this on the stack, ret 4... callee-pop)
    char m_pad[0x70 - 0x10];
};
struct CSound;
class CVehicleSoundSlot;

// AI-car engine sound (vtable 0x3AD15C, 6 slots, I16). Code: vehicleaudioai.cpp. It shares
// non-virtual code with CVehicleAudio (0x136F80 init, 0x1372F0 update, 0x13E4F0); those are
// declared here as members until vehicleaudio.cpp gives them a common base.
class CVehicleAudioAI : public CVehicleSound
{
public:

    virtual void Init(int a, int b, int c);         // 0x1357E0
    virtual void Update(int a);                     // 0x135900 (a = the racer)
    virtual void Stop();                            // 0x135A40
    virtual void Load(int a, int b);                // 0x135B40 (VehicleAudioAI/%s.cfg)
    virtual void Release();                         // 0x135BC0
    virtual void Pause();                           // 0x135AE0

    void UpdateCommon(CRacer *racer);               // 0x1372F0 (thiscall; shared code)
    void StopIdle();                                // 0x135C20 (this=EAX)
    void StartIdle();                               // 0x135C80 (this on the stack, ret 4)
    void UpdateIdle(CRacer *racer);                 // 0x135DC0 (this=ESI, racer=EAX)

    char               pad04[4];
    CVehicleSoundSlot *m_slot;                      // +0x08 (a g_vehicleAudioMgr.m_slots entry)
    char               pad0C[4];
    CEngineLayers      m_layers;                    // +0x10
    void              *m_cfg;                       // +0x70 ValueDB block
    char               pad74[0xC7 - 0x74];
    bool               m_registered;                // +0xC7
    char               m_cfgPath[0x148 - 0xC8];     // +0xC8
    int                m_idleFrames;                // +0x148 frames the car has been idle
    void              *m_bank;                      // +0x14C sound/generic.awd
    CSound            *m_idleSounds[2];             // +0x150
    CVoice            *m_idleVoices[2];             // +0x158
    int                m_idleIds[2];                // +0x160
};
typedef char CheckSize_CVehicleAudioAI[sizeof(CVehicleAudioAI) == 0x168 ? 1 : -1];

// Wave-dictionary sound sets ("%swd"), I17: 16/16/0/0/0.
class CVehicleSoundBank : public CVehicleSoundSet  // vtable 0x3AD148
{
public:

    virtual void Play(int a, int b, int c, int d);  // 0x149510
    virtual void Set(int a, int b, int c, int d);   // 0x149730
    virtual void Update();                          // 0x149A10
    virtual void Stop();                            // 0x149B30
    virtual void Release();                         // 0x149CC0

    char m_data[0xC8 - 4];
};

class CVehicleSoundSlot : public CVehicleSoundSet  // vtable 0x3AD190
{
public:

    virtual void Play(int a, int b, int c, int d);  // 0x149FE0
    virtual void Set(int a, int b, int c, int d);   // 0x14A0D0
    virtual void Update();                          // 0x14A200
    virtual void Stop();                            // 0x14A2D0
    virtual void Release();                         // 0x14A3E0

    char m_pad04[0x5D - 4];
    bool m_inUse;                                   // +0x5D taken by a vehicle sound
    char m_pad5E[0xD0 - 0x5E];
};

// Sub-object at manager+0x10 (out-of-line constructor 0x134FE0).
struct CVehicleAudioSet
{
    char            m_pad0[0x210];
    CVehicleAudio   m_player[2];                    // +0x210, stride 0x1A0
    CVehicleAudioAI m_ai[5];                        // +0x550, stride 0x168
    char            m_pad1[0xC60 - 0xC58];

    CVehicleAudioSet();
};

struct CVehicleAudioMgr
{
    char              m_pad0[0x10];
    CVehicleAudioSet  m_set;                        // +0x10
    CVehicleSoundBank m_bank;                       // +0xC70
    CVehicleSoundSlot m_slots[5];                   // +0xD38, stride 0xD0

    CVehicleAudioMgr();
};

extern CVehicleAudioMgr g_vehicleAudioMgr;          // 0x0040E120

// Traffic-car side of the vehicle audio set-up (0x134ED0). Field names are placeholders:
// the caller (0x120D9B, traffic code) passes the car in EAX and a 0xB0-byte per-model record
// from the table at 0x00479560 in ECX.
struct CTrafficAudioParams
{
    char  m_pad0[0x88];
    int   m_model;                                  // +0x88
    float m_front[4];                               // +0x8C
    float m_rear[4];                                // +0x9C
    char  m_pad1[0xB0 - 0xAC];
};

struct CTrafficWheel
{
    float m_param;                                  // +0x00
    char  m_pad[0xC0 - 4];
};

struct CTrafficAudioCar
{
    char          m_pad0[0x1F0];
    int           m_model;                          // +0x1F0
    char          m_pad1[0x894 - 0x1F4];
    CTrafficWheel m_wheels[4];                      // +0x894, stride 0xC0
    char          m_pad2[0xCA0 - 0x894 - 4 * 0xC0];
    float         m_front[4];                       // +0xCA0
    float         m_rear[4];                        // +0xCB0
    char          m_pad3[0x1169 - 0xCC0];
    char          m_numWheels;                      // +0x1169
};

void SetTrafficAudioParams(CTrafficAudioCar *car, const CTrafficAudioParams *params);

#endif
