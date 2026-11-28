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

int   BuddySockCreate(int iFamily, int iType, int iProto);            // 0x220900
int   BuddySockSend(int iSock, const void *pData, int iLen, int iA, int iB, int iC);   // 0x220B90
int   BuddySockRecv(int iSock, void *pData, int iLen, int iA, int iB, int iC);          // 0x220C70
int   BuddySockControl(int iSock, int iSelect, int iValue, void *pValue);               // 0x220DF0
void *BuddyLookupCreate(const char *pName, int iTimeout);             // 0x221050
int   atoi(const char *pText);                                        // 0x243A41 (CRT)
int   SocketTextToAddr(void *pAddr, const char *pText);               // 0x214A30
extern const char g_lobbyRequestData[];                               // 0x3830E0

// SSL certificate OID table (.rdata 0x370B78): id, byte count, prefix of the encoded OID; ends with id 0
typedef struct SslOidT
{
    int iId;
    int iLen;
    unsigned char aData[16];
} SslOidT;
extern const SslOidT g_aSslOid[];                                     // 0x370B78

unsigned int g_aEaSeed[4];     // 0x41D150 entropy pool: first rand, rand sum, call count, stack sum (also the cipher key)

// FUNCTION: 0x00222EB0 EaRandomBytes (NONMATCHING 31 -> 29 with the game's parameter order: the game reserves i with `push ecx`, pushes EDI (pData) before the loop and ESI (pState) after the test, ours pushes ESI at entry and holds pData there; not tuned further)
// mixes the pool, then (pData != 0) keys pState from it and fills pData with the cipher's output.
// Parameter order from the game (ea16e): Init(arg3, ..), Apply(arg3, arg1, arg2), the test is on arg1; the caller
// 0x2247CC passes (&pRec->aPad2, n, state), SslReset (0, 0, &aStream)
void EaRandomBytes(unsigned char *pData, int iLen, EaArc4T *pState)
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
    if (pData != 0)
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
            EaRandomBytes(0, 0, &pSsl->pRec->aStream);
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
        pRec->iOutPos = 0;
        pRec->iOutEnd = 0;
        pRec->iRecords = 0;
        pRec->iRdPos = 0;
        pRec->iRdEnd = 0;
        pRec->iSeqIn = 0;
        pRec->pRdBuf = 0;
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

// FUNCTION: 0x00223070 SslRecBuild (NONMATCHING the game takes pSsl in EAX and pData / iLen on the stack, ours puts pSsl / pData in ECX / EDX; iLen reused as the pad count gives the game's stack slot; tried: all 6 parameter orders (identical), seq bytes as byte reads of iRecords; ea16e: a scratch caller with three 0x224400-style sites (local buffer copy, then the call) left the convention unchanged (229), so the register count is not set by SslSend being the only written caller alone; the real caller 0x224400 (0x6C0 bytes, three sites) is unwritten; best score 228)
// builds one outgoing record in pRec->aOut: header, (MAC at aOut+4 when a cipher is set), payload, block padding
static int SslRecBuild(SslT *pSsl, const unsigned char *pData, int iLen)
{
    SslRecT *pRec = pSsl->pRec;
    int iStart = 4;
    int iHdr;
    int iEnd;
    CryptMd5T Ctx;
    unsigned char aSeq[4];

    if (iLen < 1)
    {
        return -1;
    }
    if (iLen > 0x3E80)
    {
        return -1;
    }
    iHdr = 4;
    if (pRec->iCipherLen > 0)
    {
        iHdr = 0x14;
    }
    memcpy(pRec->aOut + iHdr, pData, iLen);
    iEnd = iHdr + iLen;
    if (pRec->iBlockLen > 0)
    {
        iLen = (pRec->iBlockLen - iLen % pRec->iBlockLen) % pRec->iBlockLen;
    }
    else
    {
        iLen = 0;
    }
    memset(pRec->aOut + iEnd, 0, iLen);
    iEnd += iLen;
    if (pRec->iCipherLen > 0)
    {
        aSeq[0] = ((unsigned char *)&pRec->iRecords)[3];
        aSeq[1] = ((unsigned char *)&pRec->iRecords)[2];
        aSeq[2] = ((unsigned char *)&pRec->iRecords)[1];
        aSeq[3] = ((unsigned char *)&pRec->iRecords)[0];
        CryptMd5Init(&Ctx);
        CryptMd5Update(&Ctx, pRec->aCipherKey, pRec->iCipherLen);
        CryptMd5Update(&Ctx, pRec->aOut + iHdr, iEnd - iHdr);
        CryptMd5Update(&Ctx, aSeq, 4);
        CryptMd5Final(&Ctx, (char *)(pRec->aOut + 4), 16);
    }
    if (pRec->iCipherLen > 0)
    {
        EaArc4Apply(&pRec->aStreamOut, pRec->aOut + 4, iEnd - 4);
    }
    if (iLen > 0)
    {
        iStart = 3;
        pRec->aOut[3] = (unsigned char)iLen;
    }
    iStart--;
    pRec->aOut[iStart] = (unsigned char)(iEnd - 4);
    iStart--;
    pRec->aOut[iStart] = (unsigned char)((iEnd - 4) >> 8);
    if (iLen == 0)
    {
        pRec->aOut[iStart] |= 0x80;
    }
    pRec->iOutEnd = iEnd;
    pRec->iRecords++;
    pRec->iOutPos = iStart;
    return 0;
}

