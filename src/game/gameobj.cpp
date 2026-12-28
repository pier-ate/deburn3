// The game object g_game: its construction, the start-up load sequence, the per-frame step, pause handling, and the start and
// end of the current task (front end, race or other game mode). Also the small default answers of the game-mode classes.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include "core/inobject.h"
#include "frontend/toursetup.h"
#include "game/raceobj.h"
#include "game/gameobj.h"
#include "core/conv.h"
#include "app/racetask.h"
#include "audio/soundmgr.h"
#include "cg1/frametimer.h"
#include "cg1/raceclock.h"
#include "cg1/statemachine.h"
#include "cg1/wstring.h"
#include <new>
#include "gamemodes/modec.h"
#include "input/options.h"
#include "net/netsession_min.h"
#include "rw/rwcore.h"
#include "app/appstate.h"
#include "audio/musicstream.h"
#include "audio/vehicleaudiomgr.h"
#include "core/loadqueue.h"
#include "debug/entitymgr.h"
#include "frontend/menuflow.h"
#include "race/playerflow.h"
#include "race/flowstates.h"
#include "race/incamerastate.h"
#include "race/crashcamerastate.h"
#include "cg1/childgroup.h"
#include "cg1/xinputpad.h"
#include "track/series.h"
#include "camera/placedcamera.h"
#include "camera/pathcamera.h"
#include "camera/orbitcamera.h"
#include "camera/roadsidecamera.h"
#include "camera/mountcamera.h"
#include "camera/cameratuning.h"        // CB3BehaviourOffset
#include "camera/flowblend.h"           // CB3BehaviourEffect
#include "camera/flowtimercamera.h"
#include "camera/players.h"             // CB3BehaviourFlyAround
#include "app/boottask.h"
#include "track/racetasks.h"
#include "render/graphicsmgr.h"
#include "gamemodes/offlinemodes.h"
#include <string.h>
#include "game/eventrequest.h"
#include "game/racers.h"
#include "camera/cartables.h"
#include "frontend/online/gameoptions.h"
#include "world/worldenv.h"
#include "game/statustable.h"
#include "gamemodes/memorytable.h"          // CB3MemoryManagerXBox::Construct / Update, called directly
#include "game/savegame.h"
#include "core/valuedb.h"
#include "render/eatrax.h"
#include "cg1/twod.h"
#include "cg1/frametimer.h"
#include "frontend/loadscreen.h"
#include "frontend/screenmgr.h"
#include "game/locks.h"
#include "frontend/screenload.h"
#include "app/feloadtask.h"
#include "camera/relocdata.h"
#include "render/water.h"
#include "render/radialblur.h"
#include "cg1/viewcamera.h"
#include "ai/aituning.h"

// The file's own constants, in the game's order. Do not rename them: the names decide where the derived ones lie in memory.
extern const char *const g_globalFileNames[9] = { "Data/GlobalEn.bin", "Data/GlobalDu.bin", "Data/GlobalSp.bin", "Data/GlobalSw.bin", "Data/GlobalUs.bin", "Data/GlobalJa.bin", "Data/GlobalFr.bin", "Data/GlobalGe.bin", "Data/GlobalIt.bin" }; // 0x00383E6C, by language: no reader found (0x7A4C0's names are its own)
extern const char *const g_headFileNames[9] = { "Data/HeadEn.bin", "Data/HeadDu.bin", "Data/HeadSp.bin", "Data/HeadSw.bin", "Data/HeadUs.bin", "Data/HeadJa.bin", "Data/HeadFr.bin", "Data/HeadGe.bin", "Data/HeadIt.bin" }; // 0x00383E90

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants8(float r) { return r * krPopupWidth; }
class CSaveDevice { public: int Reset(); };      // 0x1B4310 (cg1/savedevice.h needs <xtl.h>)
struct SRecords;
bool ResetRecords(SRecords *records);           // 0x0001EE50 (profile/records.cpp)
void CheckProgressionData();                          // 0x00157680 (assets/assets_008.cpp)
void UpdateDebugMaxima();                       // 0x00116110 (vehicle/debugdisplay.cpp)
void RegisterBoostBarTuning();                  // 0x0017A0F0 (score/boostbar.cpp)
void RegisterRumbleTuning();                    // 0x0001F7C0 (input/rumbletuning.cpp)

#ifndef B3_MVP
CB3Game g_game;                        // 0x004A71A0
#else
// The test build (tools/mvplink.py) keeps g_game in the original's data, so that the globals declared inside it
// (g_loadQueue = g_game+0x7C3C, g_fileDevice = +0x7BFC, ...) are the same storage.
extern CB3Game g_game;                 // 0x004A71A0
#endif

// Runs the constructor of the object that lies at offset `off` of p.
#define CONSTRUCT(off, T)   (reinterpret_cast<T *>(p + (off))->T::T())

// Raw field access for CB3Game members that are still padding in game/raceobj.h.
template <typename T> static inline T &RaceField(CB3Game *race, unsigned off)
{
    return *reinterpret_cast<T *>(reinterpret_cast<char *>(race) + off);
}
extern "C" void __stdcall XPhysicalFree(void *address);         // 0x001CFF7A (XAPILIB: one jump to MmFreeContiguousMemory)

// The music stream inside the sound manager (g_musicPlayer + 8).
static inline CMusicStream *MusicStream() { return reinterpret_cast<CMusicStream *>(reinterpret_cast<char *>(&g_soundMgr) + 0x62D8 + 8); }


// The next random number. Must stay `extern inline`: 0x146FA0, a caller, needs it.
// FUNCTION: 0x00015510
extern inline __declspec(noinline) int CRandomGen::Next()
{
    m_a = (m_a << 16) + (m_a >> 16);
    m_a += m_b;
    m_b += m_a;
    return m_a;
}

// FUNCTION: 0x00015530
void CViewSlot::SetName(const UTF16 *name)
{
    // WStrNCpy(m_name, name, 9), written out.
    UTF16 *dst = m_name;
    UTF16 *last = dst + 9 - 1;
    *dst = *name;
    while (dst < last) {
        if (*name == 0)
            return;
        *++dst = *++name;
    }
    *last = 0;
}

// ---- Small virtual functions of the game modes and the player flow (classes in gamemodes/gamemode.h,
// gamemodes/offlinemodes.h and race/playerflow.h) ----

// FUNCTION: 0x00015560 ?Init@CB3PlayerCameraManager@@UAEXHPBUCStateEntry@@PAUCStateClock@@@Z
void CB3PlayerCameraManager::Init(int context, const CStateEntry *table, CStateClock *clock)
{
    CStateMachine::Init(context, table, clock);
}

// FUNCTION: 0x00015570
// Slot 2 of every state machine's vtable.
void CStateMachine::Update()
{
    if (m_current)
        m_current->OnMessage(STATEMSG_UPDATE, m_context, 0, 0);
}

// FUNCTION: 0x00015590 ?GetScoreModeFlags@CB3StageLogic@@UAEHXZ
int CB3StageLogic::GetScoreModeFlags() { return -1; }

// FUNCTION: 0x000155a0 ?GetBoostEarnScale@CB3StageLogic@@UAEMXZ
float CB3StageLogic::GetBoostEarnScale() { return 1.0f; }

// FUNCTION: 0x000155b0 ?IsUsingTakedownCamera@CModeCOnline@@UAEEH@Z
unsigned char CModeCOnline::IsUsingTakedownCamera(int) { return false; }

// The base's other default slots. In the game the linker folded them into equal functions of other files
// (0x20CD0, 0x249B0, 0x24BA0, 0x24B90, 0x23C10), so their own places are not known.
void CB3StageLogic::Destruct() {}
void CB3StageLogic::StartLoadingTrack() {}
bool CB3StageLogic::StartReplay() { return false; }
int CB3StageLogic::GetRacePositionType() { return 0; }
int CB3StageLogic::GetResultsPageType() { return 0; }
const unsigned short *CB3StageLogic::GetResultsPageString() { return 0; }
void CB3StageLogic::OnCrashStart(CCarEntity *, const CRaceResult *) {}
void CB3StageLogic::OnBoostStart(int) {}
void CB3StageLogic::OnRaceCarStartNewLap(CRacer *) {}
void CB3StageLogic::UpdateLoading() {}
void CB3StageLogic::OnPlayerCarDeath(CRacer *) {}
void CB3StageLogic::OnNetworkCarDeath(CRacer *) {}
void CB3StageLogic::OnGameOwnerChanged(int, int) {}
bool CB3StageLogic::PlayerCarShouldResetAtFrontOfPack() { return false; }
bool CB3StageLogic::CarsBecomeFragileAfterBeingSlammed() { return false; }
int CB3StageLogic::GetOfflineGameModeType() { return 6; }
bool CB3StageLogic::IsTurnBased() { return false; }
bool CB3StageLogic::IsCooperative() { return false; }
bool CB3StageLogic::IsCrashBattle() { return false; }
bool CB3StageLogic::IsCrashIntroPlaying() { return false; }
bool CB3StageLogic::UseCrashBattleScoring() { return false; }
bool CB3StageLogic::IsRoadRage() { return false; }
bool CB3StageLogic::IsCrashType() { return false; }
bool CB3StageLogic::CanRestart() { return false; }
bool CB3StageLogic::DisplayDollarValuesAboveTraffic() { return false; }
bool CB3StageLogic::DoAfterTouchNotSlowMo() { return false; }
void CB3StageLogic::SetGameModeStatusMessageDelivered(int, int) {}
void CB3StageLogic::SetGameModeStatusMessageArrived(int, unsigned char) {}
void CB3StageLogic::LeaveLobby() {}
bool CB3StageLogic::AllowRestartButton() { return false; }
bool CB3StageLogic::CanEndEarly() { return false; }
void CB3StageLogic::SetFirstResultsPageContinuePressed() {}
void CB3StageLogic::SetSecondResultsPageContinuePressed() {}
int CB3StageLogic::GetTotalScore() { return 0; }
void CB3StageLogic::IncrementTotalScore(int) {}
bool CB3StageLogic::AllResultsAreIn() { return false; }
int CB3StageLogic::GetNumRoundsPlayed() { return 0; }

