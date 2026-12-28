// The sound effects that are not tied to a car's engine (CSfxPlayer, 0x00411560): awards, takedowns, boost, menu
// cues and the test tones of the sound options. A sound's id is its name packed in base 40 (CgsIDFromString).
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
#include "world/entitymgr.h"            // g_worldTime
#include "vehicle/carentity.h"
#include "game/b3game.h"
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
#include "app/feloader.h"                // g_frontEnd
#include "gamemodes/modec.h"             // g_localSlotA, g_raceClockHeld
#include "frontend/carview.h"            // g_feShowCars
#include "net/netsession_min.h"         // g_menuFlow.m_current, g_netSession
#include "audio/soundparams.h"

// The file's own constants, in the game's order.
const CgsID kBoostLossSound = 0x5585572C7804B600ui64;  // "BOOSTLOSS", 0x0039C310
const CgsID kBoostGainSound = 0x558557275C523400ui64;  // "BOOSTGAIN", 0x0039C318
const CgsID kSfxTestL = 0xB7326F5B16F58000ui64;  // "SFXTESTL", 0x0039C320
const CgsID kSfxTestR = 0xB7326F5B17DFE000ui64;  // "SFXTESTR", 0x0039C328
const CgsID kStaticLoopSound = 0xB9268EAB22FDC000ui64;  // "STATICLP", 0x0039C330
const CgsID kBoostLoop = 0x5585572C77658800ui64;  // "BOOSTLOOP", 0x0039C338
const CgsID kFire = 0x6BF0BC91E1000000ui64;  // "FIRE", 0x0039C340
const CgsID kIntroL = 0xA8BC4BF8DD0E6000ui64;  // "P_INTRO_L", 0x0039C348
const CgsID kIntroR = 0xA8BC4BF8DD143C00ui64;  // "P_INTRO_R", 0x0039C350
const CgsID kShuntSound = 0xB77A0416DB9FF9C0ui64;  // "SHUNT_____", 0x0039C358
const CgsID kSlamSound = 0xB7FC61C5E1FFF9C0ui64;  // "SLAM______", 0x0039C360
const float krQuietCueVolume = 0.5f;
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

