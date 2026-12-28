// EA online SDK: the SDK's hash table (string and int keys) and the shared cache of ping times.
// C code, compiled without /GL (see tagfield.cpp).
#include <string.h>
#include "eaonline/hashtable.h"

extern "C" {

void *DirtyMemAlloc(unsigned int uSize);                       // 0x1B9070
void DirtyMemFree(void *pMem);                                 // 0x1B9050
int NetTick(void);                                       // 0x243210 (tick)
void *EaDnsCreate(void);                                     // 0x2267E0
void EaDnsDestroy(void *pHandle);                             // 0x226800
int EaDnsAddHost(void *pHandle, int iArg, int iA, int iB);    // 0x2268A0

// 0x370558: case folding for the name compare, 1 = skipped character
static const unsigned char g_aEaCharMap[256] =
{
#include "eacharmap.inc"
};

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

// FUNCTION: 0x00221F20 _EaTablePop
// removes some node and returns its value, 0 when empty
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
        // ONLY-MATCHING: the cursor must be stepped through a pointer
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

// FUNCTION: 0x00221F80 _EaTableSlot (the hash is RankHashStr's, 0x83 * h + (c & 0x5F))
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

// the next value and, when pKey is not 0, its key; 0 at the end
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
// index of the entry that nobody has asked for the longest. The age must be the int difference masked with & 0xFF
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
    pCache->iTick0C = pCache->iTick10 = NetTick();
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

// a finished ping from EaDnsGetResult 0x2268C0: EaDnsInfoT of hostlookup.h under other names
typedef struct EaDnsResultT
{
    EaKeyT key;                     // +0x00 the user's address text, "$" and 16 hex digits
    int iUnk14;                     // +0x14 the last four bytes of that text's field, always 0
    int iResult;                    // +0x18 the ping in ms
    int aUnk1C[2];                  // +0x1C the ping's id; nothing
    int iStatus;                   // +0x24 1 = the ping of EA's server (EaCacheStart)
} EaDnsResultT;

int EaDnsAddUser(void *pHandle, const char *pName, char *pText, int iFlag);                  // 0x226860
int EaDnsGetResult(void *pHandle, char *pName, int *piLen, EaDnsResultT *pResult);              // 0x2268C0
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

// FUNCTION: 0x00222450 _EaCacheUpdate
// The cache's work of a frame. An entry is pinged when it is new and again 255 seconds after its last ping (the clock is a
// byte that counts seconds), or dropped then when nobody has asked for it for 60 seconds. At most one ping starts per 100 ms
// since the last. A ping without an answer after 4 seconds has failed; then the pings that have ended are stored
void EaCacheUpdate(EaCacheT *pCache)
{
    char aText[0x80];
    EaDnsResultT oResult;
    EaCacheEntryT *pEntries = pCache->aEntry;
    unsigned int uNow = (unsigned int)NetTick();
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
    for (uSent = i = 0; i < pCache->uUsed; i++)
    {
        EaCacheEntryT *pEntry = &pEntries[i];

        if (pEntry->ucAge16 == pCache->ucClock)
        {
            if (((pCache->ucClock - pEntry->ucStamp) & 0xFF) >= 60u)
            {
                pEntries[i] = pEntries[pCache->uUsed - 1];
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
            TagFieldSetNumber(aText, 0x80, "ID", i);     // the entry's index: the answer comes back with it
            TagFieldSetString(aText, 0x80, "ADDR", (const char *)&pEntry->key);
            EaDnsAddUser(pCache->pHandle, (const char *)&pEntry->key, aText, -1);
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
    while (EaDnsGetResult(pCache->pHandle, aText, &iLen, &oResult))
    {
        if ((oResult.iStatus == 1) && (pCache->iArg14 != 0))
        {
            ((void (*)(EaKeyT *, int, int))pCache->iArg14)(&oResult.key, oResult.iResult, pCache->iArg18);
        }
        else
        {
            int iIndex = TagFieldGetNumber(TagFieldFind(aText, "ID"), 0);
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

// FUNCTION: 0x00222710 _EaCacheTouch
// the ping of the address pKey in ms, -1 = not known yet, -2 = no answer. A new address gets an entry (in a full cache the
// one of the address that nobody has asked for the longest) and is pinged by the next EaCacheUpdate; iArg0 is then called
// with the key, the result and iArg1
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
    // the arm for "found" must come first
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

// FUNCTION: 0x002227F0 _EaCacheStart
// pings EA's server. EaCacheUpdate then calls iArg14 with the key of user 0, the ping in ms and iArg18; without an answer it
// calls nothing. iArg, the server's address, is not used
int EaCacheStart(EaCacheT *pCache, int iArg, int iArg14, int iArg18)
{
    pCache->iArg14 = iArg14;
    pCache->iArg18 = iArg18;
    return EaDnsAddHost(pCache->pHandle, iArg, 0, 0);
}

}
