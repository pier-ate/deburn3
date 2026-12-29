// Harness driver for src/net/netsession.cpp.
// HARNESS-LINK: /FORCE:UNRESOLVED
#include "core/inobject.h"
#include "core/conv.h"
#include "net/netsession.h"
#include "lobby_vstubs.h"
#include <stdio.h>
#include "common/pin.h"
#include "app/feloader.h"
#include "cg1/netpeers.h"
#include "cg1/buddyclient.h"
#include "render/graphicsmgr.h"

static void (*volatile g_fp)();
volatile int g_sink;
bool g_pal50Hz;
CGraphicsManager g_graphicsManager;     // 0x004D6170 (tools/partmember.py)
void *volatile harness_escape_g_graphicsManager[] = { &g_graphicsManager };
int CLobbyClient::GetHostPlayerId() { ASM_OPAQUE(); return 3; }

extern CNetSession g_netSession;
// 0x1A9C40, the element constructor Func_FC3D0 passes to ??_H (0x11000): defined so that it does not
// resolve to the same /FORCE:UNRESOLVED address as ??_H itself (esc245: that alone scored 2).
struct SEmptyRecord { SEmptyRecord *EmptyConstructor(); };
SEmptyRecord *SEmptyRecord::EmptyConstructor() { return this; }

static int CrtSink(const char *s) { return *s; }
static int (*volatile g_crt)(const char *) = CrtSink;
extern "C" int __cdecl sscanf(const char *s, const char *f, ...) { return g_crt(s) + g_crt(f); }
PIN_FUNC(sscanf);
bool PlayerListChangedCallback(void *, CNetSession *);
PIN_FUNC(PlayerListChangedCallback);

#define g_activeScreen IN_OBJECT(g_game, 0x2e1d0, char **)  // 0x004D5370
extern "C" char g_menuFlowStorage[0x970];         // g_menuFlow (m_current is the old g_netEventSink, esc132)
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCB3MenuFlowFSM@@A=_g_menuFlowStorage")
bool LeftGameCallback(int value, CNetSession *session);
void __stdcall ProcessNATData(CNetSession *sess);
void CNetSession::ClearAllPlayers() { g_fp(); g_sink = (int)this; g_fp(); g_sink += (int)this; }

void CNetPlayer::SendCarPose() { CONV_STACK_THIS(); g_sink = (int)this; g_fp(); }
// 0x101C90: this=EAX at its one call site (0xFC8F5 loop in Update).
void CNetPlayer::UpdateReceive() { g_sink = (int)this + 2; g_fp(); }
volatile int g_sink2;
void CNetSession::SendMessages() { CONV_STACK_THIS(); g_sink2 = (int)this + 1; g_fp(); }
// 0x1B7EF0: this pushed on the stack (Update 0xFC8BB `push esi`).
void CNetSession::ReceiveMessages() { CONV_STACK_THIS(); g_sink2 = (int)this + 3; g_fp(); }
// g_buddyClient (0x57C1CC): Update's presence update names it directly.
#define g_buddyClient IN_OBJECT(g_netSession, 0x984c, CBuddyClient *)  // 0x0057C1CC
// g_netComms, g_net478928/468924 and g_timeStep stay unresolved: defining them (95.6%) let LTCG
// schedule the m_countFramesDropped load after the float stores, unlike the game (98.2% unresolved).
// g_graphicsManager.m_netClock (0x4D6B2C) escapes: the game loads it after StartCountingDroppedFrames's this-> stores (esc274).
void *volatile g_netEscBuddy[] = { &g_buddyClient, &g_graphicsManager.m_netClock };


// ---- stand-ins for 0xFC9F0 ----
static const void *volatile g_esc;
void __cdecl VoipShutdown(void *p) { CONV_STACK(p); g_esc = p; g_fp(); }
static const void *volatile g_esc2;
void __cdecl SocketLookupFree(void *p) { CONV_STACK(p); g_esc2 = p; g_fp(); g_sink = 2; }
bool CNATDataManager::Release() { g_fp(); g_sink = (int)this; g_fp(); g_sink += (int)this; return g_sink != 0; }
extern "C" {
void BuddyApiDisconnect(BuddyApiRefT *r) { g_fp(); g_sink = (int)r + 7; }
void BuddyApiFlush(BuddyApiRefT *r) { g_fp(); g_sink = (int)r + 8; }
void BuddyApiUpdate(BuddyApiRefT *r) { g_fp(); g_sink = (int)r + 10; }
void BuddyApiSetPresence(BuddyApiRefT *r, int state) { g_fp(); g_sink = (int)r + state; }
void BuddyApiDestroy(BuddyApiRefT *r) { g_fp(); g_sink = (int)r + 9; }
}
extern "C" { IDirect3DDevice8 *D3D__pDevice; }
static long (__stdcall *volatile g_keWait)(void *, int, int, unsigned char, void *);
extern "C" long (__stdcall *volatile g_keWaitImp)(void *, int, int, unsigned char, void *) = 0;
#pragma comment(linker, "/alternatename:__imp__KeWaitForSingleObject@20=_g_keWaitImp")
void *volatile g_netEsc[] = { (void *)&g_keWaitImp };
void CXNetLink::Release() { g_fp(); }

// p425_net: the flags read by 0xFCD60 and the original vtable addresses written by 0xFC3D0.
#define g_onlineStage IN_OBJECT(g_netSession, 0x30dd9, bool *)  // 0x005A3759
#define g_onlineMenus IN_OBJECT(g_netSession, 0x30dda, bool *)  // 0x005A375A
extern "C" {
extern const void *const vtbl_3AC7CC[1] = { 0 };
extern const void *const vtbl_3AC6F8[1] = { 0 };
extern const void *const vtbl_3AC6E8[1] = { 0 };
}

void *volatile g_netEscP425[] = { &g_activeScreen };    // the game reloads 0x4D5370 after the host-id store

// 0xFC3D0 is called from the static initialiser with this=EBX.
static void RunCtor() { g_netSession.CNetSession::CNetSession(); }

extern "C" __declspec(dllexport) bool HarnessEntry(int *a, int *b, int n, CNetSession *sess)
{
    RunCtor();
    g_netSession.Update();          // 0xFC8B1.. (this=ESI; p561)
    g_netSession.Destruct();
    g_netSession.PrepareSyncTime();
    g_netSession.RebuildPlayerList();
    g_netSession.ResetNATStatusData();
    g_netSession.SetNewHost(n);
    bool r = false;
    for (int i = 0; i < n; i++)
        if (g_netSession.m_players[i])
            r |= g_netSession.m_players[i]->PostHostKeepAlive();
    if (g_netSession.m_players[0]->TakeNewHost(a, b))
        g_sink = 1;
    g_netSession.Release();
    g_netSession.PostUpdate();
    g_netSession.SendHostKeepAlive();
    if (g_netSession.IsHostAvailable(a != 0))
        g_sink++;
    g_netSession.StartCountingDroppedFrames();
    g_netSession.UpdateHostKeepAlive(a != 0);
    g_netSession.UpdateHostKeepAlive(n != 0);
    g_netSession.ParseLobbyAddress();
    if (LeftGameCallback(n, sess))
        g_sink++;
    if (g_netSession.IsLastRanked())
        g_sink++;
    if (g_netSession.IsGameOwner())
        g_sink++;
    ProcessNATData(sess);
    g_netSession.Construct();
    if (g_netSession.Prepare(1))
        g_sink++;
    if (g_netSession.Prepare(0))
        g_sink++;
    return r;
}
