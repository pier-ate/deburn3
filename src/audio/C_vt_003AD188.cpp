// Sound-effect cues of the CSfxPlayer (0x00411560) and its Play entry point (config/tu_split.csv
// tu 397, 0x13E980-0x1418A0, .CRT$XCU segment 378; header blocks H1 H2 H3 H5 H4). vtable 0x3AD188.
// Decompiled: CAudioGame::Init, GetGameBankName, the listener control (vtable 0x3AD188),
// LoadBanks, PlayTakedownHit and the cue tail. Not yet: 0x13EA20-0x13FE10 bodies, 0x1401F0-0x140D30.
// Sound ids are base-40 names (build/agent_w3d/cgs.py).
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
#include "core/consts/oldnames.h"
#include "core/inobject.h"
#include "audio/sfxplayer.h"
#include "audio/sound3d.h"
#include "core/rdataconst.h"
#include "audio/ambientaudio.h"
#include "core/conv.h"
#include "core/maths.h"
#include "core/assign.h"
#include "core/valuedb.h"
#include "audio/soundmgr.h"
#include "debug/entitymgr.h"            // g_worldTime
#include "vehicle/carentity.h"
#include "game/raceobj.h"
#include "audio/audiogame.h"
#include "audio/vehicleaudiomgr.h"
#include "audio/listener.h"
#include "audio/trackaudio.h"
#include "audio/proximityaudio.h"
#include "camera/enginedsp.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "cg1/cgsid.h"
#include "game/racers.h"
#include "race/playerflow.h"
#include "gamemodes/gamemode.h"
#include "audio/musicplayerdata.h"
#include "camera/emitterspec.h"
#include "cg1/audioengine.h"
#include "vehicle/netsnapshot.h"          // g_session
#include "game/eventrequest.h"           // g_tracker
#include "app/feloader.h"                // g_feLoader
#include "gamemodes/modec.h"             // g_localSlotA, g_752D30
#include "frontend/C_vt_003AB4E8.h"      // g_feShowCars
#include "net/netsession_min.h"         // g_menuFlow.m_current, g_netSession
#include "audio/soundparams.h"

// The file's own constants, in the game's order (row 395 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const CgsID kTakedownHitSoundA = 0x5585572C7804B600ui64;  // 0x0039C310
const CgsID kTakedownHitSoundB = 0x558557275C523400ui64;  // 0x0039C318
const CgsID kSfxTestL = 0xB7326F5B16F58000ui64;  // "SFXTESTL", 0x0039C320
const CgsID kSfxTestR = 0xB7326F5B17DFE000ui64;  // "SFXTESTR", 0x0039C328
const CgsID kStartSound = 0xB9268EAB22FDC000ui64;  // 0x0039C330
const CgsID kBoostLoop = 0x5585572C77658800ui64;  // "BOOSTLOOP", 0x0039C338
const CgsID kFire = 0x6BF0BC91E1000000ui64;  // "FIRE", 0x0039C340
const CgsID kIntroL = 0xA8BC4BF8DD0E6000ui64;  // "P_INTRO_L", 0x0039C348
const CgsID kIntroR = 0xA8BC4BF8DD143C00ui64;  // "P_INTRO_R", 0x0039C350
const CgsID kCarPosCue = 0xB77A0416DB9FF9C0ui64;  // read by 0x140480, 0x0039C358
const CgsID kCarPosCueB = 0xB7FC61C5E1FFF9C0ui64;  // read by 0x140610, 0x0039C360
const float krQuietCueVolume = 0.5f;
float g_streamNearDist = 10.0f;                       // 0x003EC240
int g_reverbRoomApplied = -10001;                     // 0x003EC254: the room level last sent to the DSP
const char *g_hudCfg           = "../export/ValueDB/Sound/HUD.cfg";   // 0x003EC258
const char *g_hudGroupAggr     = "Sound/Hud/Aggressive Driving";      // 0x003EC25C
const char *g_hudGroupGeneral  = "Sound/Hud/General";                 // 0x003EC260
const char *g_bankFrontEnd = "sound\\fe.awd";         // 0x003EC264
float g_boostLossVolume = 0.8f;                       // 0x003EC268
float g_boostGainVolume = 1.0f;                       // 0x003EC26C

const char *GetGameBankName();
extern int g_reverbRoomApplied;         // 0x003EC254 (last lRoom sent to the DSP; -10001 = none)
extern float g_streamNearDist;          // 0x003EC240 (.data, 10.0)

// Engine-sound ducking: the vehicle sounds stay quiet until this world time (0x0040E12C).
// Really a field (+0xC) of g_vehicleAudioMgr (audio/vehicleaudiomgr.h) that is not declared there yet.
#define g_engineDuckTime IN_OBJECT(g_vehicleAudioMgr, 0xc, float *)  // 0x0040E12C

// CSfxPlayer with its gains as named members. TODO(header): merge into audio/sfxplayer.h (padding at +0x01, +0x14, +0x20..+0x5C there).
// Real members matter: VC then knows that two of them never overlap, which is what lets the stores sink behind the pushes.
struct CSfxPlayerGains
{
    char  m_enabled;            // +0x00
    char  m_01;                 // +0x01
    char  pad02[2];
    int   m_voice;              // +0x04
    int   m_testVoiceA;         // +0x08
    int   m_testVoiceB;         // +0x0C
    int   m_10;                 // +0x10
    int   m_14;                 // +0x14
    int   m_18;                 // +0x18
    float m_testLevel;          // +0x1C
    float m_popup;              // +0x20 "Popup Message Volume" and so on: the names of Sound/HUD.cfg
    float m_position;           // +0x24
    float m_lap;                // +0x28
    float m_touch;              // +0x2C
    float m_slam;               // +0x30
    float m_slammed;            // +0x34
    float m_takenDown;          // +0x38
    float m_takenOut;           // +0x3C
    float m_crashEscape;        // +0x40
    float m_crashBonus;         // +0x44
    int   m_testTimer;          // +0x48
    int   m_4C;                 // +0x4C
    int   m_cooldown;           // +0x50
    int   m_54;                 // +0x54
    float m_shunt3D;            // +0x58
    float m_slam3D;             // +0x5C
    int   m_lastTick;           // +0x60
    int   m_tickCount;          // +0x64
    char  m_68;                 // +0x68
    char  m_busy;               // +0x69
    char  pad6A[0x78 - 0x6A];
    int   m_bankA;              // +0x78
    int   m_bankB;              // +0x7C
};

