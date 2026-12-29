// The sound manager g_soundMgr: starts the audio engine, applies the player's sound options and constructs every
// vehicle sound object (in its m_vehicleAudio, g_vehicleAudioMgr).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/fifty.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/screen.h"
#include "core/consts/fadelevel.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include "audio/vehicleaudiomgr.h"
#include "audio/soundmgr.h"
#include "audio/audiogame.h"
#include "audio/listener.h"
#include "audio/musicpreset.h"
#include "camera/enginedsp.h"
#include "cg1/audioengine.h"
#include "core/loadqueue.h"
#include "core/valuedb.h"
#include "game/memoryblock.h"
#include "game/savegame.h"
#include "input/options.h"
#include "app/racetask.h"
#include "core/conv.h"
#include "gamemodes/memorymanagerxbox.h"
#include "physics/vehiclestats.h"
#include "vehicle/poolcar.h"

// The file's own constants, in the game's order.
const float krSoundOptionScale = 0.889f;

// The file's own values. Must stand in front of the code: that puts their texts where the game has them.
const char *g_sfxBankPath = "sound\\generic.awd";        // 0x003EBFC8
float g_sfxVolumeScale = 1.0f;                           // 0x003EBFCC
extern float g_soundPitchScale;
float g_soundPitchScale = 1.0f;                              // 0x003EBFD0
const char *g_sfxVolumeCfg = "../export/ValueDB/Sound/Voice.cfg"; // 0x003EBFD4
const char *g_sfxVolumeGroup = "Sound/Voice";            // 0x003EBFD8
int g_soundEngineTable[33] = {                           // 0x003EBFE0
    0, 8192, 0, 0, 4096, 0, 0, 4096, 0, 0, 8192, 0, 0, 2048, 0, 0, 2048, 0, 0, 2048, 0, 0, 2048, 0, 0, 2048, 0, 0, 2048,
    0, 0, 2048, 0,
};
float g_sfxVolumeStep = 0.01f;                           // 0x003EC064
int g_aiCarSoundMonitorId = -1;                           // 0x003EC068 reset to 0 once the AI voices are cleared (vehicleaudio.cpp)

// FUNCTION: 0x00134ed0
// Has nothing to do with sounds: gives a traffic car that becomes a crashed car the mass and the
// suspension of its model. The first two wheels are the front ones.
void SetTrafficMassAndSuspension(CPoolCar *car, const CVehicleStats *params)
{
    car->m_mass = params->m_springs.mass;
    car->m_travelFront = params->m_springs.frontSpringLength;
    car->m_stiffnessFront = params->m_springs.frontSpringForce;
    car->m_dampingFront = params->m_springs.frontSpringDamping;
    car->m_attachHeightFront = params->m_springs.frontAttachHeight;
    car->m_travelRear = params->m_springs.rearSpringLength;
    car->m_stiffnessRear = params->m_springs.rearSpringForce;
    car->m_dampingRear = params->m_springs.rearSpringDamping;
    car->m_attachHeightRear = params->m_springs.rearAttachHeight;

    for (int i = 0; i < car->m_numWheels; i++) {
        if (i < 2)
            car->m_wheels[i].m_restHeight = car->m_attachHeightFront;
        else
            car->m_wheels[i].m_restHeight = car->m_attachHeightRear;
    }
}

// FUNCTION: 0x00134f80 ??0CVehicleAudioMgr@@
CVehicleAudioMgr::CVehicleAudioMgr()
{
}

// FUNCTION: 0x00134fe0 ??0CVehicleAudioSet@@
// Must be inline and yet not expanded, like a constructor the compiler makes itself.
__declspec(noinline) inline CVehicleAudioSet::CVehicleAudioSet()
{
}

extern float g_sfxVolumeStep;           // 0x003EC064 (0.01: a .data float owned elsewhere)

// CMemoryBlock::TryAcquire (0x18BB0) as the game inlines it in this file.
static __forceinline int TryAcquireInline(CMemoryBlock &block, int id)
{
    if (block.mode >= 0 && block.mode != id)
        return 0;
    if (block.busy != 0)
        return 0;
    block.busy = -1;
    return block.address;
}

// CListenerSet::SetCount (0x1CA1E0), inlined here.
static __forceinline void SetListenerCount(CListenerSet *set, unsigned count)
{
    set->m_count = count;
    for (unsigned i = 0; i < count; i++)
        set->m_listeners[i]->Init(i);
    if (set->m_count == 1)
        AudioSetListenerMode(2);
    else
        AudioSetListenerMode(3);
}

