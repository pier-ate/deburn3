// Objects of src/audio/audio_014.cpp (0x142550-0x14A4E0; provisional; placeholder names). These are
// overlays on audio/audiogame.h's m_pad regions, which the header owner has not filled in yet.
// TODO(merge): fold into CAudioGame1A90 / CVehicleSoundBanks.
#ifndef AUDIO_AUDIO014_H
#define AUDIO_AUDIO014_H

#include "core/inobject.h"
#include "audio/audiogame.h"
#include "audio/soundparams.h"
#include "assets/idlist.h"

// A bank of sounds from a wave dictionary (0xC8 bytes; CVehicleSoundBanks +0x08 and the first
// 0xC8 bytes of each of the five CVehicleSoundSlots). The data view of vehicleaudiomgr.h's
// CVehicleSoundSet / CVehicleSoundBank (MERGE ITEM: fold into CVehicleSoundSet).
struct CWaveBank
{
    void Init();                        // 0x00148C10 (this=EAX)

    char  m_00[8];
    float m_08[7];                      // +0x08..0x20 zeroed by Init
    char  m_24[0x30 - 0x24];
    int   m_30, m_34, m_38, m_3c;       // zeroed by Init
    char  m_40[0x5D - 0x40];
    char  m_5d;                         // +0x5D (zeroed by Init)
    bool m_5e;                          // +0x5E
    char m_5f[0x98 - 0x5F];
    int  m_98;                          // +0x98
    char m_9c[0xC8 - 0x9C];
};
typedef char CheckSize_CWaveBank[sizeof(CWaveBank) == 0xC8 ? 1 : -1];

// The five slots at CVehicleSoundBanks +0xD0 (stride 0xD0) are audio/vehicleaudiomgr.h's
// CVehicleSoundSlot (vtable 0x3AD190; g_vehicleAudioMgr.m_slots): CWaveBank overlays their first
// 0xC8 bytes, the vptr included. (consolidation4: this header's 0xD0-byte struct of the same name
// was the same object.)

// A two-ended response curve of the ambient engine sound (placeholder; this=ESI, found via 0x1489B0 / 0x149DB0).
struct CSoundCurve
{
    // 0x00143190 (this=ESI, a=XMM0, b on the stack, ret 4): blends three gains by a (a falloff raised to
    // the powers m_24 / m_28 by repeated squaring) and b (a ramp over m_10).
    float Eval(float a, float b);
    // 0x001432A0 (this=EDX, a=XMM0, b on the stack, ret 4; not decompiled): the pitch-side response.
    float EvalPitch(float a, float b);

    float m_00;                         // +0x00 (EvalPitch)
    float m_04;                         // +0x04 (EvalPitch)
    float m_08;                         // +0x08
    float m_0c;                         // +0x0C range of a
    float m_10;                         // +0x10 range of b
    float m_14;                         // +0x14 (EvalPitch)
    float m_18;                         // +0x18
    float m_1c;                         // +0x1C
    float m_20;                         // +0x20
    int   m_24;                         // +0x24 squaring count
    int   m_28;                         // +0x28 squaring count
};

// A looping ambient sound (0x5C bytes, sixteen at CAudioGame1A90 +0x13F0; its set-up is 0x142550).
extern const char *g_menuBankPath;      // 0x003EC270 (the menu sound bank path)
struct CAmbientLoop
{
    void Release();                     // 0x00142890 (this=EAX)
    bool Init();                        // 0x00142550 (this=EAX): resets the loop's fields, loads the menu/generic banks (p112_aud)
    void StopVoice();                   // 0x00142C80 (this=EDI)
    void UpdateVoices();                // 0x00142B00 (this=ESI): per-frame volume/position update of the two voices
    void StopVoices();                  // 0x00142910 (this=EDI): stops the two voices at +0x4C/+0x50
    void Update();                      // 0x00142690 (this=EAX, not decompiled): per-frame step of an active loop
    void UpdateSkid();                  // 0x00142E70 (this=EAX): fades the skid level and re-applies pitch, volume and position to the voice at +0x18

