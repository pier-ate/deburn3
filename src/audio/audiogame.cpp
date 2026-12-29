// The game's audio as a whole (CAudioGame): set-up, the load stages before an event, the per-frame update, the
// volume groups and the takedown camera's "take" loop.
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
#include "core/inobject.h"
#include "audio/sfxplayer.h"
#include "audio/sound3d.h"
#include "core/rdataconst.h"
#include "audio/carscrape.h"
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
#include "vehicle/snapshotbuffer.h"       // g_session
#include "game/eventrequest.h"           // g_carViewer
#include "app/feloader.h"                // g_frontEnd
#include "gamemodes/onlinemodeglobals.h" // g_firstPlayerCar, g_raceClockHeld
#include "frontend/carview.h"            // g_feShowCars
#include "net/netsession.h"             // g_menuFlow.m_current, g_netSession

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory.
const float krTakeEndPitch   = 0.08f;
const float krTakeLoopSeconds = 3.0f;

// The first part of the take loop, in which the pitch of the other sounds falls, is a plain variable, so the point where it
// turns (seconds before the end) is worked out at start-up.
float g_takeFadeSeconds = 2.0f;                                             // 0x003EC22C
extern const float krTakePitchTurnTime = krTakeLoopSeconds - g_takeFadeSeconds;      // 0x005A8558 1

// How loud each of the 15 sound groups is in each scene: [scene * 15 + group] for the twelve scenes (EAudioScene), the bits of
// the mask that UpdateStreamGroupMask sets. The row of AUDIOSCENE_DJ, from 0x004198B8, takes its volumes from variables:
// it is filled at start-up (0x2BC0F0).
extern float g_duckedGroupVolumeA, g_duckedGroupVolumeB;
SStreamGroupDef g_streamGroupDefs[180] = {               // 0x004191B0
    { 1.0f, 0.4f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.25f, 0 }, { 1.0f, 0.5f, 0 },
    { 1.0f, 0.45f, 0 }, { 1.0f, 0.1f, 0 }, { 1.0f, 0.9f, 0 }, { 1.0f, 0.0f, 0 }, { 1.0f, 0.7f, 0 }, { 1.0f, 1.0f, 0 },
    { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 0.5f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 },
    { 1.0f, 1.0f, 0 }, { 1.0f, 1.2f, 0 }, { 1.0f, 0.6f, 0 }, { 1.0f, 0.35f, 0 }, { 1.0f, 0.7f, 0 }, { 1.0f, 0.9f, 0 },
    { 1.0f, 0.0f, 0 }, { 1.0f, 2.0f, 1 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 },
    { 1.0f, 0.5f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 0.9f, 0 }, { 1.0f, 1.0f, 0 },
    { 1.0f, 0.45f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 1 }, { 1.0f, 3.0f, 1 }, { 1.0f, 1.0f, 0 },
    { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.1f, 1 },
    { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 0.45f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 0.9f, 0 },
    { 1.0f, 1.0f, 0 }, { 1.0f, 0.7f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 },
    { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 },
    { 1.0f, 0.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 0.9f, 0 }, { 1.0f, 0.0f, 0 }, { 1.0f, 0.7f, 0 }, { 1.0f, 1.0f, 0 },
    { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 0.4f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 },
    { 1.0f, 1.0f, 0 }, { 1.0f, 0.95f, 0 }, { 1.0f, 0.9f, 1 }, { 1.0f, 0.45f, 0 }, { 1.0f, 0.7f, 0 }, { 1.0f, 0.7f, 0 },
    { 1.0f, 0.0f, 0 }, { 1.0f, 0.5f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 0.5f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 },
    { 1.0f, 0.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 },
    { 1.0f, 0.25f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 0.9f, 0 }, { 1.0f, 0.0f, 0 }, { 1.0f, 0.7f, 0 }, { 1.0f, 1.0f, 0 },
    { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 },
    { 1.0f, 1.0f, 0 }, { 1.0f, 0.9f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 0.45f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 0.9f, 0 },
    { 1.0f, 0.0f, 0 }, { 1.0f, 0.7f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 },
    { 1.0f, 0.25f, 0 }, { 1.0f, 0.6f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 0.6f, 0 }, { 1.0f, 0.15f, 0 },
    { 1.0f, 0.25f, 0 }, { 1.0f, 0.25f, 0 }, { 1.0f, 2.0f, 1 }, { 1.0f, 0.0f, 0 }, { 1.0f, 1.0f, 1 }, { 1.0f, 0.25f, 0 },
    { 1.0f, 0.25f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 0.0f, 0 }, { 1.0f, 0.8f, 0 }, { 1.0f, 1.0f, 1 },
    { 1.0f, 0.3f, 0 }, { 1.0f, 0.0f, 0 }, { 1.0f, 0.0f, 0 }, { 1.0f, 0.0f, 0 }, { 1.0f, 0.0f, 0 }, { 1.0f, 0.0f, 0 },
    { 1.0f, 0.0f, 0 }, { 1.0f, 0.0f, 0 }, { 1.0f, 0.0f, 0 }, { 1.0f, 0.0f, 0 }, { 1.0f, 1.0f, 0 }, { 1.0f, 1.0f, 0 },
    { 1.0f, g_duckedGroupVolumeA, 0 }, { 1.0f, g_duckedGroupVolumeA, 0 }, { 1.0f, g_duckedGroupVolumeA, 0 }, { 1.0f, g_duckedGroupVolumeA, 0 },
    { 1.0f, g_duckedGroupVolumeA, 0 }, { 1.0f, g_duckedGroupVolumeA, 0 }, { 1.0f, g_duckedGroupVolumeA, 0 }, { 1.0f, g_duckedGroupVolumeA, 0 },
    { 1.0f, g_duckedGroupVolumeA, 0 }, { 1.0f, g_duckedGroupVolumeA, 0 }, { 1.0f, g_duckedGroupVolumeA, 0 }, { 1.0f, g_duckedGroupVolumeA, 0 },
    { 1.0f, g_duckedGroupVolumeA, 0 }, { 1.0f, g_duckedGroupVolumeB, 0 }, { 1.0f, 1.0f, 1 },
    { 1.0f, 0.0f, 0 }, { 1.0f, 1.0f, 1 }, { 1.0f, 0.0f, 0 }, { 1.0f, 0.0f, 0 }, { 1.0f, 0.0f, 0 }, { 1.0f, 0.0f, 0 },
    { 1.0f, 0.0f, 0 }, { 1.0f, 0.0f, 0 }, { 1.0f, 0.0f, 0 }, { 1.0f, 0.0f, 0 }, { 1.0f, 0.0f, 0 }, { 1.0f, 0.0f, 0 },
    { 1.0f, 0.0f, 0 }, { 1.0f, 0.0f, 0 }, { 1.0f, 0.0f, 0 },
};

