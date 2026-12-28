// Harness driver for src/game/gameobj.cpp: call sites shaped like the originals.
// HARNESS-LINK: /FORCE:UNRESOLVED
#include "core/inobject.h"
#include "game/raceobj.h"
#include "game/gameobj.h"
#include "app/racetask.h"
#include "audio/soundmgr.h"
#include "gamemodes/modec.h"
#include "input/options.h"
#include "net/netsession_min.h"
#include "cg1/statemachine.h"
#include "gamemodes/offlinemodes.h"
#include "common/pin.h"
#include "cg1/wstring.h"
#include "rw/rwcore.h"
#include "audio/vehicleaudiomgr.h"
#include "app/appstate.h"
#include "frontend/menuflow.h"
#include "render/graphicsmgr.h"
#include "race/playerflow.h"
#include "core/textbank.h"
#include "gamemodes/memorytable.h"
#define g_netConnecting IN_OBJECT(g_netSession, 0x30dc9, bool *)  // 0x005A3749 (defined in gameobj.data.nogl.cpp)

// Objects with virtual functions are plain storage under the class's symbol (no vtable stand-ins).
#define STORAGE(type, name, size)     __declspec(align(16)) char name##Storage[size];     __pragma(comment(linker, "/ALTERNATENAME:?" #name "@@3V" #type "@@A=?" #name "Storage@@3PADA"))
STORAGE(CSoundMgr, g_soundMgr, 0x8000)
STORAGE(CStateMachine, g_menuFlowSM, 0x40)
__declspec(align(16)) char g_netSessionStorage[0x40000];
#pragma comment(linker, "/ALTERNATENAME:?g_netSession@@3UCNetSession@@A=?g_netSessionStorage@@3PADA")
extern CStateMachine g_menuFlowSM;      // 0x567170

#include "frontend/toursetup.h"

STORAGE(CB3MenuFlowFSM, g_menuFlow, 0x100)
STORAGE(CGraphicsManager, g_graphicsManager, 0x1000)
extern CAppState g_app;
extern "C" const void *const vtbl_3A9044[] = { (void *)0x3A9044 };
extern "C" const void *const vtbl_3A9048[] = { (void *)0x3A9048 };
extern "C" const void *const vtbl_3A9154[] = { (void *)0x3A9154 };
extern "C" const void *const vtbl_3A9170[] = { (void *)0x3A9170 };
extern "C" const void *const vtbl_3A9280[] = { (void *)0x3A9280 };
extern "C" const void *const vtbl_3A9384[] = { (void *)0x3A9384 };
extern "C" const void *const vtbl_3A9398[] = { (void *)0x3A9398 };
extern "C" const void *const vtbl_3A939C[] = { (void *)0x3A939C };
extern "C" const void *const vtbl_3A93BC[] = { (void *)0x3A93BC };
extern "C" const void *const vtbl_3A93D0[] = { (void *)0x3A93D0 };
extern "C" const void *const vtbl_3A93E8[] = { (void *)0x3A93E8 };
extern "C" const void *const vtbl_3A94F4[] = { (void *)0x3A94F4 };
extern "C" const void *const vtbl_3A94F8[] = { (void *)0x3A94F8 };
extern "C" const void *const vtbl_3A94FC[] = { (void *)0x3A94FC };
extern "C" const void *const vtbl_3A9510[] = { (void *)0x3A9510 };
extern "C" const void *const vtbl_3A9514[] = { (void *)0x3A9514 };
extern "C" const void *const vtbl_3A9528[] = { (void *)0x3A9528 };
extern "C" const void *const vtbl_3A962C[] = { (void *)0x3A962C };
extern "C" const void *const vtbl_3A964C[] = { (void *)0x3A964C };
extern "C" const void *const vtbl_3A9650[] = { (void *)0x3A9650 };
extern "C" const void *const vtbl_3A975C[] = { (void *)0x3A975C };
extern "C" const void *const vtbl_3A9770[] = { (void *)0x3A9770 };
extern "C" const void *const vtbl_3A987C[] = { (void *)0x3A987C };
extern "C" const void *const vtbl_3A98A0[] = { (void *)0x3A98A0 };
extern "C" const void *const vtbl_3A99A8[] = { (void *)0x3A99A8 };
extern "C" const void *const vtbl_3A9AB8[] = { (void *)0x3A9AB8 };
extern "C" const void *const vtbl_3A9ACC[] = { (void *)0x3A9ACC };
extern "C" const void *const vtbl_3A9AEC[] = { (void *)0x3A9AEC };
extern "C" const void *const vtbl_3A9B04[] = { (void *)0x3A9B04 };
extern "C" const void *const vtbl_3A9B18[] = { (void *)0x3A9B18 };
extern "C" const void *const vtbl_3A9C28[] = { (void *)0x3A9C28 };
extern "C" const void *const vtbl_3A9C3C[] = { (void *)0x3A9C3C };
extern "C" const void *const vtbl_3A9C40[] = { (void *)0x3A9C40 };
extern "C" const void *const vtbl_3A9D4C[] = { (void *)0x3A9D4C };
extern "C" const void *const vtbl_3A9D50[] = { (void *)0x3A9D50 };
extern "C" const void *const vtbl_3A9E5C[] = { (void *)0x3A9E5C };
extern "C" const void *const vtbl_3A9E7C[] = { (void *)0x3A9E7C };
extern "C" const void *const vtbl_3A9EA0[] = { (void *)0x3A9EA0 };
extern "C" const void *const vtbl_3A9FA4[] = { (void *)0x3A9FA4 };
extern "C" const void *const vtbl_3A9FB8[] = { (void *)0x3A9FB8 };
extern "C" const void *const vtbl_3AA0C4[] = { (void *)0x3AA0C4 };
extern "C" const void *const vtbl_3AA0D8[] = { (void *)0x3AA0D8 };
extern "C" const void *const vtbl_3AA0DC[] = { (void *)0x3AA0DC };
extern "C" const void *const vtbl_3AA0E0[] = { (void *)0x3AA0E0 };
extern "C" const void *const vtbl_3AA0F8[] = { (void *)0x3AA0F8 };
extern "C" const void *const vtbl_3AA118[] = { (void *)0x3AA118 };
extern "C" const void *const vtbl_3AA130[] = { (void *)0x3AA130 };
extern "C" const void *const vtbl_3AA240[] = { (void *)0x3AA240 };
extern "C" const void *const vtbl_3AAE18[] = { (void *)0x3AAE18 };