    int           m_00;                 // +0x00
    int           m_04;                 // +0x04
    char          m_08[0x18 - 0x08];
    CSfxVoice    *m_voice;              // +0x18
    int           m_1c;                 // +0x1C
    char          m_20[0x5C - 0x20];
};

// 0x00142990 (loop on the stack, ret 4): starts the two pitched voices at +0x4C/+0x50.
struct CAmbientLoop;
void __stdcall AmbientLoopStart(CAmbientLoop *loop);
// 0x00142CD0 (loop on the stack, ret 4; p155_aud): starts one skid voice (+0x18) with a random length (+0x28).
void __stdcall AmbientLoopStartSkid(CAmbientLoop *loop);
struct CRandom;
#define g_random40FBB8 IN_OBJECT(g_soundMgr, 0x48a8, CRandom *)  // 0x0040FBB8 (inside g_soundMgr; the Int() step is inlined)

// An ambient sound slot (0x130 bytes, sixteen at CAudioGame1A90 +0xF0).
struct CAmbientSlot
{
    void Release();                     // 0x00147700 (this=EDI)
    void UpdateSlot(float level);       // 0x00146FA0 (this=EDI, ret 4, not decompiled)
    void Retire();                      // 0x00147CE0 (this=EDI): Release plus the active-slot count (g_activeAmbientSlots)
    bool Reset();                       // 0x00146DD0 (this=ESI): drops the slot's voice and defaults its parameters
    void InitTuning();                  // 0x00146A70 (this=EAX): registers the train/rails squeak tuning values once
    void UpdateVoice(float param);      // 0x00147DF0 (this=EDX, ret 4): hands the slot's car state to 0x146530
    void UpdateParamsB(float level);    // 0x00148820 (this=ESI, ret 4): re-applies position, volume and pitch to the voice at +0xC4 from the owner's speed
    void UpdateDoppler(float *pitchOut, float *gainOut, float curveGain);   // 0x001489B0 (this=EAX, ret 0xC): pitch/gain of the slot's engine curve from the closing speed
    void UpdateParamsC(float level);    // 0x001481A0 (this=ESI, ret 4): Doppler-shifted pitch and volume of the voice at +0xC8
    // 0x001486D0 (this=ECX, sound=ESI, the rest on the stack, ret 0xC; not decompiled): re-applies volume/rate to a playing squeak/rails voice
    void Func_1486D0(CSound *sound, float volume, float rate, CVoice *voice);
    void UpdateParams(float rateMul, float volMul);   // 0x00148400 (this=EAX, ret 8): re-applies position, volume and pitch to the voice at +0xC0

    int           m_00;                 // +0x00
    char          m_04[0x10 - 0x04];
    CVoice       *m_voice;              // +0x10
    char          m_14;
    unsigned char m_15;                 // +0x15
    char          m_16[2];
    float         m_level;              // +0x18
    char          m_1c[0x130 - 0x1C];
};

// 0x00147800 (driver=EAX, carId=ECX, racer=EDX, slot=ESI): hands a near traffic car to a free slot.
struct CB3TrafficVehicle;
void AssignAmbientSlot(CAmbientSlot *slot, CB3TrafficVehicle *driver, int carId, int racer);

extern int g_activeAmbientSlots;        // 0x004A1DC8

// 0x00148520 (p157_aud; sound=EAX, the rest on the stack, ret 0x18): plays a looped 3D voice for a slot.
void __stdcall AmbientPlayAt(CSound *sound, const CAmbientSlot *car, float volume, float maxDistance,
                             float minDistance, float rate, CVoice **out);

// 0x00147EA0 / 0x00147F90 (slot on the stack, ret 4): start the slot's two looped voices (+0xC0 / +0xC4).
void __stdcall AmbientSlotStartA(CAmbientSlot *slot);
void __stdcall AmbientSlotStartB(CAmbientSlot *slot);
// 0x00148080 (slot on the stack, ret 4): starts the horn voice of the slot.
void __stdcall AmbientSlotStartHorn(CAmbientSlot *slot);

// 0x00146530 (all seven on the stack, ret 0x1C, realigns the stack; not yet decompiled): per-slot voice update.
struct CVec4;
void __stdcall AmbientSlotUpdate(void *voice, float param, const CVec4 *matCol30, const CVec4 *vel, void *pos, void *owner90, int arg);

