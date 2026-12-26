// Vehicle audio manager: the global at 0x0040E120 that owns every vehicle sound object
// (config/vtables.csv V282-V287; docs/research/classes.md section 3).
//
// Layout from the constructors 0x134F80 (container, this in ESI) and 0x134FE0 (the
// sub-object at +0x10, this in EAX). Class sizes are the array strides. Virtual method names
// are placeholders: only the argument bytes per slot are known (interfaces I16 and I17).
#ifndef AUDIO_VEHICLEAUDIOMGR_H
#define AUDIO_VEHICLEAUDIOMGR_H

#include "core/inobject.h"
#include "core/defs.h"                  // CgsID
#include "audio/enginedecel.h"       // CEngineDecel

// Interface shared by the engine sounds (I16: arg bytes 12/4/0/8/0/0). Never emitted: the
// constructors are inlined and the base vtable store is dead.
class CVehicleSound
{
public:
    // Slots 0 and 1 are this base's own overrides, called qualified by both derived classes (esc56 rule;
    // the base is never instantiated). Defined in vehicleaudio.cpp.
    virtual bool Init(CgsID id, int c);             // 0x136F80 (this=ECX, ret 0xC; was InitCommon)
    virtual void Update(int a);                     // 0x1372F0 (this=ECX, a = the racer, ret 4; was UpdateCommon)
    virtual void Stop() = 0;
    virtual void Load(CgsID id) = 0;
    virtual void Release() = 0;
    virtual void Pause() = 0;
};

// Interface shared by the wave-dictionary sound sets (I17: 16/16/0/0/0).
// Handle of a loaded sound bank file (the name sits at +0x370, 0x1C9C80's node).
struct CBankHandle
{
    char m_pad[0x370];
    char m_name[1];                     // +0x370
};

struct CEngineAudioSource;              // audio/engineaudio.h (the racer)

class CVehicleSoundSet
{
public:
    // 0x00148EE0 (this=ECX, ret 0x10): this base's own slot 0, loads the set's bank and sounds; both Play
    // overrides call it qualified (esc56 rule; the base is never instantiated). Defined in audio_014.cpp.
    virtual bool Play(char kind, CgsID id, int c);
    // Per-frame engine sound of `src`: the volume scale, the engine load and the layer (emitter) scale.
    virtual void Set(CEngineAudioSource *src, float volume, float load, float layer) = 0;
    virtual void Update() = 0;
    virtual void Stop() = 0;
    virtual void Release() = 0;

    bool Load(char kind, CgsID id, int c) { return CVehicleSoundSet::Play(kind, id, c); }     // 0x00148EE0

    char         m_pad04[0x30 - 4];
    CBankHandle *m_bank;                // +0x30 the bank this set plays from
    char         m_pad34[0x5D - 0x34];
    bool         m_inUse;               // +0x5D taken by a vehicle sound
};

// Player-car engine/turbo sound (vtable 0x3AD130, 6 slots, I16: 12/4/0/8/0/0).
struct CRacer;
struct CVoice;
struct CSound;
struct CSfxVoice;
class CVehicleSoundSlot;
// Per-model tuning block (0x479EC8 + n * 0x38, ValueDB 'VehicleAudio'); starts with the
// deceleration constants.
struct CVehicleAudioCfg
{
    CEngineDecelCfg m_decel;            // +0x00
    float           m_24;               // +0x24
    float           m_gearVolume;       // +0x28 volume of the gear-change sound
    bool            m_inUse;            // +0x2C a vehicle sound owns this block
    unsigned char   m_kind;             // +0x2D
    char            m_pad2E[2];
    CgsID           m_id;               // +0x30 car model id this block belongs to
};
typedef char CheckSize_CVehicleAudioCfg[sizeof(CVehicleAudioCfg) == 0x38 ? 1 : -1];
extern CVehicleAudioCfg g_vehicleCfgs[6];       // 0x00479EC8

