// Track (world) audio: the object at 0x0040F270, owner of the scraping loops, car alarms, crash
// streams and the bank of crash sounds (trackaudio.cpp, caralarms.cpp, layeredloop.cpp).
#ifndef AUDIO_TRACKAUDIO_H
#define AUDIO_TRACKAUDIO_H

#include <stddef.h>
#include "core/inobject.h"
#include "core/loadsteps.h"
#include "core/matrix.h"
#include "audio/layeredloop.h"
#include "vehicle/carentity.h"

enum { kMaxCarAlarms = 4 };

// The car, the loose part or the prop behind one side of a contact (CCollidingPair), with the fields the sounds look at.
struct CCollidingBody;                  // vehicle/looseobjects.h
// CCollidingSlot::m_type, the same numbers as CEntitySlot::type (vehicle/entitytable.h).
enum EHitKind
{
    HITKIND_AI_CAR      = 0,
    HITKIND_NETWORK_CAR = 1,            // of a player on another console
    HITKIND_PLAYER_CAR  = 2,            // of a local player
    HITKIND_TRAFFIC     = 3,            // a traffic car that drives
    HITKIND_WRECK       = 4,            // a crashed traffic car
    HITKIND_PROP        = 5,            // a prop at the roadside
    HITKIND_LOOSE_PROP  = 6,
    HITKIND_LOOSE_PART  = 7             // of a car
};
// One side of a contact. DealWithObjectObjectCollision picks the sound by the types of the two.
struct CCollidingSlot
{
    signed char m_type;                 // +0x00 EHitKind
    char        pad01[0x0C - 0x01];
    CCollidingBody    *m_car;                  // +0x0C
};
// A contact between two things, m_a and m_b, that makes a sound; the crash effects read the same record.
struct CCollidingPair
{
    CVec4        m_pos;                 // +0x00
    char         pad10[0x20 - 0x10];
    float        m_impulse;                   // +0x20 how hard the hit was
    CCollidingSlot *m_a;                   // +0x24
    CCollidingSlot *m_b;                   // +0x28
    bool         m_hit;                 // +0x2C they touch
    unsigned char m_racerContact;       // +0x2D between two racers: 1 a side swipe, 2 a shunt, else 0 (CSlotContact::pad2D)
};
#define g_propKinds IN_OBJECT(g_world, 0x128c7c, const unsigned char **)  // 0x0073767C

// The sound of a prop that is hit: the volume goes from the first to the second as the impulse goes from min to max.
struct CPropSoundRec                     // 0x18 bytes
{
    CgsID id;                           // +0x00
    float minImpulse, maxImpulse;       // +0x08
    float minVolume, maxVolume;         // +0x10
};
enum EPropSound                         // index in CTrackAudio::m_propSounds
{
    PROPSOUND_CONE          = 1,
    PROPSOUND_WOOD_BOX      = 2,
    PROPSOUND_METAL_BOX     = 3,
    PROPSOUND_BARRIER       = 4,
    PROPSOUND_METAL_BARRIER = 5,
    PROPSOUND_SIGNPOST      = 6,
    PROPSOUND_CARD_BOX      = 7
};

// The range of a cue: nothing plays below min; from min to max the volume and the pitch go from their first to their
// second value. What is measured (an impulse, a depth, a speed) differs from cue to cue.
struct SCueWindow                       // 0x18 bytes
{
    float min, max;                     // +0x00
    float minVolume, maxVolume;         // +0x08
    float minPitch, maxPitch;           // +0x10
};
// The same with two factors on the volume, for the parts that fall off a car.
struct SPartCueWindow                   // 0x20 bytes
{
    float min, max;                     // +0x00
    float minVolume, maxVolume;         // +0x08
    float minPitch, maxPitch;           // +0x10
    float worldVolume, objectVolume;   // +0x18 when the part hits the world, and when it hits a car or a prop
};

