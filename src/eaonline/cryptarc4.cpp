// EA online SDK: CryptArc4, an RC4 variant whose key schedule is mixed with a CRC-32 table, and a sort.
// C code, compiled without /GL (see tagfield.cpp).
#include <string.h>
#include "eaonline/cryptarc4.h"

extern "C" {

// 0x370658: the CRC-32 table (polynomial 0xEDB88320)
static const unsigned int g_auArc4Crc[256] =
{
#include "arc4crc.inc"
};

// the initialisers must stay: with them the zero data stand in this order in memory
CryptArc4T g_Arc4Random = { 0 };  // 0x41D000 (the random bytes of CryptArc4Text)
int g_iArc4Init = 0;            // 0x41D108

#define ARC4_CRC(uCrc, uByte) (((uCrc) >> 8) ^ g_auArc4Crc[((uCrc) & 0xFF) ^ (uByte)])

// FUNCTION: 0x00222820 _CryptArc4Init
void CryptArc4Init(CryptArc4T *pState, const unsigned char *pKey, int iKeyLen, int iIter)
{
    unsigned int uCrc;
    unsigned char uByte;
    int iRounds;
    int k;
    int i;

    if (g_iArc4Init == 0)
    {
        g_iArc4Init = 1;
        CryptArc4Init(&g_Arc4Random, (const unsigned char *)"hello world", -1, 10);
    }
    if (iIter < 0)
    {
        iIter = -iIter;
    }
    else
    {
        for (i = 0; i < 256; i++)
        {
            pState->aState[i] = (unsigned char)i;
        }
        pState->ucI = 0;
        pState->uCrc = 0;
    }
    if (iKeyLen < 0)
    {
        iKeyLen = 0;
        while (pKey[iKeyLen] != 0)
        {
            iKeyLen++;
        }
    }
    if (iKeyLen > 0)
    {
        iRounds = iIter << 8;
        uCrc = 0;
        for (k = 0; k < iRounds; k++)
        {
            uCrc = ARC4_CRC(uCrc, pKey[k % iKeyLen]);
            uByte = pState->aState[k & 0xFF];
            uCrc = ARC4_CRC(uCrc, uByte);
            pState->aState[k & 0xFF] = pState->aState[uCrc & 0xFF];
            pState->aState[uCrc & 0xFF] = (unsigned char)uByte;
        }
    }
}

// FUNCTION: 0x00222920 _CryptArc4Apply
void CryptArc4Apply(CryptArc4T *pState, unsigned char *pData, int iLen)
{
    unsigned char ucI;
    unsigned int uCrc;
    unsigned char uA;
    unsigned char uB;
    unsigned char *pA;

    ucI = pState->ucI;
    uCrc = pState->uCrc;
    while (iLen > 0)
    {
        uCrc = ARC4_CRC(uCrc, (unsigned int)pState->aState[ucI]);
        ucI++;
        pA = &pState->aState[ucI];
        uA = *pA;
        uB = pState->aState[uCrc & 0xFF];
        *pA = (unsigned char)uB;
        pState->aState[uCrc & 0xFF] = (unsigned char)uA;
        *pData ^= pState->aState[(uA - uB) & 0xFF];
        pData++;
        iLen--;
    }
    pState->uCrc = uCrc;
    pState->ucI = ucI;
}

// FUNCTION: 0x002229C0 _CryptArc4Text
// enciphers the text pSeed with the key into iLen - 1 characters from 0x20 to 0x7F and a NUL. The text's end becomes an
// enciphered 0x7F; what is left behind it, or all of it when pSeed is 0, is filled with random characters. Returns 0
int CryptArc4Text(char *pOut, int iLen, const char *pSeed, const unsigned char *pKey, int iKeyLen, int iIter)
{
    CryptArc4T local;
    unsigned char ucKey;
    unsigned char ucChar;

    ucKey = 0;
    CryptArc4Init(&local, pKey, iKeyLen, iIter);
    CryptArc4Init(&g_Arc4Random, pKey, iKeyLen, -iIter);
    CryptArc4Init(&g_Arc4Random, (const unsigned char *)"ru paranoid?", -1, -1);
    while (iLen > 1)
    {
        if (pSeed == 0)
        {
            // the random byte must be drawn into the character itself
            CryptArc4Apply(&g_Arc4Random, &ucChar, 1);
            ucChar = (unsigned char)((ucChar & 0x3F) + 0x20);
        }
        else
        {
            // the assignment must stay inside the test
            if ((ucChar = *pSeed++) == 0)
            {
                pSeed = 0;
            }
        }
        if (ucChar < 0x20 || ucChar >= 0x7F)
        {
            ucChar = 0x7F;
        }
        CryptArc4Apply(&local, &ucKey, 1);
        *pOut++ = (char)(((ucKey % 0x60) + ucChar + 0x40) % 0x60 + 0x20);
        iLen--;
    }
    if (iLen > 0)
    {
        *pOut = 0;
    }
    return 0;
}

void *DirtyMemAlloc(int iSize);                 // 0x1B9070
void DirtyMemFree(void *pMem);                  // 0x1B9050

// FUNCTION: 0x00222AE0 _EaSortCtx
// qsort with a context pointer: the comparator gets pCtx first. Up to 511 elements the tables, and up to 1 KB per element
// the place for one, stand on the stack, else they come from DirtyMemAlloc. A merge sort over pointers (it starts from the
// runs that are in order already), then the elements are moved into place along the cycles of the permutation
void EaSortCtx(void *pCtx, void *pBase, int iCount, int iSize, int (*pCmp)(void *, void *, void *))
{
    char aTmpStack[0x400];
    int aRunsStack[0x200];
    char *aPtrStack[2][0x200];
    int *aRuns;             // the run lengths, ended by two zeros
    char **aBuf[2];         // the element pointers, merged back and forth
    char *pTmp;
    char *pElem;
    char *pEnd;
    char **pPtr;
    char **pLeft;
    char **pRight;
    char **pLeftEnd;
    char **pRightEnd;
    char **pOut;
    int *pRun;
    int *pRunOut;
    int iPass;
    int nLeft;
    int nRight;
    int iPos;
    int iCur;
    int iNext;

    if (iCount < 2)
    {
        return;
    }
    if (iCount < 0x200)
    {
        aRuns = aRunsStack;
        aBuf[0] = aPtrStack[0];
        aBuf[1] = aPtrStack[1];
    }
    else
    {
        aRuns = (int *)DirtyMemAlloc(iCount * 4);
        aBuf[0] = (char **)DirtyMemAlloc(iCount * 4);
        aBuf[1] = (char **)DirtyMemAlloc(iCount * 4);
    }
    if (iSize <= 0x400)
    {
        pTmp = aTmpStack;
    }
    else
    {
        pTmp = (char *)DirtyMemAlloc(iSize);
    }

    // the initial runs of ordered elements
    pElem = (char *)pBase;
    pEnd = pElem + iCount * iSize;
    pPtr = aBuf[0];
    *pPtr = pElem;
    pElem += iSize;
    pRun = aRuns;
    *pRun = 1;
    for (; pElem != pEnd; pElem += iSize)
    {
        if (pCmp(pCtx, *pPtr, pElem) <= 0)
        {
            ++*pRun;
        }
        else
        {
            *++pRun = 1;
        }
        *++pPtr = pElem;
    }
    ++pRun;
    pRun[0] = 0;
    pRun[1] = 0;

    // merge the runs pairwise until one is left
    for (iPass = 0; aRuns[1] != 0; iPass++)
    {
        pRun = pRunOut = aRuns;
        pOut = aBuf[~iPass & 1];
        pLeft = aBuf[iPass & 1];
        for (;;)
        {
            nLeft = *pRun++;
            nRight = *pRun++;
            pLeftEnd = pLeft + nLeft;
            pRight = pLeftEnd;
            pRightEnd = pRight + nRight;
            if (nLeft == 0)
            {
                break;
            }
            for (;;)
            {
                if (pLeft == pLeftEnd)
                {
                    if (pRight == pRightEnd)
                    {
                        break;
                    }
                    *pOut++ = *pRight++;
                }
                else if (pRight == pRightEnd)
                {
                    *pOut++ = *pLeft++;
                }
                else if (pCmp(pCtx, *pLeft, *pRight) <= 0)
                {
                    *pOut++ = *pLeft++;
                }
                else
                {
                    *pOut++ = *pRight++;
                }
            }
            *pRunOut++ = nRight + nLeft;
            pLeft = pRightEnd;
        }
        *pRunOut++ = 0;
        *pRunOut = 0;
    }

    // move the elements into place: follow every cycle of the permutation
    if (iPass != 0)
    {
        pPtr = aBuf[iPass & 1];
        for (iPos = 0; iPos < iCount; iPos++)
        {
            if (pPtr[iPos] != 0)
            {
                memcpy(pTmp, pPtr[iPos], iSize);
                iCur = iPos;
                while ((iNext = (int)(pPtr[iCur] - (char *)pBase) / iSize) != iPos)
                {
                    memcpy(pPtr[iCur], pPtr[iNext], iSize);
                    pPtr[iCur] = 0;
                    iCur = iNext;
                }
                memcpy(pPtr[iCur], pTmp, iSize);
                pPtr[iCur] = 0;
            }
        }
    }
    if (aRuns != aRunsStack)
    {
        DirtyMemFree(aRuns);
        DirtyMemFree(aBuf[0]);
        DirtyMemFree(aBuf[1]);
    }
    if (pTmp != aTmpStack)
    {
        DirtyMemFree(pTmp);
    }
}

}
