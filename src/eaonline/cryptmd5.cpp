// EA online SDK: CryptMd5, MD5 (.text 0x224CA0-0x2256C0, config/tu_split_eaonline.csv ea19).
// Non-/GL C compiled as C++ with C linkage (tools/srcsets.py). 0x224CA0 (block transform) is not done.
#include "eaonline/cryptmd5.h"

extern "C" {

extern const char *g_pcMd5Hex;
const char *g_pcMd5Hex = "0123456789abcdef";    // 0x3C5ECC

// MD5 round functions and steps (RFC 1321, F and G in the xor-and-xor form the game's code uses)
#define MD5_F(x, y, z) ((((y) ^ (z)) & (x)) ^ (z))
#define MD5_G(x, y, z) ((((x) ^ (y)) & (z)) ^ (y))
#define MD5_H(x, y, z) ((x) ^ (y) ^ (z))
#define MD5_I(x, y, z) ((y) ^ ((x) | ~(z)))
#define MD5_ROTL(v, s) (((v) << (s)) | ((v) >> (32 - (s))))
#define MD5_STEP(f, a, b, c, d, k, s, t) { (a) += f((b), (c), (d)) + X[k] + (t); (a) = MD5_ROTL((a), (s)); (a) += (b); }

// FUNCTION: 0x00224CA0 _CryptMd5Transform (first pass: the 64 steps are fully unrolled in the game, words read back to front)
void CryptMd5Transform(CryptMd5T *pCtx)
{
    unsigned int X[16];
    unsigned int a;
    unsigned int b;
    unsigned int c;
    unsigned int d;
    const unsigned char *pSrc;
    unsigned int uWord;
    unsigned int i;

    pSrc = pCtx->aBuf + 0x40;
    for (i = 16; i > 0;)
    {
        uWord = *--pSrc;
        uWord = (uWord << 8) + *--pSrc;
        uWord = (uWord << 8) + *--pSrc;
        uWord = (uWord << 8) + *--pSrc;
        X[--i] = uWord;
    }
    a = pCtx->aState[0];
    b = pCtx->aState[1];
    c = pCtx->aState[2];
    d = pCtx->aState[3];

    MD5_STEP(MD5_F, a, b, c, d, 0, 7, 0xD76AA478);
    MD5_STEP(MD5_F, d, a, b, c, 1, 12, 0xE8C7B756);
    MD5_STEP(MD5_F, c, d, a, b, 2, 17, 0x242070DB);
    MD5_STEP(MD5_F, b, c, d, a, 3, 22, 0xC1BDCEEE);
    MD5_STEP(MD5_F, a, b, c, d, 4, 7, 0xF57C0FAF);
    MD5_STEP(MD5_F, d, a, b, c, 5, 12, 0x4787C62A);
    MD5_STEP(MD5_F, c, d, a, b, 6, 17, 0xA8304613);
    MD5_STEP(MD5_F, b, c, d, a, 7, 22, 0xFD469501);
    MD5_STEP(MD5_F, a, b, c, d, 8, 7, 0x698098D8);
    MD5_STEP(MD5_F, d, a, b, c, 9, 12, 0x8B44F7AF);
    MD5_STEP(MD5_F, c, d, a, b, 10, 17, 0xFFFF5BB1);
    MD5_STEP(MD5_F, b, c, d, a, 11, 22, 0x895CD7BE);
    MD5_STEP(MD5_F, a, b, c, d, 12, 7, 0x6B901122);
    MD5_STEP(MD5_F, d, a, b, c, 13, 12, 0xFD987193);
    MD5_STEP(MD5_F, c, d, a, b, 14, 17, 0xA679438E);
    MD5_STEP(MD5_F, b, c, d, a, 15, 22, 0x49B40821);

    MD5_STEP(MD5_G, a, b, c, d, 1, 5, 0xF61E2562);
    MD5_STEP(MD5_G, d, a, b, c, 6, 9, 0xC040B340);
    MD5_STEP(MD5_G, c, d, a, b, 11, 14, 0x265E5A51);
    MD5_STEP(MD5_G, b, c, d, a, 0, 20, 0xE9B6C7AA);
    MD5_STEP(MD5_G, a, b, c, d, 5, 5, 0xD62F105D);
    MD5_STEP(MD5_G, d, a, b, c, 10, 9, 0x02441453);
    MD5_STEP(MD5_G, c, d, a, b, 15, 14, 0xD8A1E681);
    MD5_STEP(MD5_G, b, c, d, a, 4, 20, 0xE7D3FBC8);
    MD5_STEP(MD5_G, a, b, c, d, 9, 5, 0x21E1CDE6);
    MD5_STEP(MD5_G, d, a, b, c, 14, 9, 0xC33707D6);
    MD5_STEP(MD5_G, c, d, a, b, 3, 14, 0xF4D50D87);
    MD5_STEP(MD5_G, b, c, d, a, 8, 20, 0x455A14ED);
    MD5_STEP(MD5_G, a, b, c, d, 13, 5, 0xA9E3E905);
    MD5_STEP(MD5_G, d, a, b, c, 2, 9, 0xFCEFA3F8);
    MD5_STEP(MD5_G, c, d, a, b, 7, 14, 0x676F02D9);
    MD5_STEP(MD5_G, b, c, d, a, 12, 20, 0x8D2A4C8A);

    MD5_STEP(MD5_H, a, b, c, d, 5, 4, 0xFFFA3942);
    MD5_STEP(MD5_H, d, a, b, c, 8, 11, 0x8771F681);
    MD5_STEP(MD5_H, c, d, a, b, 11, 16, 0x6D9D6122);
    MD5_STEP(MD5_H, b, c, d, a, 14, 23, 0xFDE5380C);
    MD5_STEP(MD5_H, a, b, c, d, 1, 4, 0xA4BEEA44);
    MD5_STEP(MD5_H, d, a, b, c, 4, 11, 0x4BDECFA9);
    MD5_STEP(MD5_H, c, d, a, b, 7, 16, 0xF6BB4B60);
    MD5_STEP(MD5_H, b, c, d, a, 10, 23, 0xBEBFBC70);
    MD5_STEP(MD5_H, a, b, c, d, 13, 4, 0x289B7EC6);
    MD5_STEP(MD5_H, d, a, b, c, 0, 11, 0xEAA127FA);
    MD5_STEP(MD5_H, c, d, a, b, 3, 16, 0xD4EF3085);
    MD5_STEP(MD5_H, b, c, d, a, 6, 23, 0x04881D05);
    MD5_STEP(MD5_H, a, b, c, d, 9, 4, 0xD9D4D039);
    MD5_STEP(MD5_H, d, a, b, c, 12, 11, 0xE6DB99E5);
    MD5_STEP(MD5_H, c, d, a, b, 15, 16, 0x1FA27CF8);
    MD5_STEP(MD5_H, b, c, d, a, 2, 23, 0xC4AC5665);

    MD5_STEP(MD5_I, a, b, c, d, 0, 6, 0xF4292244);
    MD5_STEP(MD5_I, d, a, b, c, 7, 10, 0x432AFF97);
    MD5_STEP(MD5_I, c, d, a, b, 14, 15, 0xAB9423A7);
    MD5_STEP(MD5_I, b, c, d, a, 5, 21, 0xFC93A039);
    MD5_STEP(MD5_I, a, b, c, d, 12, 6, 0x655B59C3);
    MD5_STEP(MD5_I, d, a, b, c, 3, 10, 0x8F0CCC92);
    MD5_STEP(MD5_I, c, d, a, b, 10, 15, 0xFFEFF47D);
    MD5_STEP(MD5_I, b, c, d, a, 1, 21, 0x85845DD1);
    MD5_STEP(MD5_I, a, b, c, d, 8, 6, 0x6FA87E4F);
    MD5_STEP(MD5_I, d, a, b, c, 15, 10, 0xFE2CE6E0);
    MD5_STEP(MD5_I, c, d, a, b, 6, 15, 0xA3014314);
    MD5_STEP(MD5_I, b, c, d, a, 13, 21, 0x4E0811A1);
    MD5_STEP(MD5_I, a, b, c, d, 4, 6, 0xF7537E82);
    MD5_STEP(MD5_I, d, a, b, c, 11, 10, 0xBD3AF235);
    MD5_STEP(MD5_I, c, d, a, b, 2, 15, 0x2AD7D2BB);
    MD5_STEP(MD5_I, b, c, d, a, 9, 21, 0xEB86D391);

    pCtx->aState[0] += a;
    pCtx->aState[1] += b;
    pCtx->aState[2] += c;
    pCtx->aState[3] += d;
}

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

// FUNCTION: 0x002255E0 _CryptMd5Final (l2s 26 -> 0: uWord cleared before pOut is copied, iLen re-read through volatile; k4s 46 -> 26: the byte's word in a local of its own per round)
void CryptMd5Final(CryptMd5T *pCtx, char *pOut, int iLen)
{
    unsigned int uWord;
    unsigned int uIdx;
    unsigned char ucPad;
    const char *pHex;
    char *pDst;
    int i;

    uIdx = pCtx->uCount;
    uWord = 0;          // set before pOut is read for the last time: a slot of its own, not pOut's home (l2s)
    pDst = pOut;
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
    iLen = *(volatile int *)&iLen;      // matching: loads the length ahead of the table pointer
    pHex = g_pcMd5Hex;
    for (i = 0; i < 16; i++)
    {
        unsigned int uCur;

        if ((i & 3) == 0)
        {
            uCur = pCtx->aState[i >> 2];
        }
        else
        {
            uCur = uWord;
        }
        if (iLen >= 0x21)
        {
            *pDst++ = pHex[(uCur >> 4) & 0xF];
            *pDst++ = pHex[uCur & 0xF];
        }
        else if (i < iLen)
        {
            *pDst++ = (char)uCur;
        }
        uWord = uCur >> 8;
    }
    if (iLen >= 0x21)
    {
        *pDst = 0;
    }
}

}
