// EA online SDK: small helpers of the secure transport (.text 0x2262E0-0x226500, config/tu_split_eaonline.csv ea21):
// a connection's optional packet security (two stream ciphers keyed from one 32 byte secret, and a trailing 8 byte
// MD5 check) and a thunk. Each is called from 0x221630 / 0x221B40 / 0x221D90 / 0x2215D0 / 0x21EBD0.
// Non-/GL C compiled as C++ with C linkage (tools/srcsets.py; see src/eaonline/tagfield.cpp).
#include "eaonline/eaonline_2262e0.h"
#include "eaonline/cryptmd5.h"
#include <string.h>   // memcmp: an intrinsic under /O2

extern "C" {

// stream cipher at 0x226970 (init) / 0x226AD0 (apply): another copy of the CryptArc4 pair (0x222820 / 0x222920)
void EaCipherInit(EaCipherT *pState, const unsigned char *pKey, int iKeyLen, int iIter);   // 0x226970
void EaCipherApply(EaCipherT *pState, unsigned char *pData, int iLen);                     // 0x226AD0
void *BuddyLookupCreate(int iA, int iB);                                                   // 0x221050

// FUNCTION: 0x002262E0 _EaLookupCreate
void *EaLookupCreate(int iA, int iB)
{
    return BuddyLookupCreate(iA, iB);
}

// FUNCTION: 0x002262F0 _EaSecretGet
int EaSecretGet(const EaSecretT *pSecret, EaSecretHalfAT *pHalfA, EaSecretHalfBT *pHalfB)
{
    if (pHalfA)
        *pHalfA = pSecret->halfA;
    if (pHalfB)
        *pHalfB = pSecret->halfB;
    return 1;
}

// FUNCTION: 0x00226330 _EaSecInit
int EaSecInit(EaSecT *pSec, const unsigned char *pKey)
{
    pSec->bSecure = 0;
    if (pKey)
    {
        pSec->bSecure = 1;
        pSec->bReady = 0;
        EaCipherInit(&pSec->cipherOut, pKey, 16, -1);
        EaCipherInit(&pSec->cipherIn, pKey + 16, 16, -1);
    }
    return pSec->bSecure;
}

// FUNCTION: 0x00226380 _EaSecEncrypt
void EaSecEncrypt(EaSecT *pSec, unsigned char *pData, int iLen)
{
    if (pSec->bSecure)
    {
        EaCipherApply(&pSec->cipherIn, pData, iLen);
        pSec->bReady = 1;
    }
}

// FUNCTION: 0x002263B0 _EaSecCheck
int EaSecCheck(EaSecT *pSec, const unsigned char *pData, int iLen)
{
    CryptMd5T md5;
    unsigned char aDigest[16];

    if (pSec->bSecure && pSec->bReady)
    {
        if (iLen < 8)
            return -1;
        CryptMd5Init(&md5);
        CryptMd5Update(&md5, pData, iLen - 8);
        CryptMd5Final(&md5, (char *)aDigest, 16);
        return memcmp(pData + iLen - 8, aDigest, 8) == 0 ? 0 : -2;
    }
    return 0;
}

// FUNCTION: 0x00226430 _EaSecPayloadLen
int EaSecPayloadLen(const EaSecT *pSec, int iLen)
{
    if (pSec->bSecure && pSec->bReady && iLen >= 8)
        iLen -= 8;
    return iLen;
}

// FUNCTION: 0x00226460 _EaSecPacketLen
int EaSecPacketLen(const EaSecT *pSec, int iLen)
{
    if (pSec->bSecure)
        iLen += 8;
    return iLen;
}

// FUNCTION: 0x00226480 _EaSecSign
int EaSecSign(EaSecT *pSec, unsigned char *pData, int iLen)
{
    CryptMd5T md5;
    int iPayload = iLen - 8;

    if (pSec->bSecure)
    {
        if (iPayload < 0)
            return -1;
        CryptMd5Init(&md5);
        CryptMd5Update(&md5, pData, iPayload);
        CryptMd5Final(&md5, (char *)pData + iPayload, 8);
    }
    return 0;
}

// FUNCTION: 0x002264E0 _EaSecDecrypt
void EaSecDecrypt(EaSecT *pSec, unsigned char *pData, int iLen)
{
    if (pSec->bSecure)
        EaCipherApply(&pSec->cipherOut, pData, iLen);
}

}
