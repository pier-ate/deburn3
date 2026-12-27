// 0x216460 LobbyApiGetInfo (EA lobby library, cdecl): compiled without /GL, as the game's link couldn't see into it.
#include "cg1/lobbyclient.h"

static void (*volatile g_lbClob)();
static void *volatile g_lbEsc[4];
static volatile int g_lbSink[2];

extern "C" LobbyInfoT *LobbyApiGetInfo(LobbyApiRefT *lobby, int tag)
{
    g_lbEsc[0] = lobby;
    g_lbSink[0] = tag;
    g_lbClob();
    return (LobbyInfoT *)g_lbEsc[1];
}
