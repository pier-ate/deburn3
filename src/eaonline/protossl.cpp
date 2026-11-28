// EA online SDK: ProtoSSL (ea7b), the first part: random byte source, hash wrappers and the socket object
// create / reset / destroy / accept (.text 0x222EB0-0x224230, config/tu_split_eaonline.csv). Non-/GL C compiled
// as C++ with C linkage (tools/srcsets.py). See include/eaonline/protossl.h for what is not done.
#include "eaonline/protossl.h"
#include "eaonline/cryptmd5.h"
#include <string.h>

extern "C" {

unsigned int EaRand(void);                       // 0x243210
void *DirtyMemAlloc(int iSize);                  // 0x1B9070 (game allocator)
void  OnlineFree(void *pMem);                    // 0x1FEDC0
void  BuddySockClose(int iSock);                 // 0x2209B0
int   BuddySockAccept(int iSock, const void *pAddr, int *pAddrLen);   // 0x220AD0

unsigned int g_aEaSeed[4];      // 0x41D150 entropy pool: first rand, rand sum, call count, stack sum (also the cipher key)

// FUNCTION: 0x00222EB0 EaRandomBytes (NONMATCHING 31: ours pushes esi at entry and keeps the loop counter at [esp+4]; the game reserves it with push ecx and pushes edi later; best score 31)
// mixes the pool, then (iLen != 0) keys pState from it and fills pData with the cipher's output
void EaRandomBytes(int iLen, EaArc4T *pState, unsigned char *pData)
{
    unsigned int uSum;
    int i;

    if (g_aEaSeed[0] == 0)
    {
        g_aEaSeed[0] = EaRand();
    }
    g_aEaSeed[1] += EaRand();
    g_aEaSeed[2]++;
    uSum = g_aEaSeed[3];
    for (i = 0; i < 32; i++)
    {
        uSum += (&i)[i];        // adds stack garbage on purpose: the pool's entropy
    }
    g_aEaSeed[3] = uSum;
    if (iLen != 0)
    {
        EaArc4Init(pState, (const unsigned char *)g_aEaSeed, 16, 3);
        EaArc4Apply(pState, pData, iLen);
    }
}

// FUNCTION: 0x00222F40 SslReset
int SslReset(SslT *pSsl, int iKeepRec)
{
    SslRecT *pRec;
    int i;

    if (pSsl->iSock != 0)
    {
        BuddySockClose(pSsl->iSock);
        pSsl->iSock = 0;
    }
    if (pSsl->pObj != 0)
    {
        pSsl->pObj->pfnRelease(pSsl->pObj);
        pSsl->pObj = 0;
    }
    pSsl->iType = 0;
    pSsl->iFlag = 1;
    if (iKeepRec == 0)
    {
        if (pSsl->pRec != 0)
        {
            OnlineFree(pSsl->pRec);
            pSsl->pRec = 0;
        }
    }
    else if (pSsl->pRec == 0)
    {
        pSsl->pRec = (SslRecT *)DirtyMemAlloc(sizeof(SslRecT));
        if (pSsl->pRec != 0)
        {
            memset(pSsl->pRec, 0, sizeof(SslRecT));
            EaRandomBytes(0, 0, (unsigned char *)&pSsl->pRec->aStream);
        }
    }
    pRec = pSsl->pRec;
    if (pRec != 0)
    {
        pRec->iIdLen = 0x10;
        for (i = 0; i < pRec->iIdLen; i++)
        {
            pRec->aId[i] = (unsigned char)(i + '0');
        }
        pRec->iSeqOut = 0;
        pRec->iEnd = 0;
        pRec->iRecords = 0;
        pRec->iRdPos = 0;
        pRec->iRdEnd = 0;
        pRec->iSeqIn = 0;
        pRec->iRdBuf = 0;
        pRec->iRdState = 0;
        pRec->iMacLen = 0;
        pRec->iCipherLen = 0;
    }
    if (iKeepRec != 0)
    {
        if (pRec == 0)
        {
            return -8;
        }
    }
    return 0;
}

// FUNCTION: 0x00223350 EaMd5Hash
void EaMd5Hash(const unsigned char *pData, int iLen, char *pOut)
{
    CryptMd5T Ctx;

    CryptMd5Init(&Ctx);
    CryptMd5Update(&Ctx, pData, iLen);
    CryptMd5Final(&Ctx, pOut, 16);
}

// FUNCTION: 0x00223390 EaSha1Hash
void EaSha1Hash(const unsigned char *pData, int iLen, unsigned char *pOut)
{
    EaSha1T Ctx;

    EaSha1Init(&Ctx);
    EaSha1Update(&Ctx, pData, iLen);
    EaSha1Final(&Ctx, pOut, 20);
}

// FUNCTION: 0x00224160 SslNew
SslT *SslNew(void)
{
    SslT *pSsl = (SslT *)DirtyMemAlloc(sizeof(SslT));

    if (pSsl != 0)
    {
        memset(pSsl, 0, sizeof(SslT));
    }
    return pSsl;
}

// FUNCTION: 0x00224190 SslDestroy
void SslDestroy(SslT *pSsl)
{
    SslReset(pSsl, 0);
    OnlineFree(pSsl);
}

// FUNCTION: 0x002241B0 SslAccept
SslT *SslAccept(SslT *pListen, int iFlags, const void *pAddr, int *pAddrLen)
{
    SslT *pNew;
    int iSock;

    if (iFlags != 0)
    {
        return 0;
    }
    iSock = BuddySockAccept(pListen->iSock, pAddr, pAddrLen);
    if (iSock == 0)
    {
        return 0;
    }
    pNew = (SslT *)DirtyMemAlloc(sizeof(SslT));
    if (pNew != 0)
    {
        memset(pNew, 0, sizeof(SslT));
        pNew->iSock = iSock;
        memcpy(pNew->aAddr, pAddr, *pAddrLen);
        pNew->iType = 0x14;
        return pNew;
    }
    BuddySockClose(iSock);
    return 0;
}

}