// The file's initialised globals 0x3EC22C-0x3EC26C in the game's order: the compiler lays them out as defined.
// The in-game sound banks, one per kind of event (0x003EC230-0x003EC23C).
const char *g_bankSingle   = "sound\\single.awd";     // 0x003EC230
const char *g_bankRoadRage = "sound\\roadrage.awd";   // 0x003EC234
const char *g_bankCrash    = "sound\\crash.awd";      // 0x003EC238
const char *g_bankElim     = "sound\\elim.awd";       // 0x003EC23C
float g_streamNearDist = 10.0f;                       // 0x003EC240
float g_duckedGroupVolumeA = 0.4f;                    // 0x003EC244 of the other sounds while the DJ speaks (read only when g_streamGroupDefs is filled)
float g_duckedGroupVolumeB = 0.4f;                    // 0x003EC248 of the music while the DJ speaks
int g_audioGameMonitorId = -1;                               // 0x003EC24C
int g_reverbRoom = -5000;                             // 0x003EC250: the room level the reverb is easing towards
extern int g_reverbRoomApplied;

// FUNCTION: 0x0013e980
// Sets up every part of the game's audio once at start-up.
void CAudioGame::Init()
{
    Vehicles()->Init();
    m_banks.Init();
    m_trackAudio.Init();
    m_ambientAudio.Init();
    m_sfx.Init();
    m_music.Init();
    m_lastProximityTime = 0.0f;
    m_nextProximityTime = 0.0f;
    if (g_musicMonitorId == -1)
        g_musicMonitorId = 0;
    m_numListeners = 1;
    m_prepareStage = LOADSTEP_BEGIN;
    m_trackBank = 0;
    m_gameBank = 0;
    m_takeVoice = 0;
    if (g_audioGameMonitorId == -1)
        g_audioGameMonitorId = 0;
}