// Stand-ins for globals owned by other (not yet decompiled) TUs.
// CLink's virtuals (g_special needs its vtable).
void CLink::Reset() {}
void CLink::Start() { pad004[1] = 1; }
void CLink::Update() { pad004[2] = 2; }
void CLink::Render() { pad004[3] = 3; }
void CLink::Stop() { pad004[4] = 4; }
void CLink::IsFinished() { pad004[5] = 5; }
int  CLink::GetLapCount() { return pad004[6]; }

float g_sfxVolumeScale, g_soundPitchScale;
extern bool g_pal50Hz;
extern int g_language;
UTF16 g_thousandSep = ',';  UTF16 g_decimalPoint = '.';      // q31x: cg1/string/utf8tounicode.cpp
CFeFade g_feFade;                       // 0x00557880 (tools/partmember.py)
void *volatile harness_escape_g_feFade[] = { &g_feFade };
extern int g_netClock;  extern int g_frameCount;
STORAGE(CB3World, g_world, 0x140000)   // StartRace reaches the slot arrays inside it
// esc482: g_raceClock IS the clock at the start of g_world (0x60EA00 for both: 0x165F0 passes it to
// EntityMgr_LoadStep/Release and to CRaceClock::Update); two symbols mapped one game address to two of ours.
#pragma comment(linker, "/ALTERNATENAME:?g_raceClock@@3VCRaceClock@@A=?g_worldStorage@@3PADA")
extern "C" {
unsigned g_rwXbRenderState[168], g_rwXbRenderStateDirty[168], g_rwXbRenderStateList[168];
int g_rwXbRenderStateNumDirty;
}
#define g_viewSlots IN_OBJECT(g_game, 0x28930, CViewSlot (*)[2])  // 0x4CFAD0
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_pal50Hz, g_netClock
// (esc305 also listed g_entityClockFlag here; that name is retired: 0x60EA28 is g_raceClock.m_running, escaped below with &g_raceClock)
// esc339: re-escaped g_frameCount (esc305 had un-escaped it as DIRECT-RW; escaped, harness --score all 0x15F10 559 -> 557,
// nothing worse; g_frameStep (init.cpp) gives the same 557 alone or together, so it stays un-escaped; g_is60Hz costs 0x15F10
// +2 and g_frameCountNext 0x165F0 496 -> 500; g_entityClockFlag is a retired name (esc315: g_raceClock.m_running))
// esc329: re-escaped g_feFade.m_loading, g_trafficActive (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_escape[] = { &g_graphicsManager.m_screenOffset, &g_graphicsManager.m_screenAccumX, &g_graphicsManager.m_screenAccumY, &g_graphicsManager.m_screenLast, &g_language,
    &g_thousandSep, &g_decimalPoint, &g_paused, &g_memoryManager.m_streamPool.busy, &g_memoryManager.m_buffers[0] /* esc284: needed although never written in the game: 0x16D00 MATCH -> 10 without */, &g_memoryManager.m_musicBuffer.busy, &g_frameTime, &g_app,
    &g_raceClock /* esc310/esc315: 0x60EA28 is g_raceClock.m_running (+0x28); the game passes the clock's address to Update, so stores through unknown pointers stay ordered against it (0x16EF0 tail) */, &g_feFade.m_loading, &g_trafficActive,
    /* esc567 (tools/escprune.py): &g_frameCount dropped again: 0x15F10 139 -> 133 since esc482's stand-ins, no MATCH lost */
    &g_memoryManager.mode /* w22a: 0x15F10 reloads [0x3FA644] (edx) before each TryAcquire call; the lock write may alias it */,
    &g_textBank /* esc482: 0x15F10 re-reads [0x4d532c] after the RaceField stores (0x16503, 0x1656C) */,
    &g_netConnecting /* esc482: 0x165F0 loads it after the fe2E1E0/resumeRequest stores (0x16789) */,
    &g_audioTime /* esc482: re-read per store in 0x15F10 (0x164F3, 0x1655C) and 0x165F0 (0x16B30, 0x16B4F) */ };

