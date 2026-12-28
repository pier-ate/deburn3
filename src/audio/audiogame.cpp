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
#include "app/feloader.h"                // g_frontEnd
#include "gamemodes/modec.h"             // g_localSlotA, g_raceClockHeld
#include "frontend/carview.h"            // g_feShowCars
#include "net/netsession_min.h"         // g_menuFlow.m_current, g_netSession

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory.
const float krTakeDuckLevel   = 0.08f;
const float krTakeLoopSeconds = 3.0f;

// The length of the take loop's fade is a plain variable, so the point where it starts is worked out at start-up.
float g_takeFadeSeconds = 2.0f;                                             // 0x003EC22C
extern const float krTakeFade = krTakeLoopSeconds - g_takeFadeSeconds;      // 0x005A8558 1

// [track * 15 + group] for the twelve tracks. The last two tracks' rows, from 0x004198B8, take a volume from a
// variable: they are filled at start-up (0x2BC0F0).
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

// The game-mode rules object's type queries, slots 36 and 37 (+0x90/+0x94).
// TODO(header): gamemodes/gamemode.h declares them as `void V36()`/`void V37()`; they return ints
// (the mode type and its sub-type). This view only gives the calls the right slots and returns.
class CGameModeTypes
{
public:
    virtual void Construct(); virtual void Prepare(); virtual void Update(); virtual void UpdateCameras();
    virtual void Release(); virtual void Destruct(); virtual void StartLoadingTrack(); virtual void OnQuit();
    virtual void HasStageFinished(); virtual void StartReplay(); virtual void GetHUDType(); virtual void GetRacePositionType();
    virtual void GetResultsPageType(); virtual void GetTitleType(); virtual void GetAIMode(); virtual void GetCheckpointMarkerFlags();
    virtual void GetScoreModeFlags(); virtual void GetResultsPageString(); virtual void OnCrashStart(); virtual void OnPreCrashReset();
    virtual void OnPostCrashReset(); virtual void OnNonFatalCollision(); virtual void OnPropHit(); virtual void OnTakedown();
    virtual void OnBoostStart(); virtual void OnRaceCarCollision(); virtual void OnRaceCarStartNewLap(); virtual void OnWorldPrepared();
    virtual void UpdateLoading(); virtual void OnPlayerCarDeath(); virtual void OnNetworkCarDeath(); virtual void OnRaceCarFinished();
    virtual void OnGameOwnerChanged(); virtual void ClearUpCrash(); virtual void PlayerCarShouldResetAtFrontOfPack(); virtual void CarsBecomeFragileAfterBeingSlammed();
    virtual int  GetType();             // slot 36 (+0x90)
    virtual int  GetSubType();          // slot 37 (+0x94)
};

// The file's initialised globals 0x3EC22C-0x3EC26C in the game's order: the compiler lays them out as defined.
// The in-game sound banks, one per kind of event (0x003EC230-0x003EC23C).
const char *g_bankSingle   = "sound\\single.awd";     // 0x003EC230
const char *g_bankRoadRage = "sound\\roadrage.awd";   // 0x003EC234
const char *g_bankCrash    = "sound\\crash.awd";      // 0x003EC238
const char *g_bankElim     = "sound\\elim.awd";       // 0x003EC23C
float g_streamNearDist = 10.0f;                       // 0x003EC240
float g_duckedGroupVolumeA = 0.4f;                    // 0x003EC244 (read only when g_streamGroupDefs is filled; the names are guesses)
float g_duckedGroupVolumeB = 0.4f;                    // 0x003EC248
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
    m_prepareStage = 1;
    m_trackBank = 0;
    m_gameBank = 0;
    m_takeVoice = 0;
    if (g_audioGameMonitorId == -1)
        g_audioGameMonitorId = 0;
}