// The voice part of an ambient slot (CAmbientSlot +0x10, 0x00147828 passes &slot.m_voice).
struct CAmbientVoice
{
    bool Reset(int param20, int param38);   // 0x001464D0 (this=EDI, ret 8)

    CVoice       *m_voice;              // +0x00
    bool          m_04, m_05, m_06;     // +0x04
    char          m_07[0x20 - 0x07];
    int           m_20;                 // +0x20
    float         m_24;                 // +0x24
    float         m_28;                 // +0x28
    char          m_2c[0x34 - 0x2C];
    int           m_34;                 // +0x34 id of the voice when it was started
    int           m_38;                 // +0x38
};

// 0x001490E0 (cdecl): "<vehicle path><.h|.l>" of a vehicle's model file.
void GetVehicleModelPath(CgsID id, bool high, char *out);

// Tuning floats of the engine-voice jitter (.data, 0x003EC2EC amplitude 250, 0x003EC2F0 period 1.2,
// 0x003EC2F4 base level 0.5); used by AccumulateVoiceJitter (0x00149150).
extern float g_voiceJitterAmp;          // 0x003EC2EC
extern float g_voiceJitterPeriod;       // 0x003EC2F0
extern float g_voiceJitterBase;         // 0x003EC2F4
struct CRacer;
// Per-voice jitter record of a vehicle sound set (state+0x40 level, +0x5C and +0x61 flag bytes).
struct CVoiceJitter
{
    char          pad00[0x40];
    float         m_level;              // +0x40
    char          pad44[0x5C - 0x44];
    unsigned char m_carCounter;         // +0x5C copy of the car's counter at +0x14C8
    char          pad5D[0x61 - 0x5D];
    unsigned char m_racerFlag;          // +0x61 copy of the racer's byte at +0x11EE
};
// 0x00149150 (racer=EDI, state=ECX, acc=EBX; called from 0x149730 and 0x14A0D0).
void AccumulateVoiceJitter(CVoiceJitter *state, float *acc, CRacer *racer);
struct CEngineAudioSource;
struct CEngineAudioParams;
// 0x00149270 (not decompiled; src=EAX, slot=EDI, params=EBX; p112_aud): one step of a vehicle sound slot's engine update.
void VehicleSlotEngineStep(CEngineAudioParams *params, CVoiceJitter *slot, CEngineAudioSource *src);

// 0x00149DB0 (src=EAX, gainOut=EBX, pitchOut=EDI, slot on the stack, ret 4; called from 0x149730): the
// Doppler/distance response of a vehicle sound slot: the listener's position, facing and velocity against
// the source's give a pitch factor (*pitchOut) and a gain factor (*gainOut) through the slot's curve at
// +0x9C; both are 1 while the listener control is inactive.
class CVehicleSoundSlot;
// h2h/h4h: src is the first parameter (0x149730 sets EAX up before the two lea).
void __stdcall EngineListenerResponse(CEngineAudioSource *src, float *gainOut, float *pitchOut, CVehicleSoundSlot *slot);

// The model-file suffixes (pointers in .data, 0x003EC2D4 ".l" and 0x003EC2D8 ".h").
extern const char *g_modelSuffixLow;    // 0x003EC2D4
extern const char *g_modelSuffixHigh;   // 0x003EC2D8

// The same object as audio/audiogame.h's CAudioGame1A90 (+0x1A90 of the game audio object).
struct CAmbientSlots
{
    bool Reset();                       // 0x00145F00 (this on the stack, ret 4): clears all slots and loops
    bool IsAnyAudible();                // 0x00146480 (this=EAX)
    void ReleaseAll();                  // 0x00146280 (this=EAX)

    char          m_00[0xD0];
    bool          m_d0;                 // +0x0D0
    bool          m_d1;                 // +0x0D1
    bool          m_d2;                 // +0x0D2
    char          m_d3[0xF0 - 0xD3];
    CAmbientSlot  m_slots[16];          // +0x0F0
    CAmbientLoop  m_loops[16];          // +0x13F0
};

#endif