// TODO(merge): audio/trafficaudio.h's CAmbientSlots (same object as CAmbientSlotsPlace) can't be included
// next to vehicleaudiomgr.h (CVehicleSoundSlot is defined by both); this is the one method used here.
struct CAmbientSlots
{
    void ReleaseAll();                  // 0x00146280 (this=EAX)
    bool IsAnyAudible();                // 0x00146480 (this=EAX)
    bool Reset();                       // 0x00145F00 (this on the stack, ret 4)
};

const char *GetGameBankName();
extern int g_reverbRoomApplied;         // 0x003EC254 (last lRoom sent to the DSP; -10001 = none)

// CMusicPlayer::SetMode as PrepareStep below needs it: the test against `mode` must read m_mode again, unlike the
// shared copy in the header.
static __forceinline void MusicSetModeReread(CMusicPlayer *mp, int mode)
{
    float fade;
    if (mode == MUSICMODE_RACE || mode == MUSICMODE_PRE_RACE || mode == MUSICMODE_CRASH)
        fade = g_eventMusicFadeScale;
    else
        fade = g_menuMusicFadeScale;
    int old = mp->m_mode;
    bool restarted = false;
    bool stopB = true;
    bool stopA = stopB;
    mp->m_inRace = (mode == MUSICMODE_RACE);
    mp->m_fade = fade;
    g_musicOn = (mode == MUSICMODE_RACE || mode == MUSICMODE_CRASH);
    if (mp->m_mode == mode)
        return;

    mp->m_mode = mode;
    switch (old) {
    case MUSICMODE_PRE_RACE:
        if (mode == MUSICMODE_RACE && mp->m_state != MUSICSTATE_OFF) {
            stopB = false;
            stopA = false;
        }
        // fall through
    case MUSICMODE_MENU:
    case MUSICMODE_MENU_2:
    case MUSICMODE_SILENT:
    case MUSICMODE_RACE:
        if (mp->m_state != MUSICSTATE_START_SONG || mode == MUSICMODE_PRE_RACE) {
            if (stopA)
                mp->StopAll();
            if (mp->m_mode != MUSICMODE_SILENT && stopB) {
                if (mp->NeedsNewSong() || !mp->IsSongAllowed()) {
                    mp->ChooseNextSong();
                    restarted = true;
                }
                if (mp->m_noSongForMode)
                    mp->m_state = MUSICSTATE_NO_SONG;
                else {
                    mp->PrepareSong();
                    mp->m_state = MUSICSTATE_WAIT_SONG;
                }
            }
        }
        break;
    }
    if (mp->m_mode == MUSICMODE_PRE_RACE) {
        mp->StopDjStream();
        if (!restarted && (!mp->m_isBuiltIn || mp->m_needsNewSong || !mp->IsSongAllowed()))
            mp->ChooseNextSong();
        mp->m_state = MUSICSTATE_WAIT_SONG;
    }
}