// FUNCTION: 0x00223240 SslRecParse (NONMATCHING register allocation and the order of the iRdEnd load / push ebp, edi; the game computes aIn first (lea edi) then adds the 2 / 3 header (sbb idiom); tried: if/else, 3 - (a > 0x7F), ternary; best score 41)
// checks and decrypts the record in pRec->aIn; returns its payload (0 on a bad MAC)
static unsigned char *SslRecParse(SslT *pSsl)
{
    SslRecT *pRec = pSsl->pRec;
    unsigned char *pData = pRec->aIn;
    int iLen;
    CryptMd5T Ctx;
    unsigned char aSeq[4];
    unsigned char aDigest[16];

    if (pRec->aIn[0] > 0x7F)
    {
        pData += 2;
    }
    else
    {
        pData += 3;
    }
    iLen = (int)((pRec->aIn + pRec->iRdEnd) - pData);
    if (pRec->iMacLen > 0)
    {
        EaArc4Apply(&pRec->aStream, pData, iLen);
        aSeq[0] = (unsigned char)(pRec->iSeqIn >> 24);
        aSeq[1] = (unsigned char)(pRec->iSeqIn >> 16);
        aSeq[2] = (unsigned char)((unsigned)pRec->iSeqIn >> 8);
        aSeq[3] = (unsigned char)pRec->iSeqIn;
        CryptMd5Init(&Ctx);
        CryptMd5Update(&Ctx, pRec->aMacSecret, pRec->iMacLen);
        iLen -= 16;
        CryptMd5Update(&Ctx, pData + 16, iLen);
        CryptMd5Update(&Ctx, aSeq, 4);
        CryptMd5Final(&Ctx, (char *)aDigest, 16);
        if (memcmp(aDigest, pData, 16) != 0)
        {
            pData = 0;
        }
        else
        {
            pData += 16;
            pRec->iRdEnd = iLen;
            pRec->iRdPos = iLen;
        }
    }
    pRec->iSeqIn++;
    return pData;
}

