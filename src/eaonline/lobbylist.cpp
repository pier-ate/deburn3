// EA online SDK: LobbyList, a growing list that can be sorted and filtered; the lobby's rooms and users stand in such lists.
// C code, compiled without /GL (see tagfield.cpp).
#include <string.h>
#include "eaonline/lobbylist.h"

extern "C" {

void *DirtyMemAlloc(int iSize);                 // 0x1B9070
void DirtyMemFree(void *pMem);                  // 0x1B9050
// 0x222AE0: qsort with a context pointer (comparator gets the context first)
void EaSortCtx(void *pCtx, void *pBase, int iCount, int iSize, int (*pCmp)(LobbyListT *, void ***, void ***));

// FUNCTION: 0x0021BEC0 _LobbyListGrow
// adds a block of free nodes (its first word links the blocks, -1 ends it) and makes a larger table; returns how many nodes
// were added, 0 = no memory. The two clamps of iGrowA must both stay
static int LobbyListGrow(LobbyListT *pList)
{
    int iNodes;
    int iBytes;
    int iAdded;
    void **pBlock;
    void ***pTable;

    if (pList->iGrowB < 1)
    {
        iNodes = pList->iGrowA;
        if (iNodes < 1)
        {
            iNodes = 1;
        }
    }
    else
    {
        int iBase = pList->iGrowA;

        iNodes = pList->iEntries * 100 / pList->iGrowB;
        if (iBase != 0)
        {
            iNodes = (iNodes + iBase) / 2;
        }
    }
    if (iNodes < 2)
    {
        iNodes = 2;
    }
    iNodes += 2;
    iBytes = iNodes * 4;
    pBlock = (void **)DirtyMemAlloc(iBytes);
    if (pBlock == 0)
    {
        return 0;
    }
    memset(pBlock, 0, iBytes);
    pBlock[0] = pList->pChain;
    pBlock[iNodes - 1] = (void *)-1;
    pList->pChain = pBlock;

    for (iAdded = 1; pBlock[iAdded] == 0; iAdded++)
    {
        pBlock[iAdded] = pList->pFree;
        pList->pFree = &pBlock[iAdded];
    }

    pList->iSpare += iAdded - 1;
    pTable = (void ***)DirtyMemAlloc((pList->iEntries + pList->iSpare) * 8);
    if (pList->pTable != 0)
    {
        memcpy(pTable, pList->pTable, pList->iEntries * 4);
        DirtyMemFree(pList->pTable);
    }
    pList->pTable = pTable;
    return iAdded - 1;
}

// FUNCTION: 0x0021BFC0 _LobbyListCompare
// the comparison for sorting. The two records must be read into locals first
int LobbyListCompare(LobbyListT *pList, void ***ppA, void ***ppB)
{
    void **pA;
    void **pB;

    pA = *ppA;
    pB = *ppB;
    return pList->pSort(pList->iSortA, pList->iSortB, *pA, *pB);
}

// FUNCTION: 0x0021BFF0 _LobbyListCreate
LobbyListT *LobbyListCreate(int iInitial, int iGrowA, int iGrowB)
{
    LobbyListT *pList = (LobbyListT *)DirtyMemAlloc(sizeof(LobbyListT));
    memset(pList, 0, sizeof(LobbyListT));
    pList->iGrowA = iInitial;
    LobbyListGrow(pList);
    pList->iGrowA = iGrowA;
    pList->iGrowB = iGrowB;
    return pList;
}

// FUNCTION: 0x0021C030 _LobbyListDestroy
void LobbyListDestroy(LobbyListT *pList)
{
    void **pBlock;

    while (pList->pChain != 0)
    {
        pBlock = pList->pChain;
        pList->pChain = (void **)*pBlock;
        DirtyMemFree(pBlock);
    }
    DirtyMemFree(pList->pTable);
    DirtyMemFree(pList);
}

// empties the list; the records themselves are not freed
// FUNCTION: 0x0021C070 _LobbyListClear
void LobbyListClear(LobbyListT *pList)
{
    int i;
    void **pNode;

    for (i = 0; i < pList->iEntries; i++)
    {
        pNode = pList->pTable[i];
        *pNode = pList->pFree;
        pList->pFree = pNode;
    }
    pList->iSpare += pList->iEntries;
    pList->iCount = 0;
    pList->iEntries = 0;
    pList->iSortPass = 1;
}

// adds a record and returns its node, 0 = no memory. LobbyListUpdate brings it to its place
// FUNCTION: 0x0021C0C0 _LobbyListAdd
void **LobbyListAdd(LobbyListT *pList, void *pData)
{
    void **pNode;

    if (pList->pFree == 0 && LobbyListGrow(pList) < 1)
    {
        return 0;
    }
    pNode = pList->pFree;
    pList->pFree = (void **)*pNode;
    *pNode = pData;
    pList->pTable[pList->iEntries] = pNode;
    pList->iEntries++;
    pList->iSpare--;
    if (pList->pFilter == 0 || pList->pFilter(pList->iFilterA, pList->iFilterB, *pNode) > 0)
    {
        pList->iSortPass++;
    }
    return pNode;
}

// gives the node pPrev the record iNew, or says with the old one that its contents have changed. The list is sorted again
// if the entry was shown or will be. The old record must still be there when the list has a filter
// FUNCTION: 0x0021C130 _LobbyListNotify
void LobbyListNotify(LobbyListT *pList, int *pPrev, int iNew)
{
    if (pList->pFilter == 0 || *pPrev == iNew ||
        pList->pFilter(pList->iFilterA, pList->iFilterB, (void *)*pPrev) > 0 ||
        pList->pFilter(pList->iFilterA, pList->iFilterB, (void *)iNew) > 0)
    {
        pList->iSortPass++;
    }
    *pPrev = iNew;
}

// the record of a node
// FUNCTION: 0x0021C180 _LobbyListRecord
void *LobbyListRecord(LobbyListT *pList, void **pHandle)
{
    if (pHandle != 0)
    {
        return *pHandle;
    }
    return 0;
}

// FUNCTION: 0x0021C190 _LobbyListRemoveAt
// takes entry iIndex out of the list and returns its record (the caller frees it), or 0
void *LobbyListRemoveAt(LobbyListT *pList, int iIndex)
{
    void **pNode;
    void *pData;

    if (iIndex >= pList->iEntries)
    {
        return 0;
    }
    pNode = pList->pTable[iIndex];
    if (pNode == 0)
    {
        return 0;
    }
    if (iIndex < pList->iCount)
    {
        pList->iSortPass++;
        pList->iCount--;
    }
    pList->iEntries--;
    for (; iIndex < pList->iEntries; iIndex++)
    {
        pList->pTable[iIndex] = pList->pTable[iIndex + 1];
    }
    pData = *pNode;
    *pNode = pList->pFree;
    pList->pFree = pNode;
    pList->iSpare++;
    return pData;
}

// FUNCTION: 0x0021C200 _LobbyListRemove
void *LobbyListRemove(LobbyListT *pList, void **pNode)
{
    int i;

    for (i = 0; i < pList->iEntries; i++)
    {
        if (pList->pTable[i] == pNode)
        {
            break;
        }
    }
    return LobbyListRemoveAt(pList, i);
}

// The entries in the list, shown or not. In the game's image this is 0x1B35F0, one body for some thirty getters of a
// field at +0x18: the linker folded this copy (/OPT:ICF) into the first one, which is the game's own (so there is no
// FUNCTION line: the address belongs to src/cg1/fs/filedevice.cpp).
int LobbyListTotal(LobbyListT *pList)
{
    return pList->iEntries;
}

// the entries that are shown, as of the last LobbyListUpdate
// FUNCTION: 0x0021C230 _LobbyListCount
int LobbyListCount(LobbyListT *pList)
{
    return pList->iCount;
}

// the record of entry iIndex, 0 past the end; from LobbyListCount on these are the hidden ones
// FUNCTION: 0x0021C240 _LobbyListGet
void *LobbyListGet(LobbyListT *pList, int iIndex)
{
    if ((pList == 0) || (iIndex < 0) || (iIndex >= pList->iEntries))
    {
        return 0;
    }
    return *pList->pTable[iIndex];
}

// FUNCTION: 0x0021C270 _LobbyListSetSort
void LobbyListSetSort(LobbyListT *pList, int iSortA, int iSortB, LobbyListSortT pSort)
{
    if (pList->iEntries > 0)
    {
        pList->iSortPass = 1;
    }
    pList->iSortA = iSortA;
    pList->iSortB = iSortB;
    pList->pSort = pSort;
}

// FUNCTION: 0x0021C2A0 _LobbyListSetFilter
void LobbyListSetFilter(LobbyListT *pList, int iFilterA, int iFilterB, LobbyListFilterT pFilter)
{
    if (pList->iEntries > 0)
    {
        pList->iSortPass = 1;
    }
    pList->iFilterA = iFilterA;
    pList->iFilterB = iFilterB;
    pList->pFilter = pFilter;
}

// bAdvance: asks for the list to be filtered and sorted again. Returns 1 when that is still to be done
// FUNCTION: 0x0021C2D0 _LobbyListChange
int LobbyListChange(LobbyListT *pList, int bAdvance)
{
    if (bAdvance)
    {
        pList->iSortPass++;
    }
    return pList->iSortPass > 0;
}

// bAdvance: says that a record has changed, but not so that the list has to be sorted. Returns 1 when LobbyListUpdate has
// yet to report a change of that kind
// FUNCTION: 0x0021C2F0 _LobbyListDirty
int LobbyListDirty(LobbyListT *pList, int bAdvance)
{
    if (bAdvance)
    {
        pList->iFilterPass++;
    }
    return pList->iFilterPass > 0;
}

// FUNCTION: 0x0021C310 _LobbyListUpdate
// filters and sorts the list after a change: the entries that the filter shows come first, sorted, the hidden ones behind.
// Returns 2 when it did so, 1 when only a record has changed (LobbyListDirty), 0 when nothing has
int LobbyListUpdate(LobbyListT *pList)
{
    void ***pIn;
    void ***pShow;
    void ***pHide;
    void ***pEnd;

    if (pList->iSortPass + pList->iFilterPass == 0)
    {
        return 0;
    }
    if (pList->iSortPass == 0)
    {
        pList->iFilterPass = 0;
        return 1;
    }
    pShow = pList->pTable;
    pHide = pEnd = pList->pTable + pList->iEntries;
    for (pIn = pList->pTable; pIn != pList->pTable + pList->iEntries; pIn++)
    {
        if (pList->pFilter != 0 && pList->pFilter(pList->iFilterA, pList->iFilterB, **pIn) <= 0)
        {
            *pHide++ = *pIn;
        }
        else
        {
            *pShow++ = *pIn;
        }
    }
    pList->iCount = pShow - pList->pTable;
    for (pIn = pList->pTable + pList->iEntries; pIn != pHide; pIn++)
    {
        *pShow++ = *pIn;
    }
    pList->iEntries = pShow - pList->pTable;
    if (pList->pSort != 0)
    {
        EaSortCtx(pList, pList->pTable, pList->iCount, 4, LobbyListCompare);
    }
    pList->iSortPass = 0;
    pList->iFilterPass = 0;
    return 2;
}

}