// FUNCTION: 0x0013fe10 (MATCH m34x 37 -> 0, plain C++: the gains as real members, no pointer array; the four addresses that get a register
// (+0x58 +0x5C +0x20 +0x24) are the ones set first, the voice fields are cleared after the gains. Older notes: k1a 39 unchanged, 136 whole-function forms (a gain struct with inlined setters, arrays): 259+; i3a 72 -> 39: the real registry and a native g_valueDB in the harness (72 -> 66), then ~2,300
// generated forms: the position gain stored last, the crash bonus gain with the other array elements (66 -> 39); every gain as a
// plain named pointer or through an inlined setter 111-260. h15a 84 -> 72 (~4200 climbed forms: which stores go through the array element and their order).
// Lead: twelve plain named pointers and no array give the game's homes (popup / shunt / slam / position in ECX / ESI / EDI / EBP,
// the other eight spilled to [esp]..[esp+0x1c]) but 83-142: the stores then schedule late as in the game, the pushes do not. h8a unchanged: 25 forms without the pointer array (reference setters, plain fields) 312-379;
//h2h 261 -> 84 (about 1000 generated forms, build/agent_h2h/ini.py, ini2.py, ini3.py): the eight
// message gains' addresses live in a stack array (the game's 0x20 frame, [esp]..[esp+0x1c]), each filled in the same statement as the store
// through it, `*(vol[i] = p) = v`; CONV_EXPOSE keeps the array in memory (without it VC promotes it to registers, 346-378). The other
// four addresses are named pointers. Left: the game stores +0x20, +0x44, +0x58, +0x5C, +0x24 last, between the pushes of the first
// RegisterFloat call; in that source order the element pointer moves from EDX to ECX here (118-145), so they are written earlier.
// Tried before: volatile array 148, plain array / named pointers 261, loop fill 377)
// Sets the message cue gains and registers them in the value database (Sound/HUD.cfg).
void CSfxPlayer::Init()
{
    CSfxPlayerGains *g = (CSfxPlayerGains *)this;
    g->m_bankA = 0;
    g->m_bankB = 0;
    g->m_cooldown = 0;
    g->m_54 = 0;
    g->m_14 = 0;
    g->m_testLevel = 1.0f;
    g->m_shunt3D = 0.8f;
    g->m_slam3D = 0.8f;
    g->m_popup = 0.2f;
    g->m_position = 0.8f;
    g->m_lap = 0.8f;
    g->m_touch = 0.8f;
    g->m_slam = 0.8f;
    g->m_slammed = 0.8f;
    g->m_takenDown = 1.0f;
    g->m_takenOut = 1.0f;
    g->m_crashEscape = 1.0f;
    g->m_crashBonus = 0.8f;
    g->m_voice = 0;
    g->m_testVoiceA = 0;
    g->m_testVoiceB = 0;
    g->m_01 = 0;
    g->m_busy = 0;
    g_valueDB->m_registry.RegisterFloat("Popup Message Volume", g_hudGroupGeneral, &g->m_popup, g_hudCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Position Message Volume", g_hudGroupGeneral, &g->m_position, g_hudCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Lap Message Volume", g_hudGroupGeneral, &g->m_lap, g_hudCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Touch Message Volume", g_hudGroupGeneral, &g->m_touch, g_hudCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Slam Message Volume", g_hudGroupGeneral, &g->m_slam, g_hudCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Slammed Message Volume", g_hudGroupGeneral, &g->m_slammed, g_hudCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Taken down Message Volume", g_hudGroupGeneral, &g->m_takenDown, g_hudCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Taken out Message Volume", g_hudGroupGeneral, &g->m_takenOut, g_hudCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Crash Escape Message Volume", g_hudGroupGeneral, &g->m_crashEscape, g_hudCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Crash Bonus Message Volume", g_hudGroupGeneral, &g->m_crashBonus, g_hudCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Lost Boost Segment Gain", g_hudGroupGeneral, &g_boostLossVolume, g_hudCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Gained Boost Segment Gain", g_hudGroupGeneral, &g_boostGainVolume, g_hudCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("3d Shunt Vol", g_hudGroupAggr, &g->m_shunt3D, g_hudCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("3d Slam Vol", g_hudGroupAggr, &g->m_slam3D, g_hudCfg, 0.0f, 0.0f, 0, 0);
}

// FUNCTION: 0x00140110
// The in-game bank (m_channelA) and the front-end bank (m_channelB) are never loaded together:
// switching first releases the other one and fails, so the caller retries next frame.
// TODO(header): +0x01, +0x14, +0x54, +0x6A, +0x6B, +0x70 and +0x74 are fields inside CSfxPlayer's pads.
bool CSfxPlayer::LoadBanks(bool inGame)
{
    m_enabled = inGame;
    m_busy = 0;
    pad6A[0] = 0;
    m_countBusy = 0;
    pad6A[1] = 0;
    m_lastTick = 999;
    m_tickCount = 0;
    *(int *)pad14 = 0;
    *(int *)(pad6D + (0x74 - 0x6D)) = 2;
    pad01[0] = 0;
    m_testLevel = 0.0f;
    m_voice = 0;
    m_testVoiceA = 0;
    m_testVoiceB = 0;
    m_swooshAlt = true;
    if (inGame) {
        if (m_channelB) {
            g_soundMgr.m_banks.Unload((void *)m_channelB);
            m_channelB = 0;
            return false;
        }
        if (!m_channelA) {
            m_channelA = (int)g_soundMgr.m_banks.Load(GetGameBankName(), 1, 0x1000);
            if (!m_channelA)
                return false;
        }
    } else {
        if (m_channelA) {
            g_soundMgr.m_banks.Unload((void *)m_channelA);
            m_channelA = 0;
            return false;
        }
        if (!m_channelB) {
            m_channelB = (int)g_soundMgr.m_banks.Load(g_bankFrontEnd, 0, 0x2000);
            if (!m_channelB)
                return false;
        }
    }
    m_cooldown = 0;
    *(int *)(pad54) = 0;
    m_verticalStarted = false;
    m_started = false;
    m_backStarted = false;
    *(int *)(pad6D + (0x70 - 0x6D)) = -1;
    return true;
}

#define g_mode_4D4C28 IN_OBJECT(g_game, 0x2da88, char (*)[])  // 0x004D4C28 a game-mode rules object (CLink::mode)


#define g_mode_4D4C28 IN_OBJECT(g_game, 0x2da88, char (*)[])  // 0x004D4C28 a game-mode rules object (CLink::mode)

// FUNCTION: 0x001401f0
// Per-frame tick of the cue player (this on the stack, ret 4): counts every cue's cooldown down, plays
// the delayed cue when +0x68 runs out, ages the sound-test voices (stopping them at zero) and announces
// players joining or leaving a lobby (session 0x4D4008 with the menu-flow event sink in its state).
void CSfxPlayer::Func_1401F0()
{
    g_rand4A1BE0.Int();
    if (g_session && *(char **)((char *)g_session + 0x1B8) == g_mode_4D4C28)
        PlayCountdownTick10(g_raceState.racerPool[0].progress.startTimer - g_raceState.racerPool[0].progress.time);
    int &cooldownA = m_cooldown;
    int &cooldownB = *(int *)pad54;         // +0x54
    if (cooldownA)
        cooldownA--;
    if (cooldownB)
        cooldownB--;
    if ((unsigned char)m_busy > 0)
        m_busy--;
    if (m_68) {
        m_68--;
        if (!m_68)
            SfxPlayInline(m_channelB, 0xA4F3B88DDAB40000ui64, 1.0f, 1.0f, false, 0.0f);
    }
    if (pad6A[0])
        pad6A[0]--;
    if (pad6A[1])
        pad6A[1]--;
    if (m_countBusy)
        m_countBusy--;
    int &timer14 = *(int *)pad14;
    if (timer14)
        timer14--;
    if (m_testLevel < 1.0f)
        m_testLevel += g_k3A69BC;
    if (m_testTimer) {
        m_testTimer--;
        CSound3DParams params;
        params.volume = m_testLevel;
        if (m_testVoiceA)
            ((CSound3D *)m_testVoiceA)->SetParams(&params);
        if (m_testVoiceB)
            ((CSound3D *)m_testVoiceB)->SetParams(&params);
        if (!m_testTimer) {
            if (m_testVoiceA) {
                m_testVoiceA->Stop();
                m_testVoiceA = 0;
            }
            if (m_testVoiceB) {
                m_testVoiceB->Stop();
                m_testVoiceB = 0;
            }
        }
    }
    m_verticalStarted = false;
    m_started = false;
    m_backStarted = false;
    if ((void *)g_session == (void *)&g_frontEnd && g_menuFlow.m_current) {
        struct Id { unsigned lo, hi; };
        const Id id = *(const Id *)((char *)g_menuFlow.m_current + 8);
        if (id.lo == 0xF8506AFE && id.hi == 0x94414018) {
            int &lastPlayers = *(int *)(pad6D + (0x70 - 0x6D));
            if (lastPlayers != g_netSession.m_numPlayers) {
                if (lastPlayers == -1) {
                    lastPlayers = g_netSession.m_numPlayers;
                    return;
                }
                if (g_netSession.m_numPlayers < lastPlayers) {
                    if (g_netSession.m_numPlayers == 0)
                        PlayGameShut();
                    else
                        PlayPlayerLeft();
                } else {
                    PlayPlayerJoin();
                }
                lastPlayers = g_netSession.m_numPlayers;
            }
        }
    }
}

// FUNCTION: 0x00140480
// A positional cue for two cars: skipped while the previous one runs (+0x54) or when neither car is a
// human player (racer kind 0); a human car's cue also ducks the engine sounds for a moment.
void CSfxPlayer::Func_140480(const CVec4 &pos, CCarEntity *other, CCarEntity *car)
{
    CONV_STACK_THIS();
    CONV_STACK(other);
    bool human = false;
    if (*(int *)((char *)this + 0x54) > 0)
        return;
    if (*(int *)((char *)other->m_racer + 0x1920) != 0 && *(int *)((char *)car->m_racer + 0x1920) != 0)
        return;
    if (*(int *)((char *)other->m_racer + 0x1920) == 0)
        human = true;
    CSoundParams params;
    params.m_sound = FindBankSound((void *)m_channelA, &kCarPosCue, 1);
    params.m_volume = *(float *)((char *)this + 0x58);
    params.m_frequency = (float)params.m_sound->m_data->m_sampleRate;
    params.m_pos.x = pos.x;
    params.m_pos.y = pos.y;
    params.m_priority = 2;
    params.m_pos.z = pos.z;
    if (human)
        g_engineDuckTime = g_worldTime + g_k387C04;
    CVoice *voice = g_soundMgr.m_player.Play(&params);
    if (voice) {
        *((unsigned char *)*(void **)((char *)voice + 0xC) + 0x87) = 0xBF;
        *((unsigned char *)*(void **)((char *)voice + 0xC) + 0x84) = 0xFF;
    }
    *(int *)((char *)this + 0x54) = 30;
}

// FUNCTION: 0x00140610
// The cue of 0x140480 for the other cue sound: skipped while the cooldown (+0x50) runs or when neither
// car is a human player; the cue ducks the engine sounds and a human car's is played at half volume.
void CSfxPlayer::Func_140610(const CVec4 &pos, CCarEntity *other, CCarEntity *car)
{
    CONV_STACK_THIS();
    CONV_STACK(other);
    bool human = false;
    if (m_cooldown > 0)
        return;
    if (*(int *)((char *)other->m_racer + 0x1920) != 0 && *(int *)((char *)car->m_racer + 0x1920) != 0)
        return;
    if (*(int *)((char *)other->m_racer + 0x1920) == 0)
        human = true;
    CSoundParams params;
    params.m_sound = FindBankSound((void *)m_channelA, &kCarPosCueB, 1);
    params.m_volume = *(float *)((char *)this + 0x5C);
    params.m_frequency = (float)params.m_sound->m_data->m_sampleRate;
    g_engineDuckTime = g_worldTime + g_k387C04;
    params.m_pos.x = pos.x;
    params.m_pos.y = pos.y;
    params.m_priority = 2;
    params.m_pos.z = pos.z;
    if (human)
        params.m_volume = params.m_volume * krQuietCueVolume;
    CVoice *voice = g_soundMgr.m_player.Play(&params);
    if (voice) {
        *((unsigned char *)*(void **)((char *)voice + 0xC) + 0x87) = 0xBF;
        *((unsigned char *)*(void **)((char *)voice + 0xC) + 0x84) = 0xFF;
    }
    m_cooldown = 30;
}

// (mvploop61: a trap hit at every award cue; MVP-tested.) Harness-visible since esc59: it used to cost Play
// 0x141010 and StartTakeLoop 0x13F2C0 their match only because the driver's aligned caller held a CVec4 (EBX
// taken from 0x1C9E50 below Play, esc57); the game's caller 0x54700 realigns to 8, now CONV_ALIGN_NEED.
// FUNCTION: 0x001407b0
// The single PlayTakedownHit call is shared through a `hit:` label: d < 5 && d > level jumps to it
// with d, every other path sets d = level first (the game's `jg 97c; 97a: mov eax,edi`).
// The award/cue sound for a result kind (and, for kind 4, the takedown level from the award id).
// Kinds 9, 14 and 10-12 play one cue; kind 4 plays the takedown sting; then the award id picks the
// bonus cue chain (CASH/DING pairs by medal, speed-up, count cues). `this` in EAX, ret 0xC.
void CSfxPlayer::PlayAward(int kind, int award, int extra)
{
    switch (kind) {
    case 9:
        SfxPlayInline(m_channelA, 0x5370D087C0000000ui64, 1.0f, 1.0f, false, 0.0f);
        return;
    case 14:
        SfxPlayInline(m_channelA, 0xBEBB1CDB8DB40000ui64, 0.9f, 1.0f, false, 0.75f);
        return;
    case 4:
        if (award >= 0xAA && award <= 0xAE) {
            PlayTakedown(award - 0xAA);
            return;
        }
        if (award >= 0xAF && award <= 0xC2) {
            SfxPlayInline(m_channelA, 0xBCB1BD0D08820000ui64, 1.0f, 1.0f, false, 0.0f);
            SfxPlayInline(m_channelA, 0xBCB1BD0D08820000ui64, 1.0f, 1.0f, false, 0.0f);
            SfxPlayInline(m_channelA, 0xBCB1BD0D08820000ui64, 1.0f, 1.0f, false, 0.0f);
            g_engineDuckTime = g_worldTime + 0.5f;
            return;
        }
        {
            int level = 0;
            int d;
            if (award == 0x93)
                level = 0;
            else if (award == 0xA3 || award == 0x9F)
                level = 1;
            else if (award == 0xA4 || award == 0xA0)
                level = 2;
            else if (award == 0xA5 || award == 0xA1)
                level = 3;
            else if (award == 0xA6 || award == 0xA2)
                level = 4;
            if (g_session && g_game.Is370() && *(char **)((char *)g_session + 0x1B8) == g_mode_4D4C28) {
                int *other = *(int **)((char *)&g_raceState.racerPool[0] + 0x1150);
                d = *(int *)((char *)&g_raceState.racerPool[0] + 0x1138) - other[2];
                if (d > 0) {
                    if (d < 5) {
                        if (d > level)
                            goto hit;
                    } else {
                        if (d > 4) {
                            int l = d - 5;
                            PlayTakedown(l > 4 ? 4 : l);
                            return;
                        }
                        break;
                    }
                }
            }
            d = level;
        hit:
            PlayTakedownHit(d);
            return;
        }
    case 10:
        SfxPlayInline(m_channelA, 0x6048D35D03000000ui64, 1.0f, 1.0f, false, 0.0f);   // DING
        break;
    case 11:
        SfxPlayInline(m_channelA, 0x6048D35D03000000ui64, 1.0f, 1.0f, false, 0.0f);
        break;
    case 12:
        SfxPlayInline(m_channelA, 0x6048D35D03000000ui64, 1.0f, 1.0f, false, 0.0f);
        break;
    case 5:
        break;
    case 6:
        break;
    case 7:
        break;
    case 8:
        break;
    case 13:
        break;
    }
    switch (award) {
    case 0x38: case 0x3B: case 0x3E: case 0x41: case 0x46: case 0x4E: case 0x56: case 0x5E: case 0x77: case 0x7C:
        SfxPlayInline(m_channelA, 0xB9A33E7654300000ui64, 0.75f, 1.0f, true, 0.0f);
        SfxPlayInline(m_channelA, 0x6048D35D03000000ui64, 0.6f, 1.1224600076675415f, true, 0.25f);
        break;
    case 0x39: case 0x3C: case 0x3F: case 0x47: case 0x4F: case 0x57: case 0x5F: case 0x78: case 0x7D:
        SfxPlayInline(m_channelA, 0xB9A33E7654300000ui64, 0.75f, 1.0f, true, 0.0f);
        SfxPlayInline(m_channelA, 0x6048D35D03000000ui64, 0.7f, 1.189210057258606f, true, 0.25f);
        break;
    case 0x48: case 0x50: case 0x58: case 0x60: case 0x7E:
        SfxPlayInline(m_channelA, 0xB9A33E7654300000ui64, 0.75f, 1.0f, true, 0.0f);
        SfxPlayInline(m_channelA, 0x6048D35D03000000ui64, 0.8f, 1.2599200010299683f, true, 0.25f);
        break;
    case 0x83:
        PlaySpeedUp();
        return;
    case 0x88:
        SfxPlayInline(m_channelA, 0xBCB1BD0D08820000ui64, 1.0f, 1.0f, false, 0.0f);
        SfxPlayInline(m_channelA, 0xBCB1BD0D08820000ui64, 1.0f, 1.0f, false, 0.0f);
        g_engineDuckTime = g_worldTime + 0.5f;
        return;
    case 0xC5:
        g_engineDuckTime = g_worldTime + 0.25f;
        SfxPlayInline(m_channelA, 0x940D6B9284900000ui64, 1.0f, 0.9438700079917908f, false, 0.0f);
        SfxPlayInline(m_channelA, 0xB9A33E7654300000ui64, 0.7f, 1.0f, true, 0.0f);
        return;
    case 0xC6:
        g_engineDuckTime = g_worldTime + 0.25f;
        SfxPlayInline(m_channelA, 0x940D6B9284900000ui64, 1.0f, 1.0f, false, 0.0f);
        SfxPlayInline(m_channelA, 0xB9A33E7654300000ui64, 0.7f, 1.0f, true, 0.0f);
        return;
    case 0xC7:
        g_engineDuckTime = g_worldTime + 0.25f;
        SfxPlayInline(m_channelA, 0x940D6B9378B40000ui64, 1.0f, 1.0f, false, 0.0f);
        SfxPlayInline(m_channelA, 0xB9A33E7654300000ui64, 0.7f, 1.0f, true, 0.0f);
        return;
    case 0x71: case 0x72: case 0x73: case 0x74: case 0x75:
        SfxPlayInline(m_channelA, 0xB9A33E7654300000ui64, 0.3f, 1.0f, true, 0.0f);
        SfxPlayInline(m_channelA, 0xB9267F8F66000000ui64, 0.4f, 1.0f, true, 0.25f);
        if (extra >= 2)
            SfxPlayInline(m_channelA, 0xB9267F8F66000000ui64, 0.5f, 1.0f, true, 0.5f);
        if (extra == 3) {
            SfxPlayInline(m_channelA, 0xB9267F8F66000000ui64, 1.0f, 1.0f, true, 0.75f);
            return;
        }
        break;
    default:
        if (kind != 1 && kind != 2 && kind != 5 && kind != 6 && kind != 7 && kind != 8)
            break;
    case 0x37: case 0x3A: case 0x3D: case 0x40: case 0x45: case 0x4D: case 0x55: case 0x5D: case 0x76: case 0x7A: case 0x7B:
        SfxPlayInline(m_channelA, 0xB9A33E7654300000ui64, 0.75f, 1.0f, true, 0.0f);
        SfxPlayInline(m_channelA, 0x6048D35D03000000ui64, 0.5f, 1.0f, true, 0.25f);
        break;
    }
}

// FUNCTION: 0x00140d30
// The takedown hit, pitched up a semitone per level like PlayTakedown; the second hit is quieter.
// A level above 4 leaves the pitch unset (the original reads an uninitialised stack slot).
void CSfxPlayer::PlayTakedownHit(int level)
{
    float pitch;
    switch (level) {
    case 0:
        pitch = 1.0f;
        break;
    case 1:
        pitch = 1.12246f;
        break;
    case 2:
        pitch = 1.18921f;
        break;
    case 3:
        pitch = 1.25992f;
        break;
    case 4:
        pitch = 1.41421f;
        break;
    }
    SfxPlayInline(m_channelA, 0xBCB1BCEECD400000ui64, TakedownVolume(), pitch, false, 0.0f);          // TDOWN
    SfxPlayInline(m_channelA, 0xBCB1BCEECD400000ui64, TakedownVolume() * 0.5f, pitch, false, 0.0f);
    g_engineDuckTime = g_worldTime + 0.5f;
}

// FUNCTION: 0x00140df0
// The boost bar's second cue (id 0x558557275C523400, name unknown), played twice at g_boostGainVolume.
void CSfxPlayer::PlayBoostGain()
{
    CSoundParams params;
    params.m_sound = FindBankSound((void *)m_channelA, &kTakedownHitSoundB, 0);
    if (params.m_sound) {
        params.m_volume = g_boostGainVolume;
        params.m_frequency = (float)params.m_sound->m_data->m_sampleRate;
        params.m_priority = 1;
        CVoice *voice = g_soundMgr.m_player.Play(&params);
        if (voice) {
            voice->flags37 |= 0x10;
            voice = g_soundMgr.m_player.Play(&params);
            if (voice)
                voice->flags37 |= 0x10;
        }
    }
}

// FUNCTION: 0x00140ef0
// The boost bar's loss cue (BOOSTLOSS from the in-game bank, at its own volume and the sound's own rate).
void CSfxPlayer::PlayBoostLoss()
{
    CSoundParams params;
    params.m_sound = FindBankSound((void *)m_channelA, &kTakedownHitSoundA, 0);
    if (params.m_sound) {
        params.m_volume = g_boostLossVolume;
        params.m_frequency = (float)params.m_sound->m_data->m_sampleRate;
        params.m_priority = 1;
        CVoice *voice = g_soundMgr.m_player.Play(&params);
        if (voice)
            voice->flags37 |= 0x10;
    }
}

// FUNCTION: 0x00140fe0
void CSfxPlayer::PlayCount()
{
    if (!m_countBusy) {
        SfxPlayInline(0, 0x5B5CED8476000000ui64, 0.25f, 1.0f, false, 0.0f);   // COUNT
        m_countBusy = 2;
    }
}

// FUNCTION: 0x00141010
// Plays a sound by id from a bank (channel), or from any loaded bank when the channel is 0.
// `loop` picks the engine's player (0x1CD8D0) over the streamed one (0x1CD9F0); both mark the voice
// as a cue's (bit 4 of +0x37 / +0x31). `this` is unused (ret 0x18).
void CSfxPlayer::Play(int channel, CgsID id, float volume, float pitch, bool loop, float fade)
{
    CSoundParams params;
    if (channel)
        params.m_sound = FindBankSound((void *)channel, &id, 0);
    else
        params.m_sound = g_soundMgr.m_banks.FindSound(&id, 0);
    if (params.m_sound) {
        params.m_volume = volume;
        params.m_frequency = (float)params.m_sound->m_data->m_sampleRate * pitch;
        params.m_34 = fade;
        params.m_priority = 1;
        if (loop) {
            CVoice *voice = g_soundMgr.m_player.Play(&params);
            if (voice)
                voice->flags37 |= 0x10;
        } else {
            CVoice *voice = g_soundMgr.m_player.PlayLooped(&params);
            if (voice)
                voice->flags31 |= 0x10;
        }
    }
}

// FUNCTION: 0x00141150
// The takedown sting, pitched up a semitone per takedown level (2^(n/12)); 99 adds a third hit.
void CSfxPlayer::PlayTakedown(int level)
{
    float pitch = 1.0f;
    switch (level) {
    case 0:
        pitch = 1.0f;
        break;
    case 1:
        pitch = 1.12246f;
        break;
    case 2:
        pitch = 1.18921f;
        break;
    case 3:
        pitch = 1.25992f;
        break;
    case 4:
        pitch = 1.41421f;
        break;
    case 99:
        pitch = 1.0f;
        SfxPlayInline(m_channelA, 0xBCB1BD0D08820000ui64, 1.0f, 1.0f, false, 0.0f);   // TDOWNSP
        break;
    }
    SfxPlayInline(m_channelA, 0xBCB1BD0D08820000ui64, 1.0f, pitch, false, 0.0f);
    SfxPlayInline(m_channelA, 0xBCB1BD0D08820000ui64, 1.0f, pitch, false, 0.0f);
    g_engineDuckTime = g_worldTime + 0.5f;
}

// FUNCTION: 0x001412b0
void CSfxPlayer::PlayMedal(int medal, bool ding)
{
    if (ding) {
        SfxPlayInline(m_channelA, 0x6048D35D03000000ui64, 1.0f, 1.0f, false, 0.0f);   // DING
        return;
    }
    g_engineDuckTime = g_worldTime + 0.25f;
    if (medal == 2)
        SfxPlayInline(m_channelA, 0x940D6B9284900000ui64, 1.0f, 0.94387f, false, 0.0f);   // MEDAL1
    else if (medal == 1)
        SfxPlayInline(m_channelA, 0x940D6B9284900000ui64, 1.0f, 1.0f, false, 0.0f);
    else if (medal == 0)
        SfxPlayInline(m_channelA, 0x940D6B9378B40000ui64, 1.0f, 1.0f, false, 0.0f);     // MEDAL2
    else
        return;
    SfxPlayInline(m_channelA, 0xB9A33E7654300000ui64, 0.7f, 1.0f, true, 0.0f);         // SWOOSH
}

// FUNCTION: 0x00141370
void CSfxPlayer::PlayKbDelete()
{
    SfxPlayInline(m_channelB, 0x87F985B778000000ui64, 0.3f, 1.0f, false, 0.0f);   // KBDEL
}

// FUNCTION: 0x001413a0
void CSfxPlayer::PlayKbMove()
{
    SfxPlayInline(m_channelB, 0x880224A458A40000ui64, 0.3f, 1.0f, false, 0.0f);   // KBMOVE
}

// FUNCTION: 0x001413d0
void CSfxPlayer::PlayKbSelect()
{
    SfxPlayInline(m_channelB, 0x88077E0F66D38000ui64, 0.3f, 1.0f, false, 0.0f);   // KBSELECT
}

// FUNCTION: 0x00141400
void CSfxPlayer::Func_141400()
{
    if (!m_verticalStarted) {
        m_verticalStarted = true;
        if (m_enabled)
            SfxPlayInline(m_channelA, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, true, 0.0f);    // VERTICAL
        else
            SfxPlayInline(m_channelB, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, false, 0.0f);
    }
}

// FUNCTION: 0x00141440
void CSfxPlayer::Func_141440()
{
    if (!m_started) {
        m_started = true;
        if (m_enabled)
            SfxPlayInline(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);    // SELECT
        else
            SfxPlayInline(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
    }
}

// FUNCTION: 0x00141480
void CSfxPlayer::Func_141480()
{
    if (!m_backStarted) {
        m_backStarted = true;
        if (m_enabled)
            SfxPlayInline(m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);    // BACK
        else
            SfxPlayInline(m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
    }
}

// FUNCTION: 0x001414c0
void CSfxPlayer::PlayGTurn()
{
    SfxPlayInline(m_channelB, 0x735FBF1658400000ui64, g_k387C04, 1.0f, false, 0.0f);   // GTURN
}

// FUNCTION: 0x001414f0
void CSfxPlayer::PlayRoadshow()
{
    SfxPlayInline(m_channelB, 0xB299CF5E2352B000ui64, 0.6f, 1.0f, false, 0.0f);   // ROADSHOW
}

// FUNCTION: 0x00141520
void CSfxPlayer::PlayGlobeHigh()
{
    SfxPlayInline(m_channelB, 0x722FC1FF9B963800ui64, 0.02f, 1.0f, false, 0.0f);   // GLOBEHIGH
}

// FUNCTION: 0x00141550
void CSfxPlayer::PlayResolve()
{
    SfxPlayInline(m_channelB, 0xB1364C0B2E8A8000ui64, 0.4f, 1.0f, false, 0.0f);   // RESOLVE
}

// FUNCTION: 0x00141580
void CSfxPlayer::PlayIconHilite()
{
    if (!m_busy) {
        m_busy = 5;
        SfxPlayInline(m_channelB, 0x7C84FEBD5F43FA40ui64, 0.4f, 1.0f, false, 0.0f);   // ICONHILITE
    }
}

// FUNCTION: 0x001415b0
void CSfxPlayer::PlayGSweep()
{
    SfxPlayInline(m_channelB, 0x733C0C755C900000ui64, 0.24f, 1.0f, false, 0.0f);   // GSWEEP
}

// FUNCTION: 0x001415e0
void CSfxPlayer::PlayGameMade()
{
    SfxPlayInline(m_channelB, 0x709430088FB41000ui64, 0.5f, 1.0f, false, 0.0f);   // GAMEMADE
}

// FUNCTION: 0x00141610
void CSfxPlayer::PlayGameShut()
{
    SfxPlayInline(m_channelB, 0x709430F4887C8000ui64, 0.35f, 1.0f, false, 0.0f);   // GAMESHUT
}

// FUNCTION: 0x00141640
void CSfxPlayer::PlayJoinedGame()
{
    SfxPlayInline(m_channelB, 0x84108E6819EC2440ui64, 0.5f, 1.0f, false, 0.0f);   // JOINEDGAME
}

// FUNCTION: 0x00141670
void CSfxPlayer::PlayPlayerJoin()
{
    SfxPlayInline(m_channelB, 0xA6864CCE3352D480ui64, 0.5f, 1.0f, false, 0.0f);   // PLAYERJOIN
}

// FUNCTION: 0x001416a0
void CSfxPlayer::PlayPlayerLeft()
{
    SfxPlayInline(m_channelB, 0xA6864CCE3DFE6C00ui64, 0.5f, 1.0f, false, 0.0f);   // PLAYERLEFT
}

// FUNCTION: 0x001416d0
void CSfxPlayer::PlayGameStart()
{
    SfxPlayInline(m_channelB, 0x709430FF7FEBA000ui64, 0.5f, 1.0f, false, 0.0f);   // GAMESTART
}


// FUNCTION: 0x00141700
void CSfxPlayer::Func_141700(CCarEntity *other, CCarEntity *car)
{
    Func_140480(car->GetPosition(), other, car);
}

// FUNCTION: 0x00141750
void CSfxPlayer::PlayMulti()
{
    SfxPlayInline(m_channelA, 0x96695B9936200000ui64, 1.0f, 1.0f, false, 0.0f);   // MULTI
}

// FUNCTION: 0x00141780
void CSfxPlayer::PlayNMulti()
{
    SfxPlayInline(m_channelA, 0x9B19A72E3AF40000ui64, 1.0f, 1.0f, false, 0.0f);   // NMULTI
}

// FUNCTION: 0x001417b0
void CSfxPlayer::PlaySteal()
{
    SfxPlayInline(m_channelA, 0xB929D77B9C000000ui64, 1.0f, 1.0f, false, 0.0f);   // STEAL
}

// FUNCTION: 0x001417e0
void CSfxPlayer::PlayCashBonus()
{
    if (!m_busy) {
        SfxPlayInline(m_channelA, 0x59515DBEAC000000ui64, 1.0f, 1.0f, false, 0.0f);   // CASH
        m_busy = 1;
    }
}

// FUNCTION: 0x00141810
void CSfxPlayer::PlayHBreak()
{
    if (!m_busy) {
        SfxPlayInline(m_channelA, 0x769034D7F95C0000ui64, 1.0f, 1.0f, false, 0.0f);   // HBREAK
        m_busy = 1;
    }
}

// FUNCTION: 0x00141840
void CSfxPlayer::PlayCBreak()
{
    SfxPlayInline(m_channelA, 0x5975A035F95C0000ui64, 1.0f, 1.0f, false, 0.0f);   // CBREAK
}

// FUNCTION: 0x00141870
void CSfxPlayer::PlaySpeedUp()
{
    SfxPlayInline(m_channelA, 0xB894EB49168A0000ui64, 1.0f, 1.0f, false, 0.0f);   // SPEEDUP
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
extern const float g_k387C04 = 0.06f;                    // 0x00387C04
// ==== end of data ====

// ---- audio_005.cpp before the merge (tools/filemerge.py) ----
// FUNCTION: 0x001419f0
// The CgsID is declared before the CSoundParams, so its two stores come before the parameter-block defaults.
void PlayMenuLoop()
{
    CgsID id = 0x6C51001C37800000ui64;
    CSoundParams params;
    params.m_sound = g_soundMgr.m_banks.FindSound(&id, 0);
    if (params.m_sound) {
        params.m_volume = 1.0f;
        params.m_frequency = (float)params.m_sound->m_data->m_sampleRate;
        params.m_34 = 0.0f;
        params.m_priority = 1;
        CVoice *voice = g_soundMgr.m_player.PlayLooped(&params);
        if (voice)
            voice->flags31 |= 0x10;
    }
}

// ---- audio_006.cpp before the merge (tools/filemerge.py) ----

// FUNCTION: 0x00141b00
// Starts the left and right test tones (panned hard left and right) for the sound options.
void CSfxPlayer::StartSpeakerTest()
{
    m_testLevel = 1.0f;
    if (!m_testVoiceA) {
        CSoundParams params;
        params.m_sound = FindBankSound((void *)m_channelB, &kSfxTestL, 0);
        if (params.m_sound) {
            params.m_volume = 1.0f;
            params.m_frequency = (float)params.m_sound->m_data->m_sampleRate;
            params.m_priority = 1;
            params.m_looped = true;
            params.m_pan = -1.0f;
            m_testVoiceA = g_soundMgr.m_player.Play(&params);
        }
    }
    if (!m_testVoiceB) {
        CSoundParams params;
        params.m_sound = FindBankSound((void *)m_channelB, &kSfxTestR, 0);
        if (params.m_sound) {
            params.m_volume = 1.0f;
            params.m_frequency = (float)params.m_sound->m_data->m_sampleRate;
            params.m_priority = 1;
            params.m_looped = true;
            params.m_pan = 1.0f;
            m_testVoiceB = g_soundMgr.m_player.Play(&params);
        }
    }
    m_testTimer = 3600;
}

// ---- audio_007.cpp before the merge (tools/filemerge.py) ----

// FUNCTION: 0x00141d20
// Starts the boost loop and the fire sound at the player car for the sound options.
void CSfxPlayer::StartEffectsTest()
{
    if (!m_testVoiceA) {
        CSoundParams params;
        params.m_sound = g_soundMgr.m_banks.FindSound(&kBoostLoop, 0);
        if (params.m_sound) {
            params.m_volume = 1.0f;
            params.m_frequency = (float)params.m_sound->m_data->m_sampleRate;
            params.m_priority = 1;
            params.m_looped = true;
            const CVec4 &pos = g_playerCar->m_matrix->row[3];
            params.m_x = pos.x;
            params.m_y = pos.y;
            params.m_z = pos.z;
            m_testVoiceA = g_soundMgr.m_player.Play(&params);
            if (m_testVoiceA)
                m_testVoiceA->flags37 |= 0x10;
        }
        m_testLevel = 0.0f;
    }
    if (!m_testVoiceB) {
        CSoundParams params;
        params.m_sound = g_soundMgr.m_banks.FindSound(&kFire, 0);
        if (params.m_sound) {
            params.m_volume = 1.0f;
            params.m_frequency = (float)params.m_sound->m_data->m_sampleRate;
            params.m_priority = 1;
            params.m_looped = true;
            const CVec4 &pos = g_playerCar->m_matrix->row[3];
            params.m_x = pos.x;
            params.m_y = pos.y;
            params.m_z = pos.z;
            m_testVoiceB = g_soundMgr.m_player.Play(&params);
            if (m_testVoiceB)
                m_testVoiceB->flags37 |= 0x10;
        }
        m_testTimer = 3600;
    }
}

// ---- audio_008.cpp before the merge (tools/filemerge.py) ----
// FUNCTION: 0x00141f90
void CSfxPlayer::Func_141F90(float volume, float pitch)
{
    if (m_cooldown == 0) {
        if (pitch < 2.0f)
            Play(m_channelA, 0xB9A33E7654300000ui64, volume, pitch, true, 0.15f);
        else
            Play(m_channelA, 0xB9A33E7654300000ui64, volume, pitch, true, 0.0f);
        m_cooldown = 5;
    }
}

// FUNCTION: 0x00141ff0
void CSfxPlayer::Func_141FF0()
{
    if (!m_busy) {
        Play(0, 0x5B5CED8476000000ui64, 0.6f, 1.0f, true, 0.0f);
        m_busy = 2;
    }
}

// ---- audio_009.cpp before the merge (tools/filemerge.py) ----
// FUNCTION: 0x00142020
// Starts the sound at a random offset into its first 80000 samples.
void CSfxVoiceOwner::PlayStart()
{
    if (voice)
        return;
    CSoundParams params;
    params.m_sound = FindBankSound(bank, &kStartSound, 0);
    if (params.m_sound) {
        params.m_volume = 0.25f;        // esc62: the game reads 0.25 (0x3B1730); 0.5f matched the masking harness
        params.m_frequency = (float)params.m_sound->m_data->m_sampleRate;
        params.m_voice = g_audioRandom.Int() % 80000;
        params.m_priority = 1;
        voice = g_soundMgr.m_player.Play(&params);
        if (voice)
            voice->flags37 |= 0x10;
    }
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
// ==== end of data ====

// ---- audio_011.cpp before the merge (tools/filemerge.py) ----

// FUNCTION: 0x00142200
// The stereo intro sting: the left half panned left, then the same block re-used for the right.
void CSfxPlayer::PlayIntro()
{
    if (!m_busy) {
        CSoundParams params;
        params.m_sound = FindBankSound((void *)m_channelB, &kIntroL, 0);
        if (params.m_sound) {
            params.m_volume = 0.5f;
            params.m_frequency = (float)params.m_sound->m_data->m_sampleRate;
            params.m_priority = 1;
            params.m_pan = -1.0f;
            g_soundMgr.m_player.Play(&params);
        }
        params.m_sound = FindBankSound((void *)m_channelB, &kIntroR, 0);
        if (params.m_sound) {
            params.m_pan = 1.0f;
            g_soundMgr.m_player.Play(&params);
        }
        m_busy = 20;
    }
}

// FUNCTION: 0x00142340
void CSfxPlayer::PlaySwoosh()
{
    if (m_swooshAlt)
        Play(m_channelB, 0xA8C5D19D149A0000ui64, 1.0f, 1.0f, true, 0.15f);    // "P_SWSH1"
    else
        Play(m_channelB, 0xA8C5D19D1AB48000ui64, 1.0f, 1.0f, true, 0.15f);    // "P_SWSH2"
    m_swooshAlt = !m_swooshAlt;
}

// FUNCTION: 0x00142390
void CSfxPlayer::PlayCash()
{
    Play(m_channelB, 0xA8B667C926300000ui64, 1.0f, 1.0f, false, 0.2f);         // "P_CASH"
}

// ---- audio_012.cpp before the merge (tools/filemerge.py) ----
// FUNCTION: 0x001423c0
void CSfxPlayer::Func_1423C0()
{
    Play(m_channelB, 0xA8C02E2F34AC8000ui64, 1.0f, 1.0f, false, 0.2f);
}

// FUNCTION: 0x001423f0
void CSfxPlayer::Func_1423F0()
{
    Play(m_channelB, 0xBEBB1CDB8DB40000ui64, 0.45f, 1.0f, false, 0.0f);
}

// FUNCTION: 0x00142420
void CSfxPlayer::Func_142420()
{
    Play(m_channelB, 0x6048D35D03000000ui64, 0.7f, 1.0f, false, 0.0f);
}

// FUNCTION: 0x00142450
void CSfxPlayer::Func_142450()
{
    if (!m_busy) {
        Play(m_channelB, 0xA4F3B88CE6900000ui64, 1.0f, 1.0f, false, 0.0f);
        m_busy = 8;
        m_68 = 0x10;
    }
}

// FUNCTION: 0x00142480
void CSfxPlayer::Func_142480()
{
    Play(m_channelB, 0xBD608E178EA1C000ui64, 1.0f, 1.0f, false, 0.0f);
}
