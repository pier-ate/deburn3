// Stand-ins for the callees of src/eaonline/lobbyapi.cpp (non-/GL, opaque calls with distinct bodies).
#include <string.h>
#include "eaonline/lobbyapi.h"

int g_eaSink;

extern "C" {

void EaCacheDestroy(EaCacheT *pIdle) { g_eaSink += (int)(long)pIdle + 11; }
void ProtoAriesDestroy(ProtoAriesT *pProto) { g_eaSink += (int)(long)pProto + 12; }
void DirtyMemFree(void *pMem) { g_eaSink += (int)(long)pMem + 1; }
void *DirtyMemAlloc(int iSize) { g_eaSink += iSize + 13; return &g_eaSink; }
EaTableT *EaTableCreate(int iA, int iB) { g_eaSink += iA + iB + 2; return (EaTableT *)&g_eaSink; }
void *EaTablePop(EaTableT *pQueue) { g_eaSink += (int)(long)pQueue + 3; return &g_eaSink; }
void EaTableDestroy(EaTableT *pQueue) { g_eaSink += (int)(long)pQueue + 4; }
void *EaTableFindInt(EaTableT *pTable, int iKey) { g_eaSink += (int)(long)pTable + iKey + 14; return &g_eaSink; }
void EaTableIterReset(EaTableT *pTable) { g_eaSink += (int)(long)pTable + 15; }
void *EaTableIterNext(EaTableT *pTable, int *pKey) { g_eaSink += (int)(long)pTable + (int)(long)pKey + 16; return &g_eaSink; }
EaCacheT *EaCacheCreate(int iEntries) { g_eaSink += iEntries + 17; return (EaCacheT *)&g_eaSink; }
int EaCacheTouch(EaCacheT *pCache, const EaKeyT *pKey, int iArg0, int iArg1) { g_eaSink += (int)(long)pCache + (int)(long)pKey + iArg0 + iArg1 + 18; return g_eaSink; }
int EaCacheStart(EaCacheT *pCache, int iArg, int iArg14, int iArg18) { g_eaSink += (int)(long)pCache + iArg + iArg14 + iArg18 + 19; return g_eaSink; }
void EaCacheUpdate(EaCacheT *pCache) { g_eaSink += (int)(long)pCache + 20; }
void LobbyListSetUser(LobbyListT *pList, void *pQueue) { g_eaSink += (int)(long)pList + (int)(long)pQueue + 5; }
void *LobbyListGetUser(LobbyListT *pList) { g_eaSink += (int)(long)pList + 6; return &g_eaSink; }
LobbyListT *LobbyListCreate(int iInitial, int iGrowA, int iGrowB) { g_eaSink += iInitial + iGrowA + iGrowB + 7; return 0; }
void LobbyListDestroy(LobbyListT *pList) { g_eaSink += (int)(long)pList + 8; }
void *LobbyListRemove(LobbyListT *pList, void **pNode) { g_eaSink += (int)(long)pList + (int)(long)pNode + 9; return &g_eaSink; }
void *LobbyListFn_21C180(LobbyListT *pList, void **pHandle) { g_eaSink += (int)(long)pList + (int)(long)pHandle + 21; return &g_eaSink; }
void *LobbyListGet(LobbyListT *pList, int iIndex) { g_eaSink += (int)(long)pList + iIndex + 22; return &g_eaSink; }
void LobbyListNotify(LobbyListT *pList, int *pPrev, int iNew) { g_eaSink += (int)(long)pList + (int)(long)pPrev + iNew + 23; }
int LobbyListUpdate(LobbyListT *pList) { g_eaSink += (int)(long)pList + 24; return g_eaSink; }
int LobbyListSetMode(LobbyListT *pList, int bAdvance) { g_eaSink += (int)(long)pList + bAdvance + 25; return g_eaSink; }
ProtoAriesT *ProtoAriesCreate(int iBufSize) { g_eaSink += iBufSize + 26; return (ProtoAriesT *)&g_eaSink; }
int ProtoAriesDisconnect(ProtoAriesT *pAries) { g_eaSink += (int)(long)pAries + 27; return 0; }
int ProtoAriesSend(ProtoAriesT *pAries, int iKind, int iType, const void *pData, int iSize) { g_eaSink += (int)(long)pAries + iKind + iType + (int)(long)pData + iSize + 28; return 0; }
int ProtoAriesTick(ProtoAriesT *pAries) { g_eaSink += (int)(long)pAries + 29; return g_eaSink; }
int NetConnElapsed(void) { g_eaSink += 30; return g_eaSink; }
int TagFieldCopyStr(char *pDst, int iLength, const char *pSrc) { g_eaSink += (int)(long)pDst + iLength + (int)(long)pSrc + 31; return 0; }
const char *TagFieldFind(const char *pRecord, const char *pName) { g_eaSink += (int)(long)pRecord + (int)(long)pName + 32; return pRecord; }
int TagFieldSetNumber(char *pRecord, int iLength, const char *pName, int iValue) { g_eaSink += (int)(long)pRecord + iLength + (int)(long)pName + iValue + 33; return 0; }
int TagFieldSetString(char *pRecord, int iLength, const char *pName, const char *pValue) { g_eaSink += (int)(long)pRecord + iLength + (int)(long)pName + (int)(long)pValue + 34; return 0; }
int TagFieldGetString(const char *pData, char *pBuf, int iLength, const char *pDefault) { g_eaSink += (int)(long)pData + (int)(long)pBuf + iLength + (int)(long)pDefault + 35; return 0; }
unsigned int TagFieldGetTime(const char *pStr, unsigned int uDefault) { g_eaSink += (int)(long)pStr + uDefault + 36; return g_eaSink; }
int TagFieldGetNumber(const char *pData, int iDefval) { g_eaSink += (int)(long)pData + iDefval + 37; return g_eaSink; }
int TagFieldGetFlags(const char *pData, int iDefval) { g_eaSink += (int)(long)pData + iDefval + 38; return g_eaSink; }
unsigned int TagFieldGetAddress(const char *pData, unsigned int uDefval) { g_eaSink += (int)(long)pData + uDefval + 39; return g_eaSink; }
int TagFieldGetListItem(const char *pData, char *pBuf, int iLength, const char *pDefault, int iIndex, int iDelim) { g_eaSink += (int)(long)pData + (int)(long)pBuf + iLength + (int)(long)pDefault + iIndex + iDelim + 40; return 0; }
int TagFieldMerge(char *pRecord, int iLength, const char *pFields) { g_eaSink += (int)(long)pRecord + iLength + (int)(long)pFields + 41; return 0; }
int TagFieldSetCrypt(char *pRecord, int iLength, const char *pName, const char *pKey, const char *pValue) { g_eaSink += (int)(long)pRecord + iLength + (int)(long)pName + (int)(long)pKey + (int)(long)pValue + 42; return 0; }
void CryptArc4Text(char *pOut, int iLen, const char *pSeed, const char *pKey, int iKeyLen, int iIter) { g_eaSink += (int)(long)pOut + iLen + (int)(long)pSeed + (int)(long)pKey + iKeyLen + iIter + 43; }
int BuddyHexFormat(char *pDst, const unsigned __int64 *pValue) { g_eaSink += (int)(long)pDst + (int)(long)pValue + 44; return 0; }
int TagFieldSetAddress(char *pRecord, int iLength, const char *pName, unsigned int uAddr) { g_eaSink += (int)(long)pRecord + iLength + (int)(long)pName + uAddr + 49; return 0; }
int TagFieldGetHex(const char *pData, void *pOut, int iSize) { g_eaSink += (int)(long)pData + (int)(long)pOut + iSize + 50; return 0; }
int TagFieldGetStruct(const char *pData, void *pOut, int iSize, const char *pFormat) { g_eaSink += (int)(long)pData + (int)(long)pOut + iSize + (int)(long)pFormat + 51; return 0; }
int TagFieldSetHex(char *pRecord, int iLength, const char *pName, const void *pData, int iDataLen) { g_eaSink += (int)(long)pRecord + iLength + (int)(long)pName + (int)(long)pData + iDataLen + 52; return 0; }
int CryptStrCmpI(const char *pA, const char *pB) { g_eaSink += (int)(long)pA + (int)(long)pB + 53; return g_eaSink; }
int ProtoAriesStatus(ProtoAriesT *pAries, int iSelect) { g_eaSink += (int)(long)pAries + iSelect + 54; return g_eaSink; }
int ProtoAriesConnect(ProtoAriesT *pAries, const char *pName, int iAddr, int iPort) { g_eaSink += (int)(long)pAries + (int)(long)pName + iAddr + iPort + 55; return 0; }
void ProtoAriesControl(ProtoAriesT *pAries, int iSelect) { g_eaSink += (int)(long)pAries + iSelect + 56; }
void ProtoAriesSetCert(ProtoAriesT *pAries, const void *pCert, int iSize) { g_eaSink += (int)(long)pAries + (int)(long)pCert + iSize + 57; }
int ProtoAriesPeek(ProtoAriesT *pAries, unsigned int *pKind, unsigned int *pType, char **ppData) { g_eaSink += (int)(long)pAries + (int)(long)pKind + (int)(long)pType + (int)(long)ppData + 58; return g_eaSink; }
int ProtoAriesRecv(ProtoAriesT *pAries, unsigned int *pKind, unsigned int *pType, void *pBuf, int iBufSize) { g_eaSink += (int)(long)pAries + (int)(long)pKind + (int)(long)pType + (int)(long)pBuf + iBufSize + 59; return 0; }
int EaTableInsert(EaTableT *pTable, const char *pKey, void *pValue) { g_eaSink += (int)(long)pTable + (int)(long)pKey + (int)(long)pValue + 60; return 0; }
void *EaTableFind(EaTableT *pTable, const char *pKey) { g_eaSink += (int)(long)pTable + (int)(long)pKey + 61; return &g_eaSink; }
void *EaTableRemove(EaTableT *pTable, const char *pKey) { g_eaSink += (int)(long)pTable + (int)(long)pKey + 62; return &g_eaSink; }
int EaTableInsertInt(EaTableT *pTable, int iKey, void *pValue) { g_eaSink += (int)(long)pTable + iKey + (int)(long)pValue + 63; return 0; }
void *EaTableRemoveInt(EaTableT *pTable, int iKey) { g_eaSink += (int)(long)pTable + iKey + 64; return &g_eaSink; }
void **LobbyListAdd(LobbyListT *pList, void *pData) { g_eaSink += (int)(long)pList + (int)(long)pData + 65; return (void **)&g_eaSink; }
// CRT (the harness DLL links no CRT, ea6c)
int sprintf(char *pDst, const char *pFmt, ...) { g_eaSink += (int)(long)pDst + (int)(long)pFmt + 45; return g_eaSink; }      // 0x243215
char *strchr(const char *pStr, int iChar) { g_eaSink += (int)(long)pStr + iChar + 46; return (char *)&g_eaSink; }            // 0x243AD0
char *strncpy(char *pDst, const char *pSrc, size_t uSize) { g_eaSink += (int)(long)pSrc + (int)uSize + 47; return pDst; }    // 0x243880
int _stricmp(const char *pA, const char *pB) { g_eaSink += (int)(long)pA + (int)(long)pB + 48; return g_eaSink; }            // 0x244C51

}
