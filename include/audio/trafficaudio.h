// The sounds of the traffic (src/audio/trafficaudio.cpp): ambient slots, one per near traffic car, and the loops of the wrecks
// that slide; also a view of a vehicle's sound bank. They are views of the parts audio/audiogame.h leaves unnamed.
#ifndef AUDIO_TRAFFICAUDIO_H
#define AUDIO_TRAFFICAUDIO_H

#include "core/inobject.h"
#include "audio/audiogame.h"
#include "audio/soundparams.h"
#include "assets/idlist.h"
#include "core/vec4.h"

struct CPoolCar;                        // vehicle/poolcar.h
struct CB3TrafficVehicle;               // traffic/trafficcar.h

// A bank of sounds from a wave dictionary (0xC8 bytes; CVehicleSoundBanks +0x08 and the first
// 0xC8 bytes of each of the five CVehicleSoundSlots). The data of vehicleaudiomgr.h's
// CVehicleSoundSet / CVehicleSoundBank.
struct CWaveBank
{
    void Init();                        // 0x00148C10 (this=EAX)

    char  m_pad00[8];
    float m_prevParams[7];                      // +0x08..0x20 zeroed by Init
    char  m_pad24[0x30 - 0x24];
    int   m_bank, m_cfg, m_loadState, m_3c;       // zeroed by Init; m_3c has no reader found
    char  m_pad40[0x5D - 0x40];
    char  m_inUse;                         // +0x5D (zeroed by Init)
    bool m_isHighDetail;                          // +0x5E
    bool m_started;                        // +0x5F these three as in CVehicleSoundSet; Init clears the first two
    bool m_updateStopped;                  // +0x60
    unsigned char m_boosting;              // +0x61
    char m_pad62[0x98 - 0x62];
    int  m_voice;                          // +0x98
    char m_pad9C[0xC8 - 0x9C];
};
typedef char CheckSize_CWaveBank[sizeof(CWaveBank) == 0xC8 ? 1 : -1];

// The five slots at CVehicleSoundBanks +0xD0 (stride 0xD0) are audio/vehicleaudiomgr.h's
// CVehicleSoundSlot (vtable 0x3AD190; g_vehicleAudioMgr.m_slots): CWaveBank overlays their first
// 0xC8 bytes, the vptr included.

// How loud and how high an engine or a traffic car sounds by its distance and speed (used by 0x1489B0 / 0x149DB0).
struct CSoundCurve
{
    // 0x00143190 (this=ESI, distance=XMM0, speed on the stack, ret 4): the volume. Blends three gains by the distance (a falloff
    // raised to the powers m_midSquarings / m_nearSquarings by repeated squaring) and the speed (a ramp over m_maxSpeed).
    float Eval(float distance, float speed);
    // 0x001432A0 (this=EDX, speed=XMM0, distance on the stack, ret 4): the pitch.
    float EvalPitch(float speed, float distance);

    float m_pitchBase;                         // +0x00 (EvalPitch)
    float m_pitchSpeedScale;                         // +0x04 (EvalPitch)
    float m_level;                         // +0x08 0..1 from the caller; scales the near part and the pitch
    float m_maxDistance;                         // +0x0C metres; silent from here on
    float m_maxSpeed;                         // +0x10 (Eval) miles per hour for a traffic car; an engine is compared in m/s
    float m_pitchMaxSpeed;                         // +0x14 (EvalPitch)
    float m_idleGain;                         // +0x18 at rest
    float m_midGain;                         // +0x1C at m_maxSpeed
    float m_nearGain;                         // +0x20 at m_maxSpeed, by m_level, heard only from near
    int   m_midSquarings;                         // +0x24 squaring count
    int   m_nearSquarings;                         // +0x28 squaring count
};

