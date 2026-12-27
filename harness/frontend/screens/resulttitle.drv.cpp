// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/frontend/screens/resulttitle.cpp.
// HARNESS-ORDER: drv-first
#define SS_R7B
#define SS_GLOBALS
#define SS_FADE
#define SS_PLAY
#define SS_SETTEXT
#define SS_REFRESH
#define SS_D4700
#include "screen_standins.h"
#include "core/vec4.h"
#include "p23_standins.h"
#include "frontend/loadscreen.h"
#include "frontend/posteventpage.h"
#include "frontend/online/lobbypage.h"
#include "gamemodes/modec.h"
#include "gamemodes/offlinemodes.h"
#include "net/netsession_min.h"
#include "vehicle/netsnapshot.h"
#include "app/racetask.h"
#include "audio/soundmgr.h"

extern "C" char g_netSessionStorage[0x30E00];
char g_netSessionStorage[0x30E00];
#pragma comment(linker, "/alternatename:?g_netSession@@3UCNetSession@@A=_g_netSessionStorage")
CFrontEndRequest g_frontEndRequest;
// esc329: re-escaped g_feFade.m_loading (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_be6cEscape[] = { &g_audioTime, &g_session, &g_frontEndRequest, &g_raceState, &g_localFinishedScore,
                                  &g_onlineStage, &g_feFade.m_screen, &g_feFade.m_startFlag, &g_feFade.m_phase, &g_feFade.m_timer, &g_netSession, &g_feFade.m_loading };

void CB3EventFinishedPage::Release() {}
CB3EventFinishedPage g_screen;

// The mode object at g_session+0x1B8: only slot 37 (+0x94) is called here.
#define MODE_SLOT(name) void CModeIface::name() { g_ssClob(); }
MODE_SLOT(Construct) MODE_SLOT(Prepare) MODE_SLOT(Update) MODE_SLOT(UpdateCameras) MODE_SLOT(Release) MODE_SLOT(Destruct) MODE_SLOT(StartLoadingTrack)
MODE_SLOT(OnQuit) MODE_SLOT(HasStageFinished) MODE_SLOT(StartReplay) MODE_SLOT(GetHUDType) MODE_SLOT(GetRacePositionType) MODE_SLOT(GetResultsPageType) MODE_SLOT(GetTitleType)
MODE_SLOT(GetAIMode) MODE_SLOT(GetCheckpointMarkerFlags) MODE_SLOT(GetScoreModeFlags) MODE_SLOT(GetResultsPageString) MODE_SLOT(OnCrashStart) MODE_SLOT(OnPreCrashReset) MODE_SLOT(OnPostCrashReset)
MODE_SLOT(OnNonFatalCollision) MODE_SLOT(OnPropHit) MODE_SLOT(OnTakedown) MODE_SLOT(OnBoostStart) MODE_SLOT(OnRaceCarCollision) MODE_SLOT(OnRaceCarStartNewLap) MODE_SLOT(OnWorldPrepared)
MODE_SLOT(UpdateLoading) MODE_SLOT(OnNetworkCarDeath) MODE_SLOT(OnRaceCarFinished) MODE_SLOT(OnGameOwnerChanged) MODE_SLOT(ClearUpCrash) MODE_SLOT(PlayerCarShouldResetAtFrontOfPack) MODE_SLOT(CarsBecomeFragileAfterBeingSlammed)
MODE_SLOT(GetOfflineGameModeType)
void CModeIface::OnPlayerCarDeath(CRacer *) { g_ssClob(); }
int CModeIface::GetOnlineGameModeType() { g_ssClob(); return g_ssSink[0]; }
// Slots 38+ were added to CModeIface by p43_hot (2ab2942); this driver instantiates the vtable, so define them.
MODE_SLOT(IsTurnBased) MODE_SLOT(IsCooperative) MODE_SLOT(IsCrashBattle) MODE_SLOT(IsCrashIntroPlaying) MODE_SLOT(UseCrashBattleScoring) MODE_SLOT(GetBoostEarnScale) MODE_SLOT(IsRoadRage)
MODE_SLOT(IsCrashType) MODE_SLOT(CanRestart) MODE_SLOT(DisplayDollarValuesAboveTraffic) MODE_SLOT(DoAfterTouchNotSlowMo) MODE_SLOT(SetGameModeStatusMessageDelivered) MODE_SLOT(SetGameModeStatusMessageArrived) MODE_SLOT(LeaveLobby)
MODE_SLOT(AllowRestartButton) MODE_SLOT(CanEndEarly) MODE_SLOT(SetFirstResultsPageContinuePressed) MODE_SLOT(SetSecondResultsPageContinuePressed) MODE_SLOT(IsUsingTakedownCamera) MODE_SLOT(GetGameModeScore) MODE_SLOT(GetTotalScore)
void CModeIface::IncrementTotalScore(int) { g_ssClob(); }
static CModeIface g_modeObj;
static char g_sessionStorage[0x200];

