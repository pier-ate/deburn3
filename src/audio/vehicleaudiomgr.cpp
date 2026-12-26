// Vehicle audio manager TU (config/tu_split.csv tu 389, 0x134ED0-0x135040, .CRT$XCU segment 370).
// Owns g_vehicleAudioMgr and constructs every vehicle sound object (vtables 0x3AD130-0x3AD190).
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
#include "game/locks.h"
#include "game/savegame.h"
#include "input/options.h"
#include "app/racetask.h"
#include "core/conv.h"
#include "gamemodes/statustable_aae48.h"

// The file's own constants, in the game's order (row 385 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krSoundOptionScale = 0.889f;

#ifndef B3_MVP
CVehicleAudioMgr g_vehicleAudioMgr;     // 0x0040E120, constructed by this TU's .CRT$XCU segment 370
#else
// MVP boot build (tools/mvplink.py): the object stays in the original .data blob. It is a hull: the music
// player g_musicPlayer (0x4115E8 = +0x34C8, which Func_13EF40 reaches as this+0x34C8), g_audioGame40E120 and
// the 0x40FAA4.. globals live inside it, so they must be the same storage. The XCU entry 0x2BB180 runs the
// constructor 0x134F80 / 0x134FE0, which only store the original vtables; this initialiser stores the same ones.
extern CVehicleAudioMgr g_vehicleAudioMgr;          // 0x0040E120
extern "C" const void *const vtbl_3AD130[];
extern "C" const void *const vtbl_3AD148[];
extern "C" const void *const vtbl_3AD15C[];
extern "C" const void *const vtbl_3AD190[];
static struct SVehicleAudioMgrInit
{
    static void Set(char *p, int n, int stride, const void *const *vt)
    {
        for (int i = 0; i < n; i++)
            *(const void *const **)(p + i * stride) = vt;
    }
    SVehicleAudioMgrInit()
    {
        char *m = (char *)&g_vehicleAudioMgr;
        Set(m + 0x10 + 0x210, 2, 0x1A0, vtbl_3AD130);
        Set(m + 0x10 + 0x550, 5, 0x168, vtbl_3AD15C);
        Set(m + 0xC70, 1, 0, vtbl_3AD148);
        Set(m + 0xD38, 5, 0xD0, vtbl_3AD190);
    }
} s_vehicleAudioMgrInit;
#endif

// FUNCTION: 0x00134ed0
// Car in EAX, record in ECX. The first two wheels take the front value, the rest the rear one.
void SetTrafficAudioParams(CTrafficAudioCar *car, const CTrafficAudioParams *params)
{
    car->m_model = params->m_model;
    car->m_front[3] = params->m_front[3];
    car->m_front[2] = params->m_front[1];
    car->m_front[1] = params->m_front[2];
    car->m_front[0] = params->m_front[0];
    car->m_rear[3] = params->m_rear[2];
    car->m_rear[2] = params->m_rear[0];
    car->m_rear[1] = params->m_rear[1];
    car->m_rear[0] = params->m_rear[3];

    for (int i = 0; i < car->m_numWheels; i++) {
        if (i < 2)
            car->m_wheels[i].m_param = car->m_front[0];
        else
            car->m_wheels[i].m_param = car->m_rear[0];
    }
}

// FUNCTION: 0x00134f80 ??0CVehicleAudioMgr@@
// `this` in ESI (saved by the initialiser 0x2BB180) because the sub-constructor 0x134FE0 is a COMDAT inline.
// The base-class vtable stores (CVehicleSound/CVehicleSoundSet) are dead and vanish, as in the game.
CVehicleAudioMgr::CVehicleAudioMgr()
{
}

// FUNCTION: 0x00134fe0 ??0CVehicleAudioSet@@
// An out-of-line inline (COMDAT, as an implicit constructor would be): its callers treat it as clobbering every
// scratch register (R6b), which puts CVehicleAudioMgr's `this` in ESI as in the game.
__declspec(noinline) inline CVehicleAudioSet::CVehicleAudioSet()
{
}

// ---- soundmgr.cpp before the merge (tools/filemerge.py) ----
extern float g_sfxVolumeStep;           // 0x003EC064 (0.01: a .data float owned elsewhere)