// FUNCTION: 0x0013fe10
// Sets the message cue gains and registers them in the value database (Sound/HUD.cfg). The order of the stores must
// stay.
void CSfxPlayer::Init()
{
    m_gameBank = 0;
    m_frontEndBank = 0;
    m_cooldown = 0;
    m_shuntCooldown = 0;
    m_unusedTimer = 0;
    m_testLevel = 1.0f;
    m_shunt3D = 0.8f;
    m_slam3D = 0.8f;
    m_popup = 0.2f;
    m_position = 0.8f;
    m_lap = 0.8f;
    m_touch = 0.8f;
    m_slam = 0.8f;
    m_slammed = 0.8f;
    m_takenDown = 1.0f;
    m_takenOut = 1.0f;
    m_crashEscape = 1.0f;
    m_crashBonus = 0.8f;
    m_voice = 0;
    m_testVoiceA = 0;
    m_testVoiceB = 0;
    m_01 = 0;
    m_busy = 0;
    g_valueDB->m_registry.RegisterFloat("Popup Message Volume", g_hudGroupGeneral, &m_popup, g_hudCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Position Message Volume", g_hudGroupGeneral, &m_position, g_hudCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Lap Message Volume", g_hudGroupGeneral, &m_lap, g_hudCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Touch Message Volume", g_hudGroupGeneral, &m_touch, g_hudCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Slam Message Volume", g_hudGroupGeneral, &m_slam, g_hudCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Slammed Message Volume", g_hudGroupGeneral, &m_slammed, g_hudCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Taken down Message Volume", g_hudGroupGeneral, &m_takenDown, g_hudCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Taken out Message Volume", g_hudGroupGeneral, &m_takenOut, g_hudCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Crash Escape Message Volume", g_hudGroupGeneral, &m_crashEscape, g_hudCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Crash Bonus Message Volume", g_hudGroupGeneral, &m_crashBonus, g_hudCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Lost Boost Segment Gain", g_hudGroupGeneral, &g_boostLossVolume, g_hudCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("Gained Boost Segment Gain", g_hudGroupGeneral, &g_boostGainVolume, g_hudCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("3d Shunt Vol", g_hudGroupAggr, &m_shunt3D, g_hudCfg, 0.0f, 0.0f, 0, 0);
    g_valueDB->m_registry.RegisterFloat("3d Slam Vol", g_hudGroupAggr, &m_slam3D, g_hudCfg, 0.0f, 0.0f, 0, 0);
}

// FUNCTION: 0x00140110
// Resets the player and loads the sounds of the event or those of the menus.
// The in-game bank (m_gameBank) and the front-end bank (m_frontEndBank) are never loaded together:
// switching first releases the other one and fails, so the caller retries next frame.
bool CSfxPlayer::LoadBanks(bool inGame)
{
    m_enabled = inGame;
    m_busy = 0;
    m_satNavDelay = 0;
    m_countBusy = 0;
    m_unusedDelay = 0;
    m_lastTick = 999;
    m_tickCount = 0;
    m_unusedTimer = 0;
    m_timeMark = 2;
    m_01 = 0;
    m_testLevel = 0.0f;
    m_voice = 0;
    m_testVoiceA = 0;
    m_testVoiceB = 0;
    m_swooshAlt = true;
    if (inGame) {
        if (m_frontEndBank) {
            g_soundMgr.m_banks.Unload(m_frontEndBank);
            m_frontEndBank = 0;
            return false;
        }
        if (!m_gameBank) {
            m_gameBank = g_soundMgr.m_banks.Load(GetGameBankName(), 1, 0x1000);
            if (!m_gameBank)
                return false;
        }
    } else {
        if (m_gameBank) {
            g_soundMgr.m_banks.Unload(m_gameBank);
            m_gameBank = 0;
            return false;
        }
        if (!m_frontEndBank) {
            m_frontEndBank = g_soundMgr.m_banks.Load(g_bankFrontEnd, 0, 0x2000);
            if (!m_frontEndBank)
                return false;
        }
    }
    m_cooldown = 0;
    m_shuntCooldown = 0;
    m_verticalStarted = false;
    m_started = false;
    m_backStarted = false;
    m_lastPlayers = -1;
    return true;
}

#define g_onlineCrashRulesMode IN_OBJECT(g_game, 0x2da88, char (*)[])  // 0x004D4C28 the rules object of Road Rage (CStageBase::mode)

// FUNCTION: 0x001401f0
// Per-frame tick of the cue player: counts every cue's cooldown down, plays
// the second half of the paint sound (PAINT2) when m_paint2Delay runs out, ages the sound-test voices (stopping them at
// zero) and announces players joining or leaving the lobby while its menu is open. In Road Rage it also ticks the last ten
// seconds of the time limit.
void CSfxPlayer::Update()
{
    g_soundRandom.Int();
    if (g_session && (char *)g_session->mode == g_onlineCrashRulesMode)
        PlayCountdownTick10(g_raceState.racerPool[0].progress.timeLimit - g_raceState.racerPool[0].progress.time);
    int &cooldownA = m_cooldown;
    int &cooldownB = m_shuntCooldown;
    if (cooldownA)
        cooldownA--;
    if (cooldownB)
        cooldownB--;
    if ((unsigned char)m_busy > 0)
        m_busy--;
    if (m_paint2Delay) {
        m_paint2Delay--;
        if (!m_paint2Delay)
            SfxPlayInline(m_frontEndBank, 0xA4F3B88DDAB40000ui64, 1.0f, 1.0f, false, 0.0f);
    }
    if (m_satNavDelay)
        m_satNavDelay--;
    if (m_unusedDelay)
        m_unusedDelay--;
    if (m_countBusy)
        m_countBusy--;
    int &timer14 = m_unusedTimer;
    if (timer14)
        timer14--;
    if (m_testLevel < 1.0f)
        m_testLevel += kTwentieth;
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
    if (g_session == &g_frontEnd && g_menuFlow.m_current) {
        struct Id { unsigned lo, hi; };
        const Id id = *(const Id *)&g_menuFlow.m_current->m_id;
        if (id.lo == 0xF8506AFE && id.hi == 0x94414018) {
            int &lastPlayers = m_lastPlayers;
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
// The shunt sound of two cars, at the place of the contact: skipped while the cooldown runs or when neither car is a
// human player (racer kind 0); when `other` is a player's the engine sounds are ducked for a moment.
void CSfxPlayer::PlayShunt(const CVec4 &pos, CCarEntity *other, CCarEntity *car)
{
    CONV_STACK_THIS();
    CONV_STACK(other);
    bool human = false;
    if (m_shuntCooldown > 0)
        return;
    if (other->m_racer->progress.kind != 0 && car->m_racer->progress.kind != 0)
        return;
    if (other->m_racer->progress.kind == 0)
        human = true;
    CSoundParams params;
    params.m_sound = FindBankSound(m_gameBank, &kShuntSound, 1);
    params.m_volume = m_shunt3D;
    params.m_frequency = (float)params.m_sound->m_data->m_sampleRate;
    params.m_pos.x = pos.x;
    params.m_pos.y = pos.y;
    params.m_priority = 2;
    params.m_pos.z = pos.z;
    if (human)
        g_engineDuckTime = g_worldTime + kPoint06;
    CVoice *voice = g_soundMgr.m_player.Play(&params);
    if (voice) {
        voice->m_rwSound->m_priorityWeight = 0xBF;
        voice->m_rwSound->m_priority = 0xFF;
    }
    m_shuntCooldown = 30;
}

// FUNCTION: 0x00140610
// The slam sound of two cars, like the shunt sound above: skipped while the cooldown (+0x50) runs or when neither
// car is a human player; the cue ducks the engine sounds, and is played at half volume when `other` is a player's.
void CSfxPlayer::PlaySlam(const CVec4 &pos, CCarEntity *other, CCarEntity *car)
{
    CONV_STACK_THIS();
    CONV_STACK(other);
    bool human = false;
    if (m_cooldown > 0)
        return;
    if (other->m_racer->progress.kind != 0 && car->m_racer->progress.kind != 0)
        return;
    if (other->m_racer->progress.kind == 0)
        human = true;
    CSoundParams params;
    params.m_sound = FindBankSound(m_gameBank, &kSlamSound, 1);
    params.m_volume = m_slam3D;
    params.m_frequency = (float)params.m_sound->m_data->m_sampleRate;
    g_engineDuckTime = g_worldTime + kPoint06;
    params.m_pos.x = pos.x;
    params.m_pos.y = pos.y;
    params.m_priority = 2;
    params.m_pos.z = pos.z;
    if (human)
        params.m_volume = params.m_volume * krQuietCueVolume;
    CVoice *voice = g_soundMgr.m_player.Play(&params);
    if (voice) {
        voice->m_rwSound->m_priorityWeight = 0xBF;
        voice->m_rwSound->m_priority = 0xFF;
    }
    m_cooldown = 30;
}

// FUNCTION: 0x001407b0
// The sound of an award message (kind and award: a row of g_awardRowTab, hud/primarymessage.cpp). By kind: 9 (bad news) BAD, 14 (a
// target reached) TROPHY, 4 the sounds of a takedown, higher for a double, triple.. or a row of them (a signature takedown has
// its own), 10 to 12 (medals) a DING first. Otherwise by the award: a SWOOSH and a DING that is higher for the better grades
// of rubbing, tailgating, slams.. and for the lead; MEDAL1/2; for boost skills one STAR for each level (`extra`).
// In a World Tour Road Rage the takedowns beyond the third target raise the pitch, and from the fifth TDOWNSP sounds.
// The one PlayTakedownHit call behind the `hit:` label must stay.
void CSfxPlayer::PlayAward(int kind, int award, int extra)
{
    switch (kind) {
    case 9:
        SfxPlayInline(m_gameBank, 0x5370D087C0000000ui64, 1.0f, 1.0f, false, 0.0f);
        return;
    case 14:
        SfxPlayInline(m_gameBank, 0xBEBB1CDB8DB40000ui64, 0.9f, 1.0f, false, 0.75f);
        return;
    case 4:
        if (award >= 0xAA && award <= 0xAE) {
            PlayTakedown(award - 0xAA);
            return;
        }
        if (award >= 0xAF && award <= 0xC2) {
            SfxPlayInline(m_gameBank, 0xBCB1BD0D08820000ui64, 1.0f, 1.0f, false, 0.0f);
            SfxPlayInline(m_gameBank, 0xBCB1BD0D08820000ui64, 1.0f, 1.0f, false, 0.0f);
            SfxPlayInline(m_gameBank, 0xBCB1BD0D08820000ui64, 1.0f, 1.0f, false, 0.0f);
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
            if (g_session && g_game.IsInSeries() && (char *)g_session->mode == g_onlineCrashRulesMode) {
                const int *targets = g_raceState.racerPool[0].progress.takedownTargets;
                d = g_raceState.racerPool[0].progress.takedowns - targets[2];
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
        SfxPlayInline(m_gameBank, 0x6048D35D03000000ui64, 1.0f, 1.0f, false, 0.0f);   // DING
        break;
    case 11:
        SfxPlayInline(m_gameBank, 0x6048D35D03000000ui64, 1.0f, 1.0f, false, 0.0f);
        break;
    case 12:
        SfxPlayInline(m_gameBank, 0x6048D35D03000000ui64, 1.0f, 1.0f, false, 0.0f);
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
        SfxPlayInline(m_gameBank, 0xB9A33E7654300000ui64, 0.75f, 1.0f, true, 0.0f);
        SfxPlayInline(m_gameBank, 0x6048D35D03000000ui64, 0.6f, 1.1224600076675415f, true, 0.25f);
        break;
    case 0x39: case 0x3C: case 0x3F: case 0x47: case 0x4F: case 0x57: case 0x5F: case 0x78: case 0x7D:
        SfxPlayInline(m_gameBank, 0xB9A33E7654300000ui64, 0.75f, 1.0f, true, 0.0f);
        SfxPlayInline(m_gameBank, 0x6048D35D03000000ui64, 0.7f, 1.189210057258606f, true, 0.25f);
        break;
    case 0x48: case 0x50: case 0x58: case 0x60: case 0x7E:
        SfxPlayInline(m_gameBank, 0xB9A33E7654300000ui64, 0.75f, 1.0f, true, 0.0f);
        SfxPlayInline(m_gameBank, 0x6048D35D03000000ui64, 0.8f, 1.2599200010299683f, true, 0.25f);
        break;
    case 0x83:
        PlaySpeedUp();
        return;
    case 0x88:
        SfxPlayInline(m_gameBank, 0xBCB1BD0D08820000ui64, 1.0f, 1.0f, false, 0.0f);
        SfxPlayInline(m_gameBank, 0xBCB1BD0D08820000ui64, 1.0f, 1.0f, false, 0.0f);
        g_engineDuckTime = g_worldTime + 0.5f;
        return;
    case 0xC5:
        g_engineDuckTime = g_worldTime + 0.25f;
        SfxPlayInline(m_gameBank, 0x940D6B9284900000ui64, 1.0f, 0.9438700079917908f, false, 0.0f);
        SfxPlayInline(m_gameBank, 0xB9A33E7654300000ui64, 0.7f, 1.0f, true, 0.0f);
        return;
    case 0xC6:
        g_engineDuckTime = g_worldTime + 0.25f;
        SfxPlayInline(m_gameBank, 0x940D6B9284900000ui64, 1.0f, 1.0f, false, 0.0f);
        SfxPlayInline(m_gameBank, 0xB9A33E7654300000ui64, 0.7f, 1.0f, true, 0.0f);
        return;
    case 0xC7:
        g_engineDuckTime = g_worldTime + 0.25f;
        SfxPlayInline(m_gameBank, 0x940D6B9378B40000ui64, 1.0f, 1.0f, false, 0.0f);
        SfxPlayInline(m_gameBank, 0xB9A33E7654300000ui64, 0.7f, 1.0f, true, 0.0f);
        return;
    case 0x71: case 0x72: case 0x73: case 0x74: case 0x75:
        SfxPlayInline(m_gameBank, 0xB9A33E7654300000ui64, 0.3f, 1.0f, true, 0.0f);
        SfxPlayInline(m_gameBank, 0xB9267F8F66000000ui64, 0.4f, 1.0f, true, 0.25f);
        if (extra >= 2)
            SfxPlayInline(m_gameBank, 0xB9267F8F66000000ui64, 0.5f, 1.0f, true, 0.5f);
        if (extra == 3) {
            SfxPlayInline(m_gameBank, 0xB9267F8F66000000ui64, 1.0f, 1.0f, true, 0.75f);
            return;
        }
        break;
    default:
        if (kind != 1 && kind != 2 && kind != 5 && kind != 6 && kind != 7 && kind != 8)
            break;
    case 0x37: case 0x3A: case 0x3D: case 0x40: case 0x45: case 0x4D: case 0x55: case 0x5D: case 0x76: case 0x7A: case 0x7B:
        SfxPlayInline(m_gameBank, 0xB9A33E7654300000ui64, 0.75f, 1.0f, true, 0.0f);
        SfxPlayInline(m_gameBank, 0x6048D35D03000000ui64, 0.5f, 1.0f, true, 0.25f);
        break;
    }
}

// FUNCTION: 0x00140d30
// The takedown hit, pitched up by 2, 3, 4 and 6 semitones like PlayTakedown; the second hit is quieter.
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
    SfxPlayInline(m_gameBank, 0xBCB1BCEECD400000ui64, m_takenDown, pitch, false, 0.0f);          // TDOWN
    SfxPlayInline(m_gameBank, 0xBCB1BCEECD400000ui64, m_takenDown * 0.5f, pitch, false, 0.0f);
    g_engineDuckTime = g_worldTime + 0.5f;
}

// FUNCTION: 0x00140df0
// The boost bar's gain cue (BOOSTGAIN), played twice at g_boostGainVolume.
void CSfxPlayer::PlayBoostGain()
{
    CSoundParams params;
    params.m_sound = FindBankSound(m_gameBank, &kBoostGainSound, 0);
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
    params.m_sound = FindBankSound(m_gameBank, &kBoostLossSound, 0);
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
// Plays a sound by id from a bank, or from any loaded bank when `bank` is 0.
// `loop` doesn't make it loop: it takes one of the voices (0x1CD8D0) instead of one of the 16 channels (0x1CD9F0). Both
// set bit 4 of +0x37 / +0x31: the slow motion doesn't lower the sound's pitch. `fade` is a delay in seconds before the
// sound starts (CSoundParams::m_fadeTime).
void CSfxPlayer::Play(void *bank, CgsID id, float volume, float pitch, bool loop, float fade)
{
    CSoundParams params;
    if (bank)
        params.m_sound = FindBankSound(bank, &id, 0);
    else
        params.m_sound = g_soundMgr.m_banks.FindSound(&id, 0);
    if (params.m_sound) {
        params.m_volume = volume;
        params.m_frequency = (float)params.m_sound->m_data->m_sampleRate * pitch;
        params.m_fadeTime = fade;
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
// The takedown sting, pitched up by the takedown level: 2, 3, 4 and 6 semitones (2^(n/12)); 99 adds a third hit.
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
        SfxPlayInline(m_gameBank, 0xBCB1BD0D08820000ui64, 1.0f, 1.0f, false, 0.0f);   // TDOWNSP
        break;
    }
    SfxPlayInline(m_gameBank, 0xBCB1BD0D08820000ui64, 1.0f, pitch, false, 0.0f);
    SfxPlayInline(m_gameBank, 0xBCB1BD0D08820000ui64, 1.0f, pitch, false, 0.0f);
    g_engineDuckTime = g_worldTime + 0.5f;
}

// FUNCTION: 0x001412b0
void CSfxPlayer::PlayMedal(int medal, bool ding)
{
    if (ding) {
        SfxPlayInline(m_gameBank, 0x6048D35D03000000ui64, 1.0f, 1.0f, false, 0.0f);   // DING
        return;
    }
    g_engineDuckTime = g_worldTime + 0.25f;
    if (medal == 2)
        SfxPlayInline(m_gameBank, 0x940D6B9284900000ui64, 1.0f, 0.94387f, false, 0.0f);   // MEDAL1
    else if (medal == 1)
        SfxPlayInline(m_gameBank, 0x940D6B9284900000ui64, 1.0f, 1.0f, false, 0.0f);
    else if (medal == 0)
        SfxPlayInline(m_gameBank, 0x940D6B9378B40000ui64, 1.0f, 1.0f, false, 0.0f);     // MEDAL2
    else
        return;
    SfxPlayInline(m_gameBank, 0xB9A33E7654300000ui64, 0.7f, 1.0f, true, 0.0f);         // SWOOSH
}

// FUNCTION: 0x00141370
void CSfxPlayer::PlayKbDelete()
{
    SfxPlayInline(m_frontEndBank, 0x87F985B778000000ui64, 0.3f, 1.0f, false, 0.0f);   // KBDEL
}

// FUNCTION: 0x001413a0
void CSfxPlayer::PlayKbMove()
{
    SfxPlayInline(m_frontEndBank, 0x880224A458A40000ui64, 0.3f, 1.0f, false, 0.0f);   // KBMOVE
}

// FUNCTION: 0x001413d0
void CSfxPlayer::PlayKbSelect()
{
    SfxPlayInline(m_frontEndBank, 0x88077E0F66D38000ui64, 0.3f, 1.0f, false, 0.0f);   // KBSELECT
}

// FUNCTION: 0x00141400
void CSfxPlayer::PlayVertical()
{
    if (!m_verticalStarted) {
        m_verticalStarted = true;
        if (m_enabled)
            SfxPlayInline(m_gameBank, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, true, 0.0f);    // VERTICAL
        else
            SfxPlayInline(m_frontEndBank, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, false, 0.0f);
    }
}

// FUNCTION: 0x00141440
void CSfxPlayer::PlaySelect()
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
void CSfxPlayer::PlayBack()
{
    if (!m_backStarted) {
        m_backStarted = true;
        if (m_enabled)
            SfxPlayInline(m_gameBank, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);    // BACK
        else
            SfxPlayInline(m_frontEndBank, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
    }
}

// FUNCTION: 0x001414c0
void CSfxPlayer::PlayGTurn()
{
    SfxPlayInline(m_frontEndBank, 0x735FBF1658400000ui64, kPoint06, 1.0f, false, 0.0f);    // GTURN
}

// FUNCTION: 0x001414f0
void CSfxPlayer::PlayRoadshow()
{
    SfxPlayInline(m_frontEndBank, 0xB299CF5E2352B000ui64, 0.6f, 1.0f, false, 0.0f);   // ROADSHOW
}

// FUNCTION: 0x00141520
void CSfxPlayer::PlayGlobeHigh()
{
    SfxPlayInline(m_frontEndBank, 0x722FC1FF9B963800ui64, 0.02f, 1.0f, false, 0.0f);   // GLOBEHIGH
}

// FUNCTION: 0x00141550
void CSfxPlayer::PlayResolve()
{
    SfxPlayInline(m_frontEndBank, 0xB1364C0B2E8A8000ui64, 0.4f, 1.0f, false, 0.0f);   // RESOLVE
}

// FUNCTION: 0x00141580
void CSfxPlayer::PlayIconHilite()
{
    if (!m_busy) {
        m_busy = 5;
        SfxPlayInline(m_frontEndBank, 0x7C84FEBD5F43FA40ui64, 0.4f, 1.0f, false, 0.0f);   // ICONHILITE
    }
}

// FUNCTION: 0x001415b0
void CSfxPlayer::PlayGSweep()
{
    SfxPlayInline(m_frontEndBank, 0x733C0C755C900000ui64, 0.24f, 1.0f, false, 0.0f);   // GSWEEP
}

// FUNCTION: 0x001415e0
void CSfxPlayer::PlayGameMade()
{
    SfxPlayInline(m_frontEndBank, 0x709430088FB41000ui64, 0.5f, 1.0f, false, 0.0f);   // GAMEMADE
}

// FUNCTION: 0x00141610
void CSfxPlayer::PlayGameShut()
{
    SfxPlayInline(m_frontEndBank, 0x709430F4887C8000ui64, 0.35f, 1.0f, false, 0.0f);   // GAMESHUT
}

// FUNCTION: 0x00141640
void CSfxPlayer::PlayJoinedGame()
{
    SfxPlayInline(m_frontEndBank, 0x84108E6819EC2440ui64, 0.5f, 1.0f, false, 0.0f);   // JOINEDGAME
}

// FUNCTION: 0x00141670
void CSfxPlayer::PlayPlayerJoin()
{
    SfxPlayInline(m_frontEndBank, 0xA6864CCE3352D480ui64, 0.5f, 1.0f, false, 0.0f);   // PLAYERJOIN
}

// FUNCTION: 0x001416a0
void CSfxPlayer::PlayPlayerLeft()
{
    SfxPlayInline(m_frontEndBank, 0xA6864CCE3DFE6C00ui64, 0.5f, 1.0f, false, 0.0f);   // PLAYERLEFT
}

// FUNCTION: 0x001416d0
void CSfxPlayer::PlayGameStart()
{
    SfxPlayInline(m_frontEndBank, 0x709430FF7FEBA000ui64, 0.5f, 1.0f, false, 0.0f);   // GAMESTART
}


// FUNCTION: 0x00141700
void CSfxPlayer::PlayShuntAtCar(CCarEntity *other, CCarEntity *car)
{
    PlayShunt(car->GetPosition(), other, car);
}

// FUNCTION: 0x00141750
void CSfxPlayer::PlayMulti()
{
    SfxPlayInline(m_gameBank, 0x96695B9936200000ui64, 1.0f, 1.0f, false, 0.0f);   // MULTI
}

// FUNCTION: 0x00141780
void CSfxPlayer::PlayNMulti()
{
    SfxPlayInline(m_gameBank, 0x9B19A72E3AF40000ui64, 1.0f, 1.0f, false, 0.0f);   // NMULTI
}

// FUNCTION: 0x001417b0
void CSfxPlayer::PlaySteal()
{
    SfxPlayInline(m_gameBank, 0xB929D77B9C000000ui64, 1.0f, 1.0f, false, 0.0f);   // STEAL
}

// FUNCTION: 0x001417e0
void CSfxPlayer::PlayCashBonus()
{
    if (!m_busy) {
        SfxPlayInline(m_gameBank, 0x59515DBEAC000000ui64, 1.0f, 1.0f, false, 0.0f);   // CASH
        m_busy = 1;
    }
}

// FUNCTION: 0x00141810
void CSfxPlayer::PlayHBreak()
{
    if (!m_busy) {
        SfxPlayInline(m_gameBank, 0x769034D7F95C0000ui64, 1.0f, 1.0f, false, 0.0f);   // HBREAK
        m_busy = 1;
    }
}

// FUNCTION: 0x00141840
void CSfxPlayer::PlayCBreak()
{
    SfxPlayInline(m_gameBank, 0x5975A035F95C0000ui64, 1.0f, 1.0f, false, 0.0f);   // CBREAK
}

// FUNCTION: 0x00141870
void CSfxPlayer::PlaySpeedUp()
{
    SfxPlayInline(m_gameBank, 0xB894EB49168A0000ui64, 1.0f, 1.0f, false, 0.0f);   // SPEEDUP
}

// FUNCTION: 0x001419f0
// Plays the "FLASH" sound. The id must be declared in front of the parameters.
void PlayFlash()
{
    CgsID id = 0x6C51001C37800000ui64;
    CSoundParams params;
    params.m_sound = g_soundMgr.m_banks.FindSound(&id, 0);
    if (params.m_sound) {
        params.m_volume = 1.0f;
        params.m_frequency = (float)params.m_sound->m_data->m_sampleRate;
        params.m_fadeTime = 0.0f;
        params.m_priority = 1;
        CVoice *voice = g_soundMgr.m_player.PlayLooped(&params);
        if (voice)
            voice->flags31 |= 0x10;
    }
}


// FUNCTION: 0x00141b00
// Starts the left and right test tones (panned hard left and right) for the sound options.
void CSfxPlayer::StartSpeakerTest()
{
    m_testLevel = 1.0f;
    if (!m_testVoiceA) {
        CSoundParams params;
        params.m_sound = FindBankSound(m_frontEndBank, &kSfxTestL, 0);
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
        params.m_sound = FindBankSound(m_frontEndBank, &kSfxTestR, 0);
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


// FUNCTION: 0x00141d20
// Starts the boost loop and the fire sound at the player's car, so that he hears the effects' volume in the sound options.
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

// FUNCTION: 0x00141f90
void CSfxPlayer::PlayTallySwoosh(float volume, float pitch)
{
    if (m_cooldown == 0) {
        if (pitch < 2.0f)
            Play(m_gameBank, 0xB9A33E7654300000ui64, volume, pitch, true, 0.15f);
        else
            Play(m_gameBank, 0xB9A33E7654300000ui64, volume, pitch, true, 0.0f);
        m_cooldown = 5;
    }
}

// FUNCTION: 0x00141ff0
void CSfxPlayer::PlayCountLoop()
{
    if (!m_busy) {
        Play(0, 0x5B5CED8476000000ui64, 0.6f, 1.0f, true, 0.0f);
        m_busy = 2;
    }
}

// FUNCTION: 0x00142020
// Starts the static noise of the car viewer (while the next car loads) at a random offset into its first 80000 samples.
void CSfxVoiceOwner::PlayStart()
{
    if (voice)
        return;
    CSoundParams params;
    params.m_sound = FindBankSound(bank, &kStaticLoopSound, 0);
    if (params.m_sound) {
        params.m_volume = 0.25f;        // 0x3B1730
        params.m_frequency = (float)params.m_sound->m_data->m_sampleRate;
        params.m_voice = g_audioRandom.Int() % 80000;
        params.m_priority = 1;
        voice = g_soundMgr.m_player.Play(&params);
        if (voice)
            voice->flags37 |= 0x10;
    }
}


// FUNCTION: 0x00142200
// The stereo intro sting: the left half panned left, then the same block re-used for the right.
void CSfxPlayer::PlayIntro()
{
    if (!m_busy) {
        CSoundParams params;
        params.m_sound = FindBankSound(m_frontEndBank, &kIntroL, 0);
        if (params.m_sound) {
            params.m_volume = 0.5f;
            params.m_frequency = (float)params.m_sound->m_data->m_sampleRate;
            params.m_priority = 1;
            params.m_pan = -1.0f;
            g_soundMgr.m_player.Play(&params);
        }
        params.m_sound = FindBankSound(m_frontEndBank, &kIntroR, 0);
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
        Play(m_frontEndBank, 0xA8C5D19D149A0000ui64, 1.0f, 1.0f, true, 0.15f);    // "P_SWSH1"
    else
        Play(m_frontEndBank, 0xA8C5D19D1AB48000ui64, 1.0f, 1.0f, true, 0.15f);    // "P_SWSH2"
    m_swooshAlt = !m_swooshAlt;
}

// FUNCTION: 0x00142390
void CSfxPlayer::PlayCash()
{
    Play(m_frontEndBank, 0xA8B667C926300000ui64, 1.0f, 1.0f, false, 0.2f);         // "P_CASH"
}

// FUNCTION: 0x001423c0
void CSfxPlayer::PlayPointsMulti()
{
    Play(m_frontEndBank, 0xA8C02E2F34AC8000ui64, 1.0f, 1.0f, false, 0.2f);          // "P_MULTI"
}

// FUNCTION: 0x001423f0
void CSfxPlayer::PlayTrophy()
{
    Play(m_frontEndBank, 0xBEBB1CDB8DB40000ui64, 0.45f, 1.0f, false, 0.0f);         // "TROPHY"
}

// FUNCTION: 0x00142420
void CSfxPlayer::PlayDing()
{
    Play(m_frontEndBank, 0x6048D35D03000000ui64, 0.7f, 1.0f, false, 0.0f);          // "DING"
}

// FUNCTION: 0x00142450
void CSfxPlayer::PlayPaint()
{
    if (!m_busy) {
        Play(m_frontEndBank, 0xA4F3B88CE6900000ui64, 1.0f, 1.0f, false, 0.0f);      // "PAINT1"
        m_busy = 8;
        m_paint2Delay = 0x10;
    }
}

// FUNCTION: 0x00142480
void CSfxPlayer::PlayTickBox()
{
    Play(m_frontEndBank, 0xBD608E178EA1C000ui64, 1.0f, 1.0f, false, 0.0f);          // "TICK_BOX"
}
