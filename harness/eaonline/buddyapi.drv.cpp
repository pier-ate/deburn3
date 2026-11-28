// Driver for src/eaonline/buddyapi.cpp (non-/GL EA online SDK, tools/srcsets.py): keeps every function referenced.
#include "eaonline/buddyapi.h"

BuddyApiT g_eaApi;
BuddyEntryT g_eaEntry;
BuddyMsgT g_eaMsg;
char g_eaBuf[0x100];

extern "C" __declspec(dllexport) void HarnessEntry()
{
    BuddyRosterName(&g_eaEntry);
    BuddyGetPresence(&g_eaEntry);
    BuddyApiSetSort(&g_eaApi, 0);
    BuddyRosterHasMessage(&g_eaEntry);
    BuddyApiNameAt(&g_eaApi, 0);
    BuddyRosterMsgCount(&g_eaEntry);
    BuddyApiLogin(&g_eaApi, "a", "b");
    BuddyRosterFlag(&g_eaEntry);
    BuddyRosterIsInvited(&g_eaEntry);
    BuddyRosterIsBlocked(&g_eaEntry);
    BuddyRosterIsPending(&g_eaEntry);
    BuddyRosterIsJoinable(&g_eaEntry);
    BuddyRosterKind(&g_eaEntry);
    BuddyRosterState(&g_eaEntry);
    BuddyApiRosterCount(&g_eaApi);
    BuddyApiSetUnk10(&g_eaApi, 0);
    BuddyApiRemove(&g_eaApi, "a");
    BuddyApiSetStateCallback(&g_eaApi, 0, 0);
    BuddyApiDisconnect(&g_eaApi);
    BuddyApiNotifyReady(&g_eaApi);
    BuddyApiUninvite(&g_eaApi, "a", 0, 0);
    BuddyRosterClearFlags(&g_eaEntry);
    BuddyApiLookup(&g_eaApi, "a", 1, 0, 0);
    BuddyRosterCompare(0, 0, g_eaEntry.pRec, g_eaEntry.pRec);
    BuddyApiSetDebug(&g_eaApi, 1, 0);
    BuddyApiSetMsgCallback(&g_eaApi, 0, 0);
    BuddyApiSetEventCallback(&g_eaApi, 0, 0);
    BuddyApiSetRosterCallback(&g_eaApi, 0, 0);
    BuddyRosterGetMsg(&g_eaEntry, 0, 1);
    BuddyRosterFree(&g_eaEntry);
    BuddyApiSetProduct(&g_eaApi, "a", 1, "b");
    BuddyApiGetRoster(&g_eaApi, 0);
    BuddyApiFind(&g_eaApi, "a");
    BuddyApiInvite(&g_eaApi, "a", 0, 0);
    BuddyApiUpdate(&g_eaApi);
    BuddyApiFindEx(&g_eaApi, "a", 0, 0);
    BuddyApiDestroy(&g_eaApi);
    BuddyApiCreate("a", "b");
    BuddyApiSetPresence(&g_eaApi, 1);
    BuddyRosterIsInGame(&g_eaEntry);
    BuddyApiProbeAll(&g_eaApi);
    BuddyRosterStatusText(&g_eaEntry, g_eaBuf);
    BuddyApiConnect(&g_eaApi, 1, 2, "a", "b");
    BuddyApiHandleMsg(0, &g_eaMsg, &g_eaApi);
    BuddyRosterFreeMsg(&g_eaEntry, 0);
    BuddyApiFreeEntries(&g_eaApi);
    BuddyApiEventCode(1);
    BuddyApiCanRequest(&g_eaApi, 4);
    BuddyApiCountFlag(&g_eaApi, 4);
    BuddyApiSetFlags(&g_eaApi, "a", 1);
    BuddyApiAdd(&g_eaApi, "a", 0, 0);
    BuddyApiNamedRequest(&g_eaApi, "a", 0, 0);
    BuddyApiMakeEntry(&g_eaApi, (BuddyRecT *)g_eaBuf);
    BuddyApiPresence(&g_eaApi, 1, 2, 3, 4);
    BuddyApiRemoveAll(&g_eaApi);
    BuddyRosterSetMark(&g_eaEntry, 1);
    BuddyApiReset(&g_eaApi);
    // ea11e
    BuddyApiAddCb(0, &g_eaMsg, &g_eaApi);
    BuddyApiRosterCb(0, 0, &g_eaApi);
    BuddyApiRequest(&g_eaApi, "a", 4, 0, 0);
    BuddyRosterSend(&g_eaEntry, 0, 0);
    BuddyApiBlock(&g_eaApi, "a", 0, 0);
    BuddyApiRespond(&g_eaApi, "a", 1, 0, 0);
    BuddyApiSendAction(&g_eaApi, "a", 0, 0);
    BuddyApiSendText(&g_eaApi, "a", "b", 0, 0);
    BuddyApiRequestEx(&g_eaApi, "a", 4, 0, 0, 0);
    BuddyApiRosterEventCb(0, g_eaEntry.pRec, 1, 2, &g_eaApi);
    BuddyApiFlush(&g_eaApi);
    BuddyApiConnectCb(0, &g_eaMsg, &g_eaApi);
    BuddyApiChatDispatch(&g_eaApi, "a", &g_eaMsg);
    BuddyApiInit(&g_eaApi, "a", "b");
}