// FUNCTION: 0x002234B0 SslOidFind (NONMATCHING register allocation: game ebx = index / ebp = iLen / edx = entry, ours ebx = iLen / edx = index / eax = entry; tried: declaration order of i / pOid; ea16e: direct g_aSslOid[i] indexing in do / for / `++i` forms (18-36), a 300-s permuter run (18); best score 18)
int SslOidFind(const unsigned char *pData, int iLen)
{
    const SslOidT *pOid = g_aSslOid;
    int i = 0;

    do
    {
        if (iLen >= pOid->iLen)
        {
            if (memcmp(pData, pOid->aData, pOid->iLen) == 0)
            {
                return g_aSslOid[i].iId;
            }
        }
        pOid++;
        i++;
    } while (pOid->iId != 0);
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

// FUNCTION: 0x00224240 SslConnect
// resets the object, opens the socket and fills the address: a.b.c.d[:port] text, else the iAddr / iPort given
int SslConnect(SslT *pSsl, int iSecure, const char *pHost, unsigned int iAddr, int iPort)
{
    int iResult;
    int iNum;
    unsigned int i;

    iResult = SslReset(pSsl, iSecure);
    if (iResult != 0)
    {
        return iResult;
    }
    pSsl->iSock = BuddySockCreate(2, 1, 0);
    if (pSsl->iSock == 0)
    {
        return -9;
    }
    *(unsigned short *)&pSsl->aAddr[0] = 2;
    *(unsigned short *)&pSsl->aAddr[2] = 0;
    *(int *)&pSsl->aAddr[4] = 0;
    *(int *)&pSsl->aAddr[8] = 0;
    *(int *)&pSsl->aAddr[12] = 0;
    if (pHost == 0)
    {
        pHost = g_lobbyRequestData;
    }
    if (iPort <= 0)
    {
        iPort = (pSsl->pRec != 0) ? 0x1BB : 0x50;
    }
    for (i = 0; pHost[i] != 0 && pHost[i] != ':' && i < 0xFF; i++)
    {
        pSsl->aName[i] = pHost[i];
    }
    pSsl->aName[i] = 0;
    SocketTextToAddr(pSsl->aAddr, pSsl->aName);
    if (((pSsl->aAddr[4] << 24) | (pSsl->aAddr[5] << 16) | (pSsl->aAddr[6] << 8) | pSsl->aAddr[7]) == 0)
    {
        pSsl->aAddr[7] = (unsigned char)iAddr;
        iAddr >>= 8;
        pSsl->aAddr[6] = (unsigned char)iAddr;
        iAddr >>= 8;
        pSsl->aAddr[5] = (unsigned char)iAddr;
        iAddr >>= 8;
        pSsl->aAddr[4] = (unsigned char)iAddr;
    }
    if (pHost[i] == ':')
    {
        pSsl->aAddr[2] = (unsigned char)(atoi(pHost + i + 1) >> 8);
        iNum = atoi(pHost + i + 1);
    }
    else
    {
        pSsl->aAddr[2] = (unsigned char)(iPort >> 8);
        iNum = iPort;
    }
    pSsl->aAddr[3] = (unsigned char)iNum;
    if (((pSsl->aAddr[4] << 24) | (pSsl->aAddr[5] << 16) | (pSsl->aAddr[6] << 8) | pSsl->aAddr[7]) == 0)
    {
        pSsl->pObj = (SslObjT *)BuddyLookupCreate(pSsl->aName, 30000);
        pSsl->iType = 1;
        return 0;
    }
    pSsl->iType = 2;
    return 0;
}

// FUNCTION: 0x002243E0 SslDisconnect
int SslDisconnect(SslT *pSsl)
{
    SslReset(pSsl, pSsl->pRec != 0);
    return 0;
}

// FUNCTION: 0x00224AC0 SslSend (NONMATCHING pRec is hoisted to the top in the game and SslRecBuild's convention differs (see 0x223070); best score 77)
// secure: builds a record, then sends it later; plain: straight to the socket. Returns the byte count or -1
int SslSend(SslT *pSsl, const char *pData, int iLen)
{
    SslRecT *pRec = pSsl->pRec;
    int iResult = -1;

    if (iLen < 0)
    {
        iLen = (int)strlen(pData);
    }
    if (iLen > 0x3E80)
    {
        iLen = 0x3E80;
    }
    if (pSsl->iType == 0x10)
    {
        iResult = 0;
        if (pRec->iOutEnd == 0)
        {
            if (SslRecBuild(pSsl, (const unsigned char *)pData, iLen) >= 0)
            {
                iResult = iLen;
            }
        }
    }
    if (pSsl->iType == 0x14)
    {
        iResult = BuddySockSend(pSsl->iSock, pData, iLen, 0, 0, 0);
    }
    return iResult;
}

// FUNCTION: 0x00224B40 SslRecv
int SslRecv(SslT *pSsl, char *pBuf, int iLen)
{
    SslRecT *pRec = pSsl->pRec;
    int iResult = -1;
    int iCount;

    if (pSsl->iType == 0x10)
    {
        iResult = 0;
        if (pRec->pRdBuf == 0)
        {
            if (pRec->iRdPos == pRec->iRdEnd)
            {
                if (pRec->iRdEnd > 4)
                {
                    pRec->iRdUsed = 0;
                    pRec->pRdBuf = SslRecParse(pSsl);
                }
                else if (pSsl->iFlag != 0)
                {
                    iResult = -1;
                }
            }
        }
        if (pRec->pRdBuf != 0)
        {
            iResult = pRec->iRdEnd - pRec->iRdUsed;
            if (iLen < iResult)
            {
                iResult = iLen;
            }
            memcpy(pBuf, pRec->pRdBuf + pRec->iRdUsed, iResult);
            pRec->iRdUsed += iResult;
            if (pRec->iRdUsed >= pRec->iRdEnd)
            {
                pRec->iRdEnd = 0;
                pRec->iRdPos = 0;
                pRec->pRdBuf = 0;
            }
        }
    }
    if (pSsl->iType == 0x14)
    {
        iResult = BuddySockRecv(pSsl->iSock, pBuf, iLen, 0, 0, 0);
    }
    if (iResult > 0)
    {
        if (iResult < iLen)
        {
            pBuf[iResult] = 0;
        }
    }
    return iResult;
}

// FUNCTION: 0x00224C50 SslControl
// forwards a control query to the socket; 'stat' (connection state) is 0 unless the socket answered for an open ssl / plain link
int SslControl(SslT *pSsl, int iSelect, int iValue, void *pValue)
{
    int iResult = -1;

    if (pSsl->iSock != 0)
    {
        iResult = BuddySockControl(pSsl->iSock, iSelect, iValue, pValue);
        if (iSelect == 0x73746174)
        {
            if (pSsl->iType != 1)
            {
                if (iResult <= 0)
                {
                    return iResult;
                }
                if (pSsl->iType == 0x14)
                {
                    return iResult;
                }
                if (pSsl->iType == 0x10)
                {
                    return iResult;
                }
            }
            iResult = 0;
        }
    }
    return iResult;
}

}
