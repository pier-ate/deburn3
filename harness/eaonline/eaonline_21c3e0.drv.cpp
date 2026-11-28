// Driver for src/eaonline/eaonline_21c3e0.cpp (non-/GL EA online SDK, tools/srcsets.py): keeps every function referenced.
#include "eaonline/eaonline_21c3e0.h"
#include "eaonline/lobbylist.h"

LobbyListT g_eaList;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    LobbyListSetUser(&g_eaList, (void *)5);
    LobbyListGetUser(&g_eaList);
    NetTimeGetSeconds();
    NetTime();
    NetMd5Digest("1:2", 3, (char *)&g_eaList, 4);
}