// FUNCTION: 0x000155c0 ?UseTakedownCamera@CModeSlotsBase@@UAE_NPBUCRacer@@0@Z
bool CModeSlotsBase::UseTakedownCamera(const CRacer *, const CRacer *) { return true; }

// FUNCTION: 0x000155d0 ?CanAdjustCameras@CModeSlots@@UAE_NXZ
bool CModeSlots::CanAdjustCameras() { return m_state == 2; }

// FUNCTION: 0x000155e0 ?GetOfflineGameModeType@CModeCOnline@@UAEHXZ
int CModeCOnline::GetOfflineGameModeType() { return 7; }

// FUNCTION: 0x000155f0 ?CanAdjustCameras@CB3OfflineSingleCrashLogic@@UAE_NXZ
bool CB3OfflineSingleCrashLogic::CanAdjustCameras() { return m_state == 3; }

// FUNCTION: 0x00015600 ?GetOnlineGameModeType@CB3StageLogic@@UAEHXZ
int CB3StageLogic::GetOnlineGameModeType() { return 6; }

// FUNCTION: 0x00015610 ?IsCrashIntroPlaying@CB3OfflineSingleCrashLogic@@UAE_NXZ
bool CB3OfflineSingleCrashLogic::IsCrashIntroPlaying() { return m_state == 1 || m_state == 4; }

// FUNCTION: 0x00015630 ?GetHUDType@CB3OnlineCoOpCrashLogic@@UAEHXZ
int CB3OnlineCoOpCrashLogic::GetHUDType() { return 13; }

// FUNCTION: 0x00015640 ?GetHUDType@CB3OnlineCompCrashLogic@@UAEHXZ
int CB3OnlineCompCrashLogic::GetHUDType() { return 15; }

// FUNCTION: 0x00015650 ?IsTurnBased@CB3Offline2PCrashPartyLogic@@UAE_NXZ
bool CB3Offline2PCrashPartyLogic::IsTurnBased() { return g_tourSetup.cars > 1; }
// The same body once more; the linker folds the two.
bool CB3OfflineCrashPartyLogic::IsTurnBased() { return g_tourSetup.cars > 1; }

// FUNCTION: 0x00015660 ?GetHUDType@CB3Offline2PRoadRageLogic@@UAEHXZ
int CB3Offline2PRoadRageLogic::GetHUDType() { return 8; }

// FUNCTION: 0x00015670 ?SetFirstResultsPageContinuePressed@CModeCOnline@@UAEXXZ
void CModeCOnline::SetFirstResultsPageContinuePressed() { m_firstContinuePressed = true; }

// FUNCTION: 0x00015680 ?SetSecondResultsPageContinuePressed@CModeCOnline@@UAEXXZ
void CModeCOnline::SetSecondResultsPageContinuePressed() { m_secondContinuePressed = true; }

// FUNCTION: 0x00015690 ?GetTitleType@CB3OnlineSingleRaceLogic@@UAEHXZ
int CB3OnlineSingleRaceLogic::GetTitleType() { return 16; }

// FUNCTION: 0x000156a0 ?GetTitleType@CB3OnlineRoadRageRaceLogic@@UAEHXZ
int CB3OnlineRoadRageRaceLogic::GetTitleType() { return 17; }

// FUNCTION: 0x000156b0 ?GetCheckpointMarkerFlags@CB3OfflineBurningLapLogic@@UAEHXZ
int CB3OfflineBurningLapLogic::GetCheckpointMarkerFlags() { return 18; }

// FUNCTION: 0x000156c0 ?GetTotalScore@CModeCStates@@UAEHXZ
int CModeCStates::GetTotalScore() { return m_totalScore; }

// FUNCTION: 0x000156d0 ?GetTitleType@CB3OnlineCompCrashLogic@@UAEHXZ
int CB3OnlineCompCrashLogic::GetTitleType() { return 19; }

// FUNCTION: 0x000156e0 ?GetNumRoundsPlayed@CB3OnlineCompCrashLogic@@UAEHXZ
int CB3OnlineCompCrashLogic::GetNumRoundsPlayed() { return m_numRoundsPlayed; }

// FUNCTION: 0x000156f0 ?IncrementTotalScore@CModeCStates@@UAEXH@Z
void CModeCStates::IncrementTotalScore(int value) { m_totalScore += value; }

// FUNCTION: 0x00015700 ?GetTitleType@CB3OnlineTurnBasedCrashLogic@@UAEHXZ
int CB3OnlineTurnBasedCrashLogic::GetTitleType() { return 20; }

// FUNCTION: 0x00015710 ?GetNumRoundsPlayed@CB3OnlineTurnBasedCrashLogic@@UAEHXZ
int CB3OnlineTurnBasedCrashLogic::GetNumRoundsPlayed() { return m_numRoundsPlayed; }

// FUNCTION: 0x00015720 ?GetTotalScore@CB3OnlineTurnBasedCrashLogic@@UAEHXZ
int CB3OnlineTurnBasedCrashLogic::GetTotalScore() { return m_totalScore; }

// FUNCTION: 0x00015730 ?IncrementTotalScore@CB3OnlineTurnBasedCrashLogic@@UAEXH@Z
void CB3OnlineTurnBasedCrashLogic::IncrementTotalScore(int value) { m_totalScore += value; }

// FUNCTION: 0x00015740 ?AllResultsAreIn@CB3OnlineTurnBasedCrashLogic@@UAE_NXZ
bool CB3OnlineTurnBasedCrashLogic::AllResultsAreIn() { return m_allResultsAreIn; }

// FUNCTION: 0x00015750
// The called copy of RenderWare's render-state setter (rw/rwcore.h's inline). Must stay `extern inline`:
// CLightVolume::SetTypeB 0x3A3C0, a caller, needs it.
extern inline __declspec(noinline) void RwXbSetRenderStateOOL(unsigned state, unsigned value)
{
    RwXbSetRenderState(state, value);
}

// ONLY-MATCHING: a base whose constructor sets a vtable pointer that every derived constructor below overwrites. The store
// never reaches the program, but the constructor at 0x15790 needs it. The 0 stands for a vtable that is not known.
struct SVtBase
{
    const void *const *vt;
    SVtBase() { vt = 0; }
};
struct SPadVtSlot : SVtBase
{
    char pad[0x11C];
    SPadVtSlot() { reinterpret_cast<CXInputPad *>(this)->CXInputPad::CXInputPad(); }
};
struct SPadVtBlock
{
    SPadVtSlot pads[4];
    SPadVtBlock() : pads() {}
};
// The race series at +0x2E070 (vtable 0x3A962C).
struct SSeriesSlot : SVtBase
{
    SSeriesSlot() { reinterpret_cast<CB3ChampionshipChallenge *>(this)->CB3ChampionshipChallenge::CB3ChampionshipChallenge(); }
};
// The front-end task at +0x2CE68 (vtable 0x3A9E7C).
struct SFrontEndSlot
{
    char pad00[0x264];
    // +0x264 what CFeStreamBuffer's constructor sets (not a CFeStreamBuffer: that would be constructed before the base)
    struct { char m_used; char pad01[3]; void *m_buf; char pad08[0xC]; unsigned m_align; } m_buffer;
    SFrontEndSlot()
    {
        reinterpret_cast<CB3FrontEnd *>(this)->CB3FrontEnd::CB3FrontEnd();
        m_buffer.m_align = 4;
        m_buffer.m_buf = 0;
        m_buffer.m_used = 0;
    }
};

// FUNCTION: 0x00015790
// Constructor of the game object g_game, run at start-up: constructs the embedded task and mode objects. Not a real
// constructor here, because the matching harnesses define g_game themselves. Must stay: the explicit constructor calls
// (placement `new` adds a null test) and the pads as a member array of their own block.

