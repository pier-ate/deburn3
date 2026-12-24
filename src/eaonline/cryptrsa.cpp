// EA online SDK: crypto helpers (ea7b): RC4-style stream cipher with an iterated key schedule, SHA-1, big-number
// helpers on 16-bit digits (most significant digit first) and the RSA public-key operation with PKCS#1 type 2
// padding (.text 0x226970-0x227700, config/tu_split_eaonline.csv). Non-/GL C compiled as C++ with C linkage
// (tools/srcsets.py). The static helpers take register arguments, so they live in this TU (ea3e).
#include "eaonline/cryptrsa.h"
#include <string.h>

extern "C" {

unsigned int EaRand(void);      // 0x243210 (tail jump to the CRT rand-like seed generator)

#define EA_ROL(v, n) (((v) << (n)) | ((v) >> (32 - (n))))

// FUNCTION: 0x00226970 EaArc4Init
// ea20e: i is unsigned (the game's `jb` loop tests and `xor edx,edx; div` key index: `i % iKeyLen` in unsigned
// arithmetic), 38 -> MATCH
void EaArc4Init(EaArc4T *pState, const unsigned char *pKey, int iKeyLen, int iIter)
{
    unsigned char ucJ;
    unsigned char ucT;
    int iPass;
    unsigned int i;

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

// FUNCTION: 0x00226AD0 EaArc4Apply
// ea20e: the output index is the int sum masked, `(ucA + ucB) & 0xFF` (the game's `add eax,ecx; and eax,0xff`);
// a `(unsigned char)` cast of the sum moved the registers (67 -> MATCH)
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
        *pData++ ^= pState->aState[(ucA + ucB) & 0xFF];
        iLen--;
    }
    pState->ucX = ucX;
    pState->ucY = ucY;
}

// FUNCTION: 0x00226B40 Sha1Extract
// static; eax = byte count (clamped to 20), edi = out, stack = context: the state words as big-endian bytes.
// The parameter order (ctx, out, len) decides which of out / ctx gets the register (ea10e: with (len, out, ctx)
// they were swapped) and the caller's evaluation order.
static void Sha1Extract(EaSha1T *pCtx, unsigned char *pOut, unsigned int uLen)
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