// The payload sounds' tuning ("Max/Min Impulse", "Max/Min Volume", registered by LoadTuningDefaults): the volume fades
// between the two volumes as the impulse goes from min to max.
struct SImpactWindow
{
    float maxImpulse, minImpulse;
    float maxVolume, minVolume;
};
enum EPayloadSound                      // index in CTrackAudio::m_payloads
{
    PAYLOAD_BARREL     = 0,
    PAYLOAD_CRATE      = 1,
    PAYLOAD_BOAT       = 2,
    PAYLOAD_HAY_BALE   = 3,
    PAYLOAD_HAY_DRUM   = 4,
    PAYLOAD_CABLE_DRUM = 5,
    PAYLOAD_CONTAINER  = 6,
    PAYLOAD_LOG        = 7
};

struct CStreamVoice;

enum { CLOCKSTATE_NORMAL = 1 };         // g_clockState (0x0060EA18): time runs at normal speed, no slow motion

// CTrackAudio::m_prepareState, the steps of Prepare between LOADSTEP_BEGIN and LOADSTEP_READY (core/loadsteps.h).
enum ETrackAudioStep
{
    TRACKAUDIO_CRASH_STREAM      = 2,   // crash events only: take a stream for crash3.rws
    TRACKAUDIO_OPEN_CRASH_STREAM = 3
};

