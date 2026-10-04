// Harness driver for src/game/gameobj.cpp: call sites shaped like the originals.
#include "game/raceobj.h"
#include "game/gameobj.h"
#include "app/racetask.h"
#include "audio/soundmgr.h"
#include "gamemodes/modec.h"
#include "input/options.h"
#include "net/netsession_min.h"
#include "cg1/statemachine.h"
#include "gamemodes/modes007.h"
#include "common/pin.h"
#include "cg1/wstring.h"
#include "rw/rwcore.h"
#include "audio/vehicleaudiomgr.h"
#include "app/appstate.h"
#include "frontend/menuflow.h"
#include "render/graphicsmgr.h"
#include "race/playerflow.h"

// Objects with virtual functions are plain storage under the class's symbol (no vtable stand-ins).
#define STORAGE(type, name, size)     __declspec(align(16)) char name##Storage[size];     __pragma(comment(linker, "/ALTERNATENAME:?" #name "@@3V" #type "@@A=?" #name "Storage@@3PADA"))
STORAGE(CSoundMgr, g_soundMgr, 0x8000)
STORAGE(CStateMachine, g_menuFlowSM, 0x40)
__declspec(align(16)) char g_netSessionStorage[0x40000];
#pragma comment(linker, "/ALTERNATENAME:?g_netSession@@3UCNetSession@@A=?g_netSessionStorage@@3PADA")
extern CStateMachine g_menuFlowSM;      // 0x567170

STORAGE(CMenuFlow, g_menuFlow, 0x100)
STORAGE(CGraphicsManager, g_graphicsManager, 0x1000)
__declspec(align(16)) char g_vehicleAudioMgrStorage[0x2000];
#pragma comment(linker, "/ALTERNATENAME:?g_vehicleAudioMgr@@3UCVehicleAudioMgr@@A=?g_vehicleAudioMgrStorage@@3PADA")
bool g_entityClockFlag;
int g_audioLockState;
void *g_audioBufA, *g_audioBufB, *g_audioBufC;
int g_musicBufferClaimed;
float g_frameTime;
unsigned g_sfxMixFlagsA;
bool g_752D30, g_752D31;
CAppState g_app;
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
bool   g_paused;
CLink  g_special;
CFeLoader g_feLoader;
// CLink's virtuals (g_special needs its vtable).
void CLink::V00() {}
void CLink::V01() { pad004[1] = 1; }
void CLink::V02() { pad004[2] = 2; }
void CLink::V03() { pad004[3] = 3; }
void CLink::V04() { pad004[4] = 4; }
void CLink::V05() { pad004[5] = 5; }
int  CLink::GetLapCount() { return pad004[6]; }

float g_sfxVolumeScale, g_audio3EBFD0, g_audioTime, g_audio4AE1FC;
int   g_audio4D53AC;
bool  g_pal50Hz;
int   g_language;
UTF16 g_thousandSep, g_decimalPoint;
CVec2 g_screenOffset, g_screenLast;
float g_screenAccumX, g_screenAccumY;
char  g_taskFlag649B9B;
bool  g_feFlag_55927D;
int   g_netClock, g_frameCount, g_netEventArg;
CNetEventSink *g_netEventSink;
CFeObject g_feObject;
CRaceClock g_raceClock;
CEntityMgr g_entityMgr;
extern "C" {
unsigned g_rwXbRenderState[168], g_rwXbRenderStateDirty[168], g_rwXbRenderStateList[168];
int g_rwXbRenderStateNumDirty;
}
CViewSlot g_viewSlots[2];               // 0x4CFAD0
void *volatile g_escape[] = { &g_screenOffset, &g_screenAccumX, &g_screenAccumY, &g_screenLast, &g_taskFlag649B9B, &g_netClock, &g_frameCount, &g_language,
    &g_thousandSep, &g_decimalPoint, &g_feFlag_55927D, &g_pal50Hz, &g_paused, &g_entityClockFlag, &g_audioLockState, &g_audioBufA, &g_audioBufB, &g_audioBufC, &g_musicBufferClaimed, &g_frameTime, &g_app };

// RenderCurrent keeps an 8-aligned CVec2 (EBP frame, no `and esp`) only when LTCG sees callers that
// keep the stack aligned (docs/research/wave3-frontend-2.md rule 4): two callers with named CVec2s.
static CVec2 *volatile g_alignPtr;
static __declspec(noinline) void RenderCallerA(CRaceObj *s) { CVec2 v(1.0f, 2.0f); g_alignPtr = &v; s->RenderCurrent(); }
static __declspec(noinline) void RenderCallerB(CRaceObj *s) { CVec2 v(3.0f, 4.0f); g_alignPtr = &v; s->RenderCurrent(); }

