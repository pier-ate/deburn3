// EA online SDK: small helpers of the secure transport:
// a connection's optional packet security (two RC4 ciphers, one per direction, keyed from one 32 byte secret, and a trailing
// 8 byte MD5 check) for ProtoAries, and EaLookupCreate, which BuddyClientConnect calls for the server's address. Packets are
// signed first, then enciphered.
// C code, compiled without /GL (see tagfield.cpp).
#include "eaonline/packetsecurity.h"
#include "eaonline/cryptmd5.h"
#include "eaonline/buddyclient.h"   // BuddyLookupCreate 0x221050
#include <string.h>   // memcmp: an intrinsic under /O2

extern "C" {

// looks up a host name; nothing to do with the packet security
// FUNCTION: 0x002262E0 _EaLookupCreate
struct BuddyLookupT *EaLookupCreate(const char *pName, int iTimeoutMs)
{
    return BuddyLookupCreate(pName, iTimeoutMs);
}

// splits what the server sent for '@tic': the first 32 bytes are the key, the other 52 the ticket, which the
// next connection sends first ('?tic') so that the server knows the key too
// FUNCTION: 0x002262F0 _EaSecretGet
int EaSecretGet(const EaSecretT *pSecret, EaSecretHalfAT *pHalfA, EaSecretHalfBT *pHalfB)
{
    if (pHalfA)
        *pHalfA = pSecret->halfA;
    if (pHalfB)
        *pHalfB = pSecret->halfB;
    return 1;
}

// turns the security on with the 32 bytes at pKey (16 for each direction), or off with 0. The cipher, EaArc4 (cryptrsa.cpp),
// is the ordinary RC4; CryptArc4 (cryptarc4.cpp) is another one
// FUNCTION: 0x00226330 _EaSecInit
int EaSecInit(EaSecT *pSec, const unsigned char *pKey)
{
    pSec->bSecure = 0;
    if (pKey)
    {
        pSec->bSecure = 1;
        pSec->bReady = 0;
        EaArc4Init(&pSec->cipherOut, pKey, 16, -1);
        EaArc4Init(&pSec->cipherIn, pKey + 16, 16, -1);
    }
    return pSec->bSecure;
}

// deciphers received bytes
// FUNCTION: 0x00226380 _EaSecDecrypt
void EaSecDecrypt(EaSecT *pSec, unsigned char *pData, int iLen)
{
    if (pSec->bSecure)
    {
        EaArc4Apply(&pSec->cipherIn, pData, iLen);
        pSec->bReady = 1;
    }
}

// checks a received packet's last 8 bytes against the MD5 of the rest: 0 right, -1 too short, -2 wrong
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

// writes the MD5's first 8 bytes to the end of a packet of iLen bytes (EaSecPacketLen made room for them)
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

// enciphers a packet to be sent
// FUNCTION: 0x002264E0 _EaSecEncrypt
void EaSecEncrypt(EaSecT *pSec, unsigned char *pData, int iLen)
{
    if (pSec->bSecure)
        EaArc4Apply(&pSec->cipherOut, pData, iLen);
}

}
