// EA online SDK: crypto helpers (ea7b): RC4-style stream cipher with an iterated key schedule, SHA-1,
// big-number helpers on 16-bit digits and the RSA public-key operation with PKCS#1 type 2 padding
// (.text 0x226970-0x227700, config/tu_split_eaonline.csv). Non-/GL C (tools/srcsets.py).
// 0x226970 / 0x226AD0 are also the cipher pair of eaonline_2262e0.cpp's EaSec* (ea8e unified the names).
#ifndef EAONLINE_CRYPTRSA_H
#define EAONLINE_CRYPTRSA_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct EaArc4T
{
    unsigned char ucX;              // +0x00
    unsigned char ucY;              // +0x01
    unsigned char aState[256];      // +0x02 permutation
} EaArc4T;                          // 0x102 bytes

typedef struct EaSha1T
{
    unsigned int uBytes;            // +0x00 bytes already hashed (whole blocks)
    unsigned int uCount;            // +0x04 bytes waiting in aBuf
    unsigned int aState[5];         // +0x08
    unsigned char aBuf[64];         // +0x1C
} EaSha1T;                          // 0x5C bytes

typedef struct EaRsaT
{
    unsigned char aBlock[0x400];    // +0x000 message block (padded to the modulus length), in place
    int iModLen;                    // +0x400 modulus length in bytes
    unsigned char aMod[0x84];       // +0x404 modulus, big endian
    int iExpLen;                    // +0x488 exponent length in bytes
    unsigned char aExp[0x8C];       // +0x48C exponent, big endian
} EaRsaT;                           // 0x518 bytes (the frame of 0x2233D0)

void EaArc4Init(EaArc4T *pState, const unsigned char *pKey, int iKeyLen, int iIter);   // 0x226970
void EaArc4Apply(EaArc4T *pState, unsigned char *pData, int iLen);                     // 0x226AD0
void EaSha1Init(EaSha1T *pCtx);                                                         // 0x226D70
void EaSha1Update(EaSha1T *pCtx, const unsigned char *pData, unsigned int uLen);        // 0x226DB0
void EaSha1Final(EaSha1T *pCtx, unsigned char *pOut, int iLen);                         // 0x226E70
void EaRsaSetKey(EaRsaT *pRsa, const unsigned char *pMod, int iModLen, const unsigned char *pExp, int iExpLen); // 0x2275A0
void EaRsaPad(EaRsaT *pRsa, const unsigned char *pData, int iLen);                      // 0x227600
void EaMemCopy(void *pDst, const void *pSrc, int iLen);                                  // 0x2276A0
void EaRsaPublic(EaRsaT *pRsa);                                                          // 0x2276C0

#ifdef __cplusplus
}
#endif

#endif