// Engine sound layers shared by both vehicle sounds (+0x10; vehicleaudio.cpp).
struct CEngineLayers
{
    void Stop();                        // 0x0013E4F0 (this on the stack, ret 4)
    void Clear();                       // 0x0013B480 (this=EAX; not decompiled): resets the layers
    bool Load();                        // 0x0013DBC0 (this on the stack, ret 4)
    void Update(const CRacer *racer);   // 0x0013DCA0 (this=EBX, racer=EDI): positions the two wheel-pair groups and updates their voices

    CSound        *m_sounds[3];         // +0x00 sounds of the generic bank (0x1C99D0)
    CSfxVoice     *m_voices[6];         // +0x0C
    union {
        int        m_state[10];         // +0x24 cleared by Load
        struct {
            float  m_slip[4];           // +0x24 smoothed wheel slip of the two wheel-pair groups (UpdateLayerGroup)
            int    m_row[6];            // +0x34
        };
    };
    char           m_pad4C[4];
    int            m_randA;             // +0x50 additive generator picking the sample start (UpdateLayerGroup)
    int            m_randB;             // +0x54
    void          *m_bank;              // +0x58 generic sound bank (0x1C9C80)
    char           m_pad5C[4];
};
typedef char CheckSize_CEngineLayers[sizeof(CEngineLayers) == 0x60 ? 1 : -1];

// The sound player's pool of voice records (inside CSoundPlayer, 0x0040B848, 158 records of 0x40
// bytes) with the stack of free indices (0x0040DFC8) and its depth (0x0040E0C8).
struct CVoiceRec
{
    char          pad00[0x37];
    unsigned char flags;                // +0x37 bit 0: allocated
    char          pad38[8];
};
#define g_voiceRecords IN_OBJECT(g_soundMgr, 0x538, CVoiceRec (*)[158])  // 0x0040B848
#define g_freeVoiceList IN_OBJECT(g_soundMgr, 0x2cb8, unsigned char (*)[256])  // 0x0040DFC8
#define g_numFreeVoices IN_OBJECT(g_soundMgr, 0x2db8, unsigned int *)  // 0x0040E0C8

// Per-layer constants (3 x 0x48 bytes at 0x003EC108; the first two floats of the tail are tuned
// through the ValueDB, 0x13DAA0).
struct CEngineLayerCfg
{
    CgsID id;                           // +0x00 sound looked up in the generic bank
    float m_cfg[16];                    // +0x08 (q16x: floats, as the table in vehicleaudio.cpp has them)
};
extern CEngineLayerCfg g_engineLayerCfg[3];     // 0x003EC108
extern float g_layerScaleA;                     // 0x003EC208 (1.0)
extern float g_layerScaleB;                     // 0x003EC20C (3.0)
struct CVec4;
// 0x0013DE10 (wheels=EAX, grounded=ECX, eight stack arguments, ret 0x20): updates the
// voices of one wheel pair (layers=a1 ... a3 = first voice of the group, a6 = its two state words).
void __stdcall UpdateLayerGroup(const void *const *wheels, CEngineLayers *layers, float carField, CSfxVoice **voices,
                                const CVec4 *pos, unsigned char side, float *state, bool human, bool noKind, bool grounded);
// Tuning floats of UpdateLayerGroup (.data 0x003EC1E0-0x003EC220).
extern float g_slipRateLo;                      // 0x003EC1E0 (-0.4) lowest slip change per frame
extern float g_slipRateHi;                      // 0x003EC1E4 (1.0)
extern float g_humanLayerScale;                 // 0x003EC1E8 (0.5) volume scale on a human car
extern float g_wheelSlipScale[7];               // 0x003EC1EC (1.0 each, indexed by the wheel's +0x78 surface)
extern float g_layerPitchBase[2];               // 0x003EC210 (1000.0 for side 1, -1000.0 for side 0)
extern float g_slipPositiveScale;               // 0x003EC218 (0.025)
extern float g_slipLimitHi;                     // 0x003EC21C (20.0)
extern float g_slipLimitLo;                     // 0x003EC220 (20.0)
extern bool g_surroundTuned;                    // 0x004A1DC4
extern bool g_skidTuned;                        // 0x004A1DC6 the skid-layer tuning (Sound/Skids.cfg) is registered (Clear 0x13B480)
extern float g_vehicleTuned479EC0;              // 0x00479EC0 (ValueDB, Sound/Misc.cfg)
extern int g_numVehicleCfgs;                    // 0x004A1DC0 blocks in use     // 0x003EC108
extern const char *g_genericBankPath;           // 0x003EC100 ("sound\generic.awd", 0x3AD1E8)

