// Driver for src/eaonline/lobbytracker.cpp (non-/GL EA online SDK, tools/srcsets.py): keeps every function referenced.
#include "eaonline/lobbytracker.h"
#include "eaonline/lobbyapi.h"

LobbyTrackerT g_eaView;
char g_eaBuf[32];
LobbyApiEventT g_eaMsg;

extern "C" void LobbyTrackerSetCells(LobbyTrackerT *pView, char *pBase);

extern "C" __declspec(dllexport) void HarnessEntry()
{
    LobbyTrackerReset(&g_eaView);
    LobbyTrackerGetStatus(&g_eaView, 0);
    LobbyTrackerGetCell(&g_eaView, 0, 0, g_eaBuf, 32);
    LobbyTrackerGetRows(&g_eaView);
    LobbyTrackerFree(&g_eaView);
    LobbyTrackerCreate(g_eaBuf, 10);
    LobbyTrackerSetView(&g_eaView, g_eaBuf);
    LobbyTrackerSetColumn(&g_eaView, 1, g_eaBuf);
    LobbyTrackerOnView(0, &g_eaMsg, &g_eaView);
    LobbyTrackerSetCells(&g_eaView, g_eaBuf);
}
