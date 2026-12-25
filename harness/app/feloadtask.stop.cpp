// Stand-ins and globals for CB3FrontEnd::Stop (0x14D80); the music-player ones are in feloadtask.music.cpp.
#include "core/inobject.h"
#include "core/defs.h"
#include "common/conv.h"
#include "common/pin.h"
#include "app/racetask.h"
#include "app/feloadtask.h"
#include "game/locks.h"
#include "world/environment.h"
#include "world/trackbloom.h"
#include "net/netsession_min.h"
#include "frontend/loadscreen.h"

static void (*volatile g_stFp)();
static volatile int g_st1, g_st2, g_st3, g_st4, g_st5;

extern CLock g_lockFeTex3FA604;                // 0x003FA604
extern CLock g_lockFeA3FA624;                  // 0x003FA624
extern CLock g_lockStage3FA634;                // 0x003FA634
int g_rsCount;                          // 0x0075DB60
int g_rsList[0x100];                    // 0x0075DE20
int g_rsQueuedTab[0x100];               // 0x0075DB80
int g_rsValueTab[0x100];                // 0x0075D4A0
#define g_trackBloom7397B0 IN_OBJECT(g_world, 0x12adb0, CTrackBloom *)  // 0x007397B0
int g_raceStartDelay;                   // 0x003FA648
CEnvironment g_environment;             // 0x0060E040
extern "C" char g_netSessionStorage[sizeof(CNetSession)];
char g_netSessionStorage[sizeof(CNetSession)];  // CNetSession has virtual members: raw storage
#pragma comment(linker, "/alternatename:?g_netSession@@3UCNetSession@@A=_g_netSessionStorage")
void *volatile harness_escape_stop[] = { &g_lockFeTex3FA604, &g_lockFeA3FA624, &g_lockStage3FA634, &g_rsCount,
                                         g_rsList, g_rsQueuedTab, g_rsValueTab, &g_trackBloom7397B0,
                                         &g_raceStartDelay, &g_environment, g_netSessionStorage };

// Callees of CB3FrontEnd::Start (0x14860) that were left unresolved (all four resolved to one address,
// so harness.py reported "addresses map inconsistently"; esc272).
// 0x19AE10 UpdateTrackBloom: bloom pushed, ret 4, returns AL.
bool __stdcall UpdateTrackBloom(CTrackBloom *bloom) { CONV_STACK(bloom); g_st2 = (int)bloom; g_stFp(); return g_st2 != 0; }
PIN_FUNC(UpdateTrackBloom);
// 0x17450 CTaskLink::StartRace: this=ECX, returns AL.
// (the base's own virtual slot 1, esc681: no pin needed)
bool CTaskLink::Start() { g_stFp(); g_st5 = (int)mode; g_stFp(); return g_st5 != 0; }
// 0xFD710 / 0xFD720: cdecl lobby callbacks (only their addresses are taken by Start).
bool Func_FD710(void *unused, CNetSession *session) { g_st3 = (int)unused + (int)session; g_stFp(); return true; }
bool NotifyLobbyEvent(int value, CNetSession *session) { g_st4 = value + (int)session; g_stFp(); return g_st4 != 0; }

// 0x19B110 ResetTrackBloom: bloom pushed, ret 4.
void __stdcall ResetTrackBloom(CTrackBloom *bloom) { CONV_STACK(bloom); g_st1 = (int)bloom; g_stFp(); }
PIN_FUNC(ResetTrackBloom);

// 0x188CF0 CEnvironment::ResetLighting: this=EDI.
__declspec(noinline) void CEnvironment::ResetLighting()
{
    int a = g_st3;
    g_stFp();
    g_st2 = a; g_st2 = (int)this;
    g_stFp();
    g_st2 = a + 1; g_st2 = a + 2;
    g_st3 = (int)this;
}

// 0x1B9740 (CLobbyClient slot 5, called directly): this=ECX.
void CLobbyClient::Vfn05() { g_st4 = (int)this; g_stFp(); }
typedef void (CLobbyClient::*PFN_StLobbyV)();
PIN_METHOD(CLobbyClient, Vfn05, PFN_StLobbyV);

// 0x61BF0: request=EAX (tail-jumped).
__declspec(noinline) void Func_61BF0(CFrontEndRequest *request) { g_st5 = (int)request; g_stFp(); }
