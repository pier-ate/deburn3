// Harness driver for src/net/netsession.cpp.
#include "core/conv.h"
#include "net/netsession_min.h"
#include "lobby_vstubs.h"
#include <stdio.h>
#include "common/pin.h"

static void (*volatile g_fp)();
volatile int g_sink;
int g_netClock;
int g_netTick;
bool g_pal50Hz;
unsigned g_netClock32;
int CLobbyClient::GetHostPlayerId() { return 3; }

CNetSession g_netSession;
char g_lobbyAddrText[16];
unsigned g_lobbyAddr;

static int CrtSink(const char *s) { return *s; }
static int (*volatile g_crt)(const char *) = CrtSink;
extern "C" int __cdecl sscanf(const char *s, const char *f, ...) { return g_crt(s) + g_crt(f); }
PIN_FUNC(sscanf);

char g_lobbyScreen[0x10];
char *g_activeScreen;
CNetEventSink *g_netEventSink;
int g_netEventArg;
bool NotifyLobbyEvent(int value, CNetSession *session);
void CNetEventSink::OnEvent(int kind, int arg, int code, int value) { g_sink = kind + arg + code + value; }
void CNetSession::Func_1B7CC0() { g_fp(); g_sink = (int)this; g_fp(); g_sink += (int)this; }

void CNetPlayer::Func_1020A0() { CONV_STACK_THIS(); g_sink = (int)this; g_fp(); }
volatile int g_sink2;
void CNetSession::Func_1B7EB0() { CONV_STACK_THIS(); g_sink2 = (int)this + 1; g_fp(); }

extern "C" __declspec(dllexport) bool HarnessEntry(int *a, int *b, int n, CNetSession *sess)
{
    bool r = false;
    for (int i = 0; i < n; i++)
        if (g_netSession.m_players[i])
            r |= g_netSession.m_players[i]->PostTick();
    if (g_netSession.m_players[0]->TakeGrid(a, b))
        g_sink = 1;
    g_netSession.Func_FC990();
    g_netSession.Func_FCBF0();
    if (g_netSession.Func_FCC90(a != 0))
        g_sink++;
    g_netSession.Func_FD400();
    g_netSession.ParseLobbyAddress();
    if (NotifyLobbyEvent(n, sess))
        g_sink++;
    if (g_netSession.IsLastRanked())
        g_sink++;
    if (g_netSession.IsGameOwner())
        g_sink++;
    return r;
}