CB3Game *ConstructGame(CB3Game *self)
{
    char *p = reinterpret_cast<char *>(self);
    {
        reinterpret_cast<SPadVtBlock *>(p + 0x7104)->SPadVtBlock::SPadVtBlock();
    }
    CONSTRUCT(0x83F0, CValueRegistry);
    {
        CPlayerFlowStorage *(CPlayerFlowStorage::*ctor)() = &CPlayerFlowStorage::Construct;
        for (int i = 0; i < 2; i++)
            (reinterpret_cast<CPlayerFlowStorage *>(p + 0x28980 + i * 0xC50)->*ctor)();
    }
    reinterpret_cast<SFrontEndSlot *>(p + 0x2CE68)->SFrontEndSlot::SFrontEndSlot();
    CONSTRUCT(0x2D0F0, CCarViewer);              // with its CGtCamera at +0x1D0 (0x2D2C0)
    CONSTRUCT(0x2D430, CB3OnePlayerStage);
    CONSTRUCT(0x2D5F8, CB3TwoPlayerSplitScreenStage);
    CONSTRUCT(0x2D7C8, CB3OnlineStage);
    CONSTRUCT(0x2D9A0, CB3OfflineSingleRaceLogic);
    CONSTRUCT(0x2D9EC, CB3OfflineBurningLapLogic);
    CONSTRUCT(0x2DA38, CB3OfflineLapEliminatorLogic);
    CONSTRUCT(0x2DA88, CB3OfflineRoadRageLogic);
    CONSTRUCT(0x2DAFC, CB3OfflineSingleCrashLogic);
    CONSTRUCT(0x2DB54, CB3OfflineTeamCrashLogic);
    CONSTRUCT(0x2DBAC, CB3OfflineCrashPartyLogic);
    CONSTRUCT(0x2DC04, CB3Offline2PCrashPartyLogic);
    CONSTRUCT(0x2DC5C, CB3OfflineCrashBattleLogic);
    CONSTRUCT(0x2DCB4, CB3Offline2PRaceLogic);
    CONSTRUCT(0x2DD00, CB3Offline2PRoadRageLogic);
    CONSTRUCT(0x2DD74, CB3OnlineSingleRaceLogic);
    CONSTRUCT(0x2DDD8, CB3OnlineRoadRageRaceLogic);
    CONSTRUCT(0x2DE5C, CB3OnlineCoOpCrashLogic);
    CONSTRUCT(0x2DED0, CB3OnlineCompCrashLogic);
    CONSTRUCT(0x2DF44, CB3OnlineTurnBasedCrashLogic);
    CONSTRUCT(0x2E068, CB3SingleChallenge);
    reinterpret_cast<SSeriesSlot *>(p + 0x2E070)->SSeriesSlot::SSeriesSlot();
    CONSTRUCT(0x2E0D0, CB3TurnBasedCrashChallenge);
    return self;
}

// The current task seen through the typed interface of app/racetask.h (raceobj.h's CLink declares
// its slot 1 as void).
static inline CTaskLink *TaskOf(CB3Game *race)
{
    return reinterpret_cast<CTaskLink *>(race->current);
}

// FUNCTION: 0x00015900 ?Construct@CPlayerFlowStorage@@
// Constructs one player's flow object: the CB3PlayerCameraManager and the camera and flow states behind it. The four groups at +0x930
// must stay written out, with the last `q += 0x50` that nothing uses.
CPlayerFlowStorage *CPlayerFlowStorage::Construct()
{
    char *p = reinterpret_cast<char *>(this);
    CONSTRUCT(0x0, CB3PlayerCameraManager);
    CONSTRUCT(0x70, CB3BehaviourFlyAround);
    CONSTRUCT(0x100, CB3PlayerCameraStateInactive);
    CONSTRUCT(0x120, CB3PlayerCameraStateIntro);
    CONSTRUCT(0x138, CB3PlayerCameraStateRollingStart);
    CONSTRUCT(0x158, CB3PlayerCameraStateInGame);
    CONSTRUCT(0x190, CB3PlayerCameraStateOutro);
    CONSTRUCT(0x1A8, CB3PlayerCameraStateDebug);
    CONSTRUCT(0x1C8, CNullState);
    CONSTRUCT(0x1E0, CB3PlayerCameraStateReplay);
    CONSTRUCT(0x200, CB3PlayerCameraStateCrashMode);
    CONSTRUCT(0x218, CB3PlayerCameraStateEditor);
    CONSTRUCT(0x238, CB3PlayerCameraStatePlayer);
    CONSTRUCT(0x250, CGtCamera);
    CONSTRUCT(0x2F0, CB3BehaviourRotate);
    {
        char *q = p + 0x370;
        for (int i = 0; i < 2; i++, q += 0x28)
            reinterpret_cast<CB3BehaviourRaceCarFollow *>(q)->CB3BehaviourRaceCarFollow::CB3BehaviourRaceCarFollow();
    }
    {
        char *q = p + 0x3C0;
        for (int i = 0; i < 5; i++, q += 0x40)
            reinterpret_cast<CB3BehaviourOffset *>(q)->CB3BehaviourOffset::CB3BehaviourOffset();
    }
    {
        char *q = p + 0x500;
        for (int i = 0; i < 2; i++, q += 0x20)
            reinterpret_cast<CB3BehaviourEffect *>(q)->CB3BehaviourEffect::CB3BehaviourEffect();
    }
    {
        char *q = p + 0x540;
        for (int i = 0; i < 2; i++, q += 0x1F0)
            reinterpret_cast<CB3BehaviourCluster *>(q)->CB3BehaviourCluster::CB3BehaviourCluster();
    }
    CONSTRUCT(0x920, CB3BehaviourInterpolate);
    {
        char *q = p + 0x930;
        reinterpret_cast<CGtCamera *>(q)->CGtCamera::CGtCamera();
        q += 0x50;
        reinterpret_cast<CGtCamera *>(q)->CGtCamera::CGtCamera();
        q += 0x50;
        reinterpret_cast<CGtCamera *>(q)->CGtCamera::CGtCamera();
        reinterpret_cast<CGtCamera *>(q + 0x50)->CGtCamera::CGtCamera();
        q += 0x50;
    }
    CONSTRUCT(0xAB0, CB3BehaviourKeyFrame);
    CONSTRUCT(0xABC, CB3BehaviourKeyFrame);
    CONSTRUCT(0xAD0, CB3BehaviourFlyAround);
    CONSTRUCT(0xB60, CB3BehaviourTrackSide);
    CONSTRUCT(0xB90, CB3BehaviourOffset);
    CONSTRUCT(0xBD0, CB3BehaviourAftermath);
    return this;
}

// The start-up code of g_game (0x257580) and what atexit runs (0x2CC1F0). In the game both are g_game's own: its constructor,
// and the destructor the compiler makes from its members, of which only the loader task's packet buffer (+0x2CE68 + 0x264)
// has one. Here both are spelled out, see ConstructGame. This must stay the first start-up code of the program
// (docs/research/header-constants.md rule 5).
static struct SRaceObjInit
{
    SRaceObjInit() { ConstructGame(&g_game); }
    ~SRaceObjInit() { reinterpret_cast<SFeLoaderData *>(&g_frontEnd)->m_buffer.~CFeStreamBuffer(); }
} s_raceObjInit;

// Globals that CB3Game::Init sets up (partly placeholder names).
struct SThreadHandle { void *handle; unsigned id; };
extern SThreadHandle g_threads[4];      // 0x0049FA54 (duplicated pseudo-handle + id of the main thread)
extern int          g_cpuMonitors[31];      // 0x00420BE0 (ResetCpuMonitors block)
extern int          g_frameCountNext;   // 0x004A1EB8 (g_frameCount + 4)
extern bool         g_is60Hz;       // 0x003F7B14
extern int          g_frameInterval;    // 0x0049C11C ms per frame: 20 (50 Hz) or 16 (60 Hz)
extern int          g_499E48;           // 0x00499E48
extern int          g_profileResets;    // 0x0044CFC0 (g_profile+4)
extern char         g_profileStorage[];       // 0x0044CB20 the storage of the current profile
extern char         g_eaTraxMem[];      // 0x0045B9E0
#define g_stateClock IN_OBJECT(g_game, 0x7040, CStateClock *)  // 0x004AE1E0
void ResetCpuMonitors(int *p);            // 0x13B20 (src/app/mathcopies.cpp)
// Placement construction without the null check (the game constructs the queue in place).
inline void *operator new(size_t, void *p, int) throw() { return p; }
inline void operator delete(void *, void *, int) throw() {}
struct CSlotZero { virtual void Reset(); };     // the embedded objects' slot 0
#define RESET_PART(member)  reinterpret_cast<CSlotZero *>(p + offsetof(CB3Game, member))->Reset()
extern CB3World   g_world;        // 0x0060EA00