class CVehicleAudio : public CVehicleSound
{
public:

    virtual bool Init(CgsID id, int c);             // 0x135F40
    virtual void Update(int a);                     // 0x136120
    virtual void Stop();                            // 0x136160
    virtual void Load(CgsID id);                    // 0x136210 (VehicleAudio/%s.cfg)
    virtual void Release();                         // 0x136460
    virtual void Pause() {}                         // 0x20CD0 (ICF-folded empty body)

    // Non-virtual code shared with CVehicleAudioAI (vehicleaudio.cpp).
    void UpdateCommon(CRacer *racer) { CVehicleSound::Update((int)racer); }     // 0x1372F0: CVehicleSound::Update
    bool InitCommon(CgsID id, int c) { return CVehicleSound::Init(id, c); }     // 0x136F80: CVehicleSound::Init
    void ResetState();                              // 0x136DA0 (this=ESI): clears the fields, registers the boost volumes once
    void FindConfig(CgsID id);                      // 0x1371A0 (this=ECX, ret 8): picks the tuning block
    void UpdateEngine(CRacer *racer);               // 0x136610 (racer=EAX, this on the stack, ret 4)
    void UpdateGearSound(CRacer *racer);            // 0x136C50 (this=EBX, racer on the stack, ret 4)
    // Free-function shape: racer first (EAX), the sound object second (ECX / EBX).
    static void UpdateVoiceC(CVehicleAudio *va, CRacer *racer);     // 0x137D90
    static void UpdateVoiceD(CVehicleAudio *va, CRacer *racer);     // 0x137E20

    char               pad04[4];
    CVehicleSoundSlot *m_slot;                      // +0x08 (a g_vehicleAudioMgr.m_slots entry)
    char               pad0C[4];
    CEngineLayers      m_layers;                    // +0x10
    CVehicleAudioCfg  *m_cfg;                       // +0x70 ValueDB block (0x479EC8 + n * 0x38)
    CSfxVoice         *m_voiceA;                    // +0x74
    CSfxVoice         *m_voiceB;                    // +0x78
    int                m_7c;                        // +0x7C
    CSfxVoice         *m_voiceC;                    // +0x80
    CSfxVoice         *m_voiceD;                    // +0x84
    int                m_id88;                      // +0x88
    int                m_idC;                       // +0x8C id of m_voiceC
    int                m_idA;                       // +0x90 id of m_voiceA
    float              m_fade;                      // +0x94
    float              m_timer;                     // +0x98
    float              m_gain;                      // +0x9C
    CSound            *m_soundD;                    // +0xA0
    CSound            *m_soundA4;                   // +0xA4
    CSound            *m_soundA8;                   // +0xA8
    CSound            *m_soundAC;                   // +0xAC
    CSound            *m_soundB0;                   // +0xB0
    char               padB4[4];
    char               padB8[4];
    int                m_bc;                        // +0xBC
    char               padC0[4];
    bool               m_c4;                        // +0xC4
    bool               m_c5;                        // +0xC5
    unsigned char      m_kind;                      // +0xC6
    bool               m_registered;                // +0xC7
    char               m_cfgPath[0x148 - 0xC8];     // +0xC8
    int                m_prevGear;                  // +0x148 racer's gear counter last frame
    CEngineDecel       m_decel;                     // +0x14C
    CVoice            *m_voices[4];                 // +0x164
    int                m_ids[4];                    // +0x174
    float              m_smooth[2];                 // +0x184 smoothed slip of the first two wheels (UpdateEngine)
    CSound            *m_sound18C;                  // +0x18C
    CVoice            *m_voice190;                  // +0x190
    int                m_id194;                     // +0x194
    bool               m_boostBoosted;              // +0x198
    char               pad199[0x1A0 - 0x199];
};
typedef char CheckSize_CVehicleAudio[sizeof(CVehicleAudio) == 0x1A0 ? 1 : -1];

