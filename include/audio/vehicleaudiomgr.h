// The vehicle audio manager, the global at 0x0040E120: the engine, turbo, gear, tyre and boost sounds of the two players'
// cars and of up to five others (computer drivers, players on other consoles), and the banks of recorded engine sounds they play from.
//
// Constructors: 0x134F80 (the manager) and 0x134FE0 (its CVehicleAudioSet at +0x10).
#ifndef AUDIO_VEHICLEAUDIOMGR_H
#define AUDIO_VEHICLEAUDIOMGR_H

#include <stddef.h>
#include "core/inobject.h"
#include "core/defs.h"                  // CgsID
#include "audio/enginedecel.h"       // CEngineDecel

// The common base of the sounds of a player's car and of an AI car. It has no vtable of its own in the game.
class CVehicleSound
{
public:
    // Must stay virtual with bodies: both derived classes call them qualified. Defined in vehicleaudio.cpp.
    virtual bool Init(CgsID id, int racerSlot);             // 0x136F80 (this=ECX, ret 0xC)
    virtual void Update(int a);                     // 0x1372F0 (this=ECX, a = the racer, ret 4)
    virtual void Stop() = 0;
    virtual void Load(CgsID id) = 0;
    virtual void Release() = 0;
    virtual void Pause() = 0;
};

// Handle of a loaded sound bank file (the name sits at +0x370, 0x1C9C80's node).
struct CBankHandle
{
    char m_pad[0x370];
    char m_name[1];                     // +0x370
};

struct CEngineAudioSource;              // audio/engineaudio.h (the racer)
struct CEngineSoundCfg;                 // audio/enginesoundcfg.h
struct CPlayerChannel;                  // cg1/audioengine.h
struct CSfxVoice;

// The common base of the sets of recorded engine sounds, each from a wave dictionary of one car.
class CVehicleSoundSet
{
public:
    // 0x00148EE0 (this=ECX, ret 0x10): loads the set's bank and sounds. Must stay virtual with a body: both LoadSet
    // overrides call it qualified. Defined in vehiclesoundset.cpp.
    virtual bool LoadSet(char kind, CgsID id, int racerSlot);
    // Per-frame engine sound of `src`: the volume scale, the level of the turbo (CEngineDecel::m_level) and the scale of
    // the volume of the layers on channels.
    virtual void Update(CEngineAudioSource *src, float volume, float turboLevel, float layer) = 0;
    virtual void Unload() = 0;
    virtual void Start() = 0;
    virtual void Stop() = 0;

    bool Load(char kind, CgsID id, int racerSlot) { return CVehicleSoundSet::LoadSet(kind, id, racerSlot); }     // 0x00148EE0

    // +0x04: the compiler leaves 4 bytes free here, because of m_id
    float        m_prevParams[7];       // +0x08 last frame's CEngineAudioParams
    char         m_pad24[4];
    CgsID        m_id;                  // +0x28 the car
    CBankHandle *m_bank;                // +0x30 the bank this set plays from
    CEngineSoundCfg *m_cfg;             // +0x34 how the car's engine sound is mixed
    int          m_loadState;           // +0x38 ESoundSetState
    char         m_pad3C[4];
    float        m_shiftShakeTime;      // +0x40 how long the engine note still shakes after a change to a higher gear (0x149150)
    float        m_44;                  // +0x44 only cleared
    float        m_revClock;            // +0x48 time in the engine sound of the paused game
    float        m_offroadTime;         // +0x4C how long two wheels have been off the road (0x149270)
    float        m_offroadPeriod;       // +0x50 period of the shake that gives
    float        m_offroadPrevPeriod;   // +0x54 the one before, blended out
    float        m_offroadBlend;        // +0x58 time left of the blend
    unsigned char m_gear;               // +0x5C of the car, last frame
    bool         m_inUse;               // +0x5D taken by a vehicle sound
    bool         m_isHighDetail;        // +0x5E the bank with more recordings
    bool         m_started;             // +0x5F
    bool         m_updateStopped;                  // +0x60 the sound is not updated
    unsigned char m_boosting;           // +0x61 copy of the racer's boost flag (+0x11EE)
};
typedef char CheckLayout_CVehicleSoundSet[sizeof(CVehicleSoundSet) == 0x68 && offsetof(CVehicleSoundSet, m_bank) == 0x30 ? 1 : -1];