// FUNCTION: 0x00015a60
// Initialises the game object: clears its flags, remembers the main thread, constructs the singletons
// (status table, options, load queue, graphics manager, app state, net session, entity manager, menu
// flow, save job, value database) and resets the embedded mode objects and both player flows.
// Must stay: which fields are written as members and which through RaceField, g_frameCount = 0 in both arms.
void CB3Game::Init()
{
    char *p = reinterpret_cast<char *>(this);
    b2E209 = false;
    b2E208 = false;
    worldRunning = true;
    stopWorldRequest = false;
    runWorldRequest = false;
    b2E188 = true;
    globalTxdLoaded = false;
    globalTxdBuf = 0;
    textBankLoaded = false;
    headBankLoaded = false;
    *reinterpret_cast<int *>(vehicleList + 4) = 0;
    vehicleListLoaded = false;
    trackList.count = 0;
    trackListLoaded = false;
    RaceField<bool>(this, 0x2E20A) = false;
    CRandomGen *rng = reinterpret_cast<CRandomGen *>(p + 0x2AE38);
    rng->m_b = 0x02B9D6F8;
    rng->m_a = (int)0xFD462907;
    bootState = 1;
    g_threads[0].handle = 0;
    g_threads[1].handle = 0;
    g_threads[2].handle = 0;
    g_threads[3].handle = 0;
    g_threads[0].id = GetCurrentThreadId();
    DuplicateHandle(0, (void *)-2, 0, &g_threads[0].handle, 0, 0, 0);
    g_memoryManager.CB3MemoryManagerXBox::Construct();     // 0x22F60
    reinterpret_cast<CGameOptions *>(p + 0x7000)->Reset();
    // the frame timer: 50 or 60 pictures a second
    g_frameCountNext = 0;
    g_is60Hz = true;
    CFrameTimer *timer = reinterpret_cast<CFrameTimer *>(p + 0x2E198);
    if (g_pal50Hz) {
        g_frameCount = 0;
        g_frameInterval = 20;
        g_frameStep = 0.02f;
        timer->Init(20.0f, 0.0f);
    } else {
        g_frameCount = 0;
        g_frameInterval = 16;
        g_frameStep = 0.0166666675f;        // 1/60 (0x3B1838)
        timer->Init(1000.0f / 60.0f, 0.0f);
    }
    frameCount7054 = g_frameCount;
    clock7040[0] = 0;
    clock7040[1] = 0;
    clock7040[2] = 0;
    clock7040[3] = 0;
    clock7040[4] = 0;
    clock7058 = 1;
    clock7064 = 1;
    clock7068 = false;
    frameStep705C = 0.0f;
    clock7060 = 0.0f;
    ResetCpuMonitors(g_cpuMonitors);
    g_cpuMonitors[0] = 0;
    g_cpuMonitors[4] = 0;
    g_cpuMonitors[1] = 0;
    g_cpuMonitors[9] = 0;
    g_cpuMonitors[2] = 0;
    g_cpuMonitors[3] = 0;
    g_cpuMonitors[5] = 0;
    g_cpuMonitors[6] = 0;
    g_cpuMonitors[7] = 0;
    g_cpuMonitors[8] = 0;
    g_cpuMonitors[10] = 0;
    ResetCarSlots(&g_carSlots);
    textBank = 0;
    headBank = 0;
    // the big parts of the game: files, graphics, network, world, menus, profile and saving
    reinterpret_cast<CLoadQueue *>(p + 0x7C3C)->Init();
    g_graphicsManager.Construct();
    g_app.Init();
    g_netSession.Construct();
    g_world.Construct();
    g_feFade.Init();
    InitSpriteView(1, 0xF0, &g_eaTraxDisplay, 1, 0, g_eaTraxMem);
    g_eaTraxDisplay.m_title = 0;
    g_eaTraxDisplay.m_artist = 0;
    g_eaTraxDisplay.m_album = 0;
    *reinterpret_cast<int *>(reinterpret_cast<char *>(&g_menuFlow) + 0x968) = 0;
    g_menuFlow.CStateMachine::Init((int)this, CB3MenuFlowFSM::ms_states, &g_stateClock);
    g_profileResets = 0;
    g_profile = reinterpret_cast<SProfileRecord *>(g_profileStorage);
    g_saveJob.Setup();
    {                                   // the database of tuning values, still empty
        CValueDB *db = reinterpret_cast<CValueDB *>(p + 0x83E0);
        db->m_registry.m_capacity = 1736;
        db->m_registry.m_cursor = 0;
        db->m_registry.m_entries = db->m_registry.m_entryArray;
        memset(db->m_registry.m_entryArray, 0, sizeof(db->m_registry.m_entryArray));
        reinterpret_cast<char *>(db)[0xC2C] = 0;
        *reinterpret_cast<int *>(reinterpret_cast<char *>(db) + 0xC24) = 0;
        *reinterpret_cast<int *>(reinterpret_cast<char *>(db) + 0xC28) = 0;
        g_valueDB = db;
    }
    g_499E48 = 0;
    quit = false;
    current = 0;
    nextTask = 0;
    globalTxdBuf = 0;
    // the stages, the rules of the game modes and the challenges (game/raceobj.h)
    RESET_PART(frontEnd);
    RESET_PART(carViewer);
    RESET_PART(crashSetup1P);
    RESET_PART(crashSetup2P);
    RESET_PART(onlineSetup);
    RESET_PART(singleRaceLogic);
    RESET_PART(burningLapLogic);
    RESET_PART(lapEliminatorLogic);
    RESET_PART(roadRageLogic);
    RESET_PART(singleCrashLogic);
    RESET_PART(teamCrashLogic);
    RESET_PART(crashRules2P);
    RESET_PART(modeNoGoalsB);
    RESET_PART(crashBattleLogic);
    RESET_PART(race2PLogic);
    RESET_PART(roadRage2PLogic);
    RESET_PART(onlineSingleRaceLogic);
    RESET_PART(onlineRoadRageLogic);
    RESET_PART(onlineCoOpCrash);
    RESET_PART(onlineCompCrash);
    RESET_PART(onlineTurnCrash);
    RESET_PART(singleChallenge);
    RESET_PART(series);
    RESET_PART(crashTournament);
    // the two players: their pads and cameras
    RaceField<bool>(this, 0x28950) = false;
    RaceField<int>(this, 0x28948) = 0;
    slot1Active = false;
    slot1Pad = 1;
    reinterpret_cast<CB3PlayerCameraManager *>(p + 0x28980)->Setup(0);
    reinterpret_cast<CB3PlayerCameraManager *>(p + 0x295D0)->Setup(1);
    loadStep = 1;
    bootState = 1;
    loading = false;
    pollWhileLoading = false;
    textBankBuf = 0;
    headBankBuf = 0;
    mode = 0;
    state = 0;
    pauseRequest = -1;
    resumeRequest = -1;
    pausedBy = -1;
}

// ---- The load state machine (LoadStep, 0x15F10) and the per-frame step (Update, 0x165F0) -----------------
// What they use from files without a header (partly placeholder names).
#define g_netConnecting IN_OBJECT(g_netSession, 0x30dc9, bool *)  // 0x005A3749 (frontend/online/screens_xblserver.h)
extern float g_3EAD58;                  // 0x003EAD58 (render/graphicsmgr.cpp)
#define g_padPromptActive IN_OBJECT(g_widgetMgr, 0x5e2a, bool *)  // 0x00555D5A (g_widgetMgr+0x5E2A)
extern char        *g_slotData;         // 0x003C838C (profile/profiles.cpp)
// g_raceClock is the clock at the start of g_world (0x60EA00). This file uses both, so here the clock must be a view of
// g_world, not a second extern name.
#define g_raceClock (*(CRaceClock *)&g_world)
#define g_activePadTable IN_OBJECT(g_game, 0x7ba5, char (*)[])  // 0x004AED45
#define g_onlinePlayersTable IN_OBJECT(g_game, 0x7584, char (*)[])  // 0x004AE724 (stride 0x188)

bool  WaitDiscReady(CB3Game *race);                // 0x00021790
void  ReleaseWorld(CB3World *mgr);           // 0x001AA990
bool  __stdcall PrepareWorld(CB3World *mgr); // 0x001AA100 (CB3World::Prepare)
void  RwObjectRelease(int obj);                     // 0x001D9280
void  RwCameraSetup(int gm, int a, int b);          // 0x001D9420
void  RegisterScoreTuning();                        // 0x00190430 (src/score/score.cpp)

// Copies a wide name of at most 8 characters (+ terminator) into a player record.
static __forceinline void CopyName(short *dst, const short *src)
{
    short *end = dst + 8;
    *dst = *src;
    while (dst < end) {
        if (*src == 0)
            return;
        src++;
        dst++;
        *dst = *src;
    }
    *end = 0;
}

// Copies of CRaceClock::Init (0x1B5A80) and CInput::StopRumble (0x18250), which the game has inlined in LoadStep and calls
// elsewhere: header inlines in the original.
static __forceinline void InitClockInline(CRaceClock *c)
{
    c->m_startFrame = g_frameCount;
    c->m_tickTime = g_frameStep;
    c->m_lastFrame = 0;
    c->m_lastElapsed = 0;
    c->m_stoppedFrames = 0;
    c->m_ticks = 0;
    c->m_subTicks = 0;
    c->m_rate = 1;
    c->m_newRate = 1;
    c->m_running = false;
    c->m_time = 0.0f;
}
// Start the clock if it is stopped. The game still tests m_running although Init has just cleared it.
static __forceinline void StartClockInline(CRaceClock *c)
{
    if (!c->m_running) {
        c->Update();
        c->m_running = true;
    }
}
static __forceinline void StopRumbleInline(CInput *in)
{
    if (in->rumbleOff) {
        in->SetRumbleEnabled(false);
        in->rumbleOff = false;
    }
    for (char p = 0; p < kNumPlayers; p++)
        in->stop[p] = true;
    in->OutputRumble();
}