// Helpers of CVehicleAudio::UpdateCommon in the same module, not yet decompiled.
// 0x00137460 (va and racer on the stack, ret 8).
void __stdcall VehicleAudioFunc137460(CVehicleAudio *va, CRacer *racer);
// 0x00137600 (racer=EAX, va on the stack, ret 4; p155_aud, not decompiled): the tail of 0x137460.
void __stdcall VehicleAudioFunc137600(CRacer *racer, CVehicleAudio *va);
// 0x00137AF0 (racer=ECX, va=ESI, realigns the stack).
void VehicleAudioFunc137AF0(CRacer *racer, CVehicleAudio *va);
// 0x00137950 (this=ECX is the racer, va on the stack, ret 4).
struct CRacerSound { void Func137950(CVehicleAudio *va); };
// Boost volumes registered with the ValueDB by CVehicleAudio::ResetState (0x136DA0), p164_aud.
extern bool  g_boostVolumesRegistered;  // 0x004A1DC5
extern float g_boostVolume;             // 0x0047A024
extern float g_boostReadyVolume;        // 0x0047A01C
extern float g_boostInVolume;           // 0x0047A030
extern float g_boostOutVolume;          // 0x00479EC4
extern float g_boostChainVolume;        // 0x0047A028
extern float g_aiBoostInVolume;         // 0x0047A02C
extern float g_aiBoostLoopVolume;       // 0x0047A018
extern const char *g_miscSoundCfgPath;  // 0x003EC080 "../export/ValueDB/Sound/Misc.cfg" (not audio_014's g_boostCfgPath 0x3EC284)
extern const char *g_boostGroupA;       // 0x003EC084 (ValueDB group of "Boost Volume")
extern const char *g_boostGroupB;       // 0x003EC088 (ValueDB group of the other boost volumes)
extern float g_audio47A020;             // 0x0047A020 (volume of the timed loop on a non-player racer; p155_aud)

// AI-car engine sound (vtable 0x3AD15C, 6 slots, I16). Code: vehicleaudioai.cpp. It shares
// non-virtual code with CVehicleAudio (0x136F80 init, 0x1372F0 update, 0x13E4F0); those are
// declared here as members until vehicleaudio.cpp gives them a common base.
class CVehicleAudioAI : public CVehicleSound
{
public:

    virtual bool Init(CgsID id, int c);             // 0x1357E0
    virtual void Update(int a);                     // 0x135900 (a = the racer)
    virtual void Stop();                            // 0x135A40
    virtual void Load(CgsID id);                    // 0x135B40 (VehicleAudioAI/%s.cfg)
    virtual void Release();                         // 0x135BC0
    virtual void Pause();                           // 0x135AE0

    // 0x1372F0 / 0x136F80: CVehicleAudio's code, called on this object (esc54: forwarders, so the
    // final link resolves them to the one definition without an alias).
    void UpdateCommon(CRacer *racer) { CVehicleSound::Update((int)racer); }
    bool InitCommon(CgsID id, int c) { return CVehicleSound::Init(id, c); }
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

    virtual bool Play(char kind, CgsID id, int c);   // 0x149510
    virtual void Set(CEngineAudioSource *src, float volume, float load, float layer);   // 0x149730
    virtual void Update();                          // 0x149A10
    virtual void Stop();                            // 0x149B30
    virtual void Release();                         // 0x149CC0

    char m_data[0xC8 - 0x60];
};

class CVehicleSoundSlot : public CVehicleSoundSet  // vtable 0x3AD190
{
public:

    virtual bool Play(char kind, CgsID id, int c);   // 0x149FE0
    virtual void Set(CEngineAudioSource *src, float volume, float load, float layer);   // 0x14A0D0
    virtual void Update();                          // 0x14A200
    virtual void Stop();                            // 0x14A2D0
    virtual void Release();                         // 0x14A3E0