// RenderCurrent keeps an 8-aligned CVec2 (EBP frame, no `and esp`) only when LTCG sees callers that
// keep the stack aligned (docs/research/wave3-frontend-2.md rule 4): two callers with named CVec2s.
static CVec2 *volatile g_alignPtr;
static __declspec(noinline) void RenderCallerA(CB3Game *s) { CVec2 v(1.0f, 2.0f); g_alignPtr = &v; s->RenderCurrent(); }
static __declspec(noinline) void RenderCallerB(CB3Game *s) { CVec2 v(3.0f, 4.0f); g_alignPtr = &v; s->RenderCurrent(); }

static __declspec(noinline) void SessionCallerA() { CVec2 v(1.0f, 2.0f); g_alignPtr = &v; g_netSession.Update(); }


// Stand-in for the real 0x1B4170 (thiscall, ret 0xC).
static int g_sinkInit;
void CStateMachine::Init(int context, const CStateEntry *, CStateClock *) { g_sinkInit = context; }

// esc20: the other tiny slot bodies are virtual overrides. A qualified (direct) call keeps each
// one in the link; being virtual, it keeps its declared thiscall (R1).
static volatile int g_slotSink;
extern "C" __declspec(dllexport) void KeepSlots(CB3StageLogic *m, CModeCOnline *o, CModeCStates *st,
    CB3OnlineCompCrashLogic *c80, CB3OnlineTurnBasedCrashLogic *c98, CB3OnlineCoOpCrashLogic *cea, CB3Offline2PRoadRageLogic *b18, CB3OnlineSingleRaceLogic *c528,
    CB3OnlineRoadRageRaceLogic *a240, CB3OfflineBurningLapLogic *c48, CModeSlots *sl, CB3OfflineSingleCrashLogic *c170, CB3Offline2PCrashPartyLogic *e8)
{
    g_slotSink += e8->CB3Offline2PCrashPartyLogic::IsTurnBased();
    g_slotSink += m->CB3StageLogic::GetScoreModeFlags();
    g_slotSink += (int)m->CB3StageLogic::GetBoostEarnScale();
    g_slotSink += m->CB3StageLogic::GetOnlineGameModeType();
    g_slotSink += m->CB3StageLogic::GetCheckpointMarkerFlags();
    g_slotSink += sl->CModeSlotsBase::UseTakedownCamera((CRacer *)o, (CRacer *)st);
    g_slotSink += o->CModeCOnline::IsUsingTakedownCamera(g_slotSink);
    g_slotSink += o->CModeCOnline::GetOfflineGameModeType();
    o->CModeCOnline::SetFirstResultsPageContinuePressed();
    o->CModeCOnline::SetSecondResultsPageContinuePressed();
    g_slotSink += st->CModeCStates::GetTotalScore();
    g_slotSink += c80->CB3OnlineCompCrashLogic::GetHUDType();
    g_slotSink += c80->CB3OnlineCompCrashLogic::GetTitleType();
    g_slotSink += c80->CB3OnlineCompCrashLogic::GetNumRoundsPlayed();
    g_slotSink += c98->CB3OnlineTurnBasedCrashLogic::GetTitleType();
    g_slotSink += c98->CB3OnlineTurnBasedCrashLogic::GetTotalScore();
    g_slotSink += c98->CB3OnlineTurnBasedCrashLogic::AllResultsAreIn();
    g_slotSink += c98->CB3OnlineTurnBasedCrashLogic::GetNumRoundsPlayed();
    g_slotSink += cea->CB3OnlineCoOpCrashLogic::GetHUDType();
    g_slotSink += b18->CB3Offline2PRoadRageLogic::GetHUDType();
    g_slotSink += c528->CB3OnlineSingleRaceLogic::GetTitleType();
    g_slotSink += a240->CB3OnlineRoadRageRaceLogic::GetTitleType();
    g_slotSink += c48->CB3OfflineBurningLapLogic::GetCheckpointMarkerFlags();
    g_slotSink += sl->CModeSlots::CanAdjustCameras();
    g_slotSink += c170->CB3OfflineSingleCrashLogic::CanAdjustCameras();
    g_slotSink += c170->CB3OfflineSingleCrashLogic::IsCrashIntroPlaying();
    st->CModeCStates::IncrementTotalScore(g_slotSink);
    c98->CB3OnlineTurnBasedCrashLogic::IncrementTotalScore(g_slotSink);
}
// CB3PlayerCameraManager::Init (0x15560) is virtual: CB3PlayerCameraManager's vtable keeps it.
static volatile int g_sinkSm;
void CStateMachine::Notify(int a, int) { g_sinkSm = a; }
void CStateMachine::OnLeave(CState *, int arg) { g_sinkSm = arg + 1; }
void CStateMachine::OnEnter(CState *, int arg) { g_sinkSm = arg + 2; }
CB3PlayerCameraManager g_flowVtKeep;

