// Stand-ins for the callees of src/eaonline/buddyapi.cpp (non-/GL, opaque calls with distinct bodies).
#include <string.h>   // strncpy stand-in (ea6c)
#include "eaonline/buddyapi.h"

int g_eaSink;

extern "C" {

int LobbyListTotal(void *pList) { g_eaSink += (int)(long)pList + 1; return g_eaSink; }
const char *BuddyClientNameAt(void *pClient, int iIndex) { g_eaSink += (int)(long)pClient + iIndex + 2; return 0; }
void BuddyClientPresDiff(void *pClient, const char *pPass, const char *pLocale) { g_eaSink += (int)(long)pClient + (int)(long)pPass + (int)(long)pLocale + 3; }

void BuddyClientDisconnect(void *pClient) { g_eaSink += (int)(long)pClient + 4; }
void BuddyClientSetDebug(void *pClient, int iLevel, void *pCb) { g_eaSink += (int)(long)pClient + iLevel + (int)(long)pCb + 5; }
int BuddyClientSetProduct(void *pClient, const char *pTitle, int iSku, const char *pLocale, int iA, int iB)
{
    g_eaSink += (int)(long)pClient + (int)(long)pTitle + iSku + (int)(long)pLocale + iA + iB + 6;
    return g_eaSink;
}
void *LobbyListGet(void *pList, int iIndex) { g_eaSink += (int)(long)pList + iIndex + 7; return &g_eaSink; }
void LobbyListDestroy(void *pList) { g_eaSink += (int)(long)pList + 8; }
int BuddyClientFindUsers(void *pClient, const char *pName, void *pCb, BuddyApiT *pApi, int iId)
{
    g_eaSink += (int)(long)pClient + (int)(long)pName + (int)(long)pCb + (int)(long)pApi + iId + 34;
    return g_eaSink;
}
void BuddyClientClear(void *pClient) { g_eaSink += (int)(long)pClient + 35; }
void BuddyClientPresSame(void *pClient, int iArg) { g_eaSink += (int)(long)pClient + iArg + 36; }
void *LobbyListCreate(int iInitial, int iGrowA, int iGrowB) { g_eaSink += iInitial + iGrowA + iGrowB + 38; return &g_eaSink; }
int LobbyListDirty(void *pList, int bMode) { g_eaSink += (int)(long)pList + bMode + 39; return g_eaSink; }
BuddyRecT *BuddyClientFind(void *pClient, const char *pName) { g_eaSink += (int)(long)pClient + (int)(long)pName + 12; return (BuddyRecT *)&g_eaSink; }
int BuddyClientRespondBuddy(void *pClient, void *pRec, int iArg, void *pCb, BuddyApiT *pApi, int iUnk)    // 0x2202C0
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
char *BuddyUtf8ToAnsi(char *pOut, int iSize, const char *pText, int iLen, int iArg)
{
    g_eaSink += (int)(long)pOut + iSize + (int)(long)pText + iLen + iArg + 19;
    return pOut;
}
const char *TagFieldFind(const char *pRecord, const char *pName) { g_eaSink += (int)(long)pRecord + (int)(long)pName + 22; return pRecord; }
int TagFieldGetString(const char *pData, char *pBuf, int iLength, const char *pDefault)
{
    g_eaSink += (int)(long)pData + (int)(long)pBuf + iLength + (int)(long)pDefault + 23;
    return g_eaSink;
}
void LobbyListSetSort(void *pList, void *pSortA, int iSortB, void *pSort) { g_eaSink += (int)(long)pList + (int)(long)pSortA + iSortB + (int)(long)pSort + 24; }
int LobbyListChange(void *pList, int bAdvance) { g_eaSink += (int)(long)pList + bAdvance + 25; return g_eaSink; }
int LobbyListUpdate(void *pList) { g_eaSink += (int)(long)pList + 26; return g_eaSink; }
void *LobbyListRemoveAt(void *pList, int iIndex) { g_eaSink += (int)(long)pList + iIndex + 27; return &g_eaSink; }
void *LobbyListAdd(void *pList, void *pData) { g_eaSink += (int)(long)pList + (int)(long)pData + 28; return pData; }
void *DirtyMemAlloc(int iSize) { g_eaSink += iSize + 29; return &g_eaSink; }
void DirtyMemFree(void *pMem) { g_eaSink += (int)(long)pMem + 30; }
// strncpy 0x243880 (CRT; was the EaMemCpy stand-in; the harness DLL links no CRT, ea6c)
char *strncpy(char *pDst, const char *pSrc, size_t uSize) { g_eaSink += (int)(long)pSrc + (int)uSize + 31; return pDst; }
// ea11e: callees of the rest of the module (buddy client requests, tagfield, CRT)
int BuddyClientUpdateRec(void *c, BuddyRecT *r, void *cb, BuddyApiT *a, int s) { g_eaSink += (int)(long)c + (int)(long)r + (int)(long)cb + (int)(long)a + s + 40; return g_eaSink; }
int BuddyClientDropRec(void *c, BuddyRecT *r, void *cb, BuddyApiT *a, int s) { g_eaSink += (int)(long)c + (int)(long)r + (int)(long)cb + (int)(long)a + s + 41; return g_eaSink; }
int BuddyClientBuddyInvite(void *c, BuddyRecT *r, void *cb, BuddyApiT *a, int s) { g_eaSink += (int)(long)c + (int)(long)r + (int)(long)cb + (int)(long)a + s + 42; return g_eaSink; }
int BuddyClientJoinGame(void *c, BuddyRecT *r, void *cb, BuddyApiT *a, int s) { g_eaSink += (int)(long)c + (int)(long)r + (int)(long)cb + (int)(long)a + s + 43; return g_eaSink; }
int BuddyClientGameInvite(void *c, const char *n, void *cb, BuddyApiT *a, int s, int x) { g_eaSink += (int)(long)c + (int)(long)n + (int)(long)cb + (int)(long)a + s + x + 44; return g_eaSink; }
int BuddyClientRespondGame(void *c, BuddyRecT *r, int k, void *cb, BuddyApiT *a, int s, int x) { g_eaSink += (int)(long)c + (int)(long)r + k + (int)(long)cb + (int)(long)a + s + x + 45; return g_eaSink; }
int BuddyClientSend(void *c, const char *r, void *cb, BuddyApiT *a, int s) { g_eaSink += (int)(long)c + (int)(long)r + (int)(long)cb + (int)(long)a + s + 46; return g_eaSink; }
int BuddyClientBroadcast(void *c, const char *r, void *cb, BuddyApiT *a, int s) { g_eaSink += (int)(long)c + (int)(long)r + (int)(long)cb + (int)(long)a + s + 47; return g_eaSink; }
char *BuddyClientResource(void *c) { g_eaSink += (int)(long)c + 48; return (char *)c + 0x128; }
unsigned int BuddyClientUpdate(void *c) { g_eaSink += (int)(long)c + 49; return (unsigned int)g_eaSink; }
void *BuddyClientCreate(void *pa, void *pf, const char *p, const char *v) { g_eaSink += (int)(long)pa + (int)(long)pf + (int)(long)p + (int)(long)v + 50; return &g_eaSink; }
void BuddyClientSetMsgCallback(void *c, void *cb, BuddyApiT *a) { g_eaSink += (int)(long)c + (int)(long)cb + (int)(long)a + 51; }
void BuddyClientSetChangeCallback(void *c, void *cb, BuddyApiT *a) { g_eaSink += (int)(long)c + (int)(long)cb + (int)(long)a + 52; }
void BuddyClientPresInit(void *c) { g_eaSink += (int)(long)c + 53; }
void *BuddyClientRosterOpen(void *c, void *cb, BuddyApiT *a) { g_eaSink += (int)(long)c + (int)(long)cb + (int)(long)a + 54; return &g_eaSink; }
int TagFieldSetString(char *r, int l, const char *n, const char *v) { g_eaSink += (int)(long)r + l + (int)(long)n + (int)(long)v + 55; return g_eaSink; }
int TagFieldSetNumber(char *r, int l, const char *n, int v) { g_eaSink += (int)(long)r + l + (int)(long)n + v + 56; return g_eaSink; }
int TagFieldGetNumber(const char *d, int v) { g_eaSink += (int)(long)d + v + 57; return g_eaSink; }
char *strchr(const char *s, int c) { g_eaSink += (int)(long)s + c + 58; return (char *)s; }   // 0x243AD0 (CRT)
int sprintf(char *b, const char *f, ...) { g_eaSink += (int)(long)b + (int)(long)f + 59; return g_eaSink; }   // 0x243215 (CRT)

}
