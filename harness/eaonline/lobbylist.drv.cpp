// Driver for src/eaonline/lobbylist.cpp (non-/GL EA online SDK, tools/srcsets.py): keeps every function referenced.
#include "eaonline/lobbylist.h"

LobbyListT g_eaList;
void *g_eaHandle;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    LobbyListFn_21C180(&g_eaList, &g_eaHandle);
    LobbyListCount(&g_eaList);
    LobbyListGet(&g_eaList, 0);
    LobbyListSetSort(&g_eaList, 0, 0, 0);
    LobbyListSetFilter(&g_eaList, 0, 0, 0);
    LobbyListAdvance(&g_eaList, 1);
    LobbyListSetMode(&g_eaList, 1);
    LobbyListCompare(&g_eaList, 0, 0);
    LobbyListDestroy(LobbyListCreate(4, 2, 3));
    LobbyListClear(&g_eaList);
    LobbyListAdd(&g_eaList, &g_eaHandle);
    LobbyListNotify(&g_eaList, (int *)&g_eaHandle, 1);
    LobbyListRemoveAt(&g_eaList, 0);
    LobbyListRemove(&g_eaList, &g_eaHandle);
    LobbyListUpdate(&g_eaList);
}