// FUNCTION: 0x0013ea20
// Gets all sounds ready for an event; CB3World::Prepare calls it until it returns true. With no track chosen it only runs through
// the stages (m_prepareStage).
bool CAudioGame::PrepareStep()
{
    CONV_STACK_THIS();
    bool run;
    if (g_raceState.trackIdHi | g_raceState.trackIdLo) {
        m_fadeInStep = 0;
        g_sfxVolumeScale = 0.0f;
        g_engineVolumeScale = 0.0f;
        // Must stay two statements.
        float vol = g_soundMgr.m_sfxVolume * (1.0f / 255.0f);
        g_soundMgr.SetSfxGains(vol * g_sfxVolumeScale);
        run = true;
        if (m_music.m_mode == MUSICMODE_PRE_RACE)
            MusicSetModeReread(&m_music, MUSICMODE_RACE);
    } else {
        run = false;
    }
    m_duckTime = 0.0f;
    m_quiet = false;
    g_reverbRoomApplied = -10001;
    switch (m_prepareStage) {
    case LOADSTEP_READY:
    case LOADSTEP_RELEASED:
    case LOADSTEP_BEGIN:
        if (run && ((CMusicPlayerImpl *)&m_music)->m_prepareState != LOADSTEP_READY && !m_music.PrepareStep(MUSICMODE_RACE))
            return false;
        m_prepareStage = AUDIOPREP_STREAMS;
    case AUDIOPREP_STREAMS:
        if (!((CMusicPlayerImpl *)&m_music)->UnloadIdentBank()) {
            ((CMusicPlayerImpl *)&m_music)->LoadIdentBank();
            return false;
        }
        ((CTrackAudio *)&m_trackAudio)->ReleaseCrashStreams();
        if (g_game.IsCrashMode() && !g_crashSceneActive)
            m_music.StopAll();
        m_prepareStage = AUDIOPREP_EFFECTS;
    case AUDIOPREP_EFFECTS:
        if (run && !m_sfx.LoadBanks(true))
            return false;
        m_prepareStage = AUDIOPREP_BANKS;
    case AUDIOPREP_BANKS:
        // The track's sounds: track "us_c1_v1" has them in "tracks\us\c1_v1\sound.awd".
        if (!m_trackBank && run) {
            char dir[0x34];     // the sizes are the game's
            char name[0x10];
            char path[0x40];
            strcpy(dir, "tracks\\");    // must stay strcpy, not an initialiser
            CgsIDToString(*(const CgsID *)&g_raceState.trackIdLo, name);
            strncat(dir, name, 2);
            strcat(dir, "\\");
            strncat(dir, name + 3, 2);
            strcat(dir, "_");
            strncat(dir, "v1", 2);
            strcat(dir, "\\");
            sprintf(path, "%ssound.awd", dir);
            m_trackBank = g_soundMgr.m_banks.Load(path, 1, 0x1000);
            if (!m_trackBank)
                return false;
        }
        if (run && !m_gameBank) {
            m_gameBank = g_soundMgr.m_banks.Load(GetGameBankName(), 1, 0x1000);
            if (!m_gameBank)
                return false;
        }
        m_prepareStage = AUDIOPREP_STOP_VOICES;
    case AUDIOPREP_STOP_VOICES:
        if (run)
            g_soundMgr.StopAll();
        m_3D38 = 0;
        g_soundMgr.m_listeners.SetCount(m_numListeners);
        m_prepareStage = AUDIOPREP_NOTHING_1;
    case AUDIOPREP_NOTHING_1:
        m_prepareStage = AUDIOPREP_NOTHING_2;
    case AUDIOPREP_NOTHING_2:
        m_prepareStage = AUDIOPREP_PROXIMITY;
    case AUDIOPREP_PROXIMITY:
        if (run) {
            m_lastProximityTime = 0.0f;
            m_nextProximityTime = 0.0f;
        }
        m_prepareStage = AUDIOPREP_WORLD;
        return false;
    case AUDIOPREP_WORLD:
        if (run && !m_trackAudio.Prepare())
            return false;
        m_prepareStage = AUDIOPREP_TRAFFIC;
    case AUDIOPREP_TRAFFIC:
        if (run && !((CAmbientSlots *)&m_ambientAudio)->Reset())
            return false;
        m_prepareStage = AUDIOPREP_FINISH;
    case AUDIOPREP_FINISH:
        m_takeTime = 0.0f;
        g_soundPitchScale = 1.0f;
        if (run)
            g_game.IsCrashMode();
        m_prepareStage = LOADSTEP_READY;
        return true;
    }
    return false;
}

// What the start of the take loop still lacks in volume: 1 with three seconds left, 0 a quarter of a second later (a
// smoothstep, (3 - 2v) v^2).
static __forceinline float TakeStartFade(float x)
{
    if (2.75f > x)
        return 0.0f;
    if (x >= 3.0f)
        return 1.0f;
    float v = (x - 2.75f) * 4.0f;
    return (3.0f - v * 2.0f) * v * v;
}