enum ESoundSetState                     // CVehicleSoundSet::m_loadState
{
    SOUND_SET_FREE     = 0,
    SOUND_SET_LOADING  = 2,             // the bank
    SOUND_SET_BANK_IN  = 3,
    SOUND_SET_LOADED   = 4,
    SOUND_SET_READY    = 5              // with its voices
};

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
    float           m_volume;               // +0x24
    float           m_gearVolume;       // +0x28 volume of the gear-change sound
    bool            m_inUse;            // +0x2C a vehicle sound owns this block
    unsigned char   m_kind;             // +0x2D
    char            m_pad2E[2];
    CgsID           m_id;               // +0x30 car model id this block belongs to
};
typedef char CheckSize_CVehicleAudioCfg[sizeof(CVehicleAudioCfg) == 0x38 ? 1 : -1];
extern CVehicleAudioCfg g_vehicleCfgs[6];       // 0x00479EC8

// The tyre sounds of a car, in layers for each pair of wheels, in both vehicle sounds (+0x10; vehicleaudio.cpp).
struct CSkidLayers
{
    void Stop();                        // 0x0013E4F0 (this on the stack, ret 4)
    void Clear();                       // 0x0013B480 (this=EAX): resets the layers
    bool Load();                        // 0x0013DBC0 (this on the stack, ret 4)
    void Update(const CRacer *racer);   // 0x0013DCA0 (this=EBX, racer=EDI): positions the two wheel-pair groups and updates their voices

    CSound        *m_sounds[3];         // +0x00 sounds of the generic bank (0x1C99D0)
    CSfxVoice     *m_voices[6];         // +0x0C
    union {
        int        m_state[10];         // +0x24 cleared by Load
        struct {
            float  m_slip[4];           // +0x24 smoothed slip: the left front and last wheel, then the right ones (UpdateSkidSide)
            int    m_row[6];            // +0x34
        };
    };
    char           m_pad4C[4];
    int            m_randA;             // +0x50 additive generator picking the sample start (UpdateSkidSide)
    int            m_randB;             // +0x54
    void          *m_bank;              // +0x58 generic sound bank (0x1C9C80)
    char           m_pad5C[4];
};
typedef char CheckSize_CEngineLayers[sizeof(CSkidLayers) == 0x60 ? 1 : -1];

// The sound player's voice records (inside CSoundPlayer, 0x0040B848, 0x40 bytes each) with the stack of free indices
// (0x0040DFC8) and its depth (0x0040E0C8). There are 140 records, not the 158 of this view: the channels and the levels of
// the groups stand behind them (cg1/audioengine.h, CVoiceSlotPool).
struct CVoiceRec
{
    char          pad00[0x37];
    unsigned char flags;                // +0x37 bit 0: allocated
    char          pad38[8];
};
#define g_voiceRecords IN_OBJECT(g_soundMgr, 0x538, CVoiceRec (*)[158])  // 0x0040B848
#define g_freeVoiceList IN_OBJECT(g_soundMgr, 0x2cb8, unsigned char (*)[256])  // 0x0040DFC8
#define g_numFreeVoices IN_OBJECT(g_soundMgr, 0x2db8, unsigned int *)  // 0x0040E0C8

// Per-layer constants (3 x 0x48 bytes at 0x003EC108), all tuned through the ValueDB (0x13B480; 0x13DAA0): the points of the
// curves that give volume and pitch by the slip.
struct CSkidLayerCfg
{
    CgsID id;                           // +0x00 sound looked up in the generic bank
    float m_cfg[16];                    // +0x08
};
extern CSkidLayerCfg g_skidLayerCfg[3];     // 0x003EC108
extern float g_skidEmitterForward;                     // 0x003EC208 (1.0) "Emitter Distance AT": metres that the skid sounds stand in front of the car
extern float g_skidEmitterSide;                     // 0x003EC20C (3.0) "Emitter Distance RIGHT": and to its side
struct CVec4;
// 0x0013DE10 (wheels=EAX, reversing=ECX, eight stack arguments, ret 0x20): updates the three voices of the two wheels of
// one side (side: 1 left, 0 right; state = the smoothed slip of the two).
void __stdcall UpdateSkidSide(const void *const *wheels, CSkidLayers *layers, float speed, CSfxVoice **voices,
                                const CVec4 *pos, unsigned char side, float *state, bool crashing, bool isLocalPlayer, bool reversing);