// The sounds of the world around the player: crashes, scrapes, crash streams, car alarms and the track's ambience.
// The m_...Cooldown bytes count frames down; a cue does not start again before its own is zero.
struct CTrackAudio
{
    int           m_prepareState;           // +0x000 of Prepare (0x14B600): ELoadStep, ETrackAudioStep
    char          pad004[0x10 - 0x04];
    CLayeredLoop  m_loops[6];               // +0x010 (updated by 0x14C930)
    CPropSoundRec  m_propSounds[8];          // +0x190 EPropSound; the first is not set
    CMatrix       m_listenerMatrix[2];      // +0x250 the cameras of the local players
    char          m_bankPath[0x3E0 - 0x2D0];    // +0x2D0
    char          m_steamParams[0x48];      // +0x3E0 CSoundParams of the radiator steam
    char          m_fireParams[0x48];       // +0x428 CSoundParams of the fire
    char          m_tuningPath[0x40];       // +0x470 "../export/ValueDB/Sound/Tracks/<track>.cfg"
    char          m_crashStreamPath[0x4E2 - 0x4B0];     // +0x4B0 "tracks\crash<n>.rws"
    char          m_crash3StreamPath[0x514 - 0x4E2];    // +0x4E2 "tracks\us\c1_v1\crash3.rws"
    unsigned char m_propCooldown[8];        // +0x514 EPropSound
    char          pad51C[0x520 - 0x51C];
    int           m_randA;                  // +0x520 the random number generator of these sounds
    int           m_randB;                  // +0x524
    // Tuning of the two layers of a CLayeredLoop (layeredloop.cpp reads these as globals of its own).
    float         m_loopPitchEndSpeed[2];       // +0x528
    float         m_loopPitchStartSpeed[2];     // +0x530
    float         m_loopGainEndSpeed[2];         // +0x538
    float         m_loopGainStartSpeed[2];       // +0x540
    float         m_loopPitchMax[2];        // +0x548
    float         m_loopPitchMin[2];        // +0x550
    float         m_loopGainMax[2];         // +0x558
    float         m_loopGainMin[2];         // +0x560
    float         m_loopNormalGain[2];     // +0x568
    float         m_loopCrashGain[2];      // +0x570
    char          pad578[0x594 - 0x578];
    float         m_594;                    // +0x594 written, never read
    // The three glass cues, each a window as in SCueWindow.
    float         m_glassFrontMin, m_glassWindscreenMin, m_glassSidesMin;                           // +0x598
    float         m_glassFrontMax, m_glassWindscreenMax, m_glassSidesMax;                           // +0x5A4
    float         m_glassFrontMinVolume, m_glassWindscreenMinVolume, m_glassSidesMinVolume;         // +0x5B0
    float         m_glassFrontMaxVolume, m_glassWindscreenMaxVolume, m_glassSidesMaxVolume;         // +0x5BC
    float         m_glassFrontMinPitch, m_glassWindscreenMinPitch, m_glassSidesMinPitch;            // +0x5C8
    float         m_glassFrontMaxPitch, m_glassWindscreenMaxPitch, m_glassSidesMaxPitch;            // +0x5D4
    SCueWindow    m_largeDeform;            // +0x5E0
    SCueWindow    m_smallDeform;            // +0x5F8
    SCueWindow    m_largeRemove;            // +0x610
    SCueWindow    m_smallRemove;            // +0x628
    SPartCueWindow m_largeBodyPart;         // +0x640
    SPartCueWindow m_smallBodyPart;         // +0x660
    SPartCueWindow m_looseWheel;            // +0x680
    SCueWindow    m_worldNudge;             // +0x6A0
    SCueWindow    m_trafficWorldHit;        // +0x6B8
    SCueWindow    m_carNudge;               // +0x6D0
    SCueWindow    m_worldCrash;             // +0x6E8
    SCueWindow    m_carCrash;               // +0x700
    SCueWindow    m_unusedCueWindow;                    // +0x718 (this file only sets it)
    SImpactWindow m_payloads[8];            // +0x730 EPayloadSound
    float         m_propVolumeSpread;       // +0x7B0 the largest random share taken off a prop's volume
    char          pad7B4[0x7B8 - 0x7B4];
    float         m_crashCopyPitchA;        // +0x7B8 of the two copies that follow a car crash
    char          pad7BC[0x7C0 - 0x7BC];
    float         m_crashCopyPitchB;        // +0x7C0
    float         m_7c4, m_7c8;             // +0x7C4 written, never read
    float         m_glassDebrisVolume;      // +0x7CC
    char          pad7D0[0x7D4 - 0x7D0];
    int           m_glassDebrisVoiceId;     // +0x7D4
    float         m_glassDebrisMaxVolume;   // +0x7D8
    float         m_glassDebrisFadeIn;      // +0x7DC added per frame
    float         m_glassDebrisDecay;       // +0x7E0 factor per frame after the largest volume
    float         m_glassDebrisFadeOut;     // +0x7E4 taken off per frame
    char          m_hornParams[0x48];       // +0x7E8 CSoundParams of the horn
    char          pad830[0x834 - 0x830];
    float         m_crashStreamVolume;      // +0x834
    float         m_crashModeStreamVolume;  // +0x838
    float         m_crash3StreamVolume;     // +0x83C
    CSound       *m_radiatorSteamSound;     // +0x840
    CSound       *m_creakSound;             // +0x844 looked up, never played
    CSound       *m_atmosSound;             // +0x848 the same
    CSound       *m_hornSound;            // +0x84C a car's horn: sticks after a crash; also about half of the car alarms
    char          pad850[0x854 - 0x850];
    CSound       *m_glassDebrisSound;       // +0x854
    CSound       *m_carFireSound;           // +0x858
    CSound       *m_heartSound;             // +0x85C
    CVoice       *m_radiatorSteamVoice;     // +0x860
    CVoice       *m_glassDebrisVoice;               // +0x864
    CVoice       *m_hornVoice;              // +0x868
    CVoice       *m_unusedVoiceA, *m_unusedVoiceB;            // +0x86C voices that nothing in this file starts
    CVoice       *m_airRamVoice;            // +0x874
    CVoice       *m_carFireVoice;           // +0x878
    CVoice       *m_heartbeatVoice;         // +0x87C
    void         *m_bank;                   // +0x880 the crash sounds: crashmod.awd in a crash event, else a "g_crsh04" one (Prepare)
    CStreamVoice *m_crashStream;            // +0x884 crash<n>.rws
    CStreamVoice *m_crash3Stream;           // +0x888 crash3.rws
    char          pad88C[0x890 - 0x88C];
    unsigned char m_crashStreamCount;       // +0x890 picks one of the 20 common crash streams
    unsigned char m_crashRestartCount;      // +0x891 every fifth stream is one of the track's own
    unsigned char m_trackStreamCount;       // +0x892 picks one of the track's two
    char          pad893;
    float         m_loadTime;                    // +0x894 when Prepare ran; no reader found
    float         m_898;                    // +0x898 written, never read
    float         m_airRamMinVolume;        // +0x89C
    float         m_airRamMaxVolume;        // +0x8A0
    float         m_crashStreamLevel;       // +0x8A4 fades the crash stream in a crash event
    float         m_playerSpeed;            // +0x8A8 m/s, set by CVehicleAudio::UpdateRoadNoise (0x136610)
    int           m_airRamVoiceId;          // +0x8AC
    float         m_fadeOutStart;           // +0x8B0 of the crash stream
    float         m_fadeOutEnd;             // +0x8B4
    char          pad8B8[0x8C0 - 0x8B8];
    bool          m_fadeOutChannel;         // +0x8C0 which of the stream's two levels fades out
    signed char   m_trackIndex;             // +0x8C1 set by SelectTrackIndex
    unsigned char m_crashCopyCooldown;      // +0x8C2
    unsigned char m_largePartCooldown;      // +0x8C3
    unsigned char m_smallPartCooldown;      // +0x8C4
    unsigned char m_unusedCooldown;                    // +0x8C5
    unsigned char m_glassCooldown;          // +0x8C6 of PlayGlassSideOrWindscreen; nothing sets it
    unsigned char m_carHitCooldown;         // +0x8C7
    unsigned char m_worldHitCooldown;       // +0x8C8
    unsigned char m_trafficHitCooldown;     // +0x8C9
    unsigned char m_payloadCooldown;        // +0x8CA
    unsigned char m_glassFrontCooldown;     // +0x8CB
    unsigned char m_glassSidesCooldown;     // +0x8CC
    unsigned char m_glassWindscreenCooldown;    // +0x8CD
    unsigned char m_largeBodyPartCooldown;  // +0x8CE
    unsigned char m_smallBodyPartCooldown;  // +0x8CF
    unsigned char m_looseWheelCooldown;     // +0x8D0
    signed char   m_glassDebrisRacer;       // +0x8D1 the local racer each loop follows
    signed char   m_radiatorSteamRacer;     // +0x8D2
    signed char   m_hornRacer;              // +0x8D3
    char          pad8D4;
    signed char   m_carFireRacer;           // +0x8D5
    bool          m_loopStarted;            // +0x8D6 horn, steam, fire or air ram
    bool          m_8d7;                    // +0x8D7 written, never read
    bool          m_tuningRegistered;       // +0x8D8 the prop values are in the value database
    bool          m_glassDebrisPeaked;      // +0x8D9
    bool          m_hornSkipped;            // +0x8DA this crash gets no horn, nor the next ones until Update clears it (UpdateHornLoop)
    bool          m_crashStreamOpen;        // +0x8DB
    bool          m_crashStreamStarted;     // +0x8DC
    bool          m_holdCrashStream;                    // +0x8DD keeps the crash stream from being heard (set by crashdirector.cpp)
    bool          m_crashStreamFading;      // +0x8DE
    bool          m_clockNotNormal;         // +0x8DF g_clockState is not 1: most cues do not start
    bool          m_crashStreamPlaying;     // +0x8E0
    bool          m_bankLoading;            // +0x8E1
    bool          m_crash3StreamPending;    // +0x8E2 open, not yet playing
    bool          m_8e3;                    // +0x8E3 written, never read
    bool          m_heartbeatStarted;       // +0x8E4
    char          pad8E5[3];
    float         m_heartbeatTime;          // +0x8E8
    CVec3f        m_alarmPos[kMaxCarAlarms];        // +0x8EC
    CVoice       *m_alarmVoices[kMaxCarAlarms];     // +0x91C
    CCarEntity   *m_alarmCars[kMaxCarAlarms];       // +0x92C
    unsigned char m_alarmTick;              // +0x93C
    unsigned char m_numAlarms;              // +0x93D
    bool          m_musicOn;                    // +0x93E written, never read
    char          pad93F;