// 0x2B4C0 (float key, int id on the stack, ret 8) and 0x61FC0 (request on the stack, ret 4).
int __stdcall PlaceByScoreF(float key, int id)
{
    CONV_STACK(key);
    CONV_STACK(id);
    g_ssClob();
    return (int)key + id;
}
void __stdcall OnRaceFinished(const void *request)
{
    CONV_STACK(request);
    g_ssClob();
    g_ssSink[1] = (int)request;
}
// 0xC8F10 FeTitleSetStyle (both on the stack, ret 8, returns true).
bool __stdcall FeTitleSetStyle(CB3HeadingComponent *widget, int style)
{
    CONV_STACK(widget);
    CONV_STACK(style);
    SS_NEED();
    g_ssClob();
    g_ssSink[2] = style + (int)widget;
    return true;
}
// 0xE5390 (this=EAX): calls out.
bool CB3PostEventComponent::PrepareRaceStats() { g_ssSink[3] = (int)this; g_ssClob(); return true; }
// 0xC4170 (this=ESI): holds a 16-aligned object (the game's frame is `and esp,-16`).
static CVec4 *volatile g_be6cAligned;
bool CB3EventFinishedComponent::Prepare()
{
    CVec4 v; v.x = 1.0f;
    g_be6cAligned = &v;
    g_ssClob();
    m_time = 0.0f;
    g_ssClob();
    g_ssSink[4] = (int)m_spriteA + (int)this;
    return true;
}

// esc30: the provider frame lives in its own helper so the ALIGN_UNTRUSTED_CALL below is not an aligned edge (esc29).
static __declspec(noinline) void ProviderActivate()
{
    ALIGN_PROVIDER();
    g_screenMgr.m_eventFinished.Activate();         // 0x6731E / 0x6AB1F (mov esi,0x55A0A0)
}
// h17d: LTCG's alignment walk goes from the roots in link order and the first visitor of a provider-capable function
// decides its frame (ltcg-matching.md "esc698"). In the game that is OnMessage 0x672C0, a root that is not aligned:
// ShowResult is reached unaligned and realigns (`and esp,-16`), Activate still gets its aligned entry from the
// second caller. Hence this root before HarnessEntry, and the driver linked first.
extern "C" __declspec(dllexport) void OnMessageActivate()
{
    g_ssSink[9] = g_screenMgr.m_eventFinished.Activate();
}
extern "C" __declspec(dllexport) void HarnessEntry()
{
    g_session = (CSnapSession *)g_sessionStorage;
    *(CModeIface **)(g_sessionStorage + 0x1B8) = &g_modeObj;
    ProviderActivate();
    ALIGN_UNTRUSTED_CALL(((CScreen *)&g_screen)->Update());
}

// 0xB9C30 (this=ESI, mode on the stack, ret 4) and 0xBA100 (this=ESI): Start holds a 16-aligned object.
void CB3BackgroundComponent::Start(int mode)
{
    CONV_STACK(mode);
    CVec4 v; v.x = 2.0f;
    g_be6cAligned = &v;
    g_ssClob();
    m_style = (char)mode;
    m_fade = 1.0f;
}
void CB3BackgroundComponent::LayPattern()
{
    SS_NEED();
    g_ssClob();
    m_fade += m_fadeTime;
    m_fadeTime = 2.0f;
}