// The DirectSound I3DL2 listener (reverb) block the audio manager builds each frame (XDK DSI3DL2LISTENER,
// 0x30 bytes); lRoom follows the listener's surroundings (0x13EF40).
struct SI3DL2Listener
{
    int   lRoom;                        // +0x00 (mB)
    int   lRoomHF;                      // +0x04
    float flRoomRolloffFactor;          // +0x08
    float flDecayTime;                  // +0x0C
    float flDecayHFRatio;               // +0x10
    int   lReflections;                 // +0x14
    float flReflectionsDelay;           // +0x18
    int   lReverb;                      // +0x1C
    float flReverbDelay;                // +0x20
    float flDiffusion;                  // +0x24
    float flDensity;                    // +0x28
    float flHFReference;                // +0x2C
};
// 0x0020A200 (XDK): applies the listener block to the DSP effect image (g_soundMgr.m_effects).
extern "C" void AudioSetI3DL2Listener(void *effects, const SI3DL2Listener *params);

// FUNCTION: 0x0013ef40
// Per-frame update of the game audio (0x40E120): sfx cues, the stream-group mask, the sfx volume fade-in, the sounds of
// the traffic, the racers and the track, and the echo, which grows while a local player's car is on a surface with the flag
// 0x200 (probably in a tunnel). A paused game updates only the cues and the mask.
void CVehicleAudioMgr::UpdateGameAudio()
{
    CAudioGame *audio = (CAudioGame *)this;
    SI3DL2Listener reverb = {-1000, -1000, 0.0f, 10.05f, 0.23f, -602, 0.02f, 198, 0.03f, 100.0f, 100.0f, 5000.0f};
    CStageBase *session = g_session;
    // Must stay: `any` declared here, in front of inSession, and tested with `== 1`, and both CONV_EXPOSE lines.
    unsigned char any = 0;
    bool inSession = false;
    CONV_EXPOSE_BYTE(inSession);
    CONV_EXPOSE(reverb.lRoom);
    audio->m_sfx.Update();
    if (g_worldReady && session) {
        inSession = true;
        UpdateStreamGroupMask(audio);
    }
    if (g_game.pausedBy != -1)
        return;
    audio->m_music.Update();
    if (!inSession)
        return;
    // The effects come in over the first ten frames.
    unsigned char *fade = &audio->m_fadeInStep;
    if (*fade <= 10) {
        float scale = (float)*fade * 0.1f;
        g_sfxVolumeScale = scale;
        float vol = (float)g_soundMgr.m_sfxVolume * (1.0f / 255.0f);
        float gain = vol * scale;
        g_engineVolumeScale = scale;
        g_soundMgr.m_sfxGain = gain;
        g_soundMgr.m_sfxGainB = gain * 0.85f;
        g_soundMgr.m_sfxGainC = gain * g_sfxGainCScale;
        (*fade)++;
    }
    // The sounds of the traffic, the racers and the track.
    int players = session->setup.numLocal;
    if (players > 0) {
        for (int k = 0; k < players; k++)
            any |= *(unsigned char *)&g_raceState.racerPool[k].progress.boostBar.m_boosting;
        if (any == 1)       // both arms make the same call in the game
            UpdateStreamGroupMask(audio);
        else
            UpdateStreamGroupMask(audio);
        audio->m_ambientAudio.Update();
        UpdateRacerSounds(audio->Vehicles());
        ((CTrackAudio *)&audio->m_trackAudio)->Update();
        ((CProximityAudio *)&audio->m_lastProximityTime)->Update();
        CEngineDsp *dsp = &audio->m_engineDsp;
        dsp->m_carSlot = g_raceState.racerPool[0].progress.slot;
        dsp->m_active = true;
        dsp->Update();
        // The echo: loud on a surface with the flag 0x200, else faint; outside a race none.
        for (int i = 0; i < g_raceState.numLocal; i++) {
            CCarEntity *car = g_raceState.racerPool[i].progress.car;
            if (car && (car->m_surface & 0x200)) {
                reverb.lRoom = -2500;
                break;
            }
            reverb.lRoom = -5000;
        }
        audio->UpdateTakeLoop();
    } else {
        reverb.lRoom = -10000;
        audio->m_engineDsp.m_active = false;
    }
    // It changes by at most 300 in a frame.
    int room = g_reverbRoom;            // must be read once only
    int diff = reverb.lRoom - room;
    int distance = AbsInt(diff);
    if (distance >= 300) {
        if (reverb.lRoom > room)
            room += 300;
        else
            room -= 300;
        g_reverbRoom = room;
        reverb.lRoom = room;
    }
    if (reverb.lRoom != g_reverbRoomApplied) {
        AudioSetI3DL2Listener(g_soundMgr.m_effects, &reverb);
        g_reverbRoomApplied = reverb.lRoom;
    }
}

