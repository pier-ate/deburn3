// EA online SDK: CryptArc4, an RC4 variant whose key schedule is mixed with a CRC-32 table
// (.text 0x222820-0x222EB0, config/tu_split_eaonline.csv ea17). Non-/GL C compiled as C++ with C linkage
// (tools/srcsets.py). 0x222AE0 (886 bytes) is not done.
#include <string.h>
#include "eaonline/cryptarc4.h"

extern "C" {

extern const unsigned int g_auArc4Crc[256];                 // 0x370658 (CRC-32 table)
extern const unsigned char g_aCharMapSigned[256];           // 0x370A78 (case folding, 1 = skipped character)

CryptArc4T g_Arc4Test;      // 0x41D000 (state of the self-test / the shared text generator)
int g_iArc4Init;            // 0x41D108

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
        CryptArc4Init(&g_Arc4Test, (const unsigned char *)"hello world", -1, 10);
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

// FUNCTION: 0x002229C0 _CryptArc4Text (iLen - 1 printable characters, a seed text shifts the keystream, then a NUL;
// returns 0: the game's `xor eax,eax`). ea20e: two byte locals, the test-stream byte drawn into ucChar itself (one
// slot, stored after every write because its address is taken), `if ((ucChar = *pSeed++) == 0)` (71 -> 63 -> MATCH)
int CryptArc4Text(char *pOut, int iLen, const char *pSeed, const unsigned char *pKey, int iKeyLen, int iIter)
{
    CryptArc4T local;
    unsigned char ucKey;
    unsigned char ucChar;

    ucKey = 0;
    CryptArc4Init(&local, pKey, iKeyLen, iIter);
    CryptArc4Init(&g_Arc4Test, pKey, iKeyLen, -iIter);
    CryptArc4Init(&g_Arc4Test, (const unsigned char *)"ru paranoid?", -1, -1);
    while (iLen > 1)
    {
        if (pSeed == 0)
        {
            // the test stream byte is drawn into the character itself (the game's one byte at L+2)
            CryptArc4Apply(&g_Arc4Test, &ucChar, 1);
            ucChar = (unsigned char)((ucChar & 0x3F) + 0x20);
        }
        else
        {
            // the assignment inside the test keeps this arm right after the stream arm (ea20e)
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

// FUNCTION: 0x00222E60 _CryptStrCmpI (as EaStrCmpI 0x221FC0, signed characters and its own map)
int CryptStrCmpI(const char *pA, const char *pB)
{
    unsigned char a;
    unsigned char b;
    int iDiff;

    do
    {
        do
        {
            a = g_aCharMapSigned[*pA++];
        } while (a == 1);
        do
        {
            b = g_aCharMapSigned[*pB++];
        } while (b == 1);
        iDiff = a - b;
        if (iDiff != 0)
        {
            return iDiff;
        }
    } while (a != 0);
    return 0;
}

void *DirtyMemAlloc(int iSize);                 // 0x1B9070
void DirtyMemFree(void *pMem);                  // 0x1B9050

// FUNCTION: 0x00222AE0 _EaSortCtx (NONMATCHING first draft, best score 366 (frame 0x365 vs 0x376 bytes; the game's stack arrays are one 0x1C28 frame): a natural merge sort over a pointer array (runs of already ordered elements, merged pairwise between two pointer arrays), then the elements are moved into place along the permutation cycles)
// qsort with a context pointer: the comparator gets pCtx first; at most 512 elements and 1 KB per element are
// sorted on the stack, more through DirtyMemAlloc
void EaSortCtx(void *pCtx, void *pBase, int iCount, int iSize, int (*pCmp)(void *, void *, void *))
{
    int aRunsStack[0x200 + 2];
    char *aPtrStackA[0x200];
    char *aPtrStackB[0x200];
    char aTmpStack[0x400];
    int *aRuns;
    char **aBuf[2];
    char *pTmp;
    char **pSrc;
    char **pDst;
    char **pLeft;
    char **pRight;
    char **pLeftEnd;
    char **pRightEnd;
    char **pOut;
    int *pRunIn;
    int *pRunOut;
    int iPass;
    int nLeft;
    int nRight;
    int iPos;
    int iCur;
    int iNext;
    int i;

    if (iCount < 2)
    {
        return;
    }
    if (iCount < 0x200)
    {
        aRuns = aRunsStack;
        aBuf[0] = (char **)aPtrStackA;
        aBuf[1] = (char **)aPtrStackB;
    }
    else
    {
        aRuns = (int *)DirtyMemAlloc(iCount * 4);
        aBuf[0] = (char **)DirtyMemAlloc(iCount * 4);
        aBuf[1] = (char **)DirtyMemAlloc(iCount * 4);
    }
    pTmp = (iSize > 0x400) ? (char *)DirtyMemAlloc(iSize) : aTmpStack;

    // the initial runs of ordered elements
    {
        char *pElem = (char *)pBase;
        char *pEnd = pElem + iCount * iSize;
        int *pRun = aRuns;
        char **pPtr = aBuf[0];

        *pPtr = pElem;
        pElem += iSize;
        *pRun = 1;
        while (pElem != pEnd)
        {
            if (pCmp(pCtx, *pPtr, pElem) > 0)
            {
                ++pRun;
                *pRun = 1;
            }
            else
            {
                ++*pRun;
            }
            ++pPtr;
            *pPtr = pElem;
            pElem += iSize;
        }
        ++pRun;
        pRun[0] = 0;
        pRun[1] = 0;
    }

    // merge the runs pairwise until one is left
    iPass = 0;
    if (aRuns[1] != 0)
    {
        do
        {
            pSrc = aBuf[iPass & 1];
            pDst = aBuf[~iPass & 1];
            pRunIn = aRuns;
            pRunOut = aRuns;
            pLeft = pSrc;
            pOut = pDst;
            while (*pRunIn != 0)
            {
                nLeft = pRunIn[0];
                nRight = pRunIn[1];
                pRunIn += 2;
                pLeftEnd = pLeft + nLeft;
                pRight = pLeftEnd;
                pRightEnd = pRight + nRight;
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
                    else if (pCmp(pCtx, *pLeft, *pRight) > 0)
                    {
                        *pOut++ = *pRight++;
                    }
                    else
                    {
                        *pOut++ = *pLeft++;
                    }
                }
                *pRunOut++ = nLeft + nRight;
                pLeft = pRightEnd;
            }
            pRunOut[0] = 0;
            pRunOut[1] = 0;
            ++iPass;
        } while (aRuns[1] != 0);
    }

    // move the elements into place: follow every cycle of the permutation
    if (iPass != 0)
    {
        pSrc = aBuf[iPass & 1];
        for (iPos = 0; iPos < iCount; iPos++)
        {
            if (pSrc[iPos] == 0)
            {
                continue;
            }
            memcpy(pTmp, pSrc[iPos], iSize);
            iCur = iPos;
            iNext = (int)(pSrc[iCur] - (char *)pBase) / iSize;
            while (iNext != iPos)
            {
                memcpy(pSrc[iCur], pSrc[iNext], iSize);
                pSrc[iCur] = 0;
                iCur = iNext;
                iNext = (int)(pSrc[iCur] - (char *)pBase) / iSize;
            }
            memcpy(pSrc[iCur], pTmp, iSize);
            pSrc[iCur] = 0;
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
    (void)i;
}

}