// ONLY-MATCHING: g_profile must be set by a member that stores its own `this`.
struct SCurrentProfile : public SProfileRecord
{
    void MakeCurrent() { g_profile = this; }
};

// FUNCTION: 0x00015f10
// One step of the start-up load sequence (loadStep, +0x2E1E8). A step starts a file read and falls through to the next one,
// which returns false until the read is done. In order: input, disc and sound devices (1); the shared textures (2); the
// text banks (3); the lists of cars and tracks (4, 5); the progress data with the events (6, 7); water and glass textures
// and an empty profile (8); sound (9); network (10); the icon of the online account (11); the car pictures' directory (13).
// Then it resets the clocks and flags, loads the tuning values and makes the front end the next task. Returns true once
// everything is loaded.
bool CB3Game::LoadStep()
{
    CONV_STACK_THIS();
    char *p = reinterpret_cast<char *>(this);
    CLoadQueue *queue = reinterpret_cast<CLoadQueue *>(p + 0x7C3C);
    queue->Update();
    // Must stay: RaceField in this switch, although loadStep, textBankBuf and others exist, and the members after it.
    switch (RaceField<int>(this, 0x2E1E8)) {
    case 1:
    case 0x18:
        if (!WaitDiscReady(this))
            return false;
        reinterpret_cast<CSaveDevice *>(p + 0x2A220)->Reset();
        RaceField<bool>(this, 0x2CE62) = true;
        RaceField<int>(this, 0x2E1E8) = 2;
    case 2:
        RaceField<int>(this, 0x2AE40) = g_memoryManager.m_globalTextures.TryAcquire(g_memoryManager.mode);
        if (RaceField<int>(this, 0x2AE40) == 0)
            return false;
        g_loadQueue.Load("Data/Global.txd", &RaceField<bool>(this, 0x2AE44), (void *)RaceField<int>(this, 0x2AE40), g_memoryManager.m_globalTextures.size);
        RaceField<int>(this, 0x2E1E8) = 3;
    case 3:
        if (!RaceField<bool>(this, 0x2AE44))
            return false;
        FixupTextureTable((CPackedTable *)RaceField<int>(this, 0x2AE40));
        RaceField<int>(this, 0x2E1FC) = g_memoryManager.m_globalText.TryAcquire(g_memoryManager.mode);
        {
            int head = g_memoryManager.m_headText.TryAcquire(g_memoryManager.mode);
            int text = RaceField<int>(this, 0x2E1FC);   // must be read before the store below
            RaceField<int>(this, 0x2E200) = head;
            if (text == 0 || head == 0)
                return false;
        }
        {
            const char *globalBank, *headBank;
            SetUsLanguage(&globalBank, &headBank);
            queue->Load(globalBank, &RaceField<bool>(this, 0x2AE4C), (void *)RaceField<int>(this, 0x2E1FC), g_memoryManager.m_globalText.size);
            queue->Load(headBank, &RaceField<bool>(this, 0x2AE4D), (void *)RaceField<int>(this, 0x2E200), g_memoryManager.m_headText.size);
        }
        RaceField<int>(this, 0x2E1E8) = 4;
    case 4:
        if (!RaceField<bool>(this, 0x2AE4C) || !RaceField<bool>(this, 0x2AE4D))
            return false;
        LoadTextBank((CTextBank *)RaceField<int>(this, 0x2E1FC), (CTextBank **)(p + 0x2E18C));
        LoadTextBank((CTextBank *)RaceField<int>(this, 0x2E200), (CTextBank **)(p + 0x2E190));
        queue->Load("pveh/vlist.bin", &RaceField<bool>(this, 0x2CE60), p + 0x2AE60, 0x1000);
        RaceField<int>(this, 0x2E1E8) = 5;
    case 5:
        if (!RaceField<bool>(this, 0x2CE60))
            return false;
        queue->Load("Tracks/tlist.bin", &RaceField<bool>(this, 0x2CE61), p + 0x2BE60, 0x1000);
        RaceField<int>(this, 0x2E1E8) = 6;
    case 6:
        if (!RaceField<bool>(this, 0x2CE61))
            return false;
        RaceField<int>(this, 0x2E204) = g_memoryManager.m_progressionData.TryAcquire(g_memoryManager.mode);
        if (RaceField<int>(this, 0x2E204) == 0)
            return false;
        queue->Load("Data/PrgData.bin", &RaceField<bool>(this, 0x2AE4E), (void *)RaceField<int>(this, 0x2E204), g_memoryManager.m_progressionData.size);
        RaceField<int>(this, 0x2E1E8) = 7;
    case 7:
        if (!RaceField<bool>(this, 0x2AE4E))
            return false;
        RaceField<int>(this, 0x2AE48) = RaceField<int>(this, 0x2E204);
        ((CRelocSet *)RaceField<int>(this, 0x2AE48))->Relocate((char *)RaceField<int>(this, 0x2AE48));   // base = the loaded file itself
        {
            // must stay: the header is reached through the file twice
            CRelocSet *file = (CRelocSet *)RaceField<int>(this, 0x2AE48);
            if (file->groups->numItems >= 7)
                file->groups->numItems--;
        }
        CountCourseEvents();
        CheckProgressionData();
        RaceField<int>(this, 0x2E1E8) = 8;
    case 8:
        LoadWaterTextures((CTexture **)&g_graphicsManager.m_trailPS + 0x28 / 4);
        if (!InitGlassOverlay(&g_graphicsManager))
            return false;
        ResetProfile((SProfileRecord *)g_profileStorage);
        reinterpret_cast<SCurrentProfile *>(g_profileStorage)->MakeCurrent();
        if (!ResetRecords(reinterpret_cast<SRecords *>(&g_progress)))
            return false;
        RaceField<int>(this, 0x2E1E8) = 9;
    case 9:
        if (*reinterpret_cast<int *>(reinterpret_cast<char *>(&g_soundMgr) + 0x2E00) < 1)
            g_soundMgr.Init();
        if (!g_soundMgr.Start())
            return false;
        RaceField<int>(this, 0x2E1E8) = 10;
    case 10:
        if (!g_netSession.Prepare(1))
            return false;
        RaceField<int>(this, 0x2E1E8) = 11;
    case 11:
        RaceField<bool>(this, 0x2AE4F) = false;
        memset(this, 0, 0x3000);
        queue->Load("Data/EALogin.ico", &RaceField<bool>(this, 0x2AE4F), this, 0x3000);
        RaceField<int>(this, 0x2E1E8) = 12;
    case 12:
        if (!RaceField<bool>(this, 0x2AE4F))
            return false;
        RaceField<int>(this, 0x2E1E8) = 13;
    case 13:
        if (!g_carSlots.LoadDirectory())
            return false;
        RaceField<int>(this, 0x2E1E8) = 14;
    default:
        break;
    }

    // must stay: the same store in both arms
    if (g_pal50Hz) {
        g_frameCountNext = g_graphicsManager.m_netClock;
        g_is60Hz = false;
    } else {
        g_frameCountNext = g_graphicsManager.m_netClock;
        g_is60Hz = true;
    }
    // must stay: the clock's address written at both uses
    InitClockInline(reinterpret_cast<CRaceClock *>(p + 0x7040));
    StartClockInline(reinterpret_cast<CRaceClock *>(p + 0x7040));
    g_debugVertexCount = 0;
    g_app.m_2609 = 0;
    g_app.m_260c = 0;
    g_app.pauseLatched = false;
    g_app.showLatched = false;
    g_reqPauseOn = false;
    g_reqPause = false;
    g_reqPauseHold = false;
    g_reqPauseState = false;
    g_reqPauseOff = false;
    g_reqShow = false;
    g_app.paused = true;
    g_app.showA = true;
    g_feFade.Restart();
    CSpriteView *view = reinterpret_cast<CSpriteView *>(&g_eaTraxDisplay);
    view->Reset();
    // The "EA Trax" panel lives in a view of its own, so that it is also drawn in a race, where the front end's is skipped.
    CEATraxSprite *sprite = reinterpret_cast<CEATraxSprite *>(((CFeTexDict *)&g_eaTraxDisplay)->Alloc((int)g_eaTraxDisplay.root, 0));
    g_eaTraxDisplay.m_sprite = sprite;
    InitEATraxSprite(sprite);
    g_eaTraxDisplay.m_lastTime = g_audioTime;
    g_eaTraxDisplay.m_timer = 0.0f;
    g_eaTraxDisplay.m_title = 0;
    g_eaTraxDisplay.m_artist = 0;
    g_eaTraxDisplay.m_album = 0;
    RaceField<char *>(this, 0x28930) = g_onlinePlayersTable + (int)g_activePadTable[(int)RaceField<char>(this, 0x28948)] * 0x188;
    RaceField<float>(this, 0x2894C) = g_audioTime;
    CopyName(&RaceField<short>(this, 0x28934), (const short *)g_textBank->strings[0x1A4]);
    RaceField<char *>(this, 0x28954) = g_onlinePlayersTable + (int)g_activePadTable[(int)RaceField<char>(this, 0x2896C)] * 0x188;
    RaceField<float>(this, 0x28970) = g_audioTime;
    CopyName(&RaceField<short>(this, 0x28958), (const short *)g_textBank->strings[0x1A5]);
    pauseRequest = -1;
    resumeRequest = -1;
    pausedBy = -1;
    StopRumbleInline(&input);
    CFileDevice *device = RaceField<CFileDevice *>(this, 0x7BFC);   // must be read before the flags are stored
    loading = false;
    saverRequest = false;
    saverOn = false;
    stepSaver = 1;
    stepNormal = 3;
    reinterpret_cast<CValueDB *>(p + 0x83E0)->Load(device, "Data/vdb.xml");
    g_aiTuning.Init();
    RegisterScoreTuning();
    RegisterBoostBarTuning();
    RegisterRumbleTuning();
    CGameOptions *options = reinterpret_cast<CGameOptions *>(p + 0x7000);
    frameSteps = 1;
    options->Apply();
    g_soundMgr.ApplyOptions(options);
    nextTask = reinterpret_cast<CB3FrontEnd *>(p + 0x2CE68);
    loadStep = 0x17;
    mode = 1;
    state = 1;
    return true;
}