// FUNCTION: 0x0013f1d0
// Stops all audio and releases the in-game and front-end banks.
void CAudioGame::Release()
{
    g_musicPlayer.Stop();
    AudioBeginFrame();
    g_soundMgr.m_player.StopAll();
    g_soundMgr.m_voicePool.StopAll();
    g_audioStreamPool.StopAll();
    AudioEndFrame();
    if (m_trackBank) {
        g_soundMgr.m_banks.Unload(m_trackBank);
        m_trackBank = 0;
    }
    if (m_gameBank) {
        g_soundMgr.m_banks.Unload(m_gameBank);
        m_gameBank = 0;
    }
    m_trackAudio.Release();
    ((CAmbientSlots *)&m_ambientAudio)->ReleaseAll();
    if (m_sfx.m_gameBank) {
        g_soundMgr.m_banks.Unload(m_sfx.m_gameBank);
        m_sfx.m_gameBank = 0;
    }
    if (m_sfx.m_frontEndBank) {
        g_soundMgr.m_banks.Unload(m_sfx.m_frontEndBank);
        m_sfx.m_frontEndBank = 0;
    }
    m_music.Release();
    g_soundMgr.m_listeners.m_count = 0;
    m_prepareStage = LOADSTEP_RELEASED;
    m_quiet = false;
}

// FUNCTION: 0x0013f2c0
// Restarts the looped "take" cue (the takedown camera's) at half volume, stopping the previous voice;
// m_takeTime is set to three seconds.
void CAudioGame::StartTakeLoop()
{
    CSoundParams params;
    CgsID cue = SOUND_TAKE;                 // "take"
    params.m_sound = g_soundMgr.m_banks.FindSound(&cue, 0);
    params.m_volume = 0.5f;
    params.m_looped = true;
    params.m_pan = 0.0f;
    params.m_channelPan = 0.0f;
    params.m_gain = 0.5f;
    if (m_takeVoice) {
        ((CSoundHandle *)m_takeVoice)->Stop();
        m_takeVoice = 0;
    }
    params.m_group = 1;
    m_takeVoice = g_soundMgr.m_player.PlayOnStream(&params);
    m_takeTime = krTakeLoopSeconds;
}

// FUNCTION: 0x0013f3f0
// Per frame while the take-loop timer (m_takeTime, seconds left) runs: fades the take loop in over its first and out over its
// last quarter of a second, lowers the pitch of the other sounds (g_soundPitchScale, down to 0.08) for two seconds and brings
// it back in the last one, counts the timer down and stops the voice once it is spent.
void CAudioGame::UpdateTakeLoop()
{
    float *timer = &m_takeTime;
    if (*timer > 0.0f) {
        if (m_takeVoice && ((CSoundHandle *)m_takeVoice)->IsActive()) {
            CgsSoundParams params;
            if (*timer >= krTakePitchTurnTime) {
                params.m_volume = 1.0f - TakeStartFade(*timer);
            } else {
                float t2 = *timer;
                if (0.0f > t2) {
                    params.m_volume = 0.0f;
                } else if (t2 >= 0.25f) {
                    params.m_volume = 1.0f;
                } else {
                    float v = t2 * 4.0f;
                    params.m_volume = (3.0f - v * 2.0f) * v * v;
                }
            }
            params.m_pan = 0.0f;
            params.m_channelPan = 0.0f;
            params.m_gain = 0.5f;
            PlaceVoice((SVoice *)m_takeVoice, (const SEmitterPlace *)&params);
        }
        float v;
        if (*timer >= krTakePitchTurnTime)
            v = 1.0f - (*timer - krTakePitchTurnTime) / g_takeFadeSeconds;
        else
            v = *timer / krTakePitchTurnTime;
        float smooth = 0.0f;
        if (!(0.0f > v)) {
            if (v >= 1.0f)
                smooth = 1.0f;
            else
                smooth = (3.0f - v * 2.0f) * v * v;
        }
        g_soundPitchScale = LerpF(1.0f, krTakeEndPitch, smooth);
        *timer = *timer - (float)g_lastStepFrames * g_timeStep;
    }
    if (m_takeVoice && ((CSoundHandle *)m_takeVoice)->IsActive() && *timer <= 0.0f) {
        ((CSoundHandle *)m_takeVoice)->Stop();
        m_takeVoice = 0;
    }
}