// FUNCTION: 0x00226B90 Sha1Block (k1s 249 -> MATCH: every round loop has its own block temporary and sets its own start (one function-wide
// temporary: 168), the words read as pBlock[i * 4 + k])
// static; eax = 64 byte block, stack = context
static void Sha1Block(EaSha1T *pCtx, const unsigned char *pBlock)
{
    unsigned int aW[80];
    unsigned int uA;
    unsigned int uB;
    unsigned int uC;
    unsigned int uD;
    unsigned int uE;
    int i;

    for (i = 0; i != 16; i++)
    {
        aW[i] = (((((unsigned int)pBlock[i * 4] << 8) | pBlock[i * 4 + 1]) << 8 | pBlock[i * 4 + 2]) << 8)
                | pBlock[i * 4 + 3];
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
        unsigned int uNew = ((~uB & uD) | (uC & uB)) + EA_ROL(uA, 5) + aW[i] + uE + 0x5A827999;
        uE = uD;
        uD = uC;
        uC = EA_ROL(uB, 30);
        uB = uA;
        uA = uNew;
    }
    for (i = 20; i != 40; i++)
    {
        unsigned int uNew = EA_ROL(uA, 5) + (uD ^ uC ^ uB) + aW[i] + uE + 0x6ED9EBA1;
        uE = uD;
        uD = uC;
        uC = EA_ROL(uB, 30);
        uB = uA;
        uA = uNew;
    }
    for (i = 40; i != 60; i++)
    {
        unsigned int uNew = (((uC | uB) & uD) | (uC & uB)) + EA_ROL(uA, 5) + aW[i] + uE + 0x8F1BBCDC;
        uE = uD;
        uD = uC;
        uC = EA_ROL(uB, 30);
        uB = uA;
        uA = uNew;
    }
    for (i = 60; i != 80; i++)
    {
        unsigned int uNew = EA_ROL(uA, 5) + (uD ^ uC ^ uB) + aW[i] + uE + 0xCA62C1D6;
        uE = uD;
        uD = uC;
        uC = EA_ROL(uB, 30);
        uB = uA;
        uA = uNew;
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

// FUNCTION: 0x00226DB0 EaSha1Update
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
            Sha1Block(pCtx, pCtx->aBuf);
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
            Sha1Block(pCtx, pData);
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

// FUNCTION: 0x00226E70 EaSha1Final (k1s 24 -> MATCH: the padding is a plain zeroing loop, which VC turns into the rep stosd. Earlier notes: both memsets keep uN in edx and form `lea edi` before `mov edx,ecx`, the game has uN in eax and the lea after `shr ecx,2`; tried (ea10e): uN without a local, `aBuf + uN`, a pad local, signed uN, a uCount local, declaration order; ea10e fixed the helper parameter order (ctx first) and the fill set before the add; best score 24)
void EaSha1Final(EaSha1T *pCtx, unsigned char *pOut, int iLen)
{
    unsigned char ucFill;
    unsigned int uN;

    ucFill = 0x80; // before the add: `add [esi],eax` instead of load / add / late store (ea10e)
    pCtx->uBytes += pCtx->uCount;
    if (64 - pCtx->uCount < 9)
    {
        pCtx->aBuf[pCtx->uCount] = ucFill;
        for (uN = pCtx->uCount + 1; uN < 64; uN++)
        {
            pCtx->aBuf[uN] = 0;
        }
        Sha1Block(pCtx, pCtx->aBuf);
        ucFill = 0;
        pCtx->uCount = 0;
    }
    pCtx->aBuf[pCtx->uCount] = ucFill;
    for (uN = pCtx->uCount + 1; uN < 56; uN++)
    {
        pCtx->aBuf[uN] = 0;
    }
    pCtx->aBuf[56] = 0;
    pCtx->aBuf[57] = 0;
    pCtx->aBuf[58] = 0;
    pCtx->aBuf[59] = (unsigned char)(pCtx->uBytes >> 29);
    pCtx->aBuf[60] = (unsigned char)(pCtx->uBytes >> 21);
    pCtx->aBuf[61] = (unsigned char)(pCtx->uBytes >> 13);
    pCtx->aBuf[62] = (unsigned char)(pCtx->uBytes >> 5);
    pCtx->aBuf[63] = (unsigned char)(pCtx->uBytes << 3);
    Sha1Block(pCtx, pCtx->aBuf);
    Sha1Extract(pCtx, pOut, iLen);
}

// FUNCTION: 0x00226F40 BnAdd
// static; eax = digit count, ecx = a, edx = b, stack = out: out = a + b, returns the carry.
// ea10e: pOut declared before iDigits puts pOut on the stack and the count in EAX (the other way round the count is
// the stack parameter); `*--p` keeps the `[p-2]` loads; uAcc is cleared after the pointer set-up.
static __inline unsigned int BnAdd(unsigned short *pOut, int iDigits, const unsigned short *pA, const unsigned short *pB)
{
    unsigned int uAcc;

    pA += iDigits;
    pB += iDigits;
    pOut += iDigits;
    uAcc = 0;
    for (; iDigits > 0; iDigits--)
    {
        uAcc = *--pA + (*--pB + uAcc);
        *--pOut = (unsigned short)uAcc;
        uAcc >>= 16;
    }
    return uAcc;
}

// FUNCTION: 0x00226F90 BnSub
// static; eax = b, ecx = digit count, edx = a, stack = out: out = a - b, returns the borrow.
// ea10e: of the 24 parameter orders only (a,o,n,b), (o,n,a,b) and (o,a,n,b) give these registers.
static unsigned int BnSub(unsigned short *pOut, int iDigits, const unsigned short *pA, const unsigned short *pB)
{
    unsigned int uBorrow;
    unsigned int uAcc;

    pA += iDigits;
    pB += iDigits;
    pOut += iDigits;
    uBorrow = 0;
    for (; iDigits > 0; iDigits--)
    {
        uAcc = *--pA - *--pB - uBorrow;
        *--pOut = (unsigned short)uAcc;
        uBorrow = (uAcc >> 16) & 1;
    }
    return uBorrow;
}

// FUNCTION: 0x00226FE0 BnModMul
// ea10e: BnAdd is `static __inline` (the doubling call is inlined, the conditional one is a call); the word index is
// `(iDigits * 16 - iBit - 1) / 16` (no second counter); the mask is an unsigned short (`test word [m],di`);
// pCur / pAlt are set before the memset, which clears pCur.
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
    unsigned int uCarry;
    int iBit;

    pCur = aBuf1;
    pAlt = aBuf2;
    memset(pCur, 0, iDigits * 2);
    for (iBit = iDigits * 16 - 1; iBit >= 0; iBit--)
    {
        uCarry = BnAdd(pCur, iDigits, pCur, pCur); // inlined by /Ob1 here, called at the site below
        if (BnSub(pAlt, iDigits, pCur, pMod) == 0 || uCarry != 0)
        {
            pTmp = pCur;
            pCur = pAlt;
            pAlt = pTmp;
        }
        if (pA[(iDigits * 16 - iBit - 1) / 16] & (unsigned short)(1 << (iBit % 16)))
        {
            uCarry = BnAdd(pCur, iDigits, pCur, pB);
            if (BnSub(pAlt, iDigits, pCur, pMod) == 0 || uCarry != 0)
            {
                pTmp = pCur;
                pCur = pAlt;
                pAlt = pTmp;
            }
        }
    }
    memcpy(pOut, pCur, iDigits * 2);
}

// FUNCTION: 0x00227160 BnFromBytes
// static; eax = byte count, ecx = digit count (< 0: as many as the bytes need), edx = out, stack = big-endian bytes;
// an odd byte count puts the first byte alone in the leading digit; returns the digit count the bytes need
static int BnFromBytes(unsigned short *pOut, int iDigits, int iBytes, const unsigned char *pSrc)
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

// FUNCTION: 0x002271F0 EaRsaModExp
// static; eax = modulus bytes, ecx = exponent byte count, stack = out, base, modulus length, exponent bytes:
// out = base ^ exp mod modulus on big-endian byte strings; the exponents 3, 0x11 and 0x10001 are unrolled
static void EaRsaModExp(int iExpLen, unsigned char *pOut, const unsigned char *pMod, const unsigned char *pBase,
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
    unsigned char *pDst;

    iDigits = BnFromBytes(aMod, -1, iModLen, pMod);
    BnFromBytes(aBase, -1, iModLen, pBase);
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
    pDst = pOut; // a local: the parameter itself stays in its stack slot and is reloaded every iteration
    pDigit = &aResult[iDigits - iHalf];
    for (; iHalf > 0; iHalf--)
    {
        *pDst++ = (unsigned char)(*pDigit >> 8);
        *pDst++ = (unsigned char)*pDigit;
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

// FUNCTION: 0x00227600 EaRsaPad
// PKCS#1 type 2: 00 02 <non-zero random bytes> 00 <data>, over the whole modulus length
void EaRsaPad(EaRsaT *pRsa, const unsigned char *pData, int iLen)
{
    unsigned int uRand;
    unsigned char ucByte;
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
    i = pRsa->iModLen - iLen;
    pRsa->aBlock[0] = 0;
    pRsa->aBlock[1] = 2;
    pRsa->aBlock[i - 1] = 0;
    memcpy(&pRsa->aBlock[i], pData, iLen);
}

// FUNCTION: 0x002276A0 EaMemCopy
void EaMemCopy(void *pDst, const void *pSrc, int iLen)
{
    memcpy(pDst, pSrc, iLen);
}

// FUNCTION: 0x002276C0 EaRsaPublic
// block = block ^ exponent mod modulus, in place
void EaRsaPublic(EaRsaT *pRsa)
{
    EaRsaModExp(pRsa->iExpLen, (unsigned char *)pRsa, pRsa->aMod, (unsigned char *)pRsa, pRsa->iModLen, pRsa->aExp);
}

}