static __declspec(noinline) void SessionCallerA() { CVec2 v(1.0f, 2.0f); g_alignPtr = &v; g_netSession.Func_FC710(); }


// Stand-in for the real 0x1B4170 (thiscall, ret 0xC).
static int g_sinkInit;
void CStateMachine::Init(int context, const CStateEntry *, CStateClock *) { g_sinkInit = context; }

// p138_tiny vtable stubs: address-taken keeps the declared thiscall.
// Tiny vtable slot bodies on their owner classes: address-taken keeps the declared thiscall.
#define PIN_I0(cls, m) typedef int (cls::*PFN_##cls##_##m)(); PIN_METHOD(cls, m, PFN_##cls##_##m)
PIN_I0(CGameMode, ScoreFlagsAll);
PIN_I0(CModeCStates, GetM68);
PIN_I0(C_vt_003A9280, GetM64);
PIN_I0(C_vt_003A98A0, GetM6C);
PIN_I0(C_vt_003A98A0, GetM70);
PIN_I0(CModeCOnline, Ret7);
PIN_I0(CGameMode, Ret6);
PIN_I0(CGameMode, Ret13);
PIN_I0(CGameMode, Ret15);
PIN_I0(C_vt_003A9B18, Ret8);
PIN_I0(C_vt_003A9528, Ret16);
PIN_I0(C_vt_003AA240, Ret17);
PIN_I0(CGameMode, Ret18);
PIN_I0(C_vt_003A9280, Ret19);
PIN_I0(C_vt_003A98A0, Ret20);
PIN_I0(CGameMode, Ret3);
typedef bool (CModeCOnline::*PFN_A_b1)(int);
PIN_METHOD(CModeCOnline, Slot56False, PFN_A_b1);
typedef bool (CGameMode::*PFN_A_b2)(int, int);
PIN_METHOD(CGameMode, Slot65True, PFN_A_b2);
typedef void (CModeCOnline::*PFN_A_v0)();
PIN_METHOD(CModeCOnline, Set49, PFN_A_v0);
PIN_METHOD(CModeCOnline, Set4A, PFN_A_v0);
// CPlayerFlow::Init (0x15560) is virtual: CPlayerFlow's vtable keeps it.
static volatile int g_sinkSm;
void CStateMachine::Notify(int a, int) { g_sinkSm = a; }
void CStateMachine::OnLeave(CState *, int arg) { g_sinkSm = arg + 1; }
void CStateMachine::OnEnter(CState *, int arg) { g_sinkSm = arg + 2; }
CPlayerFlow g_flowVtKeep;

extern "C" __declspec(dllexport) int HarnessEntry(CRaceObj *self, CRandomGen *rng, const UTF16 *src,
                                                   unsigned v)
{
    int r = g_race.Check2d0();          // e.g. 0x16aaf: mov eax,0x4a71a0; call; result used as int
    g_race.Set2f0(&g_feLoader);            // push 0x4d4008; mov eax,0x4a71a0; call
    if (g_race.Is370())                 // result tested with test al,al
        r++;
    if (g_race.Is390())                 // 0x261f6: call; test al,al; je
        r++;
    if (g_race.IsShowingReplay())       // 0x20a4b etc.: mov eax,0x4a71a0; call; test al,al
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
    g_race.ShutdownRace();              // 0x1564FA: mov edi,0x4a71a0; call
    self->UpdateFrameFlags();           // 0x16A76: mov esi,ebp; call
    self->FrameService();               // 0x16C12: mov edi,ebp; call
    ConstructRaceObj(self);             // 0x257586: mov esi,0x4a71a0; call
    return r;
}

// p142_tiny
typedef float (CGameMode::*PFN_A_f0)();
PIN_METHOD(CGameMode, BoostEarnScale1, PFN_A_f0);
typedef bool (CModeSlots::*PFN_C_b0)();
PIN_METHOD(CModeSlots, Is40Eq2, PFN_C_b0);
typedef bool (C_vt_003A9170::*PFN_C_b0b)();
PIN_METHOD(C_vt_003A9170, Is40Eq3, PFN_C_b0b);
typedef unsigned char (C_vt_003A98A0::*PFN_C_u0)();
PIN_METHOD(C_vt_003A98A0, GetM11E, PFN_C_u0);
