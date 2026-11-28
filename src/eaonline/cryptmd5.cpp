// EA online SDK: CryptMd5, MD5 (.text 0x224CA0-0x2256C0, config/tu_split_eaonline.csv ea19).
// Non-/GL C compiled as C++ with C linkage (tools/srcsets.py). 0x224CA0 (block transform) is not done.
#include "eaonline/cryptmd5.h"

extern "C" {

extern const char *g_pcMd5Hex;      // 0x3C5ECC, "0123456789abcdef"

// FUNCTION: 0x00225550 _CryptMd5Init
void CryptMd5Init(CryptMd5T *pCtx)
{
    pCtx->uCount = 0;
    pCtx->aState[0] = 0x67452301;
    pCtx->aState[1] = 0xEFCDAB89;
    pCtx->aState[2] = 0x98BADCFE;
    pCtx->aState[3] = 0x10325476;
}

// FUNCTION: 0x00225580 _CryptMd5Update
void CryptMd5Update(CryptMd5T *pCtx, const unsigned char *pData, int iLen)
{
    const unsigned char *pSrc;
    unsigned int uIdx;

    pSrc = pData;
    if (iLen < 0)
    {
        iLen = 0;
        while (pData[iLen] != 0)
        {
            iLen++;
        }
    }
    uIdx = pCtx->uCount & 0x3F;
    while (iLen > 0)
    {
        pCtx->aBuf[uIdx] = *pSrc;
        uIdx++;
        pSrc++;
        pCtx->uCount++;
        if (uIdx == 0x40)
        {
            CryptMd5Transform(pCtx);
            uIdx = 0;
        }
        iLen--;
    }
}

// FUNCTION: 0x002255E0 _CryptMd5Final (NONMATCHING register allocation: the game keeps the output pointer in EDI loaded before the padding loop and the length in EDX, the hex table pointer in EBP; ours differs; tried: pHex local after the transform, pDst copy, load order of uCount; suspect: variable declaration order; best score 46)
void CryptMd5Final(CryptMd5T *pCtx, char *pOut, int iLen)
{
    unsigned int uWord;
    unsigned int uIdx;
    unsigned char ucPad;
    const char *pHex;
    char *pDst;
    int i;

    uIdx = pCtx->uCount;
    pDst = pOut;
    uWord = 0;
    ucPad = 0x80;
    uIdx &= 0x3F;
    for (;;)
    {
        pCtx->aBuf[uIdx++] = ucPad;
        ucPad = 0;
        if (uIdx == 0x40)
        {
            CryptMd5Transform(pCtx);
            uIdx = 0;
            continue;
        }
        if (uIdx == 0x38)
        {
            break;
        }
    }
    pCtx->aBuf[0x38] = (unsigned char)(pCtx->uCount << 3);
    pCtx->aBuf[0x39] = (unsigned char)(pCtx->uCount >> 5);
    pCtx->aBuf[0x3A] = (unsigned char)(pCtx->uCount >> 13);
    pCtx->aBuf[0x3B] = (unsigned char)(pCtx->uCount >> 21);
    pCtx->aBuf[0x3C] = (unsigned char)(pCtx->uCount >> 29);
    pCtx->aBuf[0x3D] = 0;
    pCtx->aBuf[0x3E] = 0;
    pCtx->aBuf[0x3F] = 0;
    CryptMd5Transform(pCtx);
    pHex = g_pcMd5Hex;
    for (i = 0; i < 16; i++)
    {
        if ((i & 3) == 0)
        {
            uWord = pCtx->aState[i >> 2];
        }
        if (iLen >= 0x21)
        {
            *pDst++ = pHex[(uWord >> 4) & 0xF];
            *pDst++ = pHex[uWord & 0xF];
        }
        else if (i < iLen)
        {
            *pDst++ = (char)uWord;
        }
        uWord >>= 8;
    }
    if (iLen >= 0x21)
    {
        *pDst = 0;
    }
}

}
