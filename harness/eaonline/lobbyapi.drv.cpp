// Driver for src/eaonline/lobbyapi.cpp (non-/GL EA online SDK, tools/srcsets.py): keeps every function referenced.
#include "eaonline/lobbyapi.h"

LobbyApiT g_eaApi;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    LobbyApiSetHandler(&g_eaApi, 1, 0, 0);
    LobbyApiDelHandler(&g_eaApi, 0x1000);
    LobbyApiCloseList(&g_eaApi, 0, LobbyApiOpenList(&g_eaApi, 0, 1, 2));
    LobbyApiDestroy(&g_eaApi);
    LobbyApiGetRecord(&g_eaApi, 'user');
}
