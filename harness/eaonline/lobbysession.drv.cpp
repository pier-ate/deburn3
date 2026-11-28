// Driver for src/eaonline/lobbysession.cpp (non-/GL EA online SDK, tools/srcsets.py): keeps every function referenced.
#include "eaonline/lobbysession.h"

LobbySessionT g_eaSession;
LobbySessionInfoT g_eaInfo;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    LobbySessionDestroy(&g_eaSession);
    LobbySessionGetResult(&g_eaSession, 1);
    LobbySessionGetState(&g_eaSession);
    LobbySessionGetInfo(&g_eaSession, &g_eaInfo);
    LobbySessionPoll(0, 0, &g_eaSession);
    LobbySessionSetState(&g_eaSession, 1, 1);
}