// FUNCTION: 0x000165f0
// One frame of the game, front end and race alike: draws a random number, applies the pause requests, runs the program's state
// (`mode`; the list of its values is at CB3Game::state in game/raceobj.h) and finishes the picture. State 5 is the normal
// one: it runs as many simulation steps as the frame timer asks for and then draws once.
// Must stay: the order of the cases, with `case 5:` inside case 4's else arm.
void CB3Game::Update()
{
    CONV_STACK_THIS();
    char *p = reinterpret_cast<char *>(this);
    idLo = (idLo << 16) + ((idLo >> 16) + idHi);
    idHi += idLo;
    ApplyPauseRequests(&g_app);
    if (stopWorldRequest)
        worldRunning = false;
    else if (runWorldRequest)
        worldRunning = true;
    stopWorldRequest = false;
    runWorldRequest = false;
    if (g_game.worldRunning && g_app.paused && mode != state)
        mode = state;
    reinterpret_cast<CLoadQueue *>(p + 0x7C3C)->Update();
    g_memoryManager.CB3MemoryManagerXBox::Update();  // 0x23800
    g_frameCountNext = g_graphicsManager.m_netClock;
    *reinterpret_cast<float *>(g_slotData + 0x18) += RaceField<float>(this, 0x705C);
    switch (mode) {
    case 1:
        g_frameCount++;
        g_netClock++;
        reinterpret_cast<CRaceClock *>(p + 0x7040)->Update();
        g_raceClock.Update();
        g_feFade.m_loading = true;
        current = reinterpret_cast<CLink *>(nextTask);
        nextTask = 0;
        reinterpret_cast<CStateMachine *>(&g_menuFlow)->CStateMachine::Update();
        g_feFade.Update();
        state = 7;
        break;
    case 6:
        g_frameCount++;
        g_netClock++;
        reinterpret_cast<CRaceClock *>(p + 0x7040)->Update();
        g_raceClock.Update();
        g_feFade.m_loading = true;
        pausedBy = -1;
        pauseRequest = -1;
        resumeRequest = -1;
        if (!g_netConnecting) {
            input.StopRumble();
            input.Poll();
        }
        ReleaseWorld(&g_world);
        loading = false;
        current->Stop();
        current = reinterpret_cast<CLink *>(nextTask);
        nextTask = 0;
        saverOn = false;
        saverRequest = false;
        reinterpret_cast<CStateMachine *>(&g_menuFlow)->CStateMachine::Update();
        g_feFade.Update();
        state = 7;
        break;
    case 10:
        pausedBy = -1;
        pauseRequest = -1;
        resumeRequest = -1;
        input.StopRumble();
        g_soundMgr.StopAll();
        ReleaseWorld(&g_world);
        loading = false;
        *(reinterpret_cast<char *>(current) + 0x1C0) = 1;
        state = 11;
        mode = 11;
    case 11:
        if (BeginTask()) {
            state = 12;
            mode = 12;
        }
        break;
    case 8:
        g_frameCount++;
        g_netClock++;
        reinterpret_cast<CRaceClock *>(p + 0x7040)->Update();
        g_raceClock.Update();
        g_feFade.m_loading = true;
        pausedBy = -1;
        pauseRequest = -1;
        resumeRequest = -1;
        input.StopRumble();
        g_soundMgr.StopAll();
        ReleaseWorld(&g_world);
        loading = false;
        *(reinterpret_cast<char *>(current) + 0x1C0) = 1;
        state = 9;
        mode = 9;
        break;
    case 7:
    case 9:
        if (BeginTask()) {
            state = 4;
            mode = 4;
        }
        break;
    case 12:
        current->IsFinished();
        state = 4;
        mode = 4;
    case 4:
        loading = PrepareWorld(&g_world);
        if (!loading) {
            g_frameCount++;
            g_netClock++;
            reinterpret_cast<CRaceClock *>(p + 0x7040)->Update();
            g_raceClock.Update();
            g_feFade.m_loading = true;
            reinterpret_cast<CStateMachine *>(&g_menuFlow)->CStateMachine::Update();
            g_feFade.Update();
            if (!g_netConnecting) {
                input.StopRumble();
                input.Poll();
            }
            g_soundMgr.Service();
            g_netSession.Update();
            if (CB3StageLogic *m = current->mode)
                m->UpdateLoading();
            g_netSession.PostUpdate();
        } else {
            if (current) {
                CB3StageLogic *m = current->mode;
                if (m)
                    m->OnWorldPrepared();
            }
            {
                CFrameTimer *timer = reinterpret_cast<CFrameTimer *>(p + 0x2E198);
                timer->m_mode = 0;
                timer->m_accum = 0;
                timer->m_lastCount.QuadPart = 0;
                timer->m_pending = 0;
                timer->m_lastFrames = 0;
                timer->m_bonusFrames = 0;
            }
            state = 5;
            mode = 5;
            g_menuFlow.EnterFromGame();
    case 5:
            UpdatePreSimulation();
            int step = stepNormal;
            if (step == 3)
                step = stepSaver;
            // the `(char)` must stay: IsHeld returns an int and only its low byte is tested here
            if (pausedBy == -1 && !(char)g_game.IsHeld())
                RaceField<bool>(this, 0x2E1CC) = false;
            else
                RaceField<bool>(this, 0x2E1CC) = true;
            RaceField<int>(this, 0x2E198) = step;
            for (int i = 0; i < frameSteps; i++) {
                if (pauseRequest != -1) {
                    RaceField<int>(this, 0x2E1C0) = i;
                    break;
                }
                {
                    g_frameCount++;
                    g_netClock++;
                    reinterpret_cast<CRaceClock *>(p + 0x7040)->Update();
                    g_raceClock.Update();
                    if (!g_netConnecting)
                        input.Poll();
                    // +0x28930 / +0x28954: the two players' pads; remember when each last pressed something
                    if (RaceField<CPad *>(this, 0x28930)->AnyButton())
                        RaceField<float>(this, 0x2894C) = g_audioTime;
                    if (RaceField<CPad *>(this, 0x28954)->AnyButton())
                        RaceField<float>(this, 0x28970) = g_audioTime;
                    UpdateDebugMaxima();
                    if (!g_app.m_trafficEnabled)
                        g_trafficActive = 0;
                    if (g_3EAD58 >= 0.0f)
                        g_3EAD58 = g_3EAD58 - g_timeStep * 24.0f;
                    // the race goes on only while no player has paused it
                    if (pausedBy == -1 && g_app.paused)
                        UpdateCurrent();
                    if (g_app.paused && g_menuFlow.m_current)
                        g_menuFlow.m_current->OnMessage(4, g_menuFlow.m_context, 0, 0);
                    g_feFade.Update();
                    if (state != 5)
                        break;
                }
            }
            FrameService();
            if (saverOn)
                frameSteps = reinterpret_cast<CFrameTimer *>(p + 0x2E198)->Update(2, 8);
            else
                frameSteps = reinterpret_cast<CFrameTimer *>(p + 0x2E198)->Update(1, 4);
            RenderCurrent();
        }
    }
    g_graphicsManager.RenderWater(0);
    if (g_feFade.m_screen || g_padPromptActive)
        reinterpret_cast<CSpriteView *>(&g_feFade.m_texDict)->Render(0, g_feFade.m_numPools);
    g_eaTraxDisplay.Render();
    RwObjectRelease((int)g_graphicsManager.m_currentView->m_camera);
    g_graphicsManager.m_currentView = 0;
    g_graphicsManager.m_currentView2 = 0;
    g_graphicsManager.m_feClearedFlag = false;
    RwCameraSetup((int)g_graphicsManager.m_fullView.camera, 0, 1);
    reinterpret_cast<CB3PlayerCameraManager *>(p + 0x28980)->m_cutThisFrame = false;    // +0x295C6
    reinterpret_cast<CB3PlayerCameraManager *>(p + 0x295D0)->m_cutThisFrame = false;    // +0x2A216
}