CTaskLink *volatile g_taskLink;
extern "C" __declspec(dllexport) int HarnessEntry(CB3Game *self, CRandomGen *rng, const UTF16 *src,
                                                   unsigned v)
{
    int r = g_game.IsRunning();          // e.g. 0x16aaf: mov eax,0x4a71a0; call; result used as int
    g_game.LeaveFor(&g_frontEnd);            // push 0x4d4008; mov eax,0x4a71a0; call
    if (g_game.IsInSeries())                 // result tested with test al,al
        r++;
    if (g_game.IsTeamCrashTwoPlayer())                 // 0x261f6: call; test al,al; je
        r++;
    if (g_game.IsCrashMode())       // 0x20a4b etc.: mov eax,0x4a71a0; call; test al,al
        r++;

    r += rng->Next();                   // mov eax,esi; call 0x15510
    r += rng->Next();
    g_viewSlots[0].SetName(src + 4);    // lea ecx,[ebx+8]; mov eax,0x4cfad0; call 0x15530
    g_menuFlowSM.CStateMachine::Update();   // mov ecx,0x567170; call 0x15570
    RwXbSetRenderStateOOL(0x3b, v);     // mov edx,[ebx+0x14]; mov eax,0x3b; call 0x15750
    RwXbSetRenderStateOOL(0x7f, 0x80000001);

    // 0x165f0 (this in EBP): push ebp; call
    SessionCallerA();
    self->UpdateCurrent();
    RenderCallerA(self);
    RenderCallerB(self);
    if (self->BeginTask())              // mov eax,ebp; call 0x17250
        r++;

    // 0x16020: push ebp; lea ecx,[esp+0x18]; lea eax,[esp+0x20]; call 0x173b0
    const char *global, *head;
    self->SetUsLanguage(&global, &head);
    r += global[0] + head[0];
    g_language = r;
    UpdateNumberSeparators();
    g_game.ShutdownRace();              // 0x1564FA: mov edi,0x4a71a0; call
    self->UpdatePreSimulation();           // 0x16A76: mov esi,ebp; call
    self->FrameService();               // 0x16C12: mov edi,ebp; call
    g_taskLink->CTaskLink::Start();     // 0x128c6: mov ecx,esi; call
    g_game.Init();                      // 0x156442: push 0x4a71a0; call 0x15a60 (ret 4)
    if (g_game.LoadStep())              // 0x15644c: push 0x4a71a0; call 0x15f10; test al,al
        r++;
    g_game.Update();                 // 0x1564a5: push 0x4a71a0; call 0x165f0
    ConstructRaceObj(self);             // 0x257586: mov esi,0x4a71a0; call
    return r;
}