#define g_optionMusicVolume IN_OBJECT(g_game, 0x7035, signed char *)  // 0x004AE1D5 (percent)
#define g_clockState IN_OBJECT(g_world, 0x18, int *)  // 0x0060EA18 (+0x18 of the entity manager; 1 = running)
extern float g_streamNearDist;          // 0x003EC240 (.data, 10.0)

// FUNCTION: 0x0013f610
// Notes what goes on in the race as the bits of the group mask (the first dword of the game audio object), and chooses the
// volumes of the groups again when it changed. While the race waits or is quiet AUDIOSCENE_QUIET stands alone, but for the DJ.
// In the front end only ALWAYS and DJ; nothing in the car viewer (g_carViewer).
void __stdcall UpdateStreamGroupMask(CAudioGame *audio)
{
    CAudioGame *game = audio;
    CStageBase *stage = g_session;
    if (stage == &g_carViewer)
        return;
    unsigned int oldMask = game->m_groupMask;
    game->m_groupMask = AUDIOSCENE_ALWAYS;
    CRacer *pool = g_raceState.racerPool;
    if (stage != &g_frontEnd) {
        // What the local players do: boost, drive in the oncoming lanes, drift, fly, crash.
        unsigned char any = 0;
        for (int i = 0; i < stage->setup.numLocal; i++)
            any |= pool[i].progress.boostBar.m_boosting;
        if (any)
            game->m_groupMask = AUDIOSCENE_ALWAYS | AUDIOSCENE_BOOST;
        any = 0;
        for (int i = 0; i < stage->setup.numLocal; i++)
            any |= pool[i].progress.oncomingPaid;
        if (any)
            game->m_groupMask |= AUDIOSCENE_ONCOMING;
        any = 0;
        for (int i = 0; i < stage->setup.numLocal; i++)
            any |= pool[i].progress.driftPaid;
        if (any)
            game->m_groupMask |= AUDIOSCENE_DRIFT;
        any = 0;
        for (int i = 0; i < stage->setup.numLocal; i++)
            any |= pool[i].progress.airPaid;
        if (any)
            game->m_groupMask |= AUDIOSCENE_AIR;
        unsigned char local = 0;
        CPlayerCarView *slots = &g_firstPlayerCar;
        for (int i = 0; i < stage->setup.numLocal; i++)
            local |= (i < g_numPlayers ? &slots[i] : 0)->m_crashed;
        if (local)
            game->m_groupMask |= AUDIOSCENE_CRASHED;
        // A rival close to one of them.
        bool found = false;
        for (int i = 0; i < stage->setup.numLocal; i++) {
            int slot = pool[i].progress.slot;
            for (int j = 0; j < stage->setup.numAIDrivers; j++) {
                if (Abs(g_raceState.aiDrivers[j].Racer()->progress.gaps[slot]) < g_streamNearDist) {
                    found = true;
                    break;
                }
            }
        }
        if (found)
            game->m_groupMask |= AUDIOSCENE_RIVAL_NEAR;
        // The rest of the scene.
        if (g_clockState != CLOCKSTATE_NORMAL)
            game->m_groupMask |= AUDIOSCENE_SLOW_MOTION;
        if (((CAmbientSlots *)&g_soundMgr.m_pad47A0[256])->IsAnyAudible())
            game->m_groupMask |= AUDIOSCENE_TRAFFIC;
        if (game->m_duckTime > g_worldTime)
            game->m_groupMask |= AUDIOSCENE_ENGINES_DUCK;
        if (game->m_quiet || g_waitsForTrack || g_raceClockHeld)
            game->m_groupMask = AUDIOSCENE_QUIET;
    }
    CMusicPlayerImpl *music = (CMusicPlayerImpl *)&game->m_music;
    if (music->m_djStream && music->m_djStream->m_state == STREAM_PLAYING && g_optionMusicVolume > 0)
        game->m_groupMask |= AUDIOSCENE_DJ;
    if (game->m_groupMask != oldMask)
        SelectStreamGroupLevels((SStreamGroupSet *)game);
}