extern const char *g_menuBankPath;      // 0x003EC270 "sound\generic.awd"
// The noise of one wreck that slides over the road (0x5C bytes, sixteen at CAmbientSlotsPlace +0x13F0): the scraping skid and, while
// it flies and a local player is crashing, the crash sound. It goes on until five frames after the last call of KeepWreckNoise, which
// comes in every frame while the traffic car is a wreck; the skid is silent when it stands still. The wreck's place in the pool
// (CVehicleBank::m_trafficWrecks, 64 places, the lowest free one is taken) keeps the loop then, and a later wreck in that place
// uses it again. Only Init makes it free: once sixteen different places have had a loop, wrecks in the others have no sound
// (probably a mistake of the game).
struct CB3SoundCrashedTraffic
{
    void Release();                     // 0x00142890 (this=EAX)
    bool Init();                        // 0x00142550 (this=EAX): resets the loop's fields, loads the generic bank
    void StopVoice();                   // 0x00142C80 (this=EDI)
    void UpdateVoices();                // 0x00142B00 (this=ESI): per-frame volume/position update of the two voices
    void StopVoices();                  // 0x00142910 (this=EDI): stops the two voices at +0x4C/+0x50
    void Update();                      // 0x00142690 (this=EAX): per-frame step of an active loop
    void UpdateSkid();                  // 0x00142E70 (this=EAX): fades the skid level and re-applies pitch, volume and position to the voice at +0x18

    CPoolCar     *m_owner;              // +0x00 the wreck that slides (0: the loop is free)
    int           m_framesLeft;         // +0x04 set to 5 by every KeepWreckNoise
    void         *m_skidBank;           // +0x08
    CSound       *m_skidSmall1;         // +0x0C
    CSound       *m_skidSmall2;         // +0x10
    CSound       *m_skidLarge;          // +0x14
    CSfxVoice    *m_voice;              // +0x18 the skid voice
    int           m_voiceId;            // +0x1C
    float         m_wheelFade;          // +0x20 rises while more than two wheels touch the ground, else falls
    float         m_skidPitchOffset;                 // +0x24 added to the skid's pitch; always 0
    int           m_riseFrames;         // +0x28 frames in which m_skidLevel rises, then falls
    int           m_fallFrames;         // +0x2C
    float         m_skidPitch;          // +0x30
    float         m_skidLevel;          // +0x34
    int           m_voiceFrames;        // +0x38 fades the two crash voices in
    char          m_pad3C[0x44 - 0x3C];
    void         *m_genericBank;        // +0x44
    CSound       *m_crashSound;         // +0x48 "crashescap"
    CVoice       *m_voiceA;             // +0x4C the crash sound twice, at slightly different pitches
    CVoice       *m_voiceB;             // +0x50
    int           m_voiceAId;           // +0x54
    int           m_voiceBId;           // +0x58
};
typedef char CheckSize_CWreckLoop[sizeof(CB3SoundCrashedTraffic) == 0x5C ? 1 : -1];

// 0x00142990 (loop on the stack, ret 4): starts the two pitched voices at +0x4C/+0x50.
struct CB3SoundCrashedTraffic;
void __stdcall WreckLoopStartCrash(CB3SoundCrashedTraffic *loop);
// 0x00142CD0 (loop on the stack, ret 4): starts the skid voice (+0x18); its level rises for a random time (+0x28).
void __stdcall WreckLoopStartSkid(CB3SoundCrashedTraffic *loop);
struct CRandom;
#define g_trafficSoundRandom IN_OBJECT(g_soundMgr, 0x48a8, CRandom *)  // 0x0040FBB8 (inside g_soundMgr; the Int() step is inlined)

// The kinds of a traffic car (CB3TrafficVehicle::m_type, ETrafficType) that the sounds tell apart.
enum ETrafficSoundKind
{
    TRAFFIC_SOUND_CAR   = 1,
    TRAFFIC_SOUND_VAN   = 2,
    TRAFFIC_SOUND_TRUCK = 3,
    TRAFFIC_SOUND_LORRY = 4,
    TRAFFIC_SOUND_BUS   = 5,
    TRAFFIC_SOUND_TRAIN = 7,
    TRAFFIC_SOUND_TRAM     = 8,
    TRAFFIC_SOUND_MONORAIL = 9,
    TRAFFIC_SOUND_TRAILER  = 11
};
enum                                    // CAmbientVoice::m_state
{
    WHOOSH_WAITS = 0,                   // for the car to pass
    WHOOSH_PLAYS = 1
};

// CAmbientSlot::m_flags.
enum EAmbientSlotFlags
{
    AMBIENT_PITCH_RISES  = 0x01,        // a train's rails: the pitch goes up, else down
    AMBIENT_SQUEAKS      = 0x04,        // a train that squeaks
    AMBIENT_HORN         = 0x08,        // it may sound its horn
    AMBIENT_HORN_STEADY  = 0x10,        // the horn does not go on and off
    AMBIENT_HORN_PATTERN = 0x20         // the on and off times come from g_ambHornTable, else they are random
};

