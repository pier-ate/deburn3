// Stand-ins and globals for CB3FrontEnd::Release (0x14D80); the music-player ones are in feloadtask.music.cpp.
#include "core/inobject.h"
#include "core/defs.h"
#include "common/conv.h"
#include "common/pin.h"
#include "app/racetask.h"
#include "app/feloadtask.h"
#include "game/memoryblock.h"
#include "world/environment.h"
#include "world/statictrack.h"
#include "net/netsession.h"
#include "frontend/raceresults.h"
#include "gamemodes/memorymanagerxbox.h"

static void (*volatile g_stFp)();
static volatile int g_st1, g_st2, g_st3, g_st4, g_st5;

int g_rsCount;                          // 0x0075DB60
int g_rsList[0x100];                    // 0x0075DE20
int g_rsQueuedTab[0x100];               // 0x0075DB80
int g_rsValueTab[0x100];                // 0x0075D4A0
#define g_worldStaticTrack IN_OBJECT(g_world, 0x12adb0, CB3StaticTrack *)  // 0x007397B0
CEnvironment g_environment;             // 0x0060E040
extern "C" char g_netSessionStorage[sizeof(CNetSession)];
char g_netSessionStorage[sizeof(CNetSession)];  // CNetSession has virtual members: raw storage
#pragma comment(linker, "/alternatename:?g_netSession@@3UCNetSession@@A=_g_netSessionStorage")
void *volatile harness_escape_stop[] = { &g_memoryManager.m_frontEndTextures, &g_memoryManager.m_moviePackets, &g_memoryManager.m_stageHeaders, &g_rsCount,
                                         g_rsList, g_rsQueuedTab, g_rsValueTab, &g_worldStaticTrack,
                                         &g_memoryManager.m_modeHold, &g_environment, g_netSessionStorage };

// Callees of CB3FrontEnd::Prepare (0x14860) that were left unresolved (all four resolved to one address,
// so harness.py reported "addresses map inconsistently"; esc272).
// 0x19AE10 PrepareStaticTrack: bloom pushed, ret 4, returns AL.
bool __stdcall PrepareStaticTrack(CB3StaticTrack *bloom) { CONV_STACK(bloom); g_st2 = (int)bloom; g_stFp(); return g_st2 != 0; }
PIN_FUNC(PrepareStaticTrack);
// 0x17450: this=ECX, returns AL.
// (the base's own virtual slot 1, esc681: no pin needed)
bool CStageBase::Prepare() { g_stFp(); g_st5 = (int)mode; g_stFp(); return g_st5 != 0; }
// 0xFD710 / 0xFD720: cdecl lobby callbacks (only their addresses are taken by Prepare).
bool PlayerListChangedCallback(void *unused, CNetSession *session) { g_st3 = (int)unused + (int)session; g_stFp(); return true; }
bool LeftGameCallback(int value, CNetSession *session) { g_st4 = value + (int)session; g_stFp(); return g_st4 != 0; }

// 0x19B110 ReleaseStaticTrack: bloom pushed, ret 4.
void __stdcall ReleaseStaticTrack(CB3StaticTrack *bloom) { CONV_STACK(bloom); g_st1 = (int)bloom; g_stFp(); }
PIN_FUNC(ReleaseStaticTrack);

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
void CLobbyClient::Release() { g_st4 = (int)this; g_stFp(); }
typedef void (CLobbyClient::*PFN_StLobbyV)();
PIN_METHOD(CLobbyClient, Release, PFN_StLobbyV);

// 0x61BF0: request=EAX (tail-jumped).
__declspec(noinline) void ResetAwardState(CFrontEndRequest *request) { g_st5 = (int)request; g_stFp(); }
