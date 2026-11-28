// Stand-ins for the callees of src/eaonline/rankquery.cpp (non-/GL, opaque calls; distinct bodies).
#include "eaonline/rankquery.h"

int g_eaSink;

extern "C" {

void *DirtyMemAlloc(int iSize) { g_eaSink += iSize + 1; return &g_eaSink; }
void DirtyMemFree(void *pMem) { g_eaSink += (int)(long)pMem + 2; }
void LobbyApiCloseList(void *pApi, int iSlot, void *pList) { g_eaSink += (int)(long)pApi + iSlot + (int)(long)pList + 3; }
int DirtyGetCount(void *pList) { g_eaSink += (int)(long)pList + 4; return g_eaSink; }
void *LobbyListGet(void *pList, int iIndex) { g_eaSink += (int)(long)pList + iIndex + 5; return &g_eaSink; }
int LobbyApiCancel(void *pApi, int iId) { g_eaSink += (int)(long)pApi + iId + 6; return g_eaSink; } // 0x217010 (ea10e: was LobbyApiCancelRequest)
int TagFieldSetString(char *pRecord, int iLength, const char *pName, const char *pValue) { g_eaSink += (int)(long)pRecord + iLength + (int)(long)pName + (int)(long)pValue + 7; return g_eaSink; }   // 0x213970
int LobbyApiRequest(void *pApi, int iCmd, const char *pRecord, void *pCallback, void *pUser) { g_eaSink += (int)(long)pApi + iCmd + (int)(long)pRecord + (int)(long)pCallback + (int)(long)pUser + 8; return g_eaSink; }   // 0x216500
void RankQueryViewDone(void *pApi, void *pEvent, void *pUser) { g_eaSink += (int)(long)pApi + (int)(long)pEvent + (int)(long)pUser + 9; }   // 0x219B40
int TagFieldGetListItem(const char *pData, char *pBuf, int iLength, const char *pDefault, int iIndex, int iDelim) { g_eaSink += (int)(long)pData + (int)(long)pBuf + iLength + (int)(long)pDefault + iIndex + iDelim + 10; return g_eaSink; }   // 0x213EC0
int _snprintf(char *pBuf, unsigned int uCount, const char *pFormat, ...) { g_eaSink += (int)(long)pBuf + uCount + (int)(long)pFormat + 11; return g_eaSink; }   // 0x243816
char *strncpy(char *pDst, const char *pSrc, unsigned int uCount) { g_eaSink += (int)(long)pDst + (int)(long)pSrc + uCount + 12; return pDst; }   // 0x243880
void *LobbyApiOpenList(void *pApi, int iSlot, int iArg0, int iArg1) { g_eaSink += (int)(long)pApi + iSlot + iArg0 + iArg1 + 13; return &g_eaSink; }   // 0x216330
const char *TagFieldFind(const char *pRecord, const char *pName) { g_eaSink += (int)(long)pRecord + (int)(long)pName + 14; return pRecord; }   // 0x2134B0
int TagFieldGetNumber(const char *pData, int iDefval) { g_eaSink += (int)(long)pData + iDefval + 15; return g_eaSink; }   // 0x213DA0
int TagFieldGetString(const char *pData, char *pBuf, int iLength, const char *pDefault) { g_eaSink += (int)(long)pData + (int)(long)pBuf + iLength + (int)(long)pDefault + 16; return g_eaSink; }   // 0x214040
int TagFieldSetNumber(char *pRecord, int iLength, const char *pName, int iValue) { g_eaSink += (int)(long)pRecord + iLength + (int)(long)pName + iValue + 17; return g_eaSink; }   // 0x213630
extern const char g_lobbyRequestData[4]; const char g_lobbyRequestData[4] = { 0 };   // 0x3830E0

}