// FUNCTION: 0x00016d00
// The end of the program (only main() calls it, after the last frame): aborts loads, stops the music and the audio engine,
// takes down the world, the menu flow, the net session and the players' cameras, and frees the big buffers. State 3.
void CB3Game::ShutDownGame()
{
    reinterpret_cast<CLoadQueue *>(reinterpret_cast<char *>(this) + 0x7C3C)->Abort();
    g_graphicsManager.FreeViewTargets();
    if (MusicStream()->m_decoder)
        MusicStream()->Stop();
    reinterpret_cast<IDirectSoundStream *>(g_soundMgr.m_musicStream)->Release();
    g_memoryManager.m_musicBuffer.busy = 2;
    g_soundMgr.ReleaseEngine();
    CSoundMgr *mgr = &g_soundMgr;
    mgr->DisableEffects();
    g_memoryManager.m_streamPool.busy = 2;
    DestructWorld(&g_world);
    g_menuFlow.Shutdown();
    g_netSession.Destruct();
    quit = false;
    current = 0;
    nextTask = 0;
    reinterpret_cast<CB3PlayerCameraManager *>(reinterpret_cast<char *>(this) + 0x28980)->Shutdown();
    reinterpret_cast<CB3PlayerCameraManager *>(reinterpret_cast<char *>(this) + 0x295D0)->Shutdown();
    RaceField<int>(this, 0x2E18C) = 0;
    RaceField<int>(this, 0x2E190) = 0;
    XPhysicalFree(g_memoryManager.m_buffers[0]);
    XPhysicalFree(g_memoryManager.m_buffers[1]);
    XPhysicalFree(g_memoryManager.m_buffers[2]);
    mode = 3;
    state = 3;
}

// FUNCTION: 0x00016e00
// Runs the current task's Start until it says that it is ready, then sets the frame timer: the front end and two of the
// online crash modes (co-operative at +0x2DE5C, competitive at +0x2DED0) run at 30 frames a second (25 on a 50 Hz television),
// everything else at 60 (50). Traffic is on if the task's set-up says so (+0x1B4).
bool CB3Game::StartTask()
{
    g_soundMgr.Service();
    if (!TaskOf(this)->Start())
        return false;

    char *self = reinterpret_cast<char *>(this);
    CFrameTimer *timer = reinterpret_cast<CFrameTimer *>(reinterpret_cast<char *>(&g_game) + 0x2e198);
    if (current == reinterpret_cast<CLink *>(self + 0x2ce68)
        || (TaskOf(this)->mode && (TaskOf(this)->mode == reinterpret_cast<CTaskMode *>(self + 0x2de5c)
                                   || TaskOf(this)->mode == reinterpret_cast<CTaskMode *>(self + 0x2ded0)))) {
        if (g_pal50Hz)
            timer->Init(40.0f, 0.0f);
        else
            timer->Init(33.333332f, 0.0f);
    } else {
        if (g_pal50Hz)
            timer->Init(20.0f, 0.0f);
        else
            timer->Init(16.666666f, 0.0f);
    }
    g_trafficActive = *(reinterpret_cast<char *>(TaskOf(this)) + 0x1b4);
    return true;
}

// FUNCTION: 0x00016ef0
// Pausing: starts or stops the race clock with the race, hands the screen-saver flag to the graphics chip, and carries out
// a player's request to pause (pauseRequest: also stops the voices, the music and the rumble) or to go on (resumeRequest:
// only from the player who paused). Beware: g_gameRunning is true while the game RUNS, see app/appstate.h.
void CB3Game::UpdatePreSimulation()
{
    // must stay: g_gameRunning read at each test, not kept in a local
    if (pausedBy < 0 && !g_racePaused && !g_raceClockHeld) {
        if (g_game.worldRunning && g_gameRunning) {
            if (!g_raceClock.m_running) {
                g_raceClock.Update();
                g_raceClock.m_running = true;
            }
        } else if (g_raceClock.m_running) {
            g_raceClock.Update();
            g_raceClock.m_running = false;
        }
    }
    if (g_gameRunning) {
        bool saver = saverRequest;
        if (saverOn != saver) {
            saverOn = saver;
            if (saver)
                RwXbSetRenderStateOOL(0x7F, 0x80000002);
            else
                RwXbSetRenderStateOOL(0x7F, 0x80000001);
        }
        int request = pauseRequest;
        if (request != -1) {
            pausedBy = request;
            if (g_raceClock.m_running) {
                g_raceClock.Update();
                g_raceClock.m_running = false;
            }
            g_soundMgr.PauseVoices();
            if (!(g_musicStreamFlags & 0x10))
                IDirectSoundStream_Pause(reinterpret_cast<LPDIRECTSOUNDSTREAM>(g_soundMgr.m_musicStream), DSSTREAMPAUSE_PAUSE);
            CInput *pads = &input;
            pads->SetRumbleEnabled(true);
            pads->rumbleOff = true;
            pauseRequest = -1;
            resumeRequest = -1;
        }
        if (pausedBy != -1) {
            if (resumeRequest != -1) {
                if (pausedBy == resumeRequest) {
                    pausedBy = -1;
                    g_soundMgr.UnpauseAll();
                    CInput *pads = &input;
                    pads->SetRumbleEnabled(false);
                    pads->rumbleOff = false;
                    if (!g_raceClock.m_running) {
                        g_raceClock.Update();
                        g_raceClock.m_running = true;
                    }
                }
                pauseRequest = -1;
                resumeRequest = -1;
            }
        }
    }
}

// CVec2 comparison. Must stay a helper.
static inline bool Differs(const CVec2 &a, const CVec2 &b) { return a.x != b.x || a.y != b.y; }

// FUNCTION: 0x00017060
// One simulation step: the online session's receive part, the world (unless it is held; g_gameRunning is true while the game
// runs), the current task, then the session's send part.
void CB3Game::UpdateCurrent()
{
    g_netSession.Update();
    if (g_game.worldRunning && g_gameRunning)
        g_world.Update();
    TaskOf(this)->Update();
    g_netSession.PostUpdate();
}

// FUNCTION: 0x000170b0
// What runs once per drawn frame, after its simulation steps: a message to the menu flow, the sound, and, while nobody has
// paused, both players' cameras.
void CB3Game::FrameService()
{
    if (g_gameRunning && g_menuFlow.m_current)
        g_menuFlow.m_current->OnMessage(4, g_menuFlow.m_context, 0, 0);
    if (*reinterpret_cast<int *>(reinterpret_cast<char *>(&g_soundMgr) + 0x2E14) == 0x17)
        g_vehicleAudioMgr.UpdateGameAudio();
    g_soundMgr.Service();
    float dt = (float)frameSteps * g_frameTime;
    frameDt = dt;
    if (pausedBy == -1 && g_app.showA) {
        reinterpret_cast<CB3PlayerCameraManager *>(reinterpret_cast<char *>(this) + 0x28980)->Tick(dt);
        reinterpret_cast<CB3PlayerCameraManager *>(reinterpret_cast<char *>(this) + 0x295D0)->Tick(frameDt);
    }
}

// FUNCTION: 0x000171a0
// Adds up how far the picture was moved on the screen, then lets the current task draw.
void CB3Game::RenderCurrent()
{
    if (Differs(g_graphicsManager.m_screenOffset, g_graphicsManager.m_screenLast)) {
        CVec2 d = g_graphicsManager.m_screenOffset - g_graphicsManager.m_screenLast;
        g_graphicsManager.m_screenAccumX += d.x;
        g_graphicsManager.m_screenAccumY += d.y;
        g_graphicsManager.m_screenLast = g_graphicsManager.m_screenOffset;
    }
    TaskOf(this)->Render();
}

// FUNCTION: 0x00017250
// One frame of waiting for StartTask, with the clocks, the menu flow and the menus running. True once the task has started.
bool CB3Game::BeginTask()
{
    bool ok = false;
    g_frameCount++;
    g_netClock++;
    reinterpret_cast<CRaceClock *>(reinterpret_cast<char *>(this) + 0x7040)->Update();
    g_raceClock.Update();
    if (StartTask())
        ok = true;
    else
        g_feFade.m_loading = true;
    if (g_menuFlow.m_current)
        g_menuFlow.m_current->OnMessage(4, g_menuFlow.m_context, 0, 0);
    g_feFade.Update();
    return ok;
}

// FUNCTION: 0x000172d0
// The name is the wrong way round: 0 while the world runs, 1 while it is held (g_gameRunning is true while the game runs).
int CB3Game::IsHeld()
{
    if (worldRunning && g_gameRunning)
        return 0;
    return 1;
}