    char m_pad60[0xC8 - 0x60];
    bool m_c8;                                      // +0xC8 (cleared by CVehicleSoundBanks::Init 0x14A490)
    char m_padC9[0xD0 - 0xC9];
};
typedef char CheckSize_CVehicleSoundSlot[sizeof(CVehicleSoundSlot) == 0xD0 ? 1 : -1];

// Per-surface response curves of UpdateEngine (10 rows each; 0x40E130 and 0x40E220).
struct CEngineSurfaceCurves
{
    float m_lo[10];                     // speed at which the curve starts
    float m_hi[10];                     // speed at which it ends
    float m_volLo[10];
    float m_volHi[10];
    float m_pitchLo[10];
    float m_pitchHi[10];
};
typedef char CheckSize_CEngineSurfaceCurves[sizeof(CEngineSurfaceCurves) == 0xF0 ? 1 : -1];

// Debug record of the four engine-sound voices of UpdateEngine (0x479DA0, 0x120 bytes).
struct CEngineSoundDebug
{
    float m_freq[4];                    // +0x00
    char  m_name[4][0x40];              // +0x10 "[sound name]"
    float m_volume[4];                  // +0x110
};
extern CEngineSoundDebug g_engineSoundDebug;    // 0x00479DA0
extern float g_engineStepForward;               // 0x003EC074 (5.5)
extern float g_engineStepRight;                 // 0x003EC078 (5.5)
extern const CgsID g_engineSoundIds[];          // 0x0039BBF8 (8 bytes each, indexed by wheel kind)

// Sub-object at manager+0x10 (out-of-line constructor 0x134FE0).
struct CVehicleAudioSet
{
    CEngineSurfaceCurves m_curves[2];               // +0x000 (0x40E130, 0x40E220): wheels 0/1 and 2/3 of UpdateEngine
    char            m_pad1E0[8];
    signed char     m_row[0x28];                    // +0x1E8 (0x40E318) surface row per wheel kind
    CVehicleAudio   m_player[2];                    // +0x210, stride 0x1A0
    CVehicleAudioAI m_ai[5];                        // +0x550, stride 0x168
    char            m_pad1[0xC60 - 0xC58];

    CVehicleAudioSet();
    void Init();                                    // 0x137F50 (this=EDI; registers Sound/Surface.cfg)
};

struct CVehicleAudioMgr
{
    char              m_pad0[8];
    int               m_08;                         // +0x08 (app/racetask.h's g_40E128)
    float             m_engineDuckTime;             // +0x0C the count cue may retrigger after this time (g_engineDuckTime)
    CVehicleAudioSet  m_set;                      // +0x10
    CVehicleSoundBank m_bank;                       // +0xC70
    CVehicleSoundSlot m_slots[5];                   // +0xD38, stride 0xD0

    CVehicleAudioMgr();
    void Func_13EF40();                             // 0x13EF40 (this=EAX; p79)
};

typedef char CheckSize_CVehicleAudioMgr[sizeof(CVehicleAudioMgr) == 0x1148 ? 1 : -1];
// The one instance is g_soundMgr.m_vehicleAudio (audio/soundmgr.h); g_vehicleAudioMgr names it (core/inobject.h).
// 0x0013B270 (set=stack, ret 4): updates every racer's engine voice and drives its sound slot (set = &g_vehicleAudioMgr.m_set).
void __stdcall UpdateRacerSounds(CVehicleAudioSet *set);
extern float g_vehicleSoundTwoPlayerSelf;       // 0x003EC0C0
extern float g_vehicleSoundTwoPlayerOther;      // 0x003EC0C4
extern float g_vehicleSoundCfgVolume;           // 0x003EC0CC
extern float g_vehicleSoundSpeedLow;            // 0x003EC0D0
extern float g_vehicleSoundSpeedHigh;           // 0x003EC0D4
extern float g_vehicleSoundLayerMin;            // 0x003EC0D8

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
