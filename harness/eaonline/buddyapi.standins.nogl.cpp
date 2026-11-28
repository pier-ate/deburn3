// Stand-ins for the callees of src/eaonline/buddyapi.cpp (non-/GL, opaque calls with distinct bodies).
#include <string.h>   // strncpy stand-in (ea6c)
#include "eaonline/buddyapi.h"

int g_eaSink;

extern "C" {

int BuddyListCount(void *pList) { g_eaSink += (int)(long)pList + 1; return g_eaSink; }
const char *BuddyClientNameAt(void *pClient, int iIndex) { g_eaSink += (int)(long)pClient + iIndex + 2; return 0; }
void BuddyClientLogin(void *pClient, const char *pPass, const char *pLocale) { g_eaSink += (int)(long)pClient + (int)(long)pPass + (int)(long)pLocale + 3; }

void BuddyClientDisconnect(void *pClient) { g_eaSink += (int)(long)pClient + 4; }
void BuddyClientSetDebug(void *pClient, int iLevel, void *pCb) { g_eaSink += (int)(long)pClient + iLevel + (int)(long)pCb + 5; }
int BuddyClientSetProduct(void *pClient, const char *pTitle, int iSku, const char *pLocale, int iA, int iB)
{
    g_eaSink += (int)(long)pClient + (int)(long)pTitle + iSku + (int)(long)pLocale + iA + iB + 6;
    return g_eaSink;
}
void *LobbyListGet(void *pList, int iIndex) { g_eaSink += (int)(long)pList + iIndex + 7; return &g_eaSink; }
void LobbyListDestroy(void *pList) { g_eaSink += (int)(long)pList + 8; }
int BuddyApiRequestEx(BuddyApiT *pApi, const char *pName, int iFlags, int iArg, BuddyApiCallbackT pCb, void *pUser)
{
    g_eaSink += (int)(long)pApi + (int)(long)pName + iFlags + iArg + (int)(long)pCb + (int)(long)pUser + 32;
    return g_eaSink;
}
int BuddyApiProbeLimit(BuddyApiT *pApi) { g_eaSink += (int)(long)pApi + 33; return g_eaSink; }
int BuddyClientAdd(void *pClient, const char *pName, void *pCb, BuddyApiT *pApi, int iId)
{
    g_eaSink += (int)(long)pClient + (int)(long)pName + (int)(long)pCb + (int)(long)pApi + iId + 34;
    return g_eaSink;
}
void BuddyClientClear(void *pClient) { g_eaSink += (int)(long)pClient + 35; }
void BuddyClientSetUnk(void *pClient, int iArg) { g_eaSink += (int)(long)pClient + iArg + 36; }
void BuddyApiAddCb(void) { g_eaSink += 37; }
void *LobbyListCreate(int iInitial, int iGrowA, int iGrowB) { g_eaSink += iInitial + iGrowA + iGrowB + 38; return &g_eaSink; }
int LobbyListSetMode(void *pList, int bMode) { g_eaSink += (int)(long)pList + bMode + 39; return g_eaSink; }
BuddyRecT *BuddyClientFind(void *pClient, const char *pName) { g_eaSink += (int)(long)pClient + (int)(long)pName + 12; return (BuddyRecT *)&g_eaSink; }
int BuddyClientRequest(void *pClient, void *pRec, int iArg, void (*pCb)(void), BuddyApiT *pApi, int iUnk)    // 0x2202C0
{
    g_eaSink += (int)(long)pClient + (int)(long)pRec + iArg + (int)(long)pCb + (int)(long)pApi + iUnk + 77;
    return g_eaSink;
}
int _stricmp(const char *pA, const char *pB)    // 0x244C51 (CRT)
{
    g_eaSink += (int)(long)pA + (int)(long)pB + 78;
    return g_eaSink;
}
void BuddyClientDestroy(void *pClient) { g_eaSink += (int)(long)pClient + 13; }
void BuddyClientSetPresence(void *pClient, int iPresence) { g_eaSink += (int)(long)pClient + iPresence + 14; }
void BuddyClientSendIdle(void *pClient, int iA, int iB, int iC) { g_eaSink += (int)(long)pClient + iA + iB + iC + 15; }
int BuddyClientConnect(void *pClient, int iAddr, int iPort, int iId, const char *pUser, const char *pPath, void *pCb, BuddyApiT *pApi)
{
    g_eaSink += (int)(long)pClient + iAddr + iPort + iId + (int)(long)pUser + (int)(long)pPath + (int)(long)pCb + (int)(long)pApi + 16;
    return g_eaSink;
}
BuddyApiT *BuddyApiInit(BuddyApiT *pApi, const char *pProduct, const char *pVersion)
{
    g_eaSink += (int)(long)pApi + (int)(long)pProduct + (int)(long)pVersion + 17;
    return pApi;
}
int BuddyApiSend(BuddyApiT *pApi, int iA, int iB) { g_eaSink += (int)(long)pApi + iA + iB + 18; return g_eaSink; }
char *BuddyUtf8ToAnsi(char *pOut, int iSize, const char *pText, int iLen, int iArg)
{
    g_eaSink += (int)(long)pOut + iSize + (int)(long)pText + iLen + iArg + 19;
    return pOut;
}
void BuddyApiConnectCb(void) { g_eaSink += 20; }
void BuddyApiChatDispatch(BuddyApiT *pApi, char *pUser, BuddyMsgT *pMsg) { g_eaSink += (int)(long)pApi + (int)(long)pUser + (int)(long)pMsg + 21; }
const char *TagFieldFind(const char *pRecord, const char *pName) { g_eaSink += (int)(long)pRecord + (int)(long)pName + 22; return pRecord; }
int TagFieldGetString(const char *pData, char *pBuf, int iLength, const char *pDefault)
{
    g_eaSink += (int)(long)pData + (int)(long)pBuf + iLength + (int)(long)pDefault + 23;
    return g_eaSink;
}
void LobbyListSetSort(void *pList, void *pSortA, int iSortB, void *pSort) { g_eaSink += (int)(long)pList + (int)(long)pSortA + iSortB + (int)(long)pSort + 24; }
int LobbyListAdvance(void *pList, int bAdvance) { g_eaSink += (int)(long)pList + bAdvance + 25; return g_eaSink; }
int LobbyListUpdate(void *pList) { g_eaSink += (int)(long)pList + 26; return g_eaSink; }
void *LobbyListRemoveAt(void *pList, int iIndex) { g_eaSink += (int)(long)pList + iIndex + 27; return &g_eaSink; }
void *LobbyListAdd(void *pList, void *pData) { g_eaSink += (int)(long)pList + (int)(long)pData + 28; return pData; }
void *DirtyMemAlloc(int iSize) { g_eaSink += iSize + 29; return &g_eaSink; }
void DirtyMemFree(void *pMem) { g_eaSink += (int)(long)pMem + 30; }
// strncpy 0x243880 (CRT; was the EaMemCpy stand-in; the harness DLL links no CRT, ea6c)
char *strncpy(char *pDst, const char *pSrc, size_t uSize) { g_eaSink += (int)(long)pSrc + (int)uSize + 31; return pDst; }
int BuddyApiRequest(BuddyApiT *pApi, const char *pName, int iFlags, BuddyApiCallbackT pCb, void *pUser)
{
    g_eaSink += (int)(long)pApi + (int)(long)pName + iFlags + (int)(long)pCb + (int)(long)pUser + 11;
    return g_eaSink;
}

}