// FUNCTION: 0x000172f0
// Ends the running task and goes on with `t`, in the next frame. Does nothing while something is still loading.
void CB3Game::LeaveFor(CB3FrontEnd *t)
{
    if (mode == 5) {
        nextTask = t;
        state = 6;
    }
}

// A view of the game mode's vtable with slot 36 (+0x90) as it really is: it returns an int.
struct CModeSlot36
{
#define S4(n) virtual void V##n##a(); virtual void V##n##b(); virtual void V##n##c(); virtual void V##n##d();
    S4(0) S4(1) S4(2) S4(3) S4(4) S4(5) S4(6) S4(7) S4(8)
#undef S4
    virtual int GetOfflineGameModeType();
};

// FUNCTION: 0x00017310
// True while the current task's game mode is a crash mode: its offline type is 6 or its online type 3, 4 or 5
// (ReplayType is GetOnlineGameModeType of gamemodes/gamemode.h).
bool CB3Game::IsCrashMode()
{
    if (!current)
        return false;
    CTaskMode *rules = TaskOf(this)->mode;
    if (!rules)
        return false;
    CModeSlot36 *slots = reinterpret_cast<CModeSlot36 *>(rules);
    if (slots->GetOfflineGameModeType() == 6
        || rules->ReplayType() == 3 || rules->ReplayType() == 4 || rules->ReplayType() == 5)
        return true;
    return false;
}

// FUNCTION: 0x00017370
bool CB3Game::IsInSeries()
{
    if (current && current->owner == reinterpret_cast<CTask *>(&series))
        return true;
    return false;
}

// FUNCTION: 0x00017390
bool CB3Game::IsTeamCrashTwoPlayer()
{
    if (current && current == &g_special)
        return true;
    return false;
}

// FUNCTION: 0x000173b0
// Selects American English (g_language 1) and gives the names of its two text files. The USA version has no other.
void CB3Game::SetUsLanguage(const char **globalBank, const char **headBank)
{
    CONV_STACK_THIS();                  // `this` stays on the stack (ret 4) although it is unused
    *globalBank = "Data/GlobalUs.bin";
    g_language = 1;
    *headBank = "Data/HeadUs.bin";
    UpdateNumberSeparators();
}

// FUNCTION: 0x000173d0
// How the language writes 1,234.5: French (4) with a space, Spanish, Italian and Dutch (5, 6, 10) as 1.234,5.
void UpdateNumberSeparators()
{
    UTF16 thousand, decimal;
    switch (g_language) {
    case 4:
        thousand = ' ';
        decimal = '.';
        break;
    case 5:
    case 6:
    case 10:
        thousand = '.';
        decimal = ',';
        break;
    default:
        thousand = ',';
        decimal = '.';
        break;
    }
    g_thousandSep = thousand;
    g_decimalPoint = decimal;
}

// The car slots a race set-up fills, seen through the three object arrays that hold them: the two
// racers (CRacer, 0x27E0 each, g_raceState.racerPool), team B's AI drivers (0x2470 each, 0x73F190)
// and the opponents (0x1AB0 each, 0x74A7C0 = g_world+0x13BDC0). Each keeps the car id at
// +0x1970, its category at +0x1980 and the colour's low byte at +0x69.
struct SCarSlotView
{
    char  pad000[0x69];
    char  flag;                         // +0x69
    char  pad06A[0x1970 - 0x6A];
    CgsID car;                          // +0x1970
    char  pad1978[0x1980 - 0x1978];
    int   category;                     // +0x1980
};
template <int SIZE> struct SCarSlot : SCarSlotView { char tail[SIZE - sizeof(SCarSlotView)]; };
#define g_opponentSlots IN_OBJECT(g_world, 0x13bdc0, SCarSlot<0x1AB0> (*)[])  // 0x0074A7C0

#define g_gameData IN_OBJECT(g_world, 0x1265c0, CB3GameData *)  // 0x00734FC0 (the same address as g_vehicleModelSet)
// 0x1AACB0: clears the world's slot lists and counts the race's cars.
void __stdcall SetWorldCarNumbers(CB3World *mgr, int numB, int numOpponents, int numA);

// FindCarIndex (0x158A60) as the loops below expand it.
static inline int FindCarIndexInline(CgsID id)
{
    for (int i = 0; i < NUM_CARS; i++) {
        if (g_carIds[i] == id)
            return i;
    }
    return -1;
}

// One car slot: the id, its vehicle category and the colour's low byte.
static __forceinline void FillCarSlot(SCarSlotView *slot, const SCarId &car, const int &colour)
{
    slot->car = *(const CgsID *)&car;
    int index = FindCarIndexInline(slot->car);
    if (index == -1)
        slot->category = 0;
    else
        slot->category = g_vehicleCategory[index];
    slot->flag = (char)colour;
}

// FUNCTION: 0x00017450 ?Start@CTaskLink@@UAE_NXZ
// Start the race a task was set up for: copy the set-up's cars into the car slots, hand the track
// and event to the world environment and entity manager, then start the mode and its owner.
// (this is a CRaceSetup: the task classes derive from the set-up's layout.)
// The base class's own slot 1: the stage classes' Start overrides call it qualified.
bool CTaskLink::Start()
{
    if (reset) {
        CRaceSetup *setup = (CRaceSetup *)this;
        SRaceSetupData *data = setup->Data();
        SetWorldCarNumbers(&g_world, data->numB, data->numOpponents, data->numA);
        // must stay: the cars and colours read as the set-up's own members, not through `data`
        SCarSlot<0x27E0> *racers = (SCarSlot<0x27E0> *)g_raceState.racerPool;
        for (int i = 0; i < data->numA; i++)
            FillCarSlot(&racers[i], setup->m_cars[i], setup->m_colours[i]);
        SCarSlot<0x2470> *drivers = (SCarSlot<0x2470> *)g_raceState.aiDrivers;
        for (int i = 0; i < data->numB; i++)
            FillCarSlot(&drivers[i], setup->m_cars[2 + i], setup->m_colours[2 + i]);
        SCarSlot<0x1AB0> *opponents = g_opponentSlots;
        for (int i = 0; i < data->numOpponents; i++)
            FillCarSlot(&opponents[i], setup->m_cars[7 + i], setup->m_colours[7 + i]);
        if (data->track != 0) {
            strncpy(g_gameData.m_filePath, data->trackPath, 0x100);
            g_gameData.m_trackSet = true;
        }
        CgsID event = data->event;
        if (event != 0) {
            *(CgsID *)g_gameData.m_crashEvent = event;
            g_gameData.m_eventSet = true;
        }
        SetWorldTrackID(&g_world, data->track);
        float *view = g_graphicsManager.m_carLodDistances;
        view[0] = 15.0f;
        view[1] = 30.0f;
        view[2] = 60.0f;
        view[3] = 20.0f;
        view[4] = 80.0f;
        reset = false;
    }
    if (mode)
        mode->Prepare();
    if (owner)
        owner->Prepare();
    return true;
}

// FUNCTION: 0x00017740 ?GetCheckpointMarkerFlags@CB3StageLogic@@UAEHXZ
int CB3StageLogic::GetCheckpointMarkerFlags() { return 3; }

// ==== data this file owns ====
// What this file sets but other files hold: g_language, g_pal50Hz (app/discerror), g_eaTraxDisplay (render/eatrax), g_carSlots
// (frontend/carslots), g_frameStep and its neighbours (cg1/timer/raceclock), g_netClock (net/netsession), g_valueDB (cg1/valuedb/valuedb).
int g_cpuMonitors[31];                                       // 0x00420BE0 (in the game an earlier file holds it)
CSaveGame g_saveGame;                                    // 0x00420C88
CSaveJob g_saveJob;                                      // 0x0044CAA8
char g_profileStorage[1180];                           // 0x0044CB20
SProfileRecord *g_profile;                               // 0x0044CFBC
int g_profileResets;                                     // 0x0044CFC0
int g_499E48;                                            // 0x00499E48 (in the game a later file holds it)
SThreadHandle g_threads[4];                              // 0x0049FA54 (in the game a later file holds it)
CAppState g_app;                                        // 0x004A4B90
#define g_textBank2 IN_OBJECT(g_game, 0x2e190, CTextBank **)  // 0x004D5330
#define g_pausedBy IN_OBJECT(g_game, 0x2e1dc, int *)  // 0x004D537C
#define g_textBankBuffer IN_OBJECT(g_game, 0x2e1fc, void **)  // 0x004D539C
#define g_headBankBuffer IN_OBJECT(g_game, 0x2e200, void **)  // 0x004D53A0
#define g_raceFrameTime IN_OBJECT(g_game, 0x2e210, float *)  // 0x004D53B0
#define g_worldRunning IN_OBJECT(g_game, 0x2e21c, char *)  // 0x004D53BC
#define g_camFlag1 IN_OBJECT(g_game, 0x2e21d, bool *)  // 0x004D53BD
#define g_camFlag2 IN_OBJECT(g_game, 0x2e21e, bool *)  // 0x004D53BE
#include "core/vec2.h"
CVec2 g_unread3F84C0(0.35f, 0.23333333f);                // 0x003F84C0 (nothing reads it)
// ==== end of data ====