    float Jitter(float amount);             // 0x0014A6B0 (this=EAX, amount on the stack, ret 4)
    void StopGlassDebris();                    // 0x00150620 (this=EDI)
    void AddCarAlarm(CCarEntity *car);      // 0x00151EC0 (this and car on the stack, ret 8)
    void UpdateCarAlarms();                 // 0x001520D0 (this=ESI)

    // trackaudio.cpp; `pos` is a car's world position (&car->m_matrix->row[3]).
    void PlayGlassSideOrWindscreen(CCarEntity *car);                          // this=ECX, car=ESI
    void PlayBodyDeform(const CVec4 *pos, float strength);                // this=ESI, pos=EDI, ret 4
    // hitWorld here and below: the loose part touches the world, not a car or a prop.
    void PlayBodyPartHit(char hitWorld, int part, const CVec4 *pos, float impulse);   // this on the stack, hitWorld=ECX, part=EDX, ret 0xC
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
    void PlayAirRam(const CVec3f *pos, float strength, bool isLocal);    // 0x151490 pos=EAX, isLocal=CL, this and strength on the stack, ret 8
    void StartHeartbeat();                                         // this on the stack, ret 4
    void PlayExplosion(const CVec4 *pos);                         // 0x1516C0 this and pos on the stack, ret 8
    bool IsInListenerCone(int idx, const CVec4 *pos, float cosLimit);    // idx=EAX, this=ECX, ret 8
    void StartLoop(const CVec3f *pos, CSound *sound, float volume, CSoundParams *params,
                     CVoice **voiceOut, float *startTimeOut);        // pos=EAX, sound=ECX, this on the stack, ret 0x14
    void PlayPartRemove(int part, const CVec4 *pos, float strength);      // this=EAX, part=ECX, ret 8
    void PlayGlassFront(const CVec4 *pos, float strength, bool fromExplosion);      // this=EAX, ret 0xC
    void PlayGlassWindscreen(const CVec4 *pos, void *strengthBits, bool forced);      // this=EAX, ret 0xC
    void PlayGlassSides(const CVec4 *pos, void *strengthBits, bool force);      // this=EAX, ret 0xC
    void PlayLargePartDeform(const CVec4 *pos, float strength);                // this=EAX, pos=EDX, strength=XMM0
    // 0x0014E960 (this=EAX, pair=ECX): starts the sound of two objects that touch, by their types.
    void DealWithObjectObjectCollision(const CCollidingPair *pair);
    // 0x0014E7D0 (this and impulse on the stack, ret 8; pair=ESI, pos=EDI).
    void PlayCarHit(const CVec4 *pos, const CCollidingPair *pair, float impulse);
    // 0x00150480 (this=EAX, pos=EDX, strength=XMM0, hitWorld on the stack, ret 4). Must keep hitWorld first: the callers push it last.
    void PlayWheelHit(bool hitWorld, const CVec4 *pos, float strength);
    void PlayCarCrash(const CVec4 *pos, float impulse);                // 0x14F690 pos=EAX, this and impulse on the stack, ret 8
    void PlayCarNudge(const CVec4 *pos, float strength);                // 0x14F3E0 pos=EAX, this=ECX, strength=XMM0
    void PlayPropHit(int idx, const CVec4 *pos, bool hitWorld, float impulse);   // 0x14E510 pos=EAX, idx=ECX, this on the stack, ret 0xC
    void PlaySmallPartDeform(const CVec4 *pos, float strength);                // this=EAX, pos=EBX, strength=XMM0 (play at pos; physics/partdamage callers)
    void PlayLargePartRemove(const CVec4 *pos, float strength);                // this=EAX, pos=EBX, strength=XMM0
    void PlaySmallPartRemove(const CVec4 *pos, float strength);                // this=EAX, pos=EBX, strength=XMM0
    void PlayLargeBodyPartHit(const CVec4 *pos, float strength, char hitWorld);     // this=EAX, pos=EBX, strength=XMM0, ret 4
    void PlaySmallBodyPartHit(const CVec4 *pos, float strength, char hitWorld);     // this=EAX, pos=EBX, strength=XMM0, ret 4
    void PlayWorldCrash(const CVec4 *pos, float strength, bool fromExplosion);      // 0x14F130 this=EAX, three stack args, ret 0xC
    void PlayWorldNudge(const CVec4 *pos, float strength);                // 0x14EEA0 this=ECX, pos=EAX, strength=XMM0
    // `car` is the loose piece of the load, not the truck.
    void PlayPayloadHit(CCarEntity *car, float impulse);                  // 0x14DDF0 this=EAX, car on the stack, impulse=XMM0, ret 4
    void PlayTrafficWorldHit(CCarEntity *car);                          // 0x14D2C0 this=ECX, car=EAX: one-shot crash cue at the car
};
typedef char CTrackAudio_offset_check[offsetof(CTrackAudio, m_bank) == 0x880 && offsetof(CTrackAudio, m_alarmPos) == 0x8EC
                                      && offsetof(CTrackAudio, m_payloads) == 0x730
                                      && sizeof(CTrackAudio) == 0x940 ? 1 : -1];