// Tuning floats of UpdateSkidSide (.data 0x003EC1E0-0x003EC220).
extern float g_slipRateLo;                      // 0x003EC1E0 (-0.4) lowest slip change per frame
extern float g_slipRateHi;                      // 0x003EC1E4 (1.0)
extern float g_skidCrashVolumeScale;                 // 0x003EC1E8 (0.5) volume scale while the car crashes
extern float g_wheelSlipScale[7];               // 0x003EC1EC (1.0 each, indexed by CWheelRec::m_skidState)
extern float g_skidPitchOffset[2];               // 0x003EC210 Hz added: 1000 on the left, -1000 on the right
extern float g_slipPositiveScale;               // 0x003EC218 (0.025)
extern float g_maxSlip;                     // 0x003EC21C (20.0) of the slip
extern float g_maxSpin;                     // 0x003EC220 (20.0) of the spin (a wheel faster than the car)
extern bool g_surroundTuned;                    // 0x004A1DC4
extern bool g_skidTuned;                        // 0x004A1DC6 the skid-layer tuning (Sound/Skids.cfg) is registered (Clear 0x13B480)
extern float g_boostLoopVolume;              // 0x00479EC0 (ValueDB, Sound/Misc.cfg)
extern int g_numVehicleCfgs;                    // 0x004A1DC0 blocks in use
extern const char *g_genericBankPath;           // 0x003EC100 ("sound\generic.awd", 0x3AD1E8)

// The sounds of a player's car (vtable 0x3AD130): engine, turbo, gear changes, tyres and boost.
class CVehicleAudio : public CVehicleSound
{
public:

    virtual bool Init(CgsID id, int racerSlot);             // 0x135F40
    virtual void Update(int a);                     // 0x136120
    virtual void Stop();                            // 0x136160
    virtual void Load(CgsID id);                    // 0x136210 (VehicleAudio/%s.cfg)
    virtual void Release();                         // 0x136460
    virtual void Pause() {}                         // 0x20CD0 (the empty function that others share)

    // Non-virtual code shared with CVehicleAudioAI (vehicleaudio.cpp).
    void UpdateCommon(CRacer *racer) { CVehicleSound::Update((int)racer); }     // 0x1372F0: CVehicleSound::Update
    bool InitCommon(CgsID id, int racerSlot) { return CVehicleSound::Init(id, racerSlot); }     // 0x136F80: CVehicleSound::Init
    void ResetState();                              // 0x136DA0 (this=ESI): clears the fields, registers the boost volumes once
    void FindConfig(CgsID id);                      // 0x1371A0 (this=ECX, ret 8): picks the tuning block
    void UpdateRoadNoise(CRacer *racer);               // 0x136610 (racer=EAX, this on the stack, ret 4)
    void UpdateGearSound(CRacer *racer);            // 0x136C50 (this=EBX, racer on the stack, ret 4)
    // Must stay static (racer in EAX, the sound object in ECX / EBX).
    static void UpdateBoostOut(CVehicleAudio *va, CRacer *racer);     // 0x137D90
    static void UpdateHorn(CVehicleAudio *va, CRacer *racer);     // 0x137E20