// TODO(merge): audio/trafficaudio.h's CAmbientSlots (same object as CAudioGame1A90) can't be included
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
    if (mode == 5 || mode == 4 || mode == 6)
        fade = g_sfxScaleD;
    else
        fade = g_menuMusicFadeScale;
    int old = mp->m_mode;
    bool restarted = false;
    bool stopB = true;
    bool stopA = stopB;
    mp->m_paused = (mode == 5);
    mp->m_fade = fade;
    g_musicOn = (mode == 5 || mode == 6);
    if (mp->m_mode == mode)
        return;

    mp->m_mode = mode;
    switch (old) {
    case 4:
        if (mode == 5 && mp->m_state != 13) {
            stopB = false;
            stopA = false;
        }
        // fall through
    case 1:
    case 2:
    case 3:
    case 5:
        if (mp->m_state != 1 || mode == 4) {
            if (stopA)
                mp->StopAll();
            if (mp->m_mode != 3 && stopB) {
                if (mp->IsIdle() || !mp->IsReady()) {
                    mp->Restart();
                    restarted = true;
                }
                if (mp->m_noSongForMode)
                    mp->m_state = 11;
                else {
                    mp->PrepareSong();
                    mp->m_state = 0;
                }
            }
        }
        break;
    }
    if (mp->m_mode == 4) {
        mp->StopDjStream();
        if (!restarted && (!mp->m_isBuiltIn || mp->m_isIdle || !mp->IsReady()))
            mp->Restart();
        mp->m_state = 0;
    }
}

// FUNCTION: 0x0013ea20
// Gets all sounds ready for an event; CB3World::Prepare calls it until it returns true. With no track chosen it only runs through
// the stages. m_prepareStage: 1 the music player, 2 lets go of the ident and the crash streams, 3 the banks of the effects,
// 4 the track's and the game's bank, 5 stops all voices and sets the number of listeners, 8 clears the times of the proximity
// sounds, 9 the world's sounds (trackaudio.cpp), 10 the traffic's (trafficaudio.cpp), 11 and 23 done.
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
        if (m_music.m_mode == 4)
            MusicSetModeReread(&m_music, 5);
    } else {
        run = false;
    }
    m_duckTime = 0.0f;
    m_quiet = false;
    g_reverbRoomApplied = -10001;
    switch (m_prepareStage) {
    case 23:
    case 24:
    case 1:
        if (run && ((CMusicPlayerImpl *)&m_music)->m_prepareState != 23 && !m_music.PrepareStep(5))
            return false;
        m_prepareStage = 2;
    case 2:
        if (!((CMusicPlayerImpl *)&m_music)->UnloadIdentBank()) {
            ((CMusicPlayerImpl *)&m_music)->LoadIdentBank();
            return false;
        }
        ((CTrackAudio *)&m_trackAudio)->ReleaseCrashStreams();
        if (g_game.IsCrashMode() && !g_crashSceneActive)
            m_music.StopAll();
        m_prepareStage = 3;
    case 3:
        if (run && !m_sfx.LoadBanks(true))
            return false;
        m_prepareStage = 4;
    case 4:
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
        m_prepareStage = 5;
    case 5:
        if (run)
            g_soundMgr.StopAll();
        m_3D38 = 0;
        g_soundMgr.m_listeners.SetCount(m_numListeners);
        m_prepareStage = 6;
    case 6:
        m_prepareStage = 7;
    case 7:
        m_prepareStage = 8;
    case 8:
        if (run) {
            m_lastProximityTime = 0.0f;
            m_nextProximityTime = 0.0f;
        }
        m_prepareStage = 9;
        return false;
    case 9:
        if (run && !m_trackAudio.Prepare())
            return false;
        m_prepareStage = 10;
    case 10:
        if (run && !((CAmbientSlots *)&m_ambientAudio)->Reset())
            return false;
        m_prepareStage = 11;
    case 11:
        m_takeTime = 0.0f;
        g_soundPitchScale = 1.0f;
        if (run)
            g_game.IsCrashMode();
        m_prepareStage = 23;
        return true;
    }
    return false;
}