// CLock::TryAcquire (0x18BB0) as the game inlines it at 0x13526D and 0x1350F4.
static __forceinline int TryAcquireInline(CLock &lock, int id)
{
    if (lock.owner >= 0 && lock.owner != id)
        return 0;
    if (lock.busy != 0)
        return 0;
    lock.busy = -1;
    return lock.value;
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
void CSoundMgr::Init()
{
    m_surround = false;
    if (!m_effectsOn)
        LoadEffects();
    SSoundConfig config;
    config.m_00 = 11;
    config.m_04 = g_soundEngineTable;
    config.m_08 = 2;
    config.m_0c = 4;
    ((CEngineDsp *)((char *)this + 0x6910))->Init(m_effects);
    config.m_28 = g_soundEngineTable2;
    config.m_2c = 2;
    config.m_surround = m_surround;
    config.m_30 = 0x13;
    config.m_34 = 0x14;
    config.m_40 = 0x17;
    config.m_44 = 0x18;
    config.m_38 = 0x15;
    config.m_3c = 0x16;
    config.m_1c = g_fileDevice;
    config.m_10 = 2;
    config.m_14 = TryAcquireInline(g_statusTable.m_lock20, g_statusTable.mode);
    config.m_18 = g_statusTable.m_lock20.size;
    InitEngine(&config);

    g_listenerCtl[0].m_listener = (CSoundListener *)AudioCreateListener(0, 4, 0, 0);
    g_listenerCtl[0].m_04 = 0.0f;
    g_listenerCtl[0].m_flow = 0;
    g_listenerCtl[1].m_listener = (CSoundListener *)AudioCreateListener(0, 4, 0, 0);
    g_listenerCtl[1].m_04 = 0.0f;
    g_listenerCtl[1].m_flow = 0;
    CListenerSet *listeners = (CListenerSet *)((char *)this + 0x520);
    listeners->m_listeners[0] = (CAudioListener *)&g_listenerCtl[0];
    AudioListenerPrepareA((int)g_listenerCtl[0].m_listener);
    AudioListenerPrepareB((int)g_listenerCtl[0].m_listener);
    listeners->m_listeners[1] = (CAudioListener *)&g_listenerCtl[1];
    AudioListenerPrepareA((int)g_listenerCtl[1].m_listener);
    SetListenerCount(listeners, 1);

    ((CAudioGame *)((char *)this + 0x2E10))->Init();
    SetSfxVolume(1.0f);
    m_bank = 0;
    m_6b54 = 0;
    m_6b58 = 0;
    g_valueDB->m_registry.RegisterFloat("Master Sfx Volume", g_sfxVolumeGroup, &g_sfxVolumeScale,
                                        g_sfxVolumeCfg, 0.0f, 0.0f, 0, 0);
    m_6b5c = 0;
    m_6b60 = 1;
}

// FUNCTION: 0x00135240
bool CSoundMgr::Start()
{
    if (!m_6b54)
        m_6b54 = g_statusTable.m_rec044.TryAcquire(g_statusTable.mode);
    if (!m_6b58)
        m_6b58 = TryAcquireInline(g_statusTable.m_lock1E, g_statusTable.mode);
    if (!OpenEngine(m_6b54, m_6b58, 0x801C0, 0x400E0))
        return false;
    if (!m_bank) {
        m_bank = m_banks.Load(g_sfxBankPath, 1, 0x2000);
        if (!m_bank)
            return false;
    }
    StopAll();
    m_2e00 = 0x17;
    m_6b65 = false;
    ApplyOptions((CGameOptions *)&g_options);
    return true;
}

extern const float g_sfxScaleBc;
#pragma comment(linker, "/alternatename:?g_sfxScaleBc@@3MB=?g_sfxScaleB@@3MA")

// FUNCTION: 0x00135350 ?ApplyOptions@CSoundMgr@@QAEXPBUCGameOptions@@@Z
// g_sfxScaleB is read through a const alias (g_sfxScaleBc, ddc matched with an extern const object): with the MATCH_VOLATILE
// volume stores a non-const global would be reloaded after them. (formerly NONMATCHING score 3: only the g_sfxScaleB load comes after the two volume stores, game loads it right after the levelA store; tried: store orders, scaleB local, `float levelB = g_sfxScaleB * volume;` before the volume stores (sibling 0x153DBF shape: load right, mulss hoisted, score 7), volume2 = mix->volume, unescaping g_sfxScaleB in the driver puts the load right but hoists the mulss too; suspect: aliasing/escape of g_sfxScaleB or the volume fields being a real CMusicPlayer member; esc185 (all 3 with the
// escaped driver, all 7 with g_sfxScaleA/B unescaped and written by a noinline loader as 0x153B80 does, which the game's
// four plain references allow): levelB from mix->volume / mix->volume2, volume * scaleB, chained volume stores,
// levelB local before the volume stores, scaleB local after levelA, v2 local, levelB from volume/volume2 reload, scaleB*volume after the stores as two statements: all 7, the mulss is hoisted above the 0x62D8 store; best score 3)
void CSoundMgr::ApplyOptions(const CGameOptions *options)
{
    struct Mix
    {
        char  pad00[0x62D8];
        float volume;                   // +0x62D8 (g_sfxVolume)
        char  pad62DC[8];
        float volume2;                  // +0x62E4 (g_sfxVolume2)
        char  pad62E8[0x63A4 - 0x62E8];
        unsigned int flagsA;            // +0x63A4 bit 3 = mono (the CMusicStream flags)
        char  pad63A8[0x6810 - 0x63A8];
        bool  altMixer;                 // +0x6810
        char  pad6811[0x683C - 0x6811];
        unsigned char flagsB;           // +0x683C bit 1 = mono
        char  pad683D[0x68F8 - 0x683D];
        float levelA;                   // +0x68F8
        char  pad68FC[4];
        float levelB;                   // +0x6900
        bool  mono;                     // +0x6904
    };
    Mix *mix = (Mix *)this;
    float volume;
    if (m_surround) {
        SetSfxVolume(options->musicVolume * g_sfxVolumeStep * 0.66675f);
        volume = options->sfxVolume * g_sfxVolumeStep * 0.75f;
    } else {
        SetSfxVolume(options->musicVolume * g_sfxVolumeStep * krSoundOptionScale);
        volume = options->sfxVolume * g_sfxVolumeStep;
    }
    mix->levelA = g_sfxScaleA * volume;
    // MATCH_VOLATILE: plain stores let MSVC hoist the levelB multiply above them (ddc's only matching form).
    MATCH_VOLATILE float *volumes = &mix->volume;
    volumes[0] = volume;
    volumes[3] = volume;
    mix->levelB = g_sfxScaleBc * volume;
    if (options->stereo) {
        mix->mono = false;
        if (mix->altMixer)
            mix->flagsB &= ~2;
        else
            mix->flagsA &= ~8;
    } else {
        mix->mono = true;
        if (mix->altMixer)
            mix->flagsB |= 2;
        else
            mix->flagsA |= 8;
    }
    CMusicPreset preset = g_musicPreset;
    for (int i = 0; i < (int)preset.count; i++) {
        unsigned char bits = options->m_00[i];
        preset.entries[i].flags &= 0xFFFFFFF0;
        preset.entries[i].flags |= bits;
    }
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
const char *g_sfxBankPath = "sound\\generic.awd";        // 0x003EBFC8
float g_sfxVolumeScale = 1.0f;                           // 0x003EBFCC
extern float g_audio3EBFD0;
float g_audio3EBFD0 = 1.0f;                              // 0x003EBFD0
const char *g_sfxVolumeCfg = "../export/ValueDB/Sound/Voice.cfg"; // 0x003EBFD4
const char *g_sfxVolumeGroup = "Sound/Voice";            // 0x003EBFD8
int g_soundEngineTable[33] = {                           // 0x003EBFE0
    0, 8192, 0, 0, 4096, 0, 0, 4096, 0, 0, 8192, 0, 0, 2048, 0, 0, 2048, 0, 0, 2048, 0, 0, 2048, 0, 0, 2048, 0, 0, 2048,
    0, 0, 2048, 0,
};
float g_sfxVolumeStep = 0.01f;                           // 0x003EC064
int g_vehicleAudioAIMark = -1;                           // 0x003EC068 reset to 0 once the AI voices are cleared (vehicleaudio.cpp)
// ==== end of data ====