    char               pad04[4];
    CVehicleSoundSlot *m_slot;                      // +0x08 (a g_vehicleAudioMgr.m_slots entry)
    char               pad0C[4];
    CSkidLayers      m_layers;                    // +0x10
    CVehicleAudioCfg  *m_cfg;                       // +0x70 ValueDB block (0x479EC8 + n * 0x38)
    CSfxVoice         *m_boostLoopVoice;                    // +0x74
    CSfxVoice         *m_boostFireVoice;                    // +0x78
    CSfxVoice         *m_unusedVoice;               // +0x7C cleared with its neighbours, no reader found
    CSfxVoice         *m_boostOutVoice;                    // +0x80
    CSfxVoice         *m_hornVoice;                    // +0x84
    int                m_id88;                      // +0x88
    int                m_boostOutId;                       // +0x8C id of m_boostOutVoice
    int                m_boostLoopId;                       // +0x90 id of m_boostLoopVoice
    float              m_boostFade;                      // +0x94
    float              m_boostSoundEnd;                     // +0x98
    float              m_boostInGain;                      // +0x9C
    CSound            *m_hornSound;                    // +0xA0
    CSound            *m_boostLoopSound;                   // +0xA4
    CSound            *m_boostFireSound;                   // +0xA8
    CSound            *m_boostInSound;                   // +0xAC
    CSound            *m_boostOutSound;                   // +0xB0
    char               padB4[4];
    char               padB8[4];
    int                m_bc;                        // +0xBC no reader found
    char               padC0[4];
    bool               m_boostInReady;                        // +0xC4
    bool               m_inUse;                     // +0xC5 a racer has claimed it (CB3PlayerCar::PrepareSound)
    unsigned char      m_kind;                      // +0xC6
    bool               m_registered;                // +0xC7
    char               m_cfgPath[0x148 - 0xC8];     // +0xC8
    int                m_prevGear;                  // +0x148 racer's gear counter last frame
    CEngineDecel       m_decel;                     // +0x14C
    CVoice            *m_voices[4];                 // +0x164
    int                m_surfaceRows[4];                    // +0x174 the surface row (CVehicleAudioSet::m_row) that each voice plays
    float              m_smooth[2];                 // +0x184 smoothed slip (UpdateRoadNoise): kept, but nothing uses it
    CSound            *m_gearSound;                  // +0x18C
    CVoice            *m_gearVoice;                  // +0x190
    int                m_gearVoiceId;                     // +0x194
    bool               m_gearVolumeRaised;              // +0x198 for surround sound (Init)
    char               pad199[0x1A0 - 0x199];
};
typedef char CheckSize_CVehicleAudio[sizeof(CVehicleAudio) == 0x1A0 ? 1 : -1];

// Parts of CVehicleSound::Update.
// 0x00137460 (va and racer on the stack, ret 8).
void __stdcall StartBoostSound(CVehicleAudio *va, CRacer *racer);
// 0x00137600 (racer=EAX, va on the stack, ret 4): the last part of 0x137460.
void __stdcall PlayBoostIn(CRacer *racer, CVehicleAudio *va);
// 0x00137AF0 (racer=ECX, va=ESI).
void UpdateBoostSound(CRacer *racer, CVehicleAudio *va);
// 0x00137950 (this=ECX is the racer, va on the stack, ret 4).
struct CRacerSound { void StopBoostSound(CVehicleAudio *va); };
// Boost volumes registered with the ValueDB by CVehicleAudio::ResetState (0x136DA0).
extern bool  g_boostVolumesRegistered;  // 0x004A1DC5
extern float g_boostVolume;             // 0x0047A024
extern float g_boostReadyVolume;        // 0x0047A01C
extern float g_boostInVolume;           // 0x0047A030
extern float g_boostOutVolume;          // 0x00479EC4
extern float g_boostChainVolume;        // 0x0047A028
extern float g_aiBoostInVolume;         // 0x0047A02C
extern float g_aiBoostLoopVolume;       // 0x0047A018
extern const char *g_miscSoundCfgPath;  // 0x003EC080 "../export/ValueDB/Sound/Misc.cfg" (not audio/trafficaudio's g_boostCfgPath 0x3EC284)
extern const char *g_boostGroupA;       // 0x003EC084 (ValueDB group of "Boost Volume")
extern const char *g_boostGroupB;       // 0x003EC088 (ValueDB group of the other boost volumes)
extern float g_aiBoostOutVolume;             // 0x0047A020 (meant for "BoostOut" of the other cars, which is never played: StopBoostSound)

// The sounds of the car of a computer driver or of a player on another console (vtable 0x3AD15C; vehicleaudioai.cpp): like a
// local player's without the gears and turbo, plus two loops that sound while the car flies through the air.
class CVehicleAudioAI : public CVehicleSound
{
public:

    virtual bool Init(CgsID id, int racerSlot);             // 0x1357E0
    virtual void Update(int a);                     // 0x135900 (a = the racer)
    virtual void Stop();                            // 0x135A40
    virtual void Load(CgsID id);                    // 0x135B40 (VehicleAudioAI/%s.cfg)
    virtual void Release();                         // 0x135BC0
    virtual void Pause();                           // 0x135AE0