// Smoothstep (3 - 2v) v^2 of the take-loop fades.
static __forceinline float TakeFadeOut(float x)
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
// Per-frame update of the game audio (0x40E120): sfx cues, the stream-group mask, the sfx volume
// fade-in, racer sounds, the track audio and, with players in a network session, the reverb room level.
void CVehicleAudioMgr::UpdateGameAudio()
{
    CAudioGame *audio = (CAudioGame *)this;
    SI3DL2Listener reverb = {-1000, -1000, 0.0f, 10.05f, 0.23f, -602, 0.02f, 198, 0.03f, 100.0f, 100.0f, 5000.0f};
    CSnapSession *session = g_session;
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
    int players = session->m_numPlayerCars;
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
        for (int i = 0; i < g_raceState.numLocal; i++) {
            CSlotCar *car = (CSlotCar *)g_raceState.racerPool[i].progress.car;
            if (car && (car->surface & 0x200)) {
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
    int room = g_reverbRoom;            // must be read once only
    int diff = reverb.lRoom - room;
    int ad = AbsInt(diff);
    if (ad >= 300) {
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
    m_prepareStage = 0x18;
    m_quiet = false;
}

// FUNCTION: 0x0013f2c0
// Restarts the looped "take" cue (the takedown camera's) at half volume in the front-end bank list,
// stopping the previous voice; m_takeTime is set to three seconds.
void CAudioGame::StartTakeLoop()
{
    CSoundParams params;
    CgsID cue = 0xBC3DD1DDC9000000ui64;                 // "take"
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
    params.m_priority = 1;
    m_takeVoice = g_soundMgr.m_player.PlayLooped(&params);
    m_takeTime = krTakeLoopSeconds;
}

// FUNCTION: 0x0013f3f0
// Per frame while the take-loop timer (m_takeTime, seconds left) runs: sets the take loop's volume from a
// smoothstep of the timer, ducks the global volume (g_soundPitchScale) with a second smoothstep, counts the
// timer down and stops the handle once it is spent.
void CAudioGame::UpdateTakeLoop()
{
    float *timer = &m_takeTime;
    if (*timer > 0.0f) {
        if (m_takeVoice && ((CSoundHandle *)m_takeVoice)->IsActive()) {
            CgsSoundParams params;
            if (*timer >= krTakeFade) {
                params.m_volume = 1.0f - TakeFadeOut(*timer);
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
        if (*timer >= krTakeFade)
            v = 1.0f - (*timer - krTakeFade) / g_takeFadeSeconds;
        else
            v = *timer / krTakeFade;
        float smooth = 0.0f;
        if (!(0.0f > v)) {
            if (v >= 1.0f)
                smooth = 1.0f;
            else
                smooth = (3.0f - v * 2.0f) * v * v;
        }
        g_soundPitchScale = LerpF(1.0f, krTakeDuckLevel, smooth);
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
// Rebuilds the stream-group track mask (the first dword of the game audio object) from the race
// state, then reselects the group levels when it changed. Does nothing while the tracker session is
// current; the front-end loader session keeps only the mask's tail rules (1, 0x400).
void __stdcall UpdateStreamGroupMask(CAudioGame *audio)
{
    struct SessionView { char pad00[0xA8]; int m_racers; int m_showCars; };
    struct RacerView
    {
        char          pad0000[0x11EE];
        unsigned char m_boosting;
        char          pad11ef[0x1498 - 0x11EF];
        unsigned char m_airPaid;
        unsigned char m_oncomingPaid;
        unsigned char m_driftPaid;
        char          pad149b[0x19BC - 0x149B];
        signed char   m_slot;
        char          pad19bd[0x27E0 - 0x19BD];
    };
    struct LocalView { char pad00[0x210]; unsigned char m_crashed; char pad211[0x4AD0 - 0x211]; };
    CAudioGame *a = audio;
    SessionView *s = (SessionView *)g_session;
    if ((void *)s == (void *)&g_tracker)
        return;
    unsigned int oldMask = a->m_groupMask;
    a->m_groupMask = 1;
    RacerView *pool = (RacerView *)g_raceState.racerPool;
    if ((void *)s != (void *)&g_frontEnd) {
        unsigned char any = 0;
        for (int i = 0; i < s->m_racers; i++)
            any |= pool[i].m_boosting;
        if (any)
            a->m_groupMask = 3;
        any = 0;
        for (int i = 0; i < s->m_racers; i++)
            any |= pool[i].m_oncomingPaid;
        if (any)
            a->m_groupMask |= 4;
        any = 0;
        for (int i = 0; i < s->m_racers; i++)
            any |= pool[i].m_driftPaid;
        if (any)
            a->m_groupMask |= 0x20;
        any = 0;
        for (int i = 0; i < s->m_racers; i++)
            any |= pool[i].m_airPaid;
        if (any)
            a->m_groupMask |= 0x40;
        unsigned char local = 0;
        LocalView *slots = (LocalView *)&g_localSlotA;
        for (int i = 0; i < s->m_racers; i++)
            local |= (i < g_localCountA ? &slots[i] : 0)->m_crashed;
        if (local)
            a->m_groupMask |= 8;
        bool found = false;
        for (int i = 0; i < s->m_racers; i++) {
            int slot = pool[i].m_slot;
            for (int j = 0; j < s->m_showCars; j++) {
                if (Abs(g_raceState.aiDrivers[j].Racer()->progress.gaps[slot]) < g_streamNearDist) {
                    found = true;
                    break;
                }
            }
        }
        if (found)
            a->m_groupMask |= 0x80;
        if (g_clockState != 1)
            a->m_groupMask |= 0x10;
        if (((CAmbientSlots *)&g_soundMgr.m_pad47A0[256])->IsAnyAudible())
            a->m_groupMask |= 0x100;
        if (a->m_duckTime > g_worldTime)
            a->m_groupMask |= 0x200;
        if (a->m_quiet || g_racePaused || g_raceClockHeld)
            a->m_groupMask = 0x800;
    }
    CMusicPlayerImpl *music = (CMusicPlayerImpl *)&a->m_music;
    if (music->m_streamObj2 && music->m_streamObj2->m_state == STREAM_PLAYING && g_optionMusicVolume > 0)
        a->m_groupMask |= 0x400;
    if (a->m_groupMask != oldMask)
        SelectStreamGroupLevels((SStreamGroupSet *)a);
}

// FUNCTION: 0x0013f840
// For each of the 15 stream groups picks, among the active tracks of the set, the one whose
// definition is exclusive and has the highest volume (else the quietest non-exclusive one), copies
// its level/volume to the set's output and re-arms the sound player's group slot. Must stay: outputs, slots and
// definitions by index, only the level table by pointer, and the pair copied in both arms of `if (found)`.
void SelectStreamGroupLevels(SStreamGroupSet *set)
{
    char tracks[12];
    char n = 0, best = 0, worst = 0, found = 0;
    char bit;
    unsigned int mask = set->m_mask;
    for (bit = 0; bit < 12; bit++) {
        if (mask & (1 << bit))
            tracks[n++] = bit;
    }
    if (n == 0)
        return;
    SStreamGroupSlot *slots = (SStreamGroupSlot *)((CVoiceSlotPool *)&g_soundMgr.m_player)->m_groupSlots;
    const SStreamGroupLevel *src = g_streamGroupLevels;
    for (int g = 0, cnt = 15; cnt != 0; src++, g++, cnt--) {
        best = 0; worst = 0; found = 0;
        for (char k = 0; k < n; k++) {
            int e = tracks[k] * 15 + g;
            if (g_streamGroupDefs[e].exclusive) {
                if (g_streamGroupDefs[e].volume > g_streamGroupDefs[tracks[best] * 15 + g].volume)
                    best = k;
                found = 1;
            } else {
                if (g_streamGroupDefs[tracks[worst] * 15 + g].volume > g_streamGroupDefs[e].volume)
                    worst = k;
            }
        }
        // The definition's first two floats are the output pair (one 8-byte copy in the game).
        if (found)
            set->m_out[g] = *(const SStreamGroupOut *)&g_streamGroupDefs[tracks[best] * 15 + g];
        else
            set->m_out[g] = *(const SStreamGroupOut *)&g_streamGroupDefs[tracks[worst] * 15 + g];
        slots[g].level = src->master;
        slots[g].volume = src->volume;
        slots[g].out = &set->m_out[g];
        slots[g].m_0c = 0.1f;
        slots[g].m_10 = 0.1f;
    }
}

// FUNCTION: 0x0013f9c0
// The in-game bank for the current game mode (0 outside a race).
const char *GetGameBankName()
{
    if (g_game.current) {
        CGameModeTypes *mode = reinterpret_cast<CGameModeTypes *>(g_game.current->mode);
        int type = mode->GetType();
        int subType = mode->GetSubType();
        switch (type) {
        case 1:
            return g_bankElim;
        case 0:
        case 4:
            return g_bankSingle;
        case 3:
            return g_bankRoadRage;
        case 6:
            return g_bankCrash;
        default:
            switch (subType) {
            case 0:
                return g_bankSingle;
            case 1:
            case 2:
                return g_bankRoadRage;
            case 3:
            case 4:
            case 5:
                return g_bankCrash;
            }
        }
    }
    return 0;
}
#include "core/startvalue.h"