// The whoosh of a traffic car that passes (the voice part of an ambient slot).
struct CAmbientVoice
{
    bool Reset(int kind, int racer);    // 0x001464D0 (this=EDI, ret 8)

    CVoice       *m_voice;              // +0x00
    unsigned char m_state;              // +0x04 WHOOSH_WAITS or WHOOSH_PLAYS
    unsigned char m_count;              // +0x05 frames it has played
    unsigned char m_timer;              // +0x06 frames to wait before looking again (max 0x3C)
    char          pad07;
    float         m_volume;             // +0x08
    char          pad0C[4];
    CVec4         m_pos;                // +0x10 the point m_lead ahead of the player: the whoosh starts when the car passes it
    int           m_kind;               // +0x20 ETrafficSoundKind
    float         m_closing;            // +0x24 below 0 once the car has passed m_pos
    float         m_prevClosing;        // +0x28
    float         m_pitch;              // +0x2C
    float         m_lead;               // +0x30 metres along the player's way to where the whoosh is loudest
    int           m_voiceId;            // +0x34 id of the voice when it was started
    int           m_racer;              // +0x38 racer slot
    char          pad3C[4];
};

// An ambient sound slot (0x130 bytes, sixteen at CAmbientSlotsPlace +0xF0): the sounds of one near traffic car.
struct CAmbientSlot
{
    void Release();                     // 0x00147700 (this=EDI)
    void UpdateSlot(float level);       // 0x00146FA0 (this=EDI, ret 4)
    void Retire();                      // 0x00147CE0 (this=EDI): Release plus the count of trains (g_activeTrains)
    bool Reset();                       // 0x00146DD0 (this=ESI): drops the slot's voice and defaults its parameters
    void InitTuning();                  // 0x00146A70 (this=EAX): registers the train/rails squeak tuning values once
    void UpdateVoice(float boostLevel);     // 0x00147DF0 (this=EDX, ret 4): hands the slot's car state to 0x146530
    void UpdateParamsB(float level);    // 0x00148820 (this=ESI, ret 4): re-applies position, volume and pitch to the voice at +0xC4 from the owner's speed
    void UpdateDoppler(float *pitchOut, float *gainOut, float curveGain);   // 0x001489B0 (this=EAX, ret 0xC): pitch/gain of the slot's engine curve from the closing speed
    void UpdateHornDoppler(float level);    // 0x001481A0 (this=ESI, ret 4): Doppler-shifted pitch and volume of the voice at +0xC8
    // 0x001486D0 (this=ECX, sound=ESI, the rest on the stack, ret 0xC): re-applies volume/pitch to a playing squeak/rails voice
    void UpdateRailVoice(CSound *sound, float volume, float pitch, CVoice *voice);
    void UpdateParams(float rateMul, float volMul);   // 0x00148400 (this=EAX, ret 8): re-applies position, volume and pitch to the voice at +0xC0

