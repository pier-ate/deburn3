// Stand-ins for src/eaonline/protossl.cpp (non-/GL): opaque callees. Each has its own sink constant so the linker
// does not fold identical bodies into one address (foldaudit.py).
#include "eaonline/cryptmd5.h"
#include "eaonline/cryptrsa.h"

extern "C" {

static volatile int s_iSink;

unsigned int EaRand(void)                                                           // 0x243210
{
    return ++s_iSink;
}
void *DirtyMemAlloc(int iSize)                                                      // 0x1B9070
{
    s_iSink += iSize;
    return (void *)&s_iSink;
}
void OnlineFree(void *pMem)                                                         // 0x1FEDC0
{
    s_iSink += (int)pMem + 1;
}
void BuddySockClose(int iSock)                                                      // 0x2209B0
{
    s_iSink += iSock + 2;
}
int BuddySockAccept(int iSock, const void *pAddr, int *pAddrLen)                    // 0x220AD0
{
    s_iSink += iSock + (int)pAddr + *pAddrLen;
    return s_iSink;
}
void EaArc4Init(EaArc4T *pState, const unsigned char *pKey, int iKeyLen, int iIter)  // 0x226970
{
    s_iSink += (int)pState + (int)pKey + iKeyLen + iIter;
}
void EaArc4Apply(EaArc4T *pState, unsigned char *pData, int iLen)                    // 0x226AD0
{
    s_iSink += (int)pState + (int)pData + iLen + 3;
}
void EaSha1Init(EaSha1T *pCtx)                                                       // 0x226D70
{
    s_iSink += (int)pCtx + 4;
}
void EaSha1Update(EaSha1T *pCtx, const unsigned char *pData, unsigned int uLen)      // 0x226DB0
{
    s_iSink += (int)pCtx + (int)pData + uLen + 5;
}
void EaSha1Final(EaSha1T *pCtx, unsigned char *pOut, int iLen)                       // 0x226E70
{
    s_iSink += (int)pCtx + (int)pOut + iLen + 6;
}
void CryptMd5Init(CryptMd5T *pCtx)                                                   // 0x225550
{
    s_iSink += (int)pCtx + 7;
}
void CryptMd5Update(CryptMd5T *pCtx, const unsigned char *pData, int iLen)           // 0x225580
{
    s_iSink += (int)pCtx + (int)pData + iLen + 8;
}
void CryptMd5Final(CryptMd5T *pCtx, char *pOut, int iLen)                            // 0x2255E0
{
    s_iSink += (int)pCtx + (int)pOut + iLen + 9;
}
int BuddySockCreate(int iFamily, int iType, int iProto)                              // 0x220900
{
    s_iSink += iFamily + iType + iProto + 10;
    return s_iSink;
}
int BuddySockSend(int iSock, const void *pData, int iLen, int iA, int iB, int iC)    // 0x220B90
{
    s_iSink += iSock + (int)pData + iLen + iA + iB + iC + 11;
    return s_iSink;
}
int BuddySockRecv(int iSock, void *pData, int iLen, int iA, int iB, int iC)          // 0x220C70
{
    s_iSink += iSock + (int)pData + iLen + iA + iB + iC + 12;
    *(char *)pData = 1;
    return s_iSink;
}
int BuddySockControl(int iSock, int iSelect, void *pBuf, int iLen)                   // 0x220DF0
{
    s_iSink += iSock + iSelect + iLen + (int)pBuf + 13;
    *(int *)pBuf = 2;
    return s_iSink;
}
void *BuddyLookupCreate(const char *pName, int iTimeout)                             // 0x221050
{
    s_iSink += (int)pName + iTimeout + 14;
    *(int *)pName = 3;
    return (void *)&s_iSink;
}
int atoi(const char *pText)                                                          // 0x243A41
{
    s_iSink += (int)pText + 15;
    return s_iSink;
}
int SocketTextToAddr(void *pAddr, const char *pText)                                 // 0x214A30
{
    s_iSink += (int)pAddr + (int)pText + 16;
    *(int *)pAddr = 4;
    return s_iSink;
}
int BuddySockConnect(int iSock, const void *pAddr, int iAddrLen)                    // 0x220A40
{
    s_iSink += iSock + (int)pAddr + iAddrLen + 17;
    return s_iSink;
}
void EaMemCopy(void *pDst, const void *pSrc, int iLen)                               // 0x2276A0
{
    s_iSink += (int)pDst + (int)pSrc + iLen + 18;
    *(int *)pDst = 8;
}
struct SslCaT { const char *apName[6]; const unsigned char *pMod; int iModLen; unsigned char aExp[4]; };
extern const SslCaT g_aSslCa[] = {                                                   // 0x370DF0
    { { "US", "", "", "", "", "" }, (const unsigned char *)"", 1, { 0, 0, 0, 3 } },
    { { 0, 0, 0, 0, 0, 0 }, 0, 0, { 0 } } };
void EaRsaSetKey(EaRsaT *pRsa, const unsigned char *pMod, int iModLen, const unsigned char *pExp, int iExpLen) // 0x2275A0
{
    s_iSink += (int)pRsa + (int)pMod + iModLen + (int)pExp + iExpLen + 19;
    pRsa->aBlock[0] = 5;
}
void EaRsaPad(EaRsaT *pRsa, const unsigned char *pData, int iLen)                   // 0x227600
{
    s_iSink += (int)pRsa + (int)pData + iLen + 20;
    pRsa->aBlock[1] = 6;
}
void EaRsaPublic(EaRsaT *pRsa)                                                       // 0x2276C0
{
    s_iSink += (int)pRsa + 21;
    pRsa->aBlock[2] = 7;
}
extern const char g_lobbyRequestData[] = "request";                                        // 0x3830E0

typedef struct SslOidT { int iId; int iLen; unsigned char aData[16]; } SslOidT;
extern const SslOidT g_aSslOid[] = {                                                 // 0x370B78
    { 1, 3, { 0x55, 0x04, 0x03 } },
    { 2, 3, { 0x55, 0x04, 0x0A } },
    { 0, 0, { 0 } } };

}
