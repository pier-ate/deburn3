// EA online SDK: the SDK's hash table (string and int keys), the shared address cache and their helpers
// (.text 0x221E80-0x222820, config/tu_split_eaonline.csv ea16). Non-/GL C compiled as C++ with C linkage
// (tools/srcsets.py). 0x222450 (704 bytes) is not done.
#include <string.h>
#include "eaonline/eaonline_221e80.h"

extern "C" {

void *DirtyMemAlloc(unsigned int uSize);                       // 0x1B9070
void DirtyMemFree(void *pMem);                                 // 0x1B9050
int NetConnElapsed(void);                                       // 0x243210 (tick)
void *EaDnsCreate(void);                                     // 0x2267E0
void EaDnsDestroy(void *pHandle);                             // 0x226800
int EaDnsAddHost(void *pHandle, int iArg, int iA, int iB);    // 0x2268A0

extern const unsigned char g_aEaCharMap[256];               // 0x370558 (case folding, 1 = skipped character)

EaCacheT *g_pEaCache;   // 0x41CFF8
int g_iEaCacheRefs;     // 0x41CFFC

// FUNCTION: 0x00221E80 _EaTableDestroy
void EaTableDestroy(EaTableT *pTable)
{
    void **pBlock;

    while (pTable->pBlocks != 0)
    {
        pBlock = (void **)pTable->pBlocks;
        pTable->pBlocks = *pBlock;
        DirtyMemFree(pBlock);
    }
    DirtyMemFree(pTable->apBucket);
    DirtyMemFree(pTable);
}

// FUNCTION: 0x00221EC0 _EaTableGrow (adds a block of iNodes nodes to the free list, returns the count or -1)
int EaTableGrow(EaTableT *pTable, int iNodes)
{
    EaNodeT *pBlock;
    EaNodeT *pNode;
    int iSize;

    if (iNodes < 1)
    {
        iNodes = 1;
    }
    iNodes++;
    iSize = iNodes * (int)sizeof(EaNodeT);
    pBlock = (EaNodeT *)DirtyMemAlloc(iSize);
    if (pBlock == 0)
    {
        return -1;
    }
    pBlock->pNext = (EaNodeT *)pTable->pBlocks;
    pTable->pBlocks = pBlock;
    for (pNode = pBlock + 1; pNode != pBlock + iNodes; pNode++)
    {
        pNode->pNext = pTable->pFree;
        pTable->pFree = pNode;
    }
    return iNodes - 1;
}

// FUNCTION: 0x00221F20 _EaTablePop (NONMATCHING registers: game keeps the bucket array in EDI and the bucket count in ESI and reloads pTable->apBucket inside the skip loop, ours caches it in ESI; tried: local array pointer first, count in a local; suspect: different load/alias structure; ea16e: a 240-s permuter run matched only with a dead `pTable++; pTable--;` in the loop (not landed): something in the game's loop body kills the CSE of pTable->apBucket, so look for an inlined helper / a pointer store there; best score 33) (removes some node and returns its value, 0 when empty)
void *EaTablePop(EaTableT *pTable)
{
    EaNodeT **apBucket;
    EaNodeT *pNode;
    int iBuckets;

    if (pTable->iCount == 0)
    {
        return 0;
    }
    apBucket = pTable->apBucket;
    if (apBucket[pTable->iPop] == 0)
    {
        iBuckets = pTable->iBuckets;
        do
        {
            pTable->iPop = (pTable->iPop + 1) % iBuckets;
        } while (pTable->apBucket[pTable->iPop] == 0);
    }
    pNode = apBucket[pTable->iPop];
    apBucket[pTable->iPop] = pNode->pNext;
    pNode->pNext = pTable->pFree;
    pTable->pFree = pNode;
    pTable->iCount--;
    return pNode->pValue;
}

// FUNCTION: 0x00221F80 _EaTableSlot (static: key in EDX, table on the stack; the hash is RankHashStr's, 0x83 * h + (c & 0x5F))
static int EaTableSlot(EaTableT *pTable, const char *pKey)
{
    unsigned int uHash;
    char c;

    uHash = 0;
    for (c = *pKey; c != 0; c = *++pKey)
    {
        if (c > ' ')
        {
            uHash = uHash * 0x83 + (c & 0x5F);
        }
    }
    return (int)(uHash & 0x7FFFFFFF) % pTable->iBuckets;
}

// FUNCTION: 0x00221FC0 _EaStrCmpI (case-insensitive compare through the character map; address stored at table +0x20)
int EaStrCmpI(const char *pA, const char *pB)
{
    unsigned char a;
    unsigned char b;
    int iDiff;

    do
    {
        do
        {
            a = g_aEaCharMap[(unsigned char)*pA++];
        } while (a == 1);
        do
        {
            b = g_aEaCharMap[(unsigned char)*pB++];
        } while (b == 1);
        iDiff = a - b;
        if (iDiff != 0)
        {
            return iDiff;
        }
    } while (a != 0);
    return 0;
}

// FUNCTION: 0x00222010 _EaTableInsert
int EaTableInsert(EaTableT *pTable, const char *pKey, void *pValue)
{
    EaNodeT *pNode;
    int iSlot;

    iSlot = EaTableSlot(pTable, pKey);
    if (pTable->pFree == 0)
    {
        if (EaTableGrow(pTable, (pTable->iCount * 3 + 10) / 2) <= 0)
        {
            return -1;
        }
    }
    pNode = pTable->pFree;
    pTable->pFree = pNode->pNext;
    pNode->pKey = (void *)pKey;
    pNode->pValue = pValue;
    pNode->pNext = pTable->apBucket[iSlot];
    pTable->apBucket[iSlot] = pNode;
    pTable->iCount++;
    return 1;
}

// FUNCTION: 0x00222080 _EaTableFind
void *EaTableFind(EaTableT *pTable, const char *pKey)
{
    EaNodeT *pNode;

    pNode = pTable->apBucket[EaTableSlot(pTable, pKey)];
    while (pNode != 0)
    {
        if (pTable->pfCompare((const char *)pNode->pKey, pKey) == 0)
        {
            return pNode->pValue;
        }
        pNode = pNode->pNext;
    }
    return 0;
}

// FUNCTION: 0x002220D0 _EaTableRemove
void *EaTableRemove(EaTableT *pTable, const char *pKey)
{
    EaNodeT **ppNode;
    EaNodeT *pNode;

    ppNode = &pTable->apBucket[EaTableSlot(pTable, pKey)];
    pNode = *ppNode;
    while (pNode != 0)
    {
        if (pTable->pfCompare((const char *)(*ppNode)->pKey, pKey) == 0)
        {
            *ppNode = pNode->pNext;
            pNode->pNext = pTable->pFree;
            pTable->iCount--;
            pTable->pFree = pNode;
            return pNode->pValue;
        }
        ppNode = &(*ppNode)->pNext;
        pNode = *ppNode;
    }
    return 0;
}

// FUNCTION: 0x00222130 _EaTableInsertInt
int EaTableInsertInt(EaTableT *pTable, int iKey, void *pValue)
{
    EaNodeT *pNode;
    int iSlot;

    iSlot = (iKey < 0 ? -iKey : iKey) % pTable->iBuckets;
    if (pTable->pFree == 0)
    {
        if (EaTableGrow(pTable, (pTable->iCount * 3 + 10) / 2) <= 0)
        {
            return -1;
        }
    }
    pNode = pTable->pFree;
    pTable->pFree = pNode->pNext;
    pNode->pKey = (void *)iKey;
    pNode->pValue = pValue;
    pNode->pNext = pTable->apBucket[iSlot];
    pTable->apBucket[iSlot] = pNode;
    pTable->iCount++;
    return 1;
}

// FUNCTION: 0x002221A0 _EaTableFindInt
void *EaTableFindInt(EaTableT *pTable, int iKey)
{
    EaNodeT *pNode;

    pNode = pTable->apBucket[(iKey < 0 ? -iKey : iKey) % pTable->iBuckets];
    while (pNode != 0)
    {
        if ((int)pNode->pKey == iKey)
        {
            return pNode->pValue;
        }
        pNode = pNode->pNext;
    }
    return 0;
}

// FUNCTION: 0x002221E0 _EaTableRemoveInt
void *EaTableRemoveInt(EaTableT *pTable, int iKey)
{
    EaNodeT **ppNode;
    EaNodeT *pNode;

    ppNode = &pTable->apBucket[(iKey < 0 ? -iKey : iKey) % pTable->iBuckets];
    pNode = *ppNode;
    while (pNode != 0)
    {
        if ((int)(*ppNode)->pKey == iKey)
        {
            *ppNode = pNode->pNext;
            pNode->pNext = pTable->pFree;
            pTable->pFree = pNode;
            pTable->iCount--;
            return pNode->pValue;
        }
        ppNode = &(*ppNode)->pNext;
        pNode = *ppNode;
    }
    return 0;
}

// FUNCTION: 0x00222230 _EaTableIterReset
void EaTableIterReset(EaTableT *pTable)
{
    pTable->iIter = 0;
    pTable->pIter = 0;
}

// FUNCTION: 0x00222240 _EaTableIterNext
void *EaTableIterNext(EaTableT *pTable, int *pKey)
{
    EaNodeT *pNode;

    if (pTable->pIter == 0)
    {
        while (pTable->iIter < pTable->iBuckets && pTable->apBucket[pTable->iIter] == 0)
        {
            pTable->iIter++;
        }
        if (pTable->iIter >= pTable->iBuckets)
        {
            return 0;
        }
        pTable->pIter = pTable->apBucket[pTable->iIter++];
    }
    pNode = pTable->pIter;
    pTable->pIter = pNode->pNext;
    if (pKey != 0)
    {
        *pKey = (int)pNode->pKey;
    }
    return pNode->pValue;
}

// FUNCTION: 0x002222B0 _EaTableCreate
EaTableT *EaTableCreate(int iNodes, int iBuckets)
{
    EaTableT *pTable;

    if (iNodes < 1)
    {
        iNodes = 1;
    }
    if (iBuckets < 16)
    {
        iBuckets = 16;
    }
    pTable = (EaTableT *)DirtyMemAlloc(sizeof(EaTableT));
    memset(pTable, 0, sizeof(EaTableT));
    pTable->iBuckets = iBuckets;
    pTable->apBucket = (EaNodeT **)DirtyMemAlloc(iBuckets * sizeof(EaNodeT *));
    memset(pTable->apBucket, 0, pTable->iBuckets * sizeof(EaNodeT *));
    pTable->pfCompare = EaStrCmpI;
    if (iNodes > 0)
    {
        EaTableGrow(pTable, iNodes);
    }
    return pTable;
}

// FUNCTION: 0x00222340 _EaCacheOldest (NONMATCHING the game spills the clock byte to a stack slot (push ecx; movzx edi,[ecx+8]; mov [esp+0x10],edi) and reloads it each iteration, ours keeps the cache in EDX and the clock in BL; tried: clock in a local (55, worse); suspect: original local the optimiser could not keep in a register; best score 47) (static, cache in ECX: index of the entry with the oldest stamp)
static unsigned int EaCacheOldest(EaCacheT *pCache)
{
    unsigned int uIndex;
    unsigned int uBest;
    unsigned int uAge;
    unsigned int i;

    uIndex = 0;
    uBest = 0;
    for (i = 0; i < pCache->uUsed; i++)
    {
        uAge = (unsigned char)(pCache->ucClock - pCache->aEntry[i].ucStamp);
        if (uBest < uAge)
        {
            uIndex = i;
            uBest = uAge;
        }
    }
    return uIndex;
}

// FUNCTION: 0x00222390 _EaCacheCreate (ref counted: later calls return the first cache)
EaCacheT *EaCacheCreate(int iEntries)
{
    EaCacheT *pCache;

    if (g_pEaCache != 0)
    {
        g_iEaCacheRefs++;
        return g_pEaCache;
    }
    pCache = (EaCacheT *)DirtyMemAlloc((iEntries + 1) * 32);
    if (pCache == 0)
    {
        return 0;
    }
    memset(pCache, 0, (iEntries + 1) * 32);
    pCache->uMax = iEntries;
    pCache->iTick0C = pCache->iTick10 = NetConnElapsed();
    pCache->pHandle = EaDnsCreate();
    if (pCache->pHandle == 0)
    {
        DirtyMemFree(pCache);
        return 0;
    }
    g_pEaCache = pCache;
    g_iEaCacheRefs = 1;
    return pCache;
}

// FUNCTION: 0x00222410 _EaCacheDestroy
void EaCacheDestroy(EaCacheT *pCache)
{
    if (--g_iEaCacheRefs > 0)
    {
        return;
    }
    EaDnsDestroy(pCache->pHandle);
    DirtyMemFree(pCache);
    g_pEaCache = 0;
    g_iEaCacheRefs = 0;
}

// FUNCTION: 0x00222710 _EaCacheTouch (NONMATCHING block layout: the game lays out [loop][append/replace pick][found-stamp block, `cmp eax,-1` first][fill][flags tail], ours puts the found block last; tried: break + index compare (122), iFound = -1 variant (94), stamp store order; suspect: inlined find helper returning -1; best score 94) (finds or adds the entry for a 20-byte key; -2 failed, -1 no result yet, else the result)
int EaCacheTouch(EaCacheT *pCache, const EaKeyT *pKey, int iArg0, int iArg1)
{
    EaCacheEntryT *pEntry;
    unsigned int i;
    unsigned int uFlags;
    int iFound;

    iFound = -1;
    for (i = 0; i < pCache->uUsed; i++)
    {
        if (memcmp(&pCache->aEntry[i], pKey, sizeof(EaKeyT)) == 0)
        {
            iFound = i;
            break;
        }
    }
    if (iFound == -1)
    {
        if (pCache->uUsed == pCache->uMax)
        {
            i = EaCacheOldest(pCache);
            pEntry = &pCache->aEntry[i];
        }
        else
        {
            pEntry = &pCache->aEntry[pCache->uUsed++];
        }
        pEntry->key = *pKey;
        pEntry->iArg0 = iArg0;
        pEntry->iArg1 = iArg1;
        pEntry->uFlags = 0x8000;
        pEntry->ucAge16 = pEntry->ucStamp = pCache->ucClock - 1;
    }
    else
    {
        pEntry = &pCache->aEntry[iFound];
        pEntry->ucStamp = pCache->ucClock - 1;
    }
    uFlags = pEntry->uFlags;
    if (uFlags & 0x2000)
    {
        return -2;
    }
    uFlags &= 0xFFFF0FFF;
    if (uFlags == 0)
    {
        return -1;
    }
    return uFlags;
}

// result record of the resolver poll 0x2268C0 (guessed from 0x222450's locals: the key, a result code, a status)
typedef struct EaDnsResultT
{
    EaKeyT key;                     // +0x00
    int iUnk14;                     // +0x14
    int iResult;                    // +0x18 address / error (clamped to 0xFFF)
    int aUnk1C[3];
    int iStatus;                    // +0x24 1 = answer for a name that has a callback pending
} EaDnsResultT;

int EaDnsQuery(void *pHandle, const char *pName, char *pText, int iFlag);                  // 0x226860
int EaDnsPoll(void *pHandle, char *pName, int *piLen, EaDnsResultT *pResult);              // 0x2268C0
int TagFieldSetNumber(char *pRecord, int iLength, const char *pName, int iValue);          // 0x213630
int TagFieldSetString(char *pRecord, int iLength, const char *pName, const char *pValue);  // 0x213970
const char *TagFieldFind(const char *pRecord, const char *pName);                           // 0x2134B0
int TagFieldGetNumber(const char *pData, int iDefval);                                      // 0x213DA0

// FUNCTION: 0x00222450 _EaCacheUpdate (NONMATCHING first draft, best score 206 (frame 0x2B4 vs 0x2C0): names of the two text fields and the poll record are guesses (the callee 0x2268C0's arguments are read off the stack set-up only))
// age the cache: expire stale entries, send queries for the entries that are due (at most one per 100 ms since
// the last send) and process the answers the resolver has ready
void EaCacheUpdate(EaCacheT *pCache)
{
    char aText[0x80];
    char aName[0x80];
    EaDnsResultT oResult;
    unsigned int uNow = (unsigned int)NetConnElapsed();
    unsigned int uSecs = (uNow - pCache->iTick0C) / 1000;
    unsigned int uDue;
    unsigned int uSent = 0;
    unsigned int i;
    int iLen;

    if (uSecs > 0)
    {
        pCache->ucClock += (unsigned char)uSecs;
        pCache->iTick0C += uSecs * 1000;
    }
    uDue = (uNow - pCache->iTick10) / 100;
    for (i = 0; i < pCache->uUsed; i++)
    {
        EaCacheEntryT *pEntry = &pCache->aEntry[i];

        if (pEntry->ucAge16 == pCache->ucClock)
        {
            if ((unsigned char)(pCache->ucClock - pEntry->ucStamp) >= 60)
            {
                pCache->aEntry[i] = pCache->aEntry[pCache->uUsed - 1];
                pCache->uUsed--;
            }
            else
            {
                pEntry->uFlags = 0x8000;
                pEntry->ucStamp = pEntry->ucAge16 = (unsigned char)(pCache->ucClock - 1);
            }
        }
        if ((pEntry->uFlags & 0x8000) && (uSent < uDue))
        {
            aText[0] = 0;
            TagFieldSetNumber(aText, 0x80, "NAME", 0);
            TagFieldSetString(aText, 0x80, "ADDR", (const char *)&pEntry->key);
            EaDnsQuery(pCache->pHandle, (const char *)&pEntry->key, aText, -1);
            pEntry->uFlags = (pEntry->uFlags & 0xFFF) | 0x4000;
            pEntry->ucStamp = pEntry->ucAge16 = (unsigned char)(pCache->ucClock - 1);
            uSent++;
            pCache->iTick10 = (int)uNow;
        }
        if ((pEntry->uFlags & 0x4000) && ((unsigned char)(pCache->ucClock - pEntry->ucAge16 - 1) == 4))
        {
            pEntry->uFlags = 0x2000;
            if (pEntry->iArg0)
            {
                ((void (*)(EaKeyT *, int, int))pEntry->iArg0)(&pEntry->key, 0x2000, pEntry->iArg1);
            }
        }
    }
    iLen = 0x80;
    while (EaDnsPoll(pCache->pHandle, aName, &iLen, &oResult))
    {
        if ((oResult.iStatus == 1) && (pCache->iArg14 != 0))
        {
            ((void (*)(char *, int, int))pCache->iArg14)(aName, oResult.iResult, pCache->iArg18);
        }
        else
        {
            int iIndex = TagFieldGetNumber(TagFieldFind(aName, "NAME"), 0);
            EaCacheEntryT *pEntry = 0;

            if ((iIndex >= 0) && ((unsigned int)iIndex < pCache->uUsed)
                && (memcmp(&pCache->aEntry[iIndex].key, &oResult.key, sizeof(EaKeyT)) == 0))
            {
                pEntry = &pCache->aEntry[iIndex];
            }
            else
            {
                for (i = 0; i < pCache->uUsed; i++)
                {
                    if (memcmp(&pCache->aEntry[i].key, &oResult.key, sizeof(EaKeyT)) == 0)
                    {
                        pEntry = &pCache->aEntry[i];
                        break;
                    }
                }
            }
            if (pEntry != 0)
            {
                if (oResult.iResult > 0xFFF)
                {
                    oResult.iResult = 0xFFF;
                }
                pEntry->uFlags = (unsigned short)oResult.iResult;
                if (pEntry->iArg0)
                {
                    ((void (*)(EaKeyT *, int, int))pEntry->iArg0)(&oResult.key, oResult.iResult, pEntry->iArg1);
                }
            }
        }
        iLen = 0x80;
    }
}

// FUNCTION: 0x002227F0 _EaCacheStart (stores two arguments, then a tail call into 0x2268A0 on the handle)
int EaCacheStart(EaCacheT *pCache, int iArg, int iArg14, int iArg18)
{
    pCache->iArg14 = iArg14;
    pCache->iArg18 = iArg18;
    return EaDnsAddHost(pCache->pHandle, iArg, 0, 0);
}

}