// FUNCTION: 0x00135040
// Starts the audio engine (effects, the two listeners, the game's audio) and registers the master volume.
void CSoundMgr::Init()
{
    m_surround = false;
    if (!m_effectsOn)
        LoadEffects();
    SSoundConfig config;
    config.m_numBankSlots = 11;
    config.m_bankSlotSizes = g_soundEngineTable;
    config.m_numStreamVoices = 2;
    config.m_streamPieces = 4;
    IN_OBJECT(*this, 0x6910, CEngineDsp *).Init(m_effects);     // g_engineDsp
    config.m_soundObject = g_soundFilterOutputs;
    config.m_mode = 2;
    config.m_surround = m_surround;
    config.m_mix10 = 0x13;
    config.m_mix14 = 0x14;
    config.m_mix20 = 0x17;
    config.m_mix24 = 0x18;
    config.m_mix18 = 0x15;
    config.m_mix1c = 0x16;
    config.m_fileDevice = g_fileDevice;
    config.m_numStreams = 2;
    config.m_streamMemory = TryAcquireInline(g_memoryManager.m_streamPool, g_memoryManager.mode);
    config.m_streamMemorySize = g_memoryManager.m_streamPool.size;
    InitEngine(&config);

    g_listenerCtl[0].m_listener = (CListenerData *)AudioCreateListener(0, 4, 0, 0);
    g_listenerCtl[0].m_lastTime = 0.0f;
    g_listenerCtl[0].m_flow = 0;
    g_listenerCtl[1].m_listener = (CListenerData *)AudioCreateListener(0, 4, 0, 0);
    g_listenerCtl[1].m_lastTime = 0.0f;
    g_listenerCtl[1].m_flow = 0;
    CListenerSet *listeners = &m_listeners;
    listeners->m_listeners[0] = (CAudioListener *)&g_listenerCtl[0];
    AudioListenerPrepareA((int)g_listenerCtl[0].m_listener);
    AudioListenerPrepareB((int)g_listenerCtl[0].m_listener);
    listeners->m_listeners[1] = (CAudioListener *)&g_listenerCtl[1];
    AudioListenerPrepareA((int)g_listenerCtl[1].m_listener);
    SetListenerCount(listeners, 1);

    ((CAudioGame *)&m_vehicleAudio)->Init();
    SetSfxVolume(1.0f);
    m_bank = 0;
    m_bankMemory = 0;
    m_voiceMemory = 0;
    g_valueDB->m_registry.RegisterFloat("Master Sfx Volume", g_sfxVolumeGroup, &g_sfxVolumeScale,
                                        g_sfxVolumeCfg, 0.0f, 0.0f, 0, 0);
    m_6b5c = 0;
    m_6b60 = 1;
}

// FUNCTION: 0x00135240
// Takes the engine's memory, opens it and loads the generic sound bank; called again until it returns true.
bool CSoundMgr::Start()
{
    if (!m_bankMemory)
        m_bankMemory = g_memoryManager.m_soundBanks.TryAcquire(g_memoryManager.mode);
    if (!m_voiceMemory)
        m_voiceMemory = TryAcquireInline(g_memoryManager.m_soundVoices, g_memoryManager.mode);
    if (!OpenEngine(m_bankMemory, m_voiceMemory, 0x801C0, 0x400E0))
        return false;
    if (!m_bank) {
        m_bank = m_banks.Load(g_sfxBankPath, 1, 0x2000);
        if (!m_bank)
            return false;
    }
    StopAll();
    m_openState = 0x17;
    m_6b65 = false;
    ApplyOptions((CGameOptions *)&g_options);
    return true;
}

extern const float g_sfxScaleBc;
#pragma comment(linker, "/alternatename:?g_sfxScaleBc@@3MB=?g_identVolumeScale@@3MA")

// FUNCTION: 0x00135350 ?ApplyOptions@CSoundMgr@@QAEXPBUCGameOptions@@@Z
// Applies the player's sound options: the volumes, the DJ on or off (without him the songs follow each other) and the songs' flags.
// Must stay: g_sfxScaleBc, a second, const name of g_identVolumeScale, and the volatile stores.
void CSoundMgr::ApplyOptions(const CGameOptions *options)
{
    struct Mix
    {
        char  pad00[0x62D8];
        float volume;                   // +0x62D8 (g_musicPlayerVolume)
        char  pad62DC[8];
        float volume2;                  // +0x62E4 (g_musicStreamVolume)
        char  pad62E8[0x63A4 - 0x62E8];
        unsigned int streamFlags;       // +0x63A4 CMusicStream::m_flags, 8 = MUSICF_GO_ON
        char  pad63A8[0x6810 - 0x63A8];
        bool  useStream;                // +0x6810 CMusicPlayer::m_useStream
        char  pad6811[0x683C - 0x6811];
        unsigned char songFlags;        // +0x683C CMusicPlayer::m_songFlags, 2 = SONGF_GO_ON
        char  pad683D[0x68F8 - 0x683D];
        float levelA;                   // +0x68F8 of the DJ (g_djLineVolume)
        char  pad68FC[4];
        float levelB;                   // +0x6900 (g_identVolume)
        bool  djOff;                    // +0x6904 CMusicPlayer::m_djOff
    };
    Mix *mix = (Mix *)this;
    float volume;
    if (m_surround) {
        SetSfxVolume(options->sfxVolume * g_sfxVolumeStep * 0.66675f);
        volume = options->musicVolume * g_sfxVolumeStep * 0.75f;
    } else {
        SetSfxVolume(options->sfxVolume * g_sfxVolumeStep * krSoundOptionScale);
        volume = options->musicVolume * g_sfxVolumeStep;
    }
    mix->levelA = g_djVolumeScale * volume;
    // ONLY-MATCHING form: with plain stores the levelB product is worked out in front of them.
    MATCH_VOLATILE float *volumes = &mix->volume;
    volumes[0] = volume;
    volumes[3] = volume;
    mix->levelB = g_sfxScaleBc * volume;
    if (options->djOn) {
        mix->djOff = false;
        if (mix->useStream)
            mix->songFlags &= ~2;
        else
            mix->streamFlags &= ~8;
    } else {
        mix->djOff = true;
        if (mix->useStream)
            mix->songFlags |= 2;
        else
            mix->streamFlags |= 8;
    }
    CMusicPreset preset = g_musicPreset;
    for (int i = 0; i < (int)preset.count; i++) {
        unsigned char bits = options->songFlags[i];
        preset.entries[i].flags &= 0xFFFFFFF0;
        preset.entries[i].flags |= bits;
    }
}

// ==== data this file owns (values and order from the XBE) ====
CSoundMgr g_soundMgr;                                    // 0x0040B310
CB3SoundListener g_listenerCtl[2];                          // 0x00411E80
// ==== end of data ====