    CB3TrafficVehicle *m_driver;        // +0x00 (0: the slot is free)
    char          m_pad04[0x10 - 0x04];
    CAmbientVoice m_whoosh;             // +0x10
    CSoundCurve   m_curve;              // +0x50 pitch and gain by distance and speed
    CSoundCurve   m_curve2;             // +0x7C only set
    char          m_padA8[0xB0 - 0xA8];
    CVec4         m_pos;                // +0xB0
    CVoice       *m_voiceA;             // +0xC0 the tyres (a train: the squeak)
    CVoice       *m_voiceB;             // +0xC4 the engine of a bus or lorry (a train: the rails)
    CVoice       *m_hornVoice;          // +0xC8
    CSound       *m_soundA;             // +0xCC
    CSound       *m_soundB;             // +0xD0
    CSound       *m_hornSound;          // +0xD4
    float         m_hornLevel;          // +0xD8
    float         m_distance;           // +0xDC to the racer's car
    float         m_dopplerPitch;       // +0xE0
    float         m_dopplerGain;        // +0xE4
    float         m_hornVolume;         // +0xE8
    float         m_hornPitch;          // +0xEC
    float         m_speedOfSound;       // +0xF0 for the horn's Doppler shift
    float         m_volumeA;            // +0xF4 m_gainA by the traffic car's speed
    float         m_volumeB;            // +0xF8 m_gainB by the traffic car's speed
    float         m_closingSpeed;       // +0xFC between the racer's car and the traffic car; below 0 while they come nearer
    float         m_pitchA;             // +0x100
    float         m_gainA;              // +0x104
    float         m_pitchB;             // +0x108
    float         m_gainB;              // +0x10C
    int           m_carId;              // +0x110 near traffic car index (-1 = free)
    unsigned      m_flags;              // +0x114 EAmbientSlotFlags
    int           m_voiceAId;           // +0x118
    int           m_voiceBId;           // +0x11C
    int           m_kind;               // +0x120 ETrafficSoundKind
    char          m_active;             // +0x124
    char          m_pad125;
    char          m_hornRising;         // +0x126
    signed char   m_hornStep;           // +0x127 position in the row of g_ambHornTable
    signed char   m_hornPattern;        // +0x128 row of g_ambHornTable
    char          m_squeakFrames;       // +0x129 until the squeak starts or stops
    char          m_hornOnFrames;       // +0x12A
    char          m_hornOffFrames;      // +0x12B
    signed char   m_racer;              // +0x12C racer slot it follows (-1 = free)
    char          m_pad12D[3];
};
typedef char CheckSize_CAmbientSlot[sizeof(CAmbientSlot) == 0x130 ? 1 : -1];

// 0x00147800 (driver=EAX, carId=ECX, racer=EDX, slot=ESI): hands a near traffic car to a free slot.
void AssignAmbientSlot(CAmbientSlot *slot, CB3TrafficVehicle *driver, int carId, int racer);

extern int g_activeTrains;        // 0x004A1DC8 only those of trains

// 0x00148520 (sound=EAX, the rest on the stack, ret 0x18): plays a looped 3D voice for a slot.
void __stdcall AmbientPlayAt(CSound *sound, const CAmbientSlot *slot, float volume, float maxDistance,
                             float minDistance, float pitch, CVoice **out);

// 0x00147EA0 / 0x00147F90 (slot on the stack, ret 4): start the slot's two looped voices (+0xC0 / +0xC4).
void __stdcall AmbientSlotStartA(CAmbientSlot *slot);
void __stdcall AmbientSlotStartB(CAmbientSlot *slot);
// 0x00148080 (slot on the stack, ret 4): starts the horn voice of the slot.
void __stdcall AmbientSlotStartHorn(CAmbientSlot *slot);

// 0x00146530 (all seven on the stack, ret 0x1C): the whoosh of one passing traffic car. `velocity` is normalised in place.
void __stdcall UpdateWhoosh(CAmbientVoice *whoosh, float boostLevel, const CVec4 *playerPos, CVec4 *velocity,
                                 const CVec4 *trafficPos, const CVec4 *trafficDir, float closingSpeed);

// 0x001490E0 (cdecl): "<vehicle path><.h|.l>" of a vehicle's model file.
void GetVehicleModelPath(CgsID id, bool high, char *out);

// Tuning floats of the engine-voice jitter (.data, 0x003EC2EC amplitude 250, 0x003EC2F0 period 1.2,
// 0x003EC2F4 base level 0.5); used by ShakeEngineAfterShift (0x00149150).
extern float g_rpmModulationAmplitude;          // 0x003EC2EC
extern float g_rpmModulationPeriod;       // 0x003EC2F0
extern float g_rpmModulationTime;         // 0x003EC2F4
struct CRacer;
struct CVoiceJitter;                    // audio/vehicleaudiomgr.h's CVehicleSoundSet
// 0x00149150 (racer=EDI, state=ECX, acc=EBX; called from 0x149730 and 0x14A0D0).
void ShakeEngineAfterShift(CVoiceJitter *state, float *acc, CRacer *racer);
struct CEngineAudioSource;
struct CEngineAudioParams;
// 0x00149270 (src=EAX, slot=EDI, params=EBX): one step of a vehicle sound slot's engine update.
void ShakeEngineOffRoad(CEngineAudioParams *params, CVoiceJitter *slot, CEngineAudioSource *src);