#define g_trackAudio IN_OBJECT(g_soundMgr, 0x3f60, CTrackAudio *)  // 0x0040F270
extern float g_carFireVolume;                 // 0x003EC410 (0.8f: volume of a burning car)

// CStreamVoice::state.
enum EStreamVoiceState
{
    STREAMVOICE_CLOSED   = 0,
    STREAMVOICE_OPENING  = 1,
    STREAMVOICE_READY    = 2,
    STREAMVOICE_ENDED    = 4,
    STREAMVOICE_STOPPING = 5,
    STREAMVOICE_PLAYING  = 6,
    STREAMVOICE_PAUSED   = 7,
    STREAMVOICE_PAUSING  = 8
};

// What RwStreamSetState asks of a stream: RwaNodeRequest of renderware/audio/rwanode.h.
enum ERwStreamRequest
{
    RWSTREAM_STOP  = 1,
    RWSTREAM_PLAY  = 2,
    RWSTREAM_PAUSE = 3                  // of a stream that has not begun: fill its buffers and wait
};

// A voice that plays a stream from disc; CTrackAudio +0x884/+0x888 are the two for crashes.
struct CStreamVoice
{
    char          m_path[0x100];        // +0x000 the file it plays
    char          pad100[0x130 - 0x100];
    void         *m_table;              // +0x130 a record of 0x38 bytes for each piece of the memory it reads into
    int           m_memory;                // +0x134
    int           m_memorySize;         // +0x138
    int           m_numPieces;          // +0x13C
    int           m_numVoices;          // +0x140
    int           m_mixDescs[2];          // +0x144 RenderWare Audio's objects behind m_voices
    int           m_voices[2];          // +0x14C
    int           m_outs[2];            // +0x154
    float         m_levels[2];          // +0x15C volumes of the stream's voices
    char          pad164[0x16C - 0x164];
    int           handle;               // +0x16C RenderWare audio stream handle
    int           state;                // +0x170 EStreamVoiceState
    int           m_channels[6];        // +0x174 left and right in front, left and right behind, centre, low frequency
    unsigned char m_streamGroup;                // +0x18C
    unsigned char flags18D;             // +0x18D only VOICEF_NO_SLOWDOWN (audio/soundparams.h)
    char          pad18E[0x190 - 0x18E];
    int           m_numLevels;          // +0x190 of m_levels
    bool          m_open;               // +0x194
    char          m_paused;                // +0x195
    char          m_wasPlaying;                // +0x196
    bool Close();                // 0x1CB900 (this=ESI) returns true
    void Update();                 // 0x1CB7E0 (this=EAX): per-frame update of one voice
    void Release();                 // 0x1CB970 (this=EDI): releases the stream
    bool GetPlayingInfo(float *level, int *value);     // 0x1CBB50 (this=ESI, ret 8): reads the playing info
    void ApplyVolume();                 // this=ESI
    void RequestData(unsigned remaining, int value);   // 0x1CBBC0 (this=ESI, remaining=EAX, value on the stack, ret 4)
    void SetMixLevels(int index, float front, float rear, float centre, float low);   // this=EDI, index=ECX (-1: every voice), ret 0x10
    void AttachVoices(int a);                                        // 0x1CBD50 (this=ECX, a=EAX)
    bool OpenFile(const char *path, int b);                      // 0x1CB5B0 (this=ESI, ret 8): starts the stream file
};

// RenderWare audio stream calls (cdecl).
extern "C" void RwaStreamSetLooped(int handle, int arg);        // 0x001F9310
extern "C" void RwStreamSetState(int handle, int state);        // 0x001F93C0

// Clamped dot product of two unit vectors (a=EAX, b=ECX, result in XMM0; not inlined).
float ClampedDot(const CVec4 &a, const CVec4 &b);               // 0x000FF0E0
// The same function with its parameters the other way round. Must stay: at 4 of the 5 calls
// a is set up before b, which needs a as the last parameter.
float ClampedDotR(const CVec4 &b, const CVec4 &a);              // 0x000FF0E0

#endif