    // 0x1372F0 / 0x136F80: the base's.
    void UpdateCommon(CRacer *racer) { CVehicleSound::Update((int)racer); }
    bool InitCommon(CgsID id, int racerSlot) { return CVehicleSound::Init(id, racerSlot); }
    void StopFlightVoices();                                // 0x135C20 (this=EAX)
    void StartFlightVoices();                               // 0x135C80 (this on the stack, ret 4)
    void UpdateFlightVoices(CRacer *racer);                 // 0x135DC0 (this=ESI, racer=EAX)

    char               pad04[4];
    CVehicleSoundSlot *m_slot;                      // +0x08 (a g_vehicleAudioMgr.m_slots entry)
    char               pad0C[4];
    CSkidLayers      m_layers;                    // +0x10
    void              *m_cfg;                       // +0x70 ValueDB block
    char               pad74[0xC0 - 0x74];
    int                m_player;                    // +0xC0 index in the manager's list
    char               padC4;
    bool               m_inUse;                     // +0xC5 as in CVehicleAudio
    char               padC6;
    bool               m_registered;                // +0xC7
    char               m_cfgPath[0x148 - 0xC8];     // +0xC8
    int                m_airFrames;                // +0x148 frames the car has been in the air
    void              *m_bank;                      // +0x14C sound/generic.awd
    CSound            *m_flightSounds[2];             // +0x150
    CVoice            *m_flightVoices[2];             // +0x158
    int                m_flightIds[2];                // +0x160
};
typedef char CheckSize_CVehicleAudioAI[sizeof(CVehicleAudioAI) == 0x168 ? 1 : -1];

// The manager's own sound set, from a wave dictionary ("%swd").
class CVehicleSoundBank : public CVehicleSoundSet  // vtable 0x3AD148
{
public:

    virtual bool LoadSet(char kind, CgsID id, int racerSlot);   // 0x149510
    virtual void Update(CEngineAudioSource *src, float volume, float turboLevel, float layer);   // 0x149730
    virtual void Unload();                          // 0x149A10
    virtual void Start();                            // 0x149B30
    virtual void Stop();                         // 0x149CC0

    CPlayerChannel *m_channels[4];      // +0x68 for the layers of the kind LAYER_CHANNEL
    char            m_pad78[0x98 - 0x78];
    CSfxVoice      *m_voice;            // +0x98 for the one of the kind LAYER_VOICE
    float           m_curve[11];        // +0x9C audio/trafficaudio.h's CSoundCurve
};
typedef char CheckSize_CVehicleSoundBank[sizeof(CVehicleSoundBank) == 0xC8 ? 1 : -1];

// One of the five sound sets that cars take while they need them.
class CVehicleSoundSlot : public CVehicleSoundSet  // vtable 0x3AD190
{
public:

    virtual bool LoadSet(char kind, CgsID id, int racerSlot);   // 0x149FE0
    virtual void Update(CEngineAudioSource *src, float volume, float turboLevel, float layer);   // 0x14A0D0
    virtual void Unload();                          // 0x14A200
    virtual void Start();                            // 0x14A2D0
    virtual void Stop();                         // 0x14A3E0

    CSfxVoice *m_voices[4];                                      // +0x68 one per layer
    char m_pad78[0x98 - 0x78];
    CSfxVoice *m_secondVoices[4];                                // +0x98 a second set, when m_hasSecondVoices
    char m_padA8[0xC8 - 0xA8];
    bool m_hasSecondVoices;                                      // +0xC8 (cleared by CVehicleSoundBanks::Init 0x14A490)
    char m_padC9[0xD0 - 0xC9];
};
typedef char CheckSize_CVehicleSoundSlot[sizeof(CVehicleSoundSlot) == 0xD0 ? 1 : -1];

// The volume and pitch of the road noise by the speed, for each surface (UpdateRoadNoise; 10 rows; 0x40E130 and 0x40E220).
struct CRoadNoiseCurves
{
    float m_lo[10];                     // speed at which the curve starts
    float m_hi[10];                     // speed at which it ends
    float m_volLo[10];
    float m_volHi[10];
    float m_pitchLo[10];
    float m_pitchHi[10];
};
typedef char CheckSize_CEngineSurfaceCurves[sizeof(CRoadNoiseCurves) == 0xF0 ? 1 : -1];