// 0x00149DB0 (src=EAX, gainOut=EBX, pitchOut=EDI, bank on the stack, ret 4; called from 0x149730): the
// Doppler/distance response of the player's own car: the listener's position, facing and velocity against
// the source's give a pitch factor (*pitchOut) and a gain factor (*gainOut) through the curve of the sound
// bank (CVehicleSoundBank::m_curve); both are 1 while the listener control is inactive.
class CVehicleSoundBank;
// Must keep src as the first parameter: its caller sets it up first.
void __stdcall EngineListenerResponse(CEngineAudioSource *src, float *gainOut, float *pitchOut, CVehicleSoundBank *bank);

// The model-file suffixes (pointers in .data, 0x003EC2D4 ".l" and 0x003EC2D8 ".h").
extern const char *g_modelSuffixLow;    // 0x003EC2D4
extern const char *g_modelSuffixHigh;   // 0x003EC2D8

// The volume and the pitch of a crashed car's skid by its speed.
struct SSkidCurve
{
    float minSpeed, maxSpeed, minVolume, maxVolume, minPitch, maxPitch;
};

// All ambient slots and loops. The same object as audio/audiogame.h's CAmbientSlotsPlace (+0x1A90 of the game audio object).
struct CAmbientSlots
{
    bool Reset();                       // 0x00145F00 (this on the stack, ret 4): clears all slots and loops
    bool IsAnyAudible();                // 0x00146480 (this=EAX)
    void ReleaseAll();                  // 0x00146280 (this=EAX)

    char          pad00[8];             // +0x00 nothing touches it
    unsigned     m_randA, m_randB;     // +0x08 g_trafficSoundRandom's two seeds
    // The tuning values, under their names in Sound/Traffic.cfg.
    float         m_busVolume, m_lorryVolume, m_vanVolume, m_carVolume;                         // +0x10
    float         m_busPitch, m_lorryPitch, m_vanPitch, m_carPitch;                             // +0x20
    float         m_busEnginePitch, m_busEngineVolume, m_lorryEnginePitch, m_lorryEngineVolume; // +0x30
    // The whoosh of a passing car (Sound/Boost.cfg).
    float         m_minSpeed, m_maxSpeed, m_minPitch, m_maxPitch, m_sampleMidpoint, m_carLength;    // +0x40
    int           m_dampTime;                                                                   // +0x58
    float         m_minVolume, m_maxVolume, m_planeWidth, m_centrePitch, m_edgePitch;           // +0x5C
    float         m_bigPassScalar, m_littlePassScalar;                                          // +0x70
    SSkidCurve    m_crashSmall;         // +0x78 the skid of a crashed car
    SSkidCurve    m_crashLarge;         // +0x90 of a crashed truck, lorry or bus
    float         m_hornSpeedOfSound, m_hornMaxDistance, m_hornPitchVariance;                   // +0xA8
    float         m_carHornVolume, m_truckHornVolume, m_hornLinearScalar;                       // +0xB4
    int           m_hornMinOnTime, m_hornMinOffTime, m_hornMaxOnTime, m_hornMaxOffTime;         // +0xC0 frames
    bool          m_isMuted;            // +0x0D0
    unsigned char m_cycleHigh;          // +0x0D1 variant counter of the high horn
    unsigned char m_cycleLow;           // +0x0D2 variant counter of the low horn
    char          m_padD3;
    int           m_numHorns;           // +0x0D4 slots that sound their horn
    float         m_racerLevels[2];     // +0x0D8 per local racer: rises by 0.01 a frame to 1 while it boosts, else falls by 0.1 to 0; only [0] is read
    int           m_numNearCars;        // +0x0E0 of all local racers; no reader found
    char          m_padE4[0xF0 - 0xE4];
    CAmbientSlot  m_slots[16];          // +0x0F0
    CB3SoundCrashedTraffic  m_loops[16];          // +0x13F0
};
typedef char CheckSize_CAmbientSlots[sizeof(CAmbientSlots) == 0x19B0 ? 1 : -1];
#define g_ambientAudio IN_OBJECT(g_soundMgr, 0x48a0, CAmbientSlots *)  // 0x0040FBB0

// The tuning tables of CSoundCurve::EvalPitch (soundcurve.cpp); names and class are the original's.
class CB3SoundDoppler
{
public:
    static float garPointScalar[4];         // 0x0047A034 "Point Scalar"
    static float garBasePitch[4];           // 0x0047A044 "Base Pitch"
    static float garPointDistances[4];      // 0x0047A054 "Point Distances": 50, 2.5, -2.5 and -50
};

#endif
