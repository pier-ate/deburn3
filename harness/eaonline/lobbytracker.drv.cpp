// Driver for src/eaonline/lobbytracker.cpp (non-/GL EA online SDK, tools/srcsets.py): keeps every function referenced.
#include "eaonline/lobbytracker.h"

LobbyTrackerT g_eaView;
char g_eaBuf[32];

extern "C" __declspec(dllexport) void HarnessEntry()
{
    LobbyTrackerReset(&g_eaView);
    LobbyTrackerGetRowSize(&g_eaView, 0);
    LobbyTrackerGetCell(&g_eaView, 0, 0, g_eaBuf, 32);
    LobbyTrackerGetRows(&g_eaView);
    LobbyTrackerFree(&g_eaView);
}