// Debug record of the four road-noise voices of UpdateRoadNoise (0x479DA0, 0x120 bytes).
struct CRoadNoiseDebug
{
    float m_freq[4];                    // +0x00
    char  m_name[4][0x40];              // +0x10 "[sound name]"
    float m_volume[4];                  // +0x110
};
extern CRoadNoiseDebug g_roadNoiseDebug;    // 0x00479DA0
extern float g_roadNoiseStepForward;               // 0x003EC074 (5.5)
extern float g_roadNoiseStepSide;                 // 0x003EC078 (5.5)
extern const CgsID g_roadNoiseSoundIds[];          // 0x0039BBF8 (8 bytes each, indexed by wheel kind)

// The rows of CRoadNoiseCurves; named after their groups in Sound/Surface.cfg (CVehicleAudioSet::Init).
enum ERoadNoiseRow
{
    NOISEROW_NONE           = 0,
    NOISEROW_TARMAC         = 1,
    NOISEROW_CONCRETE       = 2,
    NOISEROW_OFFLINE_TARMAC = 3,        // no surface uses it
    NOISEROW_GRAVEL         = 4,
    NOISEROW_PAVEMENT       = 5,
    NOISEROW_SNOW           = 6,
    NOISEROW_OFFLINE_GRAVEL = 7,        // no surface uses it
    NOISEROW_METAL          = 8,
    NOISEROW_WOOD           = 9
};

// The sounds of all cars, at manager+0x10 (constructor 0x134FE0).
struct CVehicleAudioSet
{
    CRoadNoiseCurves m_curves[2];               // +0x000 (0x40E130, 0x40E220): of the tarmac voices and of the surface's own
    float           m_whooshPitch[2];               // +0x1E0 (0x40E310) per local player: the whoosh of the scenery is this plus 1 high
    signed char     m_row[0x28];                   // +0x1E8 (0x40E318) row of m_curves (NOISEROW_) for each kind of surface under a wheel (SURFACE_)
    CVehicleAudio   m_player[2];                    // +0x210, stride 0x1A0
    CVehicleAudioAI m_ai[5];                        // +0x550, stride 0x168
    char            m_pad1[0xC60 - 0xC58];

    CVehicleAudioSet();
    void Init();                                    // 0x137F50 (this=EDI; registers Sound/Surface.cfg)
};

// The first part of CAudioGame (audio/audiogame.h) under a name of its own: the sounds of the racers' cars.
struct CVehicleAudioMgr
{
    unsigned int      m_groupMask;      // +0x00 (CAudioGame::m_groupMask)
    int               m_prepareStage;   // +0x04 (CAudioGame::m_prepareStage) LOADSTEP_READY once the sounds are loaded
    int               m_numListeners;                       // +0x08 (app/racetask.h's g_audioNumPlayers)
    float             m_engineDuckTime;             // +0x0C the engines are quieter until this time (g_engineDuckTime)
    CVehicleAudioSet  m_set;                      // +0x10
    CVehicleSoundBank m_bank;                       // +0xC70
    CVehicleSoundSlot m_slots[5];                   // +0xD38, stride 0xD0

    CVehicleAudioMgr();
    void UpdateGameAudio();                             // 0x13EF40 (this=EAX)
};

typedef char CheckSize_CVehicleAudioMgr[sizeof(CVehicleAudioMgr) == 0x1148 ? 1 : -1];
// The one instance is g_soundMgr.m_vehicleAudio (audio/soundmgr.h); g_vehicleAudioMgr names it (core/inobject.h).
// 0x0013B270 (set=stack, ret 4): updates every racer's engine voice and drives its sound slot (set = &g_vehicleAudioMgr.m_set).
void __stdcall UpdateRacerSounds(CVehicleAudioSet *set);
extern float g_vehicleSoundTwoPlayerHighDetail;       // 0x003EC0C0 split screen: volume of a car with the bank of high detail
extern float g_vehicleSoundTwoPlayerLowDetail;      // 0x003EC0C4 and of the others
extern float g_vehicleSoundCfgVolume;           // 0x003EC0CC
extern float g_vehicleSoundSpeedLow;            // 0x003EC0D0
extern float g_vehicleSoundSpeedHigh;           // 0x003EC0D4
extern float g_vehicleSoundLayerMin;            // 0x003EC0D8

#endif
