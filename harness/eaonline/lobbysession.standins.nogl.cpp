// Stand-ins for the callees of src/eaonline/lobbysession.cpp (non-/GL, opaque calls; distinct bodies so the linker
// does not fold them).
#include "eaonline/lobbysession.h"

int g_eaSink;

extern "C" {

void LobbyApiDelHandler(void *pApi, int hReq)
{
    g_eaSink += (int)(long)pApi + hReq + 1;
}

void OnlineFree(void *pMem)
{
    g_eaSink += (int)(long)pMem + 2;
}

void *DirtyMemAlloc(int iSize)
{
    g_eaSink += iSize + 3;
    return &g_eaSink;
}

int NetConnStatus(unsigned int uSelect, void *pBuf, int iBufSize)
{
    g_eaSink += (int)uSelect + (int)(long)pBuf + iBufSize + 4;
    return g_eaSink;
}

const char *LobbyGetMachineId(void)
{
    g_eaSink += 5;
    return "";
}

int TagFieldCopyStr(char *pDst, int iLength, const char *pSrc)
{
    g_eaSink += (int)(long)pDst + iLength + (int)(long)pSrc + 6;
    return g_eaSink;
}

const char *TagFieldFind(const char *pRecord, const char *pName)
{
    g_eaSink += (int)(long)pRecord + (int)(long)pName + 7;
    return pRecord;
}

int TagFieldSetNumber(char *pRecord, int iLength, const char *pName, int iValue)
{
    g_eaSink += (int)(long)pRecord + iLength + (int)(long)pName + iValue + 8;
    return g_eaSink;
}

int TagFieldSetString(char *pRecord, int iLength, const char *pName, const char *pValue)
{
    g_eaSink += (int)(long)pRecord + iLength + (int)(long)pName + (int)(long)pValue + 9;
    return g_eaSink;
}

int TagFieldSetHex(char *pRecord, int iLength, const char *pName, const void *pData, int iDataLen)
{
    g_eaSink += (int)(long)pRecord + iLength + (int)(long)pName + (int)(long)pData + iDataLen + 10;
    return g_eaSink;
}

int TagFieldSetText(char *pRecord, int iLength, const char *pName, const char *pValue)
{
    g_eaSink += (int)(long)pRecord + iLength + (int)(long)pName + (int)(long)pValue + 11;
    return g_eaSink;
}

int TagFieldGetString(const char *pData, char *pBuf, int iLength, const char *pDefault)
{
    g_eaSink += (int)(long)pData + (int)(long)pBuf + iLength + (int)(long)pDefault + 12;
    return g_eaSink;
}

int TagFieldGetNumber(const char *pData, int iDefval)
{
    g_eaSink += (int)(long)pData + iDefval + 13;
    return g_eaSink;
}

int LobbyApiSetHandler(void *pApi, int iCmd, void *pCallback, void *pUser)
{
    g_eaSink += (int)(long)pApi + iCmd + (int)(long)pCallback + (int)(long)pUser + 14;
    return g_eaSink;
}

int LobbyApiRequest(void *pApi, int iTag, const char *pRecord, void *pCallback, void *pUser)
{
    g_eaSink += (int)(long)pApi + iTag + (int)(long)pRecord + (int)(long)pCallback + (int)(long)pUser + 15;
    return g_eaSink;
}

int LobbyApiConnect(void *pApi, const char *pName, int iPort, int iA, int iB, int iTime)
{
    g_eaSink += (int)(long)pApi + (int)(long)pName + iPort + iA + iB + iTime + 16;
    return g_eaSink;
}

int TagFieldGetListItem(const char *pData, char *pBuf, int iLength, const char *pDefault, int iIndex, int iDelim)
{
    g_eaSink += (int)(long)pData + (int)(long)pBuf + iLength + (int)(long)pDefault + iIndex + iDelim + 17;
    return g_eaSink;
}

void *LobbyApiGetRecord(void *pApi, int iTag)
{
    g_eaSink += (int)(long)pApi + iTag + 18;
    return &g_eaSink;
}

unsigned int SocketInTextGetAddr(const char *pText)
{
    g_eaSink += (int)(long)pText + 19;
    return g_eaSink;
}

int BuddyXboxControl(int iTag, int iA, int iB, int iC)
{
    g_eaSink += iTag + iA + iB + iC + 20;
    return g_eaSink;
}

int sscanf(const char *pText, const char *pFormat, ...)
{
    g_eaSink += (int)(long)pText + (int)(long)pFormat + 22;
    return g_eaSink;
}

void NetMd5Digest(const char *pText, int iLen, char *pOut, int iOutLen)
{
    g_eaSink += (int)(long)pText + iLen + (int)(long)pOut + iOutLen + 21;
}

}