// FUNCTION: 0x0013f840
// For each of the 15 sound groups picks, among the scenes that are on, the loudest of those whose definition is exclusive,
// else the quietest of the others; copies its pitch and volume to the set's output and starts the group's fade from the
// levels of now to it (0.1 s). Must stay: outputs, slots and
// definitions by index, only the level table by pointer, and the pair copied in both arms of `if (hasExclusive)`.
void SelectStreamGroupLevels(SStreamGroupSet *set)
{
    char scenes[12];
    char n = 0, loudest = 0, quietest = 0, hasExclusive = 0;
    char bit;
    unsigned int mask = set->m_mask;
    for (bit = 0; bit < 12; bit++) {
        if (mask & (1 << bit))
            scenes[n++] = bit;
    }
    if (n == 0)
        return;
    SStreamGroupSlot *slots = (SStreamGroupSlot *)((CVoiceSlotPool *)&g_soundMgr.m_player)->m_groupSlots;
    const SStreamGroupLevel *src = g_streamGroupLevels;
    for (int g = 0, cnt = 15; cnt != 0; src++, g++, cnt--) {
        loudest = 0; quietest = 0; hasExclusive = 0;
        for (char k = 0; k < n; k++) {
            int def = scenes[k] * 15 + g;
            if (g_streamGroupDefs[def].exclusive) {
                if (g_streamGroupDefs[def].volume > g_streamGroupDefs[scenes[loudest] * 15 + g].volume)
                    loudest = k;
                hasExclusive = 1;
            } else {
                if (g_streamGroupDefs[scenes[quietest] * 15 + g].volume > g_streamGroupDefs[def].volume)
                    quietest = k;
            }
        }
        // The definition's first two floats are the output pair (one 8-byte copy in the game).
        if (hasExclusive)
            set->m_out[g] = *(const SStreamGroupOut *)&g_streamGroupDefs[scenes[loudest] * 15 + g];
        else
            set->m_out[g] = *(const SStreamGroupOut *)&g_streamGroupDefs[scenes[quietest] * 15 + g];
        slots[g].frequencyScale = src->frequencyScale;
        slots[g].volume = src->volume;
        slots[g].out = &set->m_out[g];
        slots[g].duration = 0.1f;
        slots[g].time = 0.1f;
    }
}

// FUNCTION: 0x0013f9c0
// The in-game bank for the current game mode (0 without a mode, or when the mode has none).
const char *GetGameBankName()
{
    if (g_game.current) {
        CB3StageLogic *mode = g_game.current->mode;
        int type = mode->GetOfflineGameModeType();
        int subType = mode->GetOnlineGameModeType();
        switch (type) {
        case OFFLINETYPE_ELIMINATOR:
            return g_bankElim;
        case OFFLINETYPE_RACE:
        case OFFLINETYPE_BURNING_LAP:
            return g_bankSingle;
        case OFFLINETYPE_ROAD_RAGE:
            return g_bankRoadRage;
        case OFFLINETYPE_CRASH:
            return g_bankCrash;
        default:
            switch (subType) {
            case ONLINETYPE_RACE:
                return g_bankSingle;
            case 1:                     // no event answers this
            case ONLINETYPE_ROAD_RAGE:
                return g_bankRoadRage;
            case ONLINETYPE_CRASH_TURNS:
            case ONLINETYPE_CRASH_COMPETITIVE:
            case ONLINETYPE_CRASH_COOPERATIVE:
                return g_bankCrash;
            }
        }
    }
    return 0;
}
#include "core/startvalue.h"