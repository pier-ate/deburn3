// EA online SDK: ProtoSSL (ea7b), the SSL client: random byte source, hash wrappers, certificates, handshake and
// the socket object (.text 0x222EB0-0x224CA0, config/tu_split_eaonline.csv). Non-/GL C compiled as C++ with C
// linkage (tools/srcsets.py).
#include "eaonline/protossl.h"
#include "eaonline/cryptmd5.h"
#include <string.h>

extern "C" {

unsigned int NetTick(void);                       // 0x243210
void *DirtyMemAlloc(int iSize);                  // 0x1B9070 (game allocator)
void  OnlineFree(void *pMem);                    // 0x1FEDC0
void  BuddySockClose(int iSock);                 // 0x2209B0
int   BuddySockAccept(int iSock, const void *pAddr, int *pAddrLen);   // 0x220AD0

int   BuddySockCreate(int iFamily, int iType, int iProto);            // 0x220900
int   BuddySockSend(int iSock, const void *pData, int iLen, int iA, int iB, int iC);   // 0x220B90
int   BuddySockRecv(int iSock, void *pData, int iLen, int iA, int iB, int iC);          // 0x220C70
int   BuddySockControl(int iSock, int iSelect, void *pBuf, int iLen);                   // 0x220DF0 (memsets pBuf by iLen)
void *BuddyLookupCreate(const char *pName, int iTimeout);             // 0x221050
int   atoi(const char *pText);                                        // 0x243A41 (CRT)
int   SocketTextToAddr(void *pAddr, const char *pText);               // 0x214A30
int   BuddySockConnect(int iSock, const void *pAddr, int iAddrLen);   // 0x220A40

// ---- the module's tables, in the game's order (p4x: a native object keeps the source order) ----

// SSL certificate OID table (.rdata 0x370B78): id, byte count, prefix of the encoded OID; ends with id 0
typedef struct SslOidT
{
    int iId;
    int iLen;
    unsigned char aData[16];
} SslOidT;
static const SslOidT g_aSslOid[] =                                    // 0x370B78
{
    { 1, 3, { 0x55, 0x04, 0x06 } },                                                 // 2.5.4.6 country
    { 3, 3, { 0x55, 0x04, 0x07 } },                                                 // 2.5.4.7 city
    { 2, 3, { 0x55, 0x04, 0x08 } },                                                 // 2.5.4.8 state
    { 4, 3, { 0x55, 0x04, 0x0A } },                                                 // 2.5.4.10 organisation
    { 5, 3, { 0x55, 0x04, 0x0B } },                                                 // 2.5.4.11 unit
    { 6, 3, { 0x55, 0x04, 0x03 } },                                                 // 2.5.4.3 common name
    { 7, 9, { 0x2A, 0x86, 0x48, 0x86, 0xF7, 0x0D, 0x01, 0x01, 0x01 } },             // PKCS #1 rsaEncryption
    { 8, 9, { 0x2A, 0x86, 0x48, 0x86, 0xF7, 0x0D, 0x01, 0x01, 0x04 } },             // md5WithRSAEncryption
    { 9, 9, { 0x2A, 0x86, 0x48, 0x86, 0xF7, 0x0D, 0x01, 0x01, 0x05 } },             // sha1WithRSAEncryption
    { 0, 0, { 0 } }
};

// the one cipher spec offered in CLIENT-HELLO: SSL_CK_RC4_128_WITH_MD5 (.rdata 0x370C68)
static const unsigned char s_aSslCipher[3] = { 0x01, 0x00, 0x80 };

// the RSA moduli of the certificate authorities SslCertVerify trusts (.rdata 0x370C70, 0x370CF0, 0x370D70)
static const unsigned char s_aSslModOtg[128] =
{
#include "sslmodotg.inc"
};
static const unsigned char s_aSslModOtg3[128] =
{
#include "sslmodotg3.inc"
};
static const unsigned char s_aSslModRsa[125] =
{
#include "sslmodrsa.inc"
};

// one of these authorities: the issuer's names and its RSA key
typedef struct SslCaT
{
    const char *pCountry;           // +0x00 (0 = end of the table)
    const char *pState;             // +0x04
    const char *pCity;              // +0x08
    const char *pOrg;               // +0x0C
    const char *pUnit;              // +0x10 (not compared)
    const char *pCommon;            // +0x14
    const unsigned char *pMod;      // +0x18
    int iModLen;                    // +0x1C
    unsigned char aExp[4];          // +0x20
} SslCaT;                           // 0x24 bytes
static const SslCaT g_aSslCa[] =                                      // 0x370DF0
{
    { "US", "California", "Redwood City", "Electronic Arts, Inc.", "Online Technology Group", "OTG3 Certificate Authority",
      s_aSslModOtg3, 128, { 0, 0, 0, 3 } },
    { "US", "", "", "RSA Data Security, Inc.", "Secure Server Certification Authority", "",
      s_aSslModRsa, 125, { 0, 1, 0, 1 } },
    { "US", "California", "Redwood City", "Electronic Arts, Inc.", "Online Technology Group", "OTG Certificate Authority",
      s_aSslModOtg, 128, { 0, 1, 0, 1 } },
    { 0, 0, 0, 0, 0, 0, 0, 0, { 0 } }
};

// (p4x) 0x41D110: 64 bytes in front of the pool that nothing in the game reads: public data nobody uses, name and type
// unknown (this object's or the one before it, eaonline_222e60.cpp)
extern int g_aSslUnused[16];
int g_aSslUnused[16] = { 0 };
unsigned int g_aEaSeed[4] = { 0 };     // 0x41D150 entropy pool: first rand, rand sum, call count, stack sum (also the cipher key)

// FUNCTION: 0x00222EB0 EaRandomBytes
// mixes the pool, then (pData != 0) keys pState from it and fills pData with the cipher's output.
// Parameter order from the game (ea16e): Init(arg3, ..), Apply(arg3, arg1, arg2), the test is on arg1; the caller
// 0x2247CC passes (pRec->aMaster, n, state), SslReset (0, 0, &aStream). ea20e: the loop adds into the global
// itself (VC keeps it in ECX); a uSum local moved the ESI/EDI pushes (29 -> MATCH)
void EaRandomBytes(unsigned char *pData, int iLen, EaArc4T *pState)
{
    int i;

    if (g_aEaSeed[0] == 0)
    {
        g_aEaSeed[0] = NetTick();
    }
    g_aEaSeed[1] += NetTick();
    g_aEaSeed[2]++;
    for (i = 0; i < 32; i++)
    {
        g_aEaSeed[3] += (&i)[i];    // adds stack garbage on purpose: the pool's entropy
    }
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
        pRec->iKeyLen = 0;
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

// FUNCTION: 0x00223070 SslRecBuild
// builds one outgoing record in pRec->aOut: header, (MAC at aOut+4 when a cipher is set), payload, block padding.
// ea19e: the if / else + iResult gives the game's stack params; ea20e: the header size is set in iEnd (EBX) and
// copied to iHdr before the memcpy (the game's `lea eax,[ebx+ebp]` saved for the MAC), which moves pSsl to EAX;
// iBody = iEnd - 4 before the second cipher test (229 -> 162 -> MATCH)
static int SslRecBuild(SslT *pSsl, const unsigned char *pData, int iLen)
{
    SslRecT *pRec = pSsl->pRec;
    int iStart;
    int iHdr;
    int iEnd;
    int iBody;
    int iResult;
    CryptMd5T Ctx;
    unsigned char aSeq[4];

    if ((iLen < 1) || (iLen > 0x3E80))
    {
        iResult = -1;
    }
    else
    {
        iEnd = 4;
        iStart = 4;
        if (pRec->iCipherLen > 0)
        {
            iEnd = 0x14;
        }
        iHdr = iEnd;
        memcpy(pRec->aOut + iHdr, pData, iLen);
        iEnd += iLen;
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
            CryptMd5Update(&Ctx, &pRec->aOut[iHdr], iEnd - iHdr);
            CryptMd5Update(&Ctx, aSeq, 4);
            CryptMd5Final(&Ctx, (char *)(pRec->aOut + 4), 16);
        }
        iBody = iEnd - 4;
        if (pRec->iCipherLen > 0)
        {
            EaArc4Apply(&pRec->aStreamOut, pRec->aOut + 4, iBody);
        }
        if (iLen > 0)
        {
            iStart = 3;
            pRec->aOut[3] = (unsigned char)iLen;
        }
        iStart--;
        pRec->aOut[iStart] = (unsigned char)iBody;
        iStart--;
        pRec->aOut[iStart] = (unsigned char)(iBody >> 8);
        if (iLen == 0)
        {
            pRec->aOut[iStart] |= 0x80;
        }
        pRec->iOutEnd = iEnd;
        pRec->iRecords++;
        pRec->iOutPos = iStart;
        iResult = 0;
    }
    return iResult;
}

// FUNCTION: 0x00223240 SslRecParse (k1s 41 -> MATCH: `pData += (*pData > 0x7F) ? 2 : 3` through pData itself, the length as
// iRdEnd - (pData - aIn), `iLen - 16` written at each use. Earlier notes: register allocation and the order of the iRdEnd load / push ebp, edi; the game computes aIn first (lea edi) then adds the 2 / 3 header (sbb idiom); tried: if/else, 3 - (a > 0x7F), ternary; best score 41)
// checks and decrypts the record in pRec->aIn; returns its payload (0 on a bad MAC)
static unsigned char *SslRecParse(SslT *pSsl)
{
    SslRecT *pRec = pSsl->pRec;
    unsigned char *pData = pRec->aIn;
    int iLen;
    CryptMd5T Ctx;
    unsigned char aSeq[4];
    unsigned char aDigest[16];

    pData += (*pData > 0x7F) ? 2 : 3;
    iLen = pRec->iRdEnd - (int)(pData - pRec->aIn);
    if (pRec->iMacLen > 0)
    {
        EaArc4Apply(&pRec->aStream, pData, iLen);
        aSeq[0] = (unsigned char)(pRec->iSeqIn >> 24);
        aSeq[1] = (unsigned char)(pRec->iSeqIn >> 16);
        aSeq[2] = (unsigned char)((unsigned)pRec->iSeqIn >> 8);
        aSeq[3] = (unsigned char)pRec->iSeqIn;
        CryptMd5Init(&Ctx);
        CryptMd5Update(&Ctx, pRec->aMacSecret, pRec->iMacLen);
        CryptMd5Update(&Ctx, pData + 16, iLen - 16);
        CryptMd5Update(&Ctx, aSeq, 4);
        CryptMd5Final(&Ctx, (char *)aDigest, 16);
        if (memcmp(aDigest, pData, 16) != 0)
        {
            pData = 0;
        }
        else
        {
            pData += 16;
            pRec->iRdEnd = iLen - 16;
            pRec->iRdPos = iLen - 16;
        }
    }
    pRec->iSeqIn++;
    return pData;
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

// FUNCTION: 0x002233D0 _SslCaDecrypt
// decrypts the signature pSig with the authority's public key; pOut = the last iOutLen bytes of the block
static void SslCaDecrypt(const SslCaT *pCa, const unsigned char *pSig, int iSigLen, unsigned char *pOut, int iOutLen)
{
    EaRsaT Rsa;

    EaRsaSetKey(&Rsa, pCa->pMod, pCa->iModLen, pCa->aExp, 4);
    EaMemCopy(&Rsa, pSig, iSigLen);
    EaRsaPublic(&Rsa);
    memcpy(pOut, Rsa.aBlock + (iSigLen & ~1) - iOutLen, iOutLen);
}

// FUNCTION: 0x00223440 _SslAsnHead
// reads one ASN.1 tag and length; returns the place of the content, 0 at the end of the data.
// __inline: VC expands only the call without pType (the version element), as in the game
static __inline const unsigned char *SslAsnHead(const unsigned char *pData, const unsigned char *pLast, int *pType, int *pSize)
{
    unsigned int uSize;
    int iCount;

    if (pSize != 0)
    {
        *pSize = 0;
    }
    if (pType != 0)
    {
        *pType = 0;
    }
    if (pData == 0)             // matching: two returns (26 as one condition)
    {
        return 0;
    }
    if (pData == pLast)
    {
        return 0;
    }
    if (pType != 0)
    {
        *pType = *pData;
    }
    if (++pData == pLast)
    {
        return 0;
    }
    uSize = *pData++;
    if (uSize > 0x7F)
    {
        iCount = uSize & 0x7F;
        for (uSize = 0; iCount > 0; --iCount)
        {
            if (pData == pLast)
            {
                return 0;
            }
            uSize = (uSize << 8) | *pData++;
        }
    }
    if (pSize != 0)
    {
        *pSize = uSize;
    }
    return pData;
}

// FUNCTION: 0x002234B0 SslOidFind (k1s 18 -> MATCH: the id in a result variable, `break`, one return.
// Earlier notes: register allocation: game ebx = index / ebp = iLen / edx = entry, ours ebx = iLen / edx = index / eax = entry; tried: declaration order of i / pOid; ea16e: direct g_aSslOid[i] indexing in do / for / `++i` forms (18-36), a 300-s permuter run (18); ea22e: the table as a TU `static const` folds a top-tested for loop's first test (18 instead of 36) but moves no register, unsigned i, one `&&` test, break + `return tbl[i].iId` (43); best score 18)
int SslOidFind(const unsigned char *pData, int iLen)
{
    int i = 0;
    int iId = 0;

    do
    {
        if ((iLen >= g_aSslOid[i].iLen) && (memcmp(pData, g_aSslOid[i].aData, g_aSslOid[i].iLen) == 0))
        {
            iId = g_aSslOid[i].iId;
            break;
        }
        i++;
    } while (g_aSslOid[i].iId != 0);
    return iId;
}

// a name or date of iLen bytes into a buffer of iSize bytes, always terminated
static __inline void SslCopyText(char *pDst, int iSize, const unsigned char *pSrc, int iLen)
{
    // matching: the outer test is known at every call; it turns the base / index order of two copies (2 without it)
    if (iSize > 0)
    {
        while ((iLen > 0) && (iSize > 1))
        {
            *pDst++ = (char)*pSrc++;
            --iSize;
            --iLen;
        }
        if (iSize > 0)
        {
            *pDst = '\0';
        }
    }
}

// one name element (tags 0x13 / 0x14) of the kind iObj into its field
#define SSL_NAME(Name)                                                      \
    if (iObj == 1)                                                          \
    {                                                                       \
        SslCopyText((Name).aCountry, sizeof((Name).aCountry), pData, iLen);\
    }                                                                       \
    else if (iObj == 2)                                                     \
    {                                                                       \
        SslCopyText((Name).aState, sizeof((Name).aState), pData, iLen);    \
    }                                                                       \
    else if (iObj == 3)                                                     \
    {                                                                       \
        SslCopyText((Name).aCity, sizeof((Name).aCity), pData, iLen);      \
    }                                                                       \
    else if (iObj == 4)                                                     \
    {                                                                       \
        SslCopyText((Name).aOrg, sizeof((Name).aOrg), pData, iLen);        \
    }                                                                       \
    else if (iObj == 5)                                                     \
    {                                                                       \
        SslCopyText((Name).aUnit, sizeof((Name).aUnit), pData, iLen);      \
    }                                                                       \
    else if (iObj == 6)                                                     \
    {                                                                       \
        SslCopyText((Name).aCommon, sizeof((Name).aCommon), pData, iLen);  \
    }

// FUNCTION: 0x00223500 SslCertVerify
// parses the X.509 certificate pData into pCert and checks it: the subject must be the host pSsl was connected to and
// the issuer one of g_aSslCa, whose key must decrypt the signature to the hash of the certificate's body.
// Returns 0, or -1 .. -27 for the step that failed
int SslCertVerify(SslT *pSsl, SslCertT *pCert, const unsigned char *pData, int iLen)
{
    const unsigned char *pLast;     // the end of the certificate
    const unsigned char *pInfo;     // the signed part, with its header
    const unsigned char *pInfoLast;
    const unsigned char *pAlgLast;
    const unsigned char *pNameLast;
    const unsigned char *pEnd;
    const SslCaT *pCa;
    int iInfoLen;
    int iType;
    int iObj;
    int iHashLen;
    unsigned char aHash[20];
    unsigned char aSign[20];

    pLast = pData + iLen;
    memset(pCert, 0, sizeof(*pCert));

    // pData walks from here on, iLen is the content length of the element it stands on
    pData = SslAsnHead(pData, pLast, &iType, &iLen);
    if ((pData == 0) || (iType != 0x30))
    {
        return -1;
    }
    pInfo = pData;
    pData = SslAsnHead(pData, pLast, &iType, &iLen);
    if ((pData == 0) || (iType != 0x30))
    {
        return -2;
    }
    iInfoLen = iLen + 4;
    pInfoLast = pData + iLen;
    // the optional version element
    if (*pData != 0x02)
    {
        pData = SslAsnHead(pData, pLast, 0, &iLen);
        if (pData == 0)
        {
            return -3;
        }
        pData += iLen;
    }
    // serial number
    pData = SslAsnHead(pData, pInfoLast, &iType, &iLen);
    if ((pData == 0) || (iLen < 0) || (iLen > sizeof(pCert->aSerial)))
    {
        return -4;
    }
    pCert->iSerialLen = iLen;
    memcpy(pCert->aSerial, pData, iLen);
    pData += iLen;
    // signature algorithm
    pData = SslAsnHead(pData, pInfoLast, &iType, &iLen);
    if ((pData == 0) || (iType != 0x30))
    {
        return -5;
    }
    pAlgLast = pData + iLen;
    pData = SslAsnHead(pData, pInfoLast, &iType, &iLen);
    if ((pData == 0) || (iType != 0x06))
    {
        return -6;
    }
    pCert->iSigType = SslOidFind(pData, iLen);
    if (pCert->iSigType == 0)
    {
        return -7;
    }
    // issuer
    pData = SslAsnHead(pAlgLast, pInfoLast, &iType, &iLen);
    if ((pData == 0) || (iType != 0x30))
    {
        return -8;
    }
    pEnd = pData + iLen;            // matching: not the subject's variable (5 with it)
    iObj = 0;
    while ((pData = SslAsnHead(pData, pEnd, &iType, &iLen)) != 0)
    {
        if ((iType == 0x30) || (iType == 0x31))
        {
            continue;       // step into the set / sequence
        }
        if (iType == 0x06)
        {
            iObj = SslOidFind(pData, iLen);
        }
        else if ((iType == 0x13) || (iType == 0x14))
        {
            SSL_NAME(pCert->Issuer)
            iObj = 0;
        }
        pData += iLen;
    }
    // validity
    pData = SslAsnHead(pEnd, pLast, &iType, &iLen);
    if ((pData == 0) || (iType != 0x30))
    {
        return -9;
    }
    pData = SslAsnHead(pData, pLast, &iType, &iLen);
    if ((pData == 0) || (iType != 0x17))
    {
        return -10;
    }
    SslCopyText(pCert->aFrom, sizeof(pCert->aFrom), pData, iLen);
    pData += iLen;
    pData = SslAsnHead(pData, pLast, &iType, &iLen);
    if ((pData == 0) || (iType != 0x17))
    {
        return -11;
    }
    SslCopyText(pCert->aTill, sizeof(pCert->aTill), pData, iLen);
    pData += iLen;
    // subject
    pData = SslAsnHead(pData, pLast, &iType, &iLen);
    if ((pData == 0) || (iType != 0x30))
    {
        return -12;
    }
    pNameLast = pData + iLen;
    iObj = 0;
    while ((pData = SslAsnHead(pData, pNameLast, &iType, &iLen)) != 0)
    {
        if ((iType == 0x30) || (iType == 0x31))
        {
            continue;
        }
        if (iType == 0x06)
        {
            iObj = SslOidFind(pData, iLen);
        }
        else if ((iType == 0x13) || (iType == 0x14))
        {
            SSL_NAME(pCert->Subject)
            iObj = 0;
        }
        pData += iLen;
    }
    // public key
    pData = SslAsnHead(pNameLast, pLast, &iType, &iLen);
    if ((pData == 0) || (iType != 0x30))
    {
        return -13;
    }
    pData = SslAsnHead(pData, pLast, &iType, &iLen);
    if ((pData == 0) || (iType != 0x30))
    {
        return -14;
    }
    pEnd = pData + iLen;
    pData = SslAsnHead(pData, pEnd, &iType, &iLen);
    if ((pData == 0) || (iType != 0x06))
    {
        return -15;
    }
    pCert->iKeyType = SslOidFind(pData, iLen);
    pData = SslAsnHead(pEnd, pLast, &iType, &iLen);
    if ((pData == 0) || (iType != 0x03) || (iLen < 1) || (iLen > sizeof(pCert->aKey)))
    {
        return -16;
    }
    pCert->iKeyLen = iLen - 1;
    memcpy(pCert->aKey, pData + 1, iLen - 1);
    // the signature behind the signed part (the game ends this header at the signature algorithm's end)
    pData = SslAsnHead(pInfoLast, pAlgLast, &iType, &iLen);
    if ((pData == 0) || (iType != 0x30))
    {
        return -18;
    }
    pEnd = pData + iLen;
    pData = SslAsnHead(pData, pEnd, &iType, &iLen);
    if ((pData == 0) || (iType != 0x06))
    {
        return -19;
    }
    pCert->iSigType = SslOidFind(pData, iLen);
    pData = SslAsnHead(pEnd, pLast, &iType, &iLen);
    if ((pData == 0) || (iType != 0x03) || (iLen - 1 < 0) || (iLen - 1 > sizeof(pCert->aSig)))
    {
        return -20;
    }
    pCert->iSigLen = iLen - 1;
    memcpy(pCert->aSig, pData + 1, iLen - 1);
    // an RSA key: modulus and exponent
    if (pCert->iKeyType == 7)
    {
        pData = SslAsnHead(pCert->aKey, pCert->aKey + pCert->iKeyLen, &iType, &iLen);
        if ((pData == 0) || (iType != 0x30))
        {
            return -21;
        }
        pData = SslAsnHead(pData, pCert->aKey + pCert->iKeyLen, &iType, &iLen);
        if ((pData == 0) || (iType != 0x02) || (iLen < 4) || (iLen > sizeof(pCert->aMod)))
        {
            return -22;
        }
        if (*pData == 0)
        {
            pCert->iModLen = iLen - 1;
            memcpy(pCert->aMod, pData + 1, iLen - 1);
        }
        else
        {
            pCert->iModLen = iLen;
            memcpy(pCert->aMod, pData, iLen);
        }
        pData += iLen;
        pData = SslAsnHead(pData, pCert->aKey + pCert->iKeyLen, &iType, &iLen);
        if ((pData == 0) || (iType != 0x02) || (iLen < 1) || (iLen > sizeof(pCert->aExp)))
        {
            return -23;
        }
        if (*pData == 0)
        {
            pCert->iExpLen = iLen - 1;
            memcpy(pCert->aExp, pData + 1, iLen - 1);
        }
        else
        {
            pCert->iExpLen = iLen;
            memcpy(pCert->aExp, pData, iLen);
        }
    }
    // the certificate must be the host's
    if (strcmp(pSsl->aName, pCert->Subject.aCommon) != 0)
    {
        return -24;
    }
    // the issuer must be known
    for (pCa = g_aSslCa; pCa->pCountry != 0; ++pCa)
    {
        if ((strcmp(pCa->pCountry, pCert->Issuer.aCountry) == 0) && (strcmp(pCa->pState, pCert->Issuer.aState) == 0) &&
            (strcmp(pCa->pCity, pCert->Issuer.aCity) == 0) && (strcmp(pCa->pOrg, pCert->Issuer.aOrg) == 0) &&
            (strcmp(pCa->pCommon, pCert->Issuer.aCommon) == 0))
        {
            break;
        }
    }
    if (pCa->pCountry == 0)
    {
        return -25;
    }
    if (pCa->iModLen != pCert->iSigLen)
    {
        return -26;
    }
    switch (pCert->iSigType)
    {
    case 8:
        EaMd5Hash(pInfo, iInfoLen, (char *)aHash);
        iHashLen = 16;
        break;
    case 9:
        EaSha1Hash(pInfo, iInfoLen, aHash);
        iHashLen = 20;
        break;
    default:                    // (the game's behaviour: an unknown signature kind compares no bytes and passes)
        iHashLen = 0;
        break;
    }
    SslCaDecrypt(pCa, pCert->aSig, pCert->iSigLen, aSign, iHashLen);
    return (memcmp(aHash, aSign, iHashLen) == 0) ? 0 : -27;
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
        pHost = "";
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

// FUNCTION: 0x00224400 SslUpdate (k4s 4 -> MATCH: the SERVER-HELLO lengths are one struct, see Hello; three ints: two slots exchanged. The message buffer shares one object with the RSA state, see Work)
// one step of the connection: pumps the pending record out and the next record in, then advances the state:
// 1 lookup, 2 connect, 3 wait for the socket, then the SSL2 handshake: 10 CLIENT-HELLO, 11 SERVER-HELLO,
// 12 CLIENT-MASTER-KEY, 13 SERVER-VERIFY, 14 CLIENT-FINISHED, 15 SERVER-FINISHED, 16 open (0x14 = plain socket)
void SslUpdate(SslT *pSsl)
{
    SslRecT *pRec = pSsl->pRec;
    int iResult;
    unsigned char *pMsg;
    unsigned char *pData;
    // the lengths in the SERVER-HELLO; one struct, which fixes their frame slots
    struct
    {
        int iCipherLen;
        int iConnIdLen;
        int iCertLen;
    } Hello;
    CryptMd5T Ctx;
    // the outgoing handshake message and the RSA state are one object: stores into the message then reload
    // pRec's fields, as the address of the whole escapes with &Work.Rsa (two separate locals: 144, this: 97)
    struct
    {
        unsigned char aMsg[0x400];
        EaRsaT Rsa;
    } Work;

    if (pSsl->iSock != 0 && pSsl->iType >= 10 && pSsl->iType <= 0x10)
    {
        if (pRec->iOutPos < pRec->iOutEnd)
        {
            iResult = BuddySockSend(pSsl->iSock, pRec->aOut + pRec->iOutPos, pRec->iOutEnd - pRec->iOutPos, 0, 0, 0);
            if (iResult > 0)
            {
                pRec->iOutPos += iResult;
            }
            if (pRec->iOutPos == pRec->iOutEnd)
            {
                pRec->iOutEnd = 0;
                pRec->iOutPos = 0;
            }
        }
        if (pRec->iRdEnd < 4)
        {
            iResult = BuddySockRecv(pSsl->iSock, pRec->aIn + pRec->iRdEnd, 4 - pRec->iRdEnd, 0, 0, 0);
            if (iResult > 0)
            {
                pRec->iRdEnd += iResult;
                pRec->iRdPos = pRec->iRdEnd;
            }
            if (iResult < 0)
            {
                pSsl->iFlag = 1;
            }
        }
        if (pRec->iRdEnd == 4)
        {
            pRec->iRdEnd = (pRec->aIn[0] << 8) | pRec->aIn[1];
            if (pRec->iRdEnd < 0x8000)
            {
                pRec->iRdEnd = (pRec->iRdEnd & 0x3FFF) + pRec->aIn[2] + 3;
            }
            else
            {
                pRec->iRdEnd = (pRec->iRdEnd & 0x7FFF) + 2;
            }
        }
        if (pRec->iRdPos < pRec->iRdEnd)
        {
            iResult = BuddySockRecv(pSsl->iSock, pRec->aIn + pRec->iRdPos, pRec->iRdEnd - pRec->iRdPos, 0, 0, 0);
            if (iResult > 0)
            {
                pRec->iRdPos += iResult;
            }
            if (iResult < 0)
            {
                pSsl->iFlag = 1;
            }
        }
    }
    if (pSsl->iType == 1)
    {
        if (pSsl->pObj->pfnDone(pSsl->pObj) != 0)
        {
            if (pSsl->pObj->uAddr == 0)
            {
                pSsl->iType = 0x1001;
            }
            else
            {
                unsigned int uAddr;

                pSsl->iType = 2;
                uAddr = pSsl->pObj->uAddr;
                pSsl->aAddr[7] = (unsigned char)uAddr;
                uAddr >>= 8;
                pSsl->aAddr[6] = (unsigned char)uAddr;
                uAddr >>= 8;
                pSsl->aAddr[5] = (unsigned char)uAddr;
                uAddr >>= 8;
                pSsl->aAddr[4] = (unsigned char)uAddr;
            }
            pSsl->pObj->pfnRelease(pSsl->pObj);
            pSsl->pObj = 0;
        }
    }
    if (pSsl->iType == 2)
    {
        BuddySockConnect(pSsl->iSock, pSsl->aAddr, 0x10);
        pSsl->iType = 3;
    }
    if (pSsl->iType == 3)
    {
        iResult = BuddySockControl(pSsl->iSock, 0x73746174, 0, 0);
        if (iResult > 0)
        {
            pSsl->iType = (pRec != 0) ? 10 : 0x14;
            pSsl->iFlag = 0;
        }
        if (iResult < 0)
        {
            pSsl->iType = 0x1002;
            pSsl->iFlag = 1;
        }
    }
    if (pSsl->iType == 10)
    {
        // CLIENT-HELLO: version 2, one cipher spec, no session id, the challenge
        pMsg = Work.aMsg;
        memset(pMsg, 0, 10);
        pMsg[0] = 1;
        pMsg[1] = 0;
        pMsg[2] = 2;
        pMsg[3] = 0;
        pMsg[4] = 3;
        pMsg[5] = 0;
        pMsg[6] = 0;
        memcpy(pMsg + 9, s_aSslCipher, 3);
        pMsg[7] = (unsigned char)(pRec->iIdLen >> 8);
        pMsg[8] = (unsigned char)pRec->iIdLen;
        memcpy(pMsg + 12, pRec->aId, pRec->iIdLen);
        SslRecBuild(pSsl, pMsg, pRec->iIdLen + 12);
        pSsl->iType = 11;
    }
    if (pSsl->iType == 11)
    {
        if (pRec->iRdPos == pRec->iRdEnd)
        {
            if (pRec->iRdEnd > 4)
            {
                // SERVER-HELLO: certificate, cipher specs, connection id
                pMsg = SslRecParse(pSsl);
                Hello.iCertLen = (pMsg[5] << 8) | pMsg[6];
                Hello.iCipherLen = (pMsg[7] << 8) | pMsg[8];
                Hello.iConnIdLen = (pMsg[9] << 8) | pMsg[10];
                pData = pMsg + 11;
                if (SslCertVerify(pSsl, &pRec->Cert, pData, Hello.iCertLen) < 0)
                {
                    pSsl->iType = 0x1003;
                }
                else
                {
                    pData += Hello.iCertLen;
                    memcpy(pRec->aCipher, pData, 3);
                    pRec->iConnIdLen = Hello.iConnIdLen;
                    memcpy(pRec->aConnId, pData + Hello.iCipherLen, Hello.iConnIdLen);
                    pSsl->iType = 12;
                    pRec->iRdEnd = 0;
                    pRec->iRdPos = 0;
                }
            }
        }
    }
    if (pSsl->iType == 12)
    {
        // CLIENT-MASTER-KEY: a random master key, the read key from it, the key sent RSA-encrypted
        pRec->iKeyLen = pRec->aCipher[2] >> 3;
        EaRandomBytes(pRec->aMaster, pRec->iKeyLen, &pRec->aStream);
        CryptMd5Init(&Ctx);
        CryptMd5Update(&Ctx, pRec->aMaster, pRec->iKeyLen);
        CryptMd5Update(&Ctx, (const unsigned char *)"0", -1);
        CryptMd5Update(&Ctx, pRec->aId, pRec->iIdLen);
        CryptMd5Update(&Ctx, pRec->aConnId, pRec->iConnIdLen);
        pRec->iMacLen = 16;
        CryptMd5Final(&Ctx, (char *)pRec->aMacSecret, 16);
        EaArc4Init(&pRec->aStream, pRec->aMacSecret, pRec->iMacLen, 1);
        EaRsaSetKey(&Work.Rsa, pRec->Cert.aMod, pRec->Cert.iModLen, pRec->Cert.aExp, pRec->Cert.iExpLen);
        EaRsaPad(&Work.Rsa, pRec->aMaster, pRec->iKeyLen);
        EaRsaPublic(&Work.Rsa);
        pMsg = Work.aMsg;
        memset(pMsg, 0, 11);
        pMsg[0] = 2;
        pMsg[1] = pRec->aCipher[0];
        pMsg[2] = pRec->aCipher[1];
        pMsg[3] = pRec->aCipher[2];
        pMsg[6] = (unsigned char)(pRec->Cert.iModLen >> 8);
        pMsg[7] = (unsigned char)pRec->Cert.iModLen;
        memcpy(pMsg + 10, Work.Rsa.aBlock, pRec->Cert.iModLen);
        SslRecBuild(pSsl, pMsg, pRec->Cert.iModLen + 10);
        pSsl->iType = 13;
    }
    if (pSsl->iType == 13)
    {
        // SERVER-VERIFY (not checked)
        if (pRec->iRdPos == pRec->iRdEnd)
        {
            if (pRec->iRdEnd > 4)
            {
                SslRecParse(pSsl);
                pSsl->iType = 14;
                pRec->iRdEnd = 0;
                pRec->iRdPos = 0;
            }
        }
    }
    if (pSsl->iType == 14)
    {
        // CLIENT-FINISHED: the write key, then the connection id back
        CryptMd5Init(&Ctx);
        CryptMd5Update(&Ctx, pRec->aMaster, pRec->iKeyLen);
        CryptMd5Update(&Ctx, (const unsigned char *)"1", -1);
        CryptMd5Update(&Ctx, pRec->aId, pRec->iIdLen);
        CryptMd5Update(&Ctx, pRec->aConnId, pRec->iConnIdLen);
        pRec->iCipherLen = 16;
        CryptMd5Final(&Ctx, (char *)pRec->aCipherKey, 16);
        EaArc4Init(&pRec->aStreamOut, pRec->aCipherKey, pRec->iCipherLen, 1);
        Work.aMsg[0] = 3;
        memcpy(Work.aMsg + 1, pRec->aConnId, pRec->iConnIdLen);
        SslRecBuild(pSsl, Work.aMsg, pRec->iConnIdLen + 1);
        pSsl->iType = 15;
    }
    if (pSsl->iType == 15)
    {
        // SERVER-FINISHED (not checked)
        if (pRec->iRdPos == pRec->iRdEnd)
        {
            if (pRec->iRdEnd > 4)
            {
                SslRecParse(pSsl);
                pRec->iRdEnd = 0;
                pRec->iRdPos = 0;
                pSsl->iType = 0x10;
            }
        }
    }
}

// FUNCTION: 0x00224AC0 SslSend
// ea19e: the build result goes through iResult, which keeps it in EAX and pRec hoisted in EBP (77 -> 1); ea20e: MATCH
// once SslRecBuild 0x223070 takes pSsl in EAX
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
            iResult = SslRecBuild(pSsl, (const unsigned char *)pData, iLen);
            if (iResult >= 0)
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
int SslControl(SslT *pSsl, int iSelect, void *pBuf, int iLen)
{
    int iResult = -1;

    if (pSsl->iSock != 0)
    {
        iResult = BuddySockControl(pSsl->iSock, iSelect, pBuf, iLen);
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
