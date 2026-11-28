// Stand-ins for the callees of src/eaonline/lobbytracker.cpp (non-/GL, opaque calls with distinct bodies).
#include <string.h>   // strncpy / atoi stand-ins (ea6c)
#include <stdlib.h>
#include "eaonline/lobbytracker.h"

int g_eaSink;

extern "C" {

void DirtyMemFree(void *pMem) { g_eaSink += (int)(long)pMem + 1; }
void *DirtyMemAlloc(int iSize) { g_eaSink += iSize + 3; return &g_eaSink; }
// strncpy 0x243880 / atoi 0x243A41 (CRT; the harness DLL links no CRT, ea6c)
char *strncpy(char *pDst, const char *pSrc, size_t uSize) { g_eaSink += (int)(long)pSrc + (int)uSize + 2; return pDst; }
int atoi(const char *pStr) { g_eaSink += (int)(long)pStr + 4; return g_eaSink; }

const char *TagFieldFind(const char *pRecord, const char *pName)
{
    g_eaSink += (int)(long)pRecord + (int)(long)pName + 5;
    return pRecord;
}

int TagFieldSetNumber(char *pRecord, int iLength, const char *pName, int iValue)
{
    g_eaSink += (int)(long)pRecord + iLength + (int)(long)pName + iValue + 6;
    return g_eaSink;
}

int TagFieldSetString(char *pRecord, int iLength, const char *pName, const char *pValue)
{
    g_eaSink += (int)(long)pRecord + iLength + (int)(long)pName + (int)(long)pValue + 7;
    return g_eaSink;
}

int TagFieldGetNumber(const char *pData, int iDefval)
{
    g_eaSink += (int)(long)pData + iDefval + 8;
    return g_eaSink;
}

int TagFieldGetListItem(const char *pData, char *pBuf, int iLength, const char *pDefault, int iIndex, int iDelim)
{
    g_eaSink += (int)(long)pData + (int)(long)pBuf + iLength + (int)(long)pDefault + iIndex + iDelim + 9;
    return g_eaSink;
}

int LobbyApiRequest(void *pApi, int iTag, const char *pRecord, void *pCallback, void *pUser)
{
    g_eaSink += (int)(long)pApi + iTag + (int)(long)pRecord + (int)(long)pCallback + (int)(long)pUser + 10;
    return g_eaSink;
}

const char *LobbyApiGetRecord(void *pApi, int iTag)
{
    g_eaSink += (int)(long)pApi + iTag + 11;
    return "";
}

void LobbyTrackerOnColumn(void) { g_eaSink += 12; }

}
