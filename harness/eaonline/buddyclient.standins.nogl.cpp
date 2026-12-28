// Stand-ins for the callees of src/eaonline/buddyclient.cpp (non-/GL, opaque calls with distinct bodies).
#include "eaonline/tagfield.h"
#include "eaonline/lobbylist.h"
#include "eaonline/buddyapi.h"
#include "eaonline/buddyclient.h"

int g_eaSink;

extern "C" {

void *DirtyMemAlloc(int iSize) { g_eaSink += iSize + 1; return &g_eaSink; }                                // 0x1B9070
void OnlineFree(void *pMem) { g_eaSink += (int)(long)pMem + 2; }
void EaLock(int iWhich) { g_eaSink += iWhich + 3; }                                                         // 0x21C5C0
void EaUnlock(int iWhich) { g_eaSink += iWhich + 4; }                                                       // 0x21C650
void EaNetSync(void) { g_eaSink += 5; }                                                                     // 0x21C710
void EaCallbackAdd(void (*pFn)(void), void *pList) { g_eaSink += (int)(long)pFn + (int)(long)pList + 6; }  // 0x21C680
void EaNetStart(int iArg) { g_eaSink += iArg + 7; }                                                         // 0x21C870
void *EaTableCreate(int iA, int iB) { g_eaSink += iA + iB + 8; return &g_eaSink; }                          // 0x2222B0
void *EaTableFind(void *pTable, const void *pKey) { g_eaSink += (int)(long)pTable + (int)(long)pKey + 9; return &g_eaSink; }   // 0x222080
void EaTableInsert(void *pTable, const void *pKey, void *pNode) { g_eaSink += (int)(long)pTable + (int)(long)pKey + (int)(long)pNode + 10; }   // 0x222010
void EaTableRemove(void *pTable, const void *pKey) { g_eaSink += (int)(long)pTable + (int)(long)pKey + 11; }   // 0x2220D0
int ProtoAriesSend(void *pAries, int iKind, int iType, const void *pData, int iSize)                        // 0x221B40
{
    g_eaSink += (int)(long)pAries + iKind + iType + (int)(long)pData + iSize + 12;
    return g_eaSink;
}
void BuddyXboxFriendAction(void *pXbox, void *pRec, int iMode) { g_eaSink += (int)(long)pXbox + (int)(long)pRec + iMode + 13; }   // 0x225BD0
void BuddyXboxGameAction(void *pXbox, int iMode, int iArg) { g_eaSink += (int)(long)pXbox + iMode + iArg + 14; }              // 0x225D20
void BuddyXboxSetHook(void *pXbox, void (*pFn)(void), void *pArg) { g_eaSink += (int)(long)pXbox + (int)(long)pFn + (int)(long)pArg + 15; }   // 0x225FB0
int __stdcall CrtWaitForSingleObject(int hObject, unsigned int uMs) { g_eaSink += hObject + (int)uMs + 65; return g_eaSink; }   // 0x1D1608
void *EaLookupCreate(int iA, int iB) { g_eaSink += iA + iB + 75; return &g_eaSink; }                           // 0x2262E0
void BuddyXboxSetNotify(void *pX, void *pNotify, void *pUser) { g_eaSink += (int)(long)pX + (int)(long)pNotify + (int)(long)pUser + 76; }   // 0x225B00
int BuddyXboxSetup(void *pX, int iUnused, void *pCallback, void *pUser) { g_eaSink += (int)(long)pX + iUnused + (int)(long)pCallback + (int)(long)pUser + 77; return g_eaSink; }   // 0x225A80
int BuddyXboxGetName(void *pX, int iIndex, void *pUnused, int iSize, char *pOut) { g_eaSink += (int)(long)pX + iIndex + (int)(long)pUnused + iSize + (int)(long)pOut + 78; return g_eaSink; }   // 0x225F10
void BuddyXboxUpdate(void *pX) { g_eaSink += (int)(long)pX + 79; }                                             // 0x226240
int ProtoAriesUpdate(void *pAries) { g_eaSink += (int)(long)pAries + 80; return g_eaSink; }                     // 0x221630
int ProtoAriesPeek(void *pAries, unsigned int *pKind, unsigned int *pType, char **ppData) { g_eaSink += (int)(long)pAries + (int)(long)pKind + (int)(long)pType + (int)(long)ppData + 81; return g_eaSink; }   // 0x221C60
int ProtoAriesRecv(void *pAries, unsigned int *pKind, unsigned int *pType, void *pBuf, int iBufSize) { g_eaSink += (int)(long)pAries + (int)(long)pKind + (int)(long)pType + (int)(long)pBuf + iBufSize + 82; return g_eaSink; }   // 0x221D20
int ProtoAriesConnect(void *pAries, const char *pName, int iAddr, int iPort) { g_eaSink += (int)(long)pAries + (int)(long)pName + iAddr + iPort + 83; return g_eaSink; }   // 0x221D90
void *LobbyListGet(LobbyListT *pList, int iIndex) { g_eaSink += (int)(long)pList + iIndex + 84; return &g_eaSink; }   // 0x21C240
int LobbyListUpdate(LobbyListT *pList) { g_eaSink += (int)(long)pList + 85; return g_eaSink; }                 // 0x21C310
int _stricmp(const char *pA, const char *pB) { g_eaSink += (int)(long)pA + (int)(long)pB + 86; return g_eaSink; }   // 0x244C51
int TagFieldDelete(char *pRecord, const char *pName) { g_eaSink += (int)(long)pRecord + (int)(long)pName + 87; return g_eaSink; }   // 0x213580
int TagFieldGetToken(const char *pData, int iDefval) { g_eaSink += (int)(long)pData + iDefval + 88; return g_eaSink; }   // 0x213E80

int __stdcall XnetSocket(int iFamily, int iType, int iProto) { g_eaSink += iFamily + iType + iProto + 19; return g_eaSink; }
int __stdcall XnetIoctl(int iSock, unsigned int uCmd, int *pArg) { g_eaSink += iSock + (int)uCmd + (int)(long)pArg + 20; return g_eaSink; }
int __stdcall XnetSetOpt(int iSock, int iLevel, int iOpt, const void *pVal, int iLen)
{
    g_eaSink += iSock + iLevel + iOpt + (int)(long)pVal + iLen + 21;
    return g_eaSink;
}
int __stdcall XnetShutdown(int iSock, int iHow) { g_eaSink += iSock + iHow + 22; return g_eaSink; }
int __stdcall XnetClose(int iSock) { g_eaSink += iSock + 23; return g_eaSink; }
unsigned int __stdcall XNetGetTitleXnAddr(void *pXnAddr) { g_eaSink += (int)(long)pXnAddr + 49; return g_eaSink; }   // 0x33932E
int __stdcall XnetCleanup(void) { g_eaSink += 24; return g_eaSink; }
int __stdcall XnetGetLastError(void) { g_eaSink += 40; return g_eaSink; }
int __stdcall XnetConnect(int iSock, const void *pAddr, int iLen) { g_eaSink += iSock + (int)(long)pAddr + iLen + 41; return g_eaSink; }
int __stdcall XnetAccept(int iSock, void *pAddr, unsigned int *pLen) { g_eaSink += iSock + (int)(long)pAddr + (int)(long)pLen + 42; return g_eaSink; }
int __stdcall XnetGetSockName(int iSock, void *pAddr, int *pLen) { g_eaSink += iSock + (int)(long)pAddr + (int)(long)pLen + 67; return g_eaSink; }   // 0x339374
int __stdcall XnetGetPeerName(int iSock, void *pAddr, int *pLen) { g_eaSink += iSock + (int)(long)pAddr + (int)(long)pLen + 68; return g_eaSink; }   // 0x33937F
int __stdcall XnetSelect(int iCount, void *pRead, void *pWrite, void *pExcept, const void *pTimeout)                 // 0x3393AB
{
    g_eaSink += iCount + (int)(long)pRead + (int)(long)pWrite + (int)(long)pExcept + (int)(long)pTimeout + 69;
    return g_eaSink;
}
int __stdcall XnetSend(int iSock, const void *pBuf, int iLen, int iFlags) { g_eaSink += iSock + (int)(long)pBuf + iLen + iFlags + 43; return g_eaSink; }
int __stdcall XnetSendTo(int iSock, const void *pBuf, int iLen, int iFlags, const void *pTo, int iToLen)
{
    g_eaSink += iSock + (int)(long)pBuf + iLen + iFlags + (int)(long)pTo + iToLen + 44;
    return g_eaSink;
}
int __stdcall XnetRecv(int iSock, void *pBuf, int iLen, int iFlags) { g_eaSink += iSock + (int)(long)pBuf + iLen + iFlags + 45; return g_eaSink; }
int __stdcall XnetRecvFrom(int iSock, void *pBuf, int iLen, int iFlags, void *pFrom, int *pFromLen)
{
    g_eaSink += iSock + (int)(long)pBuf + iLen + iFlags + (int)(long)pFrom + (int)(long)pFromLen + 46;
    return g_eaSink;
}
unsigned int NetTick(void) { g_eaSink += 47; return g_eaSink; }
int __stdcall XNetDnsRelease(void *pHandle) { g_eaSink += (int)(long)pHandle + 36; return g_eaSink; }
int __stdcall XnetCloseEvent(int iTask) { g_eaSink += iTask + 37; return g_eaSink; }
void EaCallbackRemove(void (*pFn)(void), void *pList) { g_eaSink += (int)(long)pFn + (int)(long)pList + 38; }
void EaNetStop(void) { g_eaSink += 39; }

int sprintf(char *pDst, const char *pFmt, ...) { g_eaSink += (int)(long)pDst + (int)(long)pFmt + 25; return g_eaSink; }      // 0x243215
char *strchr(const char *pStr, int iChar) { g_eaSink += (int)(long)pStr + iChar + 26; return (char *)&g_eaSink; }            // 0x243AD0

// the other EA TUs' functions this one calls (their harness stand-ins; the real bodies live in their TUs)
int TagFieldCopyStr(char *pDst, int iLength, const char *pSrc) { g_eaSink += (int)(long)pDst + iLength + (int)(long)pSrc + 27; return g_eaSink; }
const char *TagFieldFind(const char *pRecord, const char *pName) { g_eaSink += (int)(long)pRecord + (int)(long)pName + 28; return pRecord; }
int TagFieldSetString(char *pRecord, int iLength, const char *pName, const char *pValue)
{
    g_eaSink += (int)(long)pRecord + iLength + (int)(long)pName + (int)(long)pValue + 29;
    return g_eaSink;
}
int TagFieldGetString(const char *pData, char *pBuf, int iLength, const char *pDefault)                     // 0x214040
{
    g_eaSink += (int)(long)pData + (int)(long)pBuf + iLength + (int)(long)pDefault + 48;
    return g_eaSink;
}
int TagFieldGetNumber(const char *pData, int iDefval) { g_eaSink += (int)(long)pData + iDefval + 30; return g_eaSink; }
int TagFieldGetFlags(const char *pData, int iDefval) { g_eaSink += (int)(long)pData + iDefval + 31; return g_eaSink; }
LobbyListT *LobbyListCreate(int iInitial, int iGrowA, int iGrowB) { g_eaSink += iInitial + iGrowA + iGrowB + 32; return (LobbyListT *)&g_eaSink; }
void **LobbyListAdd(LobbyListT *pList, void *pData) { g_eaSink += (int)(long)pList + (int)(long)pData + 33; return (void **)&g_eaSink; }
void *LobbyListRecord(LobbyListT *pList, void **pHandle) { g_eaSink += (int)(long)pList + (int)(long)pHandle + 34; return &g_eaSink; }
int TagFieldGetHex(const char *pData, void *pOut, int iSize) { g_eaSink += (int)(long)pData + (int)(long)pOut + iSize + 56; return g_eaSink; }   // 0x2141D0
void ProtoAriesDestroy(void *pAries) { g_eaSink += (int)(long)pAries + 53; }                                   // 0x221470
void DirtyMemFree(void *pMem) { g_eaSink += (int)(long)pMem + 57; }                                            // 0x1B9050
void *ProtoAriesCreate(int iSize) { g_eaSink += iSize + 58; return &g_eaSink; }                                  // 0x221420
void ProtoAriesSecure(void *pAries, int iSel) { g_eaSink += (int)(long)pAries + iSel + 59; }                    // 0x2215B0
int ProtoAriesDisconnect(void *pAries) { g_eaSink += (int)(long)pAries + 60; return g_eaSink; }                  // 0x221570
void *BuddyXboxNew(void *(*pAlloc)(int), void (*pFree)(void *))                                                  // 0x225B20
{
    g_eaSink += (int)(long)pAlloc + (int)(long)pFree + 61;
    return &g_eaSink;
}
int BuddyXboxStop(void *pXbox) { g_eaSink += (int)(long)pXbox + 62; return g_eaSink; }                           // 0x225980
int TagFieldSetNumber(char *pRecord, int iLength, const char *pName, int iValue)                                 // 0x213630
{
    g_eaSink += (int)(long)pRecord + iLength + (int)(long)pName + iValue + 63;
    return g_eaSink;
}
char *strncpy(char *pDst, const char *pSrc, unsigned int uLen) { g_eaSink += (int)(long)pDst + (int)(long)pSrc + (int)uLen + 68; return pDst; }   // 0x243880
int BuddyXboxStartTail(void *pXbox) { g_eaSink += (int)(long)pXbox + 69; return g_eaSink; }                      // 0x225AB0
int BuddyXboxReset(void *pXbox) { g_eaSink += (int)(long)pXbox + 70; return g_eaSink; }                          // 0x225AC0
int LobbyListDirty(LobbyListT *pList, int bAdvance) { g_eaSink += (int)(long)pList + bAdvance + 74; return g_eaSink; }   // 0x21C2F0
int NetConnStatus(unsigned int uSelect, void *pBuf, int iBufSize) { g_eaSink += (int)uSelect + (int)(long)pBuf + iBufSize + 71; return g_eaSink; }   // 0x2155A0
int TagFieldSetToken(char *pRecord, int iLength, const char *pName, int iToken) { g_eaSink += (int)(long)pRecord + iLength + (int)(long)pName + iToken + 72; return g_eaSink; }   // 0x2138E0
int TagFieldSetHex(char *pRecord, int iLength, const char *pName, const void *pData, int iDataLen) { g_eaSink += (int)(long)pRecord + iLength + (int)(long)pName + (int)(long)pData + iDataLen + 73; return g_eaSink; }   // 0x213AB0
int __stdcall XnetCreateEvent(void) { g_eaSink += 66; return g_eaSink; }                                            // 0x3398C9
int __stdcall XNetDnsLookup(const char *pName, int iEvent, void **ppHandle)                                       // 0x3392D6
{
    g_eaSink += (int)(long)pName + iEvent + (int)(long)ppHandle + 67;
    return g_eaSink;
}
void BuddyXboxDelete(void *pXbox) { g_eaSink += (int)(long)pXbox + 55; }                                       // 0x225B60
void LobbyListDestroy(LobbyListT *pList) { g_eaSink += (int)(long)pList + 50; }                                 // 0x21C030
void EaTableDestroy(EaTableT *pTable) { g_eaSink += (int)(long)pTable + 51; }                                  // 0x221E80
void *EaTablePop(EaTableT *pTable) { g_eaSink += (int)(long)pTable + 52; return g_eaSink > 0 ? 0 : &g_eaSink; }   // 0x221F20
void *LobbyListRemove(LobbyListT *pList, void **pNode) { g_eaSink += (int)(long)pList + (int)(long)pNode + 35; return &g_eaSink; }

}
