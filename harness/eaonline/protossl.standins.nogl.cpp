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

}
