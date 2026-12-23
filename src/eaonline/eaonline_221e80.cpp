// EA online SDK: the SDK's hash table (string and int keys), the shared address cache and their helpers
// (.text 0x221E80-0x222820, config/tu_split_eaonline.csv ea16). Non-/GL C compiled as C++ with C linkage
// (tools/srcsets.py).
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

// FUNCTION: 0x00221F20 _EaTablePop (removes some node and returns its value, 0 when empty)
// ea20e: 33 -> MATCH with the skip loop's cursor stored through `int *pPop = &pTable->iPop` (the store through a
// pointer kills the CSE of pTable->apBucket, as ea16e's dead `pTable++; pTable--;` did); an inline helper did not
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
        // the cursor is stepped through a pointer to the member: the store may alias pTable->apBucket, so the
        // game reloads it every pass (ea20e)
        int *pPop = &pTable->iPop;

        iBuckets = pTable->iBuckets;
        do
        {
            *pPop = (*pPop + 1) % iBuckets;
        } while (pTable->apBucket[*pPop] == 0);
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

// FUNCTION: 0x00222340 _EaCacheOldest
// ea20e: the bound in a local (the game's EBP), the age as the int difference masked `& 0xFF` (the clock's
// zero-extended copy spilled to a slot) and `i = 0` at the declaration (the counter zeroed first): 47 -> 3 -> MATCH
//(static, cache in ECX: index of the entry with the oldest stamp)
static unsigned int EaCacheOldest(EaCacheT *pCache)
{
    unsigned int uIndex;
    unsigned int uBest;
    unsigned int uAge;
    unsigned int i = 0;
    unsigned int uUsed = pCache->uUsed;

    uIndex = 0;
    uBest = 0;
    for (; i < uUsed; i++)
    {
        uAge = (pCache->ucClock - pCache->aEntry[i].ucStamp) & 0xFF;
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

// FUNCTION: 0x00222710 _EaCacheTouch
// finds or adds the entry for a 20-byte key; -2 failed, -1 no result yet, else the result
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
    // the found arm first (ea22e: `iFound == -1` with the arms the other way round put the found block last, 94)
    if (iFound != -1)
    {
        pEntry = &pCache->aEntry[iFound];
        pEntry->ucStamp = pCache->ucClock - 1;
    }
    else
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
    int aUnk1C[2];
    int iStatus;                   // +0x24 1 = answer for a name that has a callback pending
} EaDnsResultT;

int EaDnsQuery(void *pHandle, const char *pName, char *pText, int iFlag);                  // 0x226860
int EaDnsPoll(void *pHandle, char *pName, int *piLen, EaDnsResultT *pResult);              // 0x2268C0
int TagFieldSetNumber(char *pRecord, int iLength, const char *pName, int iValue);          // 0x213630
int TagFieldSetString(char *pRecord, int iLength, const char *pName, const char *pValue);  // 0x213970
const char *TagFieldFind(const char *pRecord, const char *pName);                           // 0x2134B0
int TagFieldGetNumber(const char *pData, int iDefval);                                      // 0x213DA0

// the index of the entry with key pKey, or -1
static __forceinline int EaCacheIndex(EaCacheT *pCache, EaKeyT *pKey)
{
    unsigned int i;

    for (i = 0; i < pCache->uUsed; i++)
    {
        if (memcmp(&pCache->aEntry[i].key, pKey, sizeof(EaKeyT)) == 0)
        {
            return (int)i;
        }
    }
    return -1;
}

// FUNCTION: 0x00222450 _EaCacheUpdate (NONMATCHING 78 (j1s, was 206: one text buffer, the key search in an inlined
// helper, the masked differences in int); left: register rotations in the send loop and pCache loaded after the first
// call where the game loads it at entry. The names in the poll record are guesses)
// age the cache: expire stale entries, send queries for the entries that are due (at most one per 100 ms since
// the last send) and process the answers the resolver has ready
void EaCacheUpdate(EaCacheT *pCache)
{
    char aText[0x80];
    EaDnsResultT oResult;
    unsigned int uNow = (unsigned int)NetConnElapsed();
    unsigned int uSecs = (uNow - pCache->iTick0C) / 1000;
    unsigned int uDue;
    unsigned int uSent;
    unsigned int i;
    int iLen;

    if (uSecs > 0)
    {
        pCache->ucClock += (unsigned char)uSecs;
        pCache->iTick0C += uSecs * 1000;
    }
    uDue = (uNow - pCache->iTick10) / 100;
    for (i = uSent = 0; i < pCache->uUsed; i++)
    {
        EaCacheEntryT *pEntry = &pCache->aEntry[i];

        if (pEntry->ucAge16 == pCache->ucClock)
        {
            if (((pCache->ucClock - pEntry->ucStamp) & 0xFF) >= 60u)
            {
                pCache->aEntry[i] = pCache->aEntry[pCache->uUsed - 1];
                pCache->uUsed--;
            }
            else
            {
                pEntry->uFlags = 0x8000;
                pEntry->ucAge16 = pEntry->ucStamp = (unsigned char)(pCache->ucClock - 1);
            }
        }
        if ((pEntry->uFlags & 0x8000) && (uSent < uDue))
        {
            aText[0] = 0;
            TagFieldSetNumber(aText, 0x80, "NAME", i);      // the entry's index: the answer comes back with it
            TagFieldSetString(aText, 0x80, "ADDR", (const char *)&pEntry->key);
            EaDnsQuery(pCache->pHandle, (const char *)&pEntry->key, aText, -1);
            pEntry->uFlags = (pEntry->uFlags & 0xFFF) | 0x4000;
            pEntry->ucAge16 = pEntry->ucStamp = (unsigned char)(pCache->ucClock - 1);
            pCache->iTick10 = (int)uNow;
            uSent++;
        }
        if ((pEntry->uFlags & 0x4000) && (((pCache->ucClock - pEntry->ucAge16 - 1) & 0xFF) == 4))
        {
            pEntry->uFlags = 0x2000;
            if (pEntry->iArg0)
            {
                ((void (*)(EaKeyT *, int, int))pEntry->iArg0)(&pEntry->key, 0x2000, pEntry->iArg1);
            }
        }
    }
    iLen = 0x80;
    while (EaDnsPoll(pCache->pHandle, aText, &iLen, &oResult))
    {
        if ((oResult.iStatus == 1) && (pCache->iArg14 != 0))
        {
            ((void (*)(EaKeyT *, int, int))pCache->iArg14)(&oResult.key, oResult.iResult, pCache->iArg18);
        }
        else
        {
            EaCacheEntryT *pEntries = pCache->aEntry;
            int iIndex = TagFieldGetNumber(TagFieldFind(aText, "NAME"), 0);
            EaCacheEntryT *pEntry;

            if (iIndex >= 0 && iIndex < (int)pCache->uUsed
                && memcmp(&pEntries[iIndex].key, &oResult.key, sizeof(EaKeyT)) == 0)
            {
                pEntry = pEntries + iIndex;
            }
            else
            {
                iIndex = EaCacheIndex(pCache, &oResult.key);
                pEntry = (iIndex == -1) ? 0 : pEntries + iIndex;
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
