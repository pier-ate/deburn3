// EA online SDK: crypto helpers (ea7b): RC4-style stream cipher with an iterated key schedule, SHA-1, big-number
// helpers on 16-bit digits (most significant digit first) and the RSA public-key operation with PKCS#1 type 2
// padding (.text 0x226970-0x227700, config/tu_split_eaonline.csv). Non-/GL C compiled as C++ with C linkage
// (tools/srcsets.py). The static helpers take register arguments, so they live in this TU (ea3e).
#include "eaonline/cryptrsa.h"
#include <string.h>

extern "C" {

unsigned int EaRand(void);      // 0x243210 (tail jump to the CRT rand-like seed generator)

#define EA_ROL(v, n) (((v) << (n)) | ((v) >> (32 - (n))))

// FUNCTION: 0x00226970 EaArc4Init (NONMATCHING 38: key schedule body differs (9 different rows); tried: 4x hand unroll, loop forms; suspect: the game's i+k key indices; best score 38)
void EaArc4Init(EaArc4T *pState, const unsigned char *pKey, int iKeyLen, int iIter)
{
    unsigned char ucJ;
    unsigned char ucT;
    int iPass;
    int i;

    if (iIter < 1)
    {
        iIter = 1;
    }
    ucJ = 0;
    pState->ucX = 0;
    pState->ucY = 0;
    for (i = 0; i < 256; i++)
    {
        pState->aState[i] = (unsigned char)i;
    }
    if (iKeyLen > 0)
    {
        for (iPass = 0; iPass < iIter; iPass++)
        {
            for (i = 0; i < 256; i += 4)
            {
                ucT = pState->aState[i];
                ucJ += pKey[i % iKeyLen] + ucT;
                pState->aState[i] = pState->aState[ucJ];
                pState->aState[ucJ] = ucT;
                ucT = pState->aState[i + 1];
                ucJ += pKey[(i + 1) % iKeyLen] + ucT;
                pState->aState[i + 1] = pState->aState[ucJ];
                pState->aState[ucJ] = ucT;
                ucT = pState->aState[i + 2];
                ucJ += pKey[(i + 2) % iKeyLen] + ucT;
                pState->aState[i + 2] = pState->aState[ucJ];
                pState->aState[ucJ] = ucT;
                ucT = pState->aState[i + 3];
                ucJ += pKey[(i + 3) % iKeyLen] + ucT;
                pState->aState[i + 3] = pState->aState[ucJ];
                pState->aState[ucJ] = ucT;
            }
        }
    }
}

// FUNCTION: 0x00226AD0 EaArc4Apply (NONMATCHING 67: regalloc / loop form (game keeps the count in memory, stores state at the loop end); tried: while loop; best score 67)
void EaArc4Apply(EaArc4T *pState, unsigned char *pData, int iLen)
{
    unsigned char ucX = pState->ucX;
    unsigned char ucY = pState->ucY;
    unsigned char ucA;
    unsigned char ucB;

    while (iLen > 0)
    {
        ucX++;
        ucA = pState->aState[ucX];
        ucY += ucA;
        ucB = pState->aState[ucY];
        pState->aState[ucX] = ucB;
        pState->aState[ucY] = ucA;
        *pData++ ^= pState->aState[(unsigned char)(ucA + ucB)];
        iLen--;
    }
    pState->ucX = ucX;
    pState->ucY = ucY;
}

// FUNCTION: 0x00226B40 Sha1Extract (NONMATCHING 2: ctx/out in swapped registers (ebp/edi); tried: permuter 180 s (5800 variants, no gain); best score 2)
// static; eax = byte count (clamped to 20), edi = out, stack = context: the state words as big-endian bytes
static void Sha1Extract(unsigned int uLen, unsigned char *pOut, EaSha1T *pCtx)
{
    unsigned int i;

    if (uLen > 20)
    {
        uLen = 20;
    }
    for (i = 0; i != uLen; i++)
    {
        pOut[i] = (unsigned char)(pCtx->aState[i >> 2] >> ((3 - (i & 3)) * 8));
    }
}

// FUNCTION: 0x00226B90 Sha1Block (NONMATCHING 249: regalloc (game keeps ctx in edi from the entry, ours loads it late), no unroll with `!=` loops; tried: `<` vs `!=` loop conditions; best score 249)
// static; eax = 64 byte block, stack = context
static void Sha1Block(const unsigned char *pBlock, EaSha1T *pCtx)
{
    unsigned int aW[80];
    unsigned int uA;
    unsigned int uB;
    unsigned int uC;
    unsigned int uD;
    unsigned int uE;
    unsigned int uTemp;
    int i;

    for (i = 0; i != 16; i++)
    {
        aW[i] = (((((unsigned int)pBlock[0] << 8) | pBlock[1]) << 8 | pBlock[2]) << 8) | pBlock[3];
        pBlock += 4;
    }
    for (i = 16; i != 80; i++)
    {
        unsigned int uX = aW[i - 3] ^ aW[i - 8] ^ aW[i - 14] ^ aW[i - 16];
        aW[i] = EA_ROL(uX, 1);
    }
    uA = pCtx->aState[0];
    uB = pCtx->aState[1];
    uC = pCtx->aState[2];
    uD = pCtx->aState[3];
    uE = pCtx->aState[4];
    for (i = 0; i != 20; i++)
    {
        uTemp = EA_ROL(uA, 5) + ((~uB & uD) | (uC & uB)) + aW[i] + uE + 0x5A827999;
        uE = uD;
        uD = uC;
        uC = EA_ROL(uB, 30);
        uB = uA;
        uA = uTemp;
    }
    for (; i != 40; i++)
    {
        uTemp = EA_ROL(uA, 5) + (uD ^ uC ^ uB) + aW[i] + uE + 0x6ED9EBA1;
        uE = uD;
        uD = uC;
        uC = EA_ROL(uB, 30);
        uB = uA;
        uA = uTemp;
    }
    for (; i != 60; i++)
    {
        uTemp = EA_ROL(uA, 5) + (((uC | uB) & uD) | (uC & uB)) + aW[i] + uE + 0x8F1BBCDC;
        uE = uD;
        uD = uC;
        uC = EA_ROL(uB, 30);
        uB = uA;
        uA = uTemp;
    }
    for (; i != 80; i++)
    {
        uTemp = EA_ROL(uA, 5) + (uD ^ uC ^ uB) + aW[i] + uE + 0xCA62C1D6;
        uE = uD;
        uD = uC;
        uC = EA_ROL(uB, 30);
        uB = uA;
        uA = uTemp;
    }
    pCtx->aState[0] += uA;
    pCtx->aState[1] += uB;
    pCtx->aState[2] += uC;
    pCtx->aState[3] += uD;
    pCtx->aState[4] += uE;
}

// FUNCTION: 0x00226D70 EaSha1Init
void EaSha1Init(EaSha1T *pCtx)
{
    pCtx->uBytes = 0;
    pCtx->uCount = 0;
    pCtx->aState[0] = 0x67452301;
    pCtx->aState[1] = 0xEFCDAB89;
    pCtx->aState[2] = 0x98BADCFE;
    pCtx->aState[3] = 0x10325476;
    pCtx->aState[4] = 0xC3D2E1F0;
}

// FUNCTION: 0x00226DB0 EaSha1Update (NONMATCHING 6: first block call pushes ctx before computing the buffer address (2 moved); tried: min via `>` and cmova form, do-while block loop; best score 6)
void EaSha1Update(EaSha1T *pCtx, const unsigned char *pData, unsigned int uLen)
{
    unsigned int uRoom;
    unsigned int uCopy;
    unsigned int uBlocks;

    if (pCtx->uCount != 0)
    {
        uRoom = 64 - pCtx->uCount;
        uCopy = (uRoom > uLen) ? uLen : uRoom;
        memcpy(&pCtx->aBuf[pCtx->uCount], pData, uCopy);
        pData += uCopy;
        uLen -= uCopy;
        if (uCopy == uRoom)
        {
            Sha1Block(pCtx->aBuf, pCtx);
            pCtx->uBytes += 64;
            pCtx->uCount = 0;
        }
        else
        {
            pCtx->uCount += uCopy;
        }
    }
    if (uLen >= 64)
    {
        uBlocks = uLen >> 6;
        do
        {
            Sha1Block(pData, pCtx);
            pCtx->uBytes += 64;
            uLen -= 64;
            pData += 64;
            uBlocks--;
        } while (uBlocks != 0);
    }
    if (uLen != 0)
    {
        memcpy(&pCtx->aBuf[pCtx->uCount], pData, uLen);
        pCtx->uCount += uLen;
    }
}

// FUNCTION: 0x00226E70 EaSha1Final (NONMATCHING 57: the game keeps uCount in eax and reloads it in the second arm; ours uses edx; tried: guarded memsets; best score 57)
void EaSha1Final(EaSha1T *pCtx, unsigned char *pOut, int iLen)
{
    unsigned char ucFill;
    unsigned int uN;

    pCtx->uBytes += pCtx->uCount;
    ucFill = 0x80;
    if (64 - pCtx->uCount < 9)
    {
        pCtx->aBuf[pCtx->uCount] = ucFill;
        uN = pCtx->uCount + 1;
        if (uN < 64)
        {
            memset(&pCtx->aBuf[uN], 0, 64 - uN);
        }
        Sha1Block(pCtx->aBuf, pCtx);
        ucFill = 0;
        pCtx->uCount = 0;
    }
    pCtx->aBuf[pCtx->uCount] = ucFill;
    uN = pCtx->uCount + 1;
    if (uN < 56)
    {
        memset(&pCtx->aBuf[uN], 0, 56 - uN);
    }
    pCtx->aBuf[56] = 0;
    pCtx->aBuf[57] = 0;
    pCtx->aBuf[58] = 0;
    pCtx->aBuf[59] = (unsigned char)(pCtx->uBytes >> 29);
    pCtx->aBuf[60] = (unsigned char)(pCtx->uBytes >> 21);
    pCtx->aBuf[61] = (unsigned char)(pCtx->uBytes >> 13);
    pCtx->aBuf[62] = (unsigned char)(pCtx->uBytes >> 5);
    pCtx->aBuf[63] = (unsigned char)(pCtx->uBytes << 3);
    Sha1Block(pCtx->aBuf, pCtx);
    Sha1Extract(iLen, pOut, pCtx);
}

// FUNCTION: 0x00226F40 BnAdd (NONMATCHING 58: the game does not hoist the [ptr-2] addressing (movzx [edx-2] then sub edx,2); tried: indexed loop, pointer decrement loop; best score 53-58)
// static; eax = digit count, ecx = a, edx = b, stack = out: out = a + b, returns the carry
static unsigned int BnAdd(int iDigits, const unsigned short *pA, const unsigned short *pB, unsigned short *pOut)
{
    unsigned int uAcc = 0;

    pA += iDigits;
    pB += iDigits;
    pOut += iDigits;
    for (; iDigits > 0; iDigits--)
    {
        uAcc = pB[-1] + uAcc;
        uAcc = pA[-1] + uAcc;
        pB--;
        pA--;
        pOut--;
        *pOut = (unsigned short)uAcc;
        uAcc >>= 16;
    }
    return uAcc;
}

// FUNCTION: 0x00226F90 BnSub (NONMATCHING 53: same pointer addressing as BnAdd; tried: indexed loop, pointer decrement loop; best score 53)
// static; eax = b, ecx = digit count, edx = a, stack = out: out = a - b, returns the borrow
static unsigned int BnSub(const unsigned short *pB, int iDigits, const unsigned short *pA, unsigned short *pOut)
{
    unsigned int uBorrow = 0;
    unsigned int uAcc;

    pA += iDigits;
    pB += iDigits;
    pOut += iDigits;
    for (; iDigits > 0; iDigits--)
    {
        uAcc = pA[-1] - pB[-1] - uBorrow;
        pA--;
        pB--;
        pOut--;
        *pOut = (unsigned short)uAcc;
        uBorrow = (uAcc >> 16) & 1;
    }
    return uBorrow;
}

// FUNCTION: 0x00226FE0 BnModMul (NONMATCHING 175: the doubling loop is an inlined BnAdd(cur, cur, cur); frame 0x414 vs ours 0x40c, bit-counter code differs; tried: index loop, BnAdd __inline (251, loses the out-of-line copy), hand pointer loop; best score 175)
// out = a * b mod m on iDigits 16-bit digits (up to 256): shift-and-add over the bits of a, most significant first
void BnModMul(unsigned short *pOut, int iDigits, const unsigned short *pA, const unsigned short *pB,
              const unsigned short *pMod);
void BnModMul(unsigned short *pOut, int iDigits, const unsigned short *pA, const unsigned short *pB,
              const unsigned short *pMod)
{
    unsigned short aBuf1[256];
    unsigned short aBuf2[256];
    unsigned short *pCur;
    unsigned short *pAlt;
    unsigned short *pTmp;
    unsigned short *pDA;
    unsigned short *pDB;
    unsigned short *pDO;
    unsigned int uCarry;
    unsigned int uAcc;
    int iBit;
    int iPos;
    int k;

    memset(aBuf1, 0, iDigits * 2);
    pCur = aBuf1;
    pAlt = aBuf2;
    iPos = 0;
    for (iBit = iDigits * 16 - 1; iBit >= 0; iBit--, iPos++)
    {
        pDA = pCur + iDigits;
        pDB = pDA;
        pDO = pDA;
        uCarry = 0;
        for (k = iDigits; k > 0; k--)
        {
            uAcc = pDB[-1] + uCarry;
            uAcc = pDA[-1] + uAcc;
            pDB--;
            pDA--;
            pDO--;
            *pDO = (unsigned short)uAcc;
            uCarry = uAcc >> 16;
        }
        if (BnSub(pMod, iDigits, pCur, pAlt) == 0 || uCarry != 0)
        {
            pTmp = pCur;
            pCur = pAlt;
            pAlt = pTmp;
        }
        if (pA[iPos / 16] & (1 << (iBit % 16)))
        {
            uCarry = BnAdd(iDigits, pCur, pB, pCur);
            if (BnSub(pMod, iDigits, pCur, pAlt) == 0 || uCarry != 0)
            {
                pTmp = pCur;
                pCur = pAlt;
                pAlt = pTmp;
            }
        }
    }
    memcpy(pOut, aBuf1, iDigits * 2);
}

// FUNCTION: 0x00227160 BnFromBytes (NONMATCHING 23: parameter registers esi/edi swapped, the odd-byte step block order; tried: memset, for / while pad loops (while best); best score 23)
// static; eax = byte count, ecx = digit count (< 0: as many as the bytes need), edx = out, stack = big-endian bytes;
// an odd byte count puts the first byte alone in the leading digit; returns the digit count the bytes need
static int BnFromBytes(int iBytes, int iDigits, unsigned short *pOut, const unsigned char *pSrc)
{
    int iHalf = iBytes / 2;
    int iNeed = (iBytes + 1) / 2;

    if (iDigits < 0)
    {
        iDigits = iNeed;
    }
    else
    {
        while (iDigits > iNeed)
        {
            *pOut++ = 0;
            iDigits--;
        }
    }
    if (iHalf != iNeed)
    {
        *pOut++ = *pSrc++;
        iDigits--;
    }
    while (iDigits > 0)
    {
        *pOut++ = (unsigned short)((pSrc[0] << 8) | pSrc[1]);
        pSrc += 2;
        iDigits--;
    }
    return iNeed;
}

// FUNCTION: 0x002271F0 EaRsaModExp (NONMATCHING 29: argument set-up order of the first two BnFromBytes calls and the final copy loop head; tried: loop vs unrolled squarings (unrolled matches the game); best score 29)
// static; eax = modulus bytes, ecx = exponent byte count, stack = out, base, modulus length, exponent bytes:
// out = base ^ exp mod modulus on big-endian byte strings; the exponents 3, 0x11 and 0x10001 are unrolled
static void EaRsaModExp(const unsigned char *pMod, int iExpLen, unsigned char *pOut, const unsigned char *pBase,
                        int iModLen, const unsigned char *pExp)
{
    unsigned short aResult[256];
    unsigned short aMod[256];
    unsigned short aBase[256];
    unsigned int uExp;
    int iDigits;
    int iHalf;
    int i;
    unsigned short *pDigit;

    iDigits = BnFromBytes(iModLen, -1, aMod, pMod);
    BnFromBytes(iModLen, -1, aBase, pBase);
    uExp = 0;
    for (i = 0; i < iExpLen; i++)
    {
        uExp = (uExp << 8) | pExp[i];
    }
    if (uExp == 3)
    {
        BnModMul(aResult, iDigits, aBase, aBase, aMod);
        BnModMul(aResult, iDigits, aResult, aBase, aMod);
    }
    else if (uExp == 0x11)
    {
        BnModMul(aResult, iDigits, aBase, aBase, aMod);
        BnModMul(aResult, iDigits, aResult, aResult, aMod);
        BnModMul(aResult, iDigits, aResult, aResult, aMod);
        BnModMul(aResult, iDigits, aResult, aResult, aMod);
        BnModMul(aResult, iDigits, aResult, aBase, aMod);
    }
    else if (uExp == 0x10001)
    {
        BnModMul(aResult, iDigits, aBase, aBase, aMod);
#define EA_SQUARE BnModMul(aResult, iDigits, aResult, aResult, aMod)
        EA_SQUARE; EA_SQUARE; EA_SQUARE; EA_SQUARE;
        EA_SQUARE; EA_SQUARE; EA_SQUARE; EA_SQUARE;
        EA_SQUARE; EA_SQUARE; EA_SQUARE; EA_SQUARE;
        EA_SQUARE; EA_SQUARE; EA_SQUARE;
#undef EA_SQUARE
        BnModMul(aResult, iDigits, aResult, aBase, aMod);
    }
    else
    {
        memset(aResult, 0, sizeof(aResult));
        aResult[iDigits - 1] = 1;
        while (uExp != 0)
        {
            if (uExp & 1)
            {
                BnModMul(aResult, iDigits, aResult, aBase, aMod);
            }
            BnModMul(aBase, iDigits, aBase, aBase, aMod);
            uExp >>= 1;
        }
    }
    iHalf = iModLen / 2;
    pDigit = &aResult[iDigits - iHalf];
    for (; iHalf > 0; iHalf--)
    {
        *pOut++ = (unsigned char)(*pDigit >> 8);
        *pOut++ = (unsigned char)*pDigit;
        pDigit++;
    }
}

// FUNCTION: 0x002275A0 EaRsaSetKey
void EaRsaSetKey(EaRsaT *pRsa, const unsigned char *pMod, int iModLen, const unsigned char *pExp, int iExpLen)
{
    pRsa->iModLen = iModLen;
    pRsa->iExpLen = iExpLen;
    memcpy(pRsa->aMod, pMod, iModLen);
    memcpy(pRsa->aExp, pExp, iExpLen);
}

// FUNCTION: 0x00227600 EaRsaPad (NONMATCHING 16: register choice around the block tail; tried: pointer for the data copy, computing it first; best score 16)
// PKCS#1 type 2: 00 02 <non-zero random bytes> 00 <data>, over the whole modulus length
void EaRsaPad(EaRsaT *pRsa, const unsigned char *pData, int iLen)
{
    unsigned int uRand;
    unsigned char ucByte;
    unsigned char *pDst;
    int i;

    uRand = EaRand();
    for (i = 0; i < pRsa->iModLen; i++)
    {
        pRsa->aBlock[i] = (uRand & (1 << (i & 31))) != 0;
    }
    for (i = 0; i < pRsa->iModLen; i++)
    {
        ucByte = pRsa->aBlock[i];
        do
        {
            uRand = (uRand + 1) * 0x10DCD;
            ucByte ^= (unsigned char)uRand;
        } while (ucByte == 0);
        pRsa->aBlock[i] = ucByte;
    }
    pDst = &pRsa->aBlock[pRsa->iModLen - iLen];
    pRsa->aBlock[0] = 0;
    pRsa->aBlock[1] = 2;
    pDst[-1] = 0;
    memcpy(pDst, pData, iLen);
}

// FUNCTION: 0x002276A0 EaMemCopy
void EaMemCopy(void *pDst, const void *pSrc, int iLen)
{
    memcpy(pDst, pSrc, iLen);
}

// FUNCTION: 0x002276C0 EaRsaPublic (NONMATCHING 6: the game pushes the two pointer arguments (ctx, ctx) in a different order; tried: nothing; best score 6)
// block = block ^ exponent mod modulus, in place
void EaRsaPublic(EaRsaT *pRsa)
{
    EaRsaModExp(pRsa->aMod, pRsa->iExpLen, (unsigned char *)pRsa, (unsigned char *)pRsa, pRsa->iModLen, pRsa->aExp);
}

}
