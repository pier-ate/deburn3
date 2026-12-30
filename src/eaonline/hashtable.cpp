// EA online SDK: the SDK's hash table (string and int keys) and the shared cache of ping times.
// C code, compiled without /GL (see tagfield.cpp).
#include <string.h>
#include "eaonline/hashtable.h"
#include "eaonline/protoping.h"

extern "C" {

void *DirtyMemAlloc(unsigned int uSize);                       // 0x1B9070
void DirtyMemFree(void *pMem);                                 // 0x1B9050
int NetTick(void);                                       // 0x243210 (tick)

// 0x370558: case folding for the name compare, 1 = skipped character
static const unsigned char g_aEaCharMap[256] =
{
#include "eacharmap.inc"
};

PingManagerT *g_pPingManager;   // 0x41CFF8
int g_iPingManagerRefs;     // 0x41CFFC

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

// adds a value; whether the key is there already isn't checked, and its text has to stay where it is. 1, or -1 = no memory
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

// FUNCTION: 0x00222340 _PingManagerFindRecordLRU
// index of the entry that has gone the longest without being asked for or pinged. The age must be the int difference masked with & 0xFF
static unsigned int PingManagerFindRecordLRU(PingManagerT *pCache)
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

// FUNCTION: 0x00222390 _PingManagerCreate (ref counted: later calls return the first cache)
PingManagerT *PingManagerCreate(int iEntries)
{
    PingManagerT *pCache;

    if (g_pPingManager != 0)
    {
        g_iPingManagerRefs++;
        return g_pPingManager;
    }
    pCache = (PingManagerT *)DirtyMemAlloc((iEntries + 1) * 32);
    if (pCache == 0)
    {
        return 0;
    }
    memset(pCache, 0, (iEntries + 1) * 32);
    pCache->uMax = iEntries;
    pCache->iClockTick = pCache->iLastPingTick = NetTick();
    pCache->pPing = ProtoPingCreate();
    if (pCache->pPing == 0)
    {
        DirtyMemFree(pCache);
        return 0;
    }
    g_pPingManager = pCache;
    g_iPingManagerRefs = 1;
    return pCache;
}

// FUNCTION: 0x00222410 _PingManagerDestroy
void PingManagerDestroy(PingManagerT *pCache)
{
    if (--g_iPingManagerRefs > 0)
    {
        return;
    }
    ProtoPingDestroy(pCache->pPing);
    DirtyMemFree(pCache);
    g_pPingManager = 0;
    g_iPingManagerRefs = 0;
}

int TagFieldSetNumber(char *pRecord, int iLength, const char *pName, int iValue);          // 0x213630
int TagFieldSetString(char *pRecord, int iLength, const char *pName, const char *pValue);  // 0x213970
const char *TagFieldFind(const char *pRecord, const char *pName);                           // 0x2134B0
int TagFieldGetNumber(const char *pData, int iDefval);                                      // 0x213DA0

// the index of the entry with key pKey, or -1
static __forceinline int PingManagerFindRecord(PingManagerT *pCache, EaKeyT *pKey)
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

// FUNCTION: 0x00222450 _PingManagerUpdate
// The cache's work of a frame. An entry is pinged when it is new and again 255 seconds after its last ping (the clock is a
// byte that counts seconds), or dropped then when somebody has asked for it since, but not in the last 60 seconds. One that
// nobody has asked for at all since the ping is pinged again: a mistake of the original, the ping sets ucStamp too, and after
// 255 seconds the byte's difference is 0. At most one ping starts per 100 ms since the last. A ping without an answer after 4 seconds has failed; then the pings that have ended are stored
void PingManagerUpdate(PingManagerT *pCache)
{
    char aText[0x80];
    ProtoPingResponseT oResult;
    PingRecordT *pEntries = pCache->aEntry;
    unsigned int uNow = (unsigned int)NetTick();
    unsigned int uSecs = (uNow - pCache->iClockTick) / 1000;
    unsigned int uDue;
    unsigned int uSent;
    unsigned int i;
    int iLen;

    if (uSecs > 0)
    {
        pCache->ucClock += (unsigned char)uSecs;
        pCache->iClockTick += uSecs * 1000;
    }
    uDue = (uNow - pCache->iLastPingTick) / 100;
    for (uSent = i = 0; i < pCache->uUsed; i++)
    {
        PingRecordT *pEntry = &pEntries[i];

        if (pEntry->ucPingTime == pCache->ucClock)
        {
            if (((pCache->ucClock - pEntry->ucStamp) & 0xFF) >= 60u)
            {
                pEntries[i] = pEntries[pCache->uUsed - 1];
                pCache->uUsed--;
            }
            else
            {
                pEntry->uFlags = 0x8000;
                pEntry->ucPingTime = pEntry->ucStamp = (unsigned char)(pCache->ucClock - 1);
            }
        }
        if ((pEntry->uFlags & 0x8000) && (uSent < uDue))
        {
            aText[0] = 0;
            TagFieldSetNumber(aText, 0x80, "ID", i);     // the entry's index: the answer comes back with it
            TagFieldSetString(aText, 0x80, "ADDR", (const char *)&pEntry->key);
            ProtoPingRequest(pCache->pPing, (const unsigned char *)&pEntry->key, aText, -1);
            pEntry->uFlags = (pEntry->uFlags & 0xFFF) | 0x4000;
            pEntry->ucPingTime = pEntry->ucStamp = (unsigned char)(pCache->ucClock - 1);
            pCache->iLastPingTick = (int)uNow;
            uSent++;
        }
        if ((pEntry->uFlags & 0x4000) && (((pCache->ucClock - pEntry->ucPingTime - 1) & 0xFF) == 4))
        {
            pEntry->uFlags = 0x2000;
            if (pEntry->iCallback)
            {
                ((void (*)(EaKeyT *, int, int))pEntry->iCallback)(&pEntry->key, 0x2000, pEntry->iCallbackArg);
            }
        }
    }
    iLen = 0x80;
    while (ProtoPingResponse(pCache->pPing, aText, &iLen, &oResult))
    {
        if ((oResult.bServer == 1) && (pCache->iServerCallback != 0))
        {
            ((void (*)(EaKeyT *, int, int))pCache->iServerCallback)((EaKeyT *)oResult.aText, oResult.iPing, pCache->iServerCallbackArg);
        }
        else
        {
            int iIndex = TagFieldGetNumber(TagFieldFind(aText, "ID"), 0);
            PingRecordT *pEntry;

            if (iIndex >= 0 && iIndex < (int)pCache->uUsed
                && memcmp(&pEntries[iIndex].key, oResult.aText, sizeof(EaKeyT)) == 0)
            {
                pEntry = pEntries + iIndex;
            }
            else
            {
                iIndex = PingManagerFindRecord(pCache, (EaKeyT *)oResult.aText);
                pEntry = (iIndex == -1) ? 0 : pEntries + iIndex;
            }
            if (pEntry != 0)
            {
                if (oResult.iPing > 0xFFF)
                {
                    oResult.iPing = 0xFFF;
                }
                pEntry->uFlags = (unsigned short)oResult.iPing;
                if (pEntry->iCallback)
                {
                    ((void (*)(EaKeyT *, int, int))pEntry->iCallback)((EaKeyT *)oResult.aText, oResult.iPing, pEntry->iCallbackArg);
                }
            }
        }
    }
}

// FUNCTION: 0x00222710 _PingManagerPingAddress
// the ping of the address pKey in ms, -1 = not known yet, -2 = no answer. A new address gets an entry (in a full cache the
// one of the address that nobody has asked for the longest) and is pinged by the next PingManagerUpdate; iCallback is then
// called with the key, the result and iCallbackArg; for an address that has an entry it is ignored. A ping of 0 ms reads as -1
int PingManagerPingAddress(PingManagerT *pCache, const EaKeyT *pKey, int iCallback, int iCallbackArg)
{
    PingRecordT *pEntry;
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
            i = PingManagerFindRecordLRU(pCache);
            pEntry = &pCache->aEntry[i];
        }
        else
        {
            pEntry = &pCache->aEntry[pCache->uUsed++];
        }
        pEntry->key = *pKey;
        pEntry->iCallback = iCallback;
        pEntry->iCallbackArg = iCallbackArg;
        pEntry->uFlags = 0x8000;
        pEntry->ucPingTime = pEntry->ucStamp = pCache->ucClock - 1;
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

// FUNCTION: 0x002227F0 _PingManagerPingServer
// pings EA's server. PingManagerUpdate then calls iCallback with the key of user 0, the ping in ms and iCallbackArg; without an
// answer it calls nothing. iAddr, the server's address, is not used
int PingManagerPingServer(PingManagerT *pCache, int iAddr, int iCallback, int iCallbackArg)
{
    pCache->iServerCallback = iCallback;
    pCache->iServerCallbackArg = iCallbackArg;
    return ProtoPingRequestServer(pCache->pPing, iAddr, 0, 0);
}

}
