// Sound manager set-up (config/tu_split.csv tu 390, 0x135040-0x1354A0, .CRT$XCU segment 371;
// header blocks H1 H2). CSoundMgr::Init opens the engine and registers the master volume,
// Start claims the bank and voice locks and loads the generic bank, ApplyOptions applies the
// saved volumes. Names are placeholders.
#include "core/hconst/h1.h"
#include "core/hconst/h2.h"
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

extern CLock g_audioLockA;              // 0x003FA67C (busy, owner, pad, value)
extern CLock g_audioLockB;              // 0x003FA69C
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
    config.m_14 = TryAcquireInline(g_audioLockB, g_localOwnerId);
    config.m_18 = g_audioLockB.pad;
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
        m_6b54 = ((CLock *)&g_audio3F9D04)->TryAcquire(g_localOwnerId);
    if (!m_6b58)
        m_6b58 = TryAcquireInline(g_audioLockA, g_localOwnerId);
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
        SetSfxVolume(options->musicVolume * g_sfxVolumeStep * 0.889f);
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
const char *g_sfxVolumeCfg = "../export/ValueDB/Sound/Voice.cfg"; // 0x003EBFD4
const char *g_sfxVolumeGroup = "Sound/Voice";            // 0x003EBFD8
int g_soundEngineTable[33] = {                           // 0x003EBFE0
    0, 8192, 0, 0, 4096, 0, 0, 4096, 0, 0, 8192, 0, 0, 2048, 0, 0, 2048, 0, 0, 2048, 0, 0, 2048, 0, 0, 2048, 0, 0, 2048,
    0, 0, 2048, 0,
};
float g_sfxVolumeStep = 0.01f;                           // 0x003EC064
CLock g_audioLockA;                                      // 0x003FA67C
CLock g_audioLockB;                                      // 0x003FA69C
// ==== end of data ====
