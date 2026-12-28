// Driver for src/eaonline/lobbyapi.cpp (non-/GL EA online SDK, tools/srcsets.py): keeps every function referenced.
#include "eaonline/lobbyapi.h"

LobbyApiT g_eaApi;
LobbyApiGameT g_eaRoom;
LobbyApiUserT g_eaUser;
LobbyApiEventT g_eaEvent;
LobbyApiReqT g_eaOnce;
unsigned char g_eaRgba[4];

extern "C" {
void LobbyApiPingDone(int iUnused, int iResult, LobbyApiT *pApi);
void LobbyApiConfigCb(LobbyApiT *pApi, LobbyApiEventT *pEvent, void *pUser);
void LobbyApiOnceHandler(LobbyApiT *pApi, LobbyApiEventT *pEvent, LobbyApiReqT *pOnce);
}

extern "C" __declspec(dllexport) void HarnessEntry()
{
    LobbyApiSetHandler(&g_eaApi, 1, 0, 0);
    LobbyApiDelHandler(&g_eaApi, 0x1000);
    LobbyApiCloseList(&g_eaApi, 0, LobbyApiOpenList(&g_eaApi, 0, 1, 2));
    LobbyApiDestroy(&g_eaApi);
    LobbyApiGetRecord(&g_eaApi, 'user');
    LobbyApiDisconnect(&g_eaApi, 'term');
    LobbyApiRequest(&g_eaApi, 'auth', "N=x", 0, 0);
    LobbyApiGameDecode(&g_eaRoom, "N=x");
    LobbyApiExpandColor(g_eaRgba, 5);
    LobbyApiOnce(&g_eaApi, 3, 0, 0);
    LobbyApiCreate("V", 1, 2);
    LobbyApiConnect(&g_eaApi, "host", 1, 0, 0, 3);
    LobbyApiCancel(&g_eaApi, 7);
    LobbyApiUserDecode(&g_eaUser, "N=x");
    LobbyApiUpdate(&g_eaApi);
    LobbyApiPingDone(0, 1, &g_eaApi);
    LobbyApiConfigCb(&g_eaApi, &g_eaEvent, 0);
    LobbyApiOnceHandler(&g_eaApi, &g_eaEvent, &g_eaOnce);
}
