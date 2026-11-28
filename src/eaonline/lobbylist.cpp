// EA online SDK: LobbyList, the lobby's room and user lists (.text 0x21BEC0-0x21C3E0, config/tu_split_eaonline.csv).
// Non-/GL C compiled as C++ with C linkage (tools/srcsets.py; see src/eaonline/tagfield.cpp).
#include <string.h>
#include "eaonline/lobbylist.h"

extern "C" {

void *DirtyMemAlloc(int iSize);                 // 0x1B9070
void DirtyMemFree(void *pMem);                  // 0x1B9050
// 0x222AE0: qsort with a context pointer (comparator gets the context first)
void EaSortCtx(void *pCtx, void *pBase, int iCount, int iSize, int (*pCmp)(LobbyListT *, void ***, void ***));

// FUNCTION: 0x0021BEC0 _LobbyListGrow (NONMATCHING the game threads the iGrowB < 1 branch (cmp a,1; jl set2) and loads iGrowA after the idiv operands; tried: no local, local iBase, else-if (iBase < 1) -> 2; suspect: source clamp shape; best score 60) (static: the original passes the list in EBX)
static int LobbyListGrow(LobbyListT *pList)
{
    int iNodes;
    int iBytes;
    int iAdded;
    int iSlots;
    void **pBlock;
    void **pNode;
    void ***pTable;

    int iBase = pList->iGrowA;

    if (pList->iGrowB >= 1)
    {
        iNodes = pList->iEntries * 100 / pList->iGrowB;
        if (iBase != 0)
        {
            iNodes = (iNodes + iBase) / 2;
        }
    }
    else
    {
        iNodes = iBase;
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

    iAdded = 1;
    pNode = pBlock + 1;
    while (*pNode == 0)
    {
        *pNode = pList->pFree;
        pList->pFree = pNode;
        pNode++;
        iAdded++;
    }

    iSlots = pList->iSpare + (iAdded - 1);
    pList->iSpare = iSlots;
    pTable = (void ***)DirtyMemAlloc((pList->iEntries + iSlots) * 8);
    if (pList->pTable != 0)
    {
        memcpy(pTable, pList->pTable, pList->iEntries * 4);
        DirtyMemFree(pList->pTable);
    }
    pList->pTable = pTable;
    return iAdded - 1;
}

// FUNCTION: 0x0021BFC0 _LobbyListCompare (NONMATCHING game loads **ppB, **ppA and pushes them before reading pList; tried: one expression, locals pB/pA; best score 15)
int LobbyListCompare(LobbyListT *pList, void ***ppA, void ***ppB)
{
    return pList->pSort(pList->iSortA, pList->iSortB, **ppA, **ppB);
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

// FUNCTION: 0x0021C180 _LobbyListFn_21C180
void *LobbyListFn_21C180(LobbyListT *pList, void **pHandle)
{
    if (pHandle != 0)
    {
        return *pHandle;
    }
    return 0;
}

// FUNCTION: 0x0021C230 _LobbyListCount
int LobbyListCount(LobbyListT *pList)
{
    return pList->iCount;
}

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

// FUNCTION: 0x0021C2D0 _LobbyListAdvance
int LobbyListAdvance(LobbyListT *pList, int bAdvance)
{
    if (bAdvance)
    {
        pList->iSortPass++;
    }
    return pList->iSortPass > 0;
}

// FUNCTION: 0x0021C2F0 _LobbyListSetMode
int LobbyListSetMode(LobbyListT *pList, int bAdvance)
{
    if (bAdvance)
    {
        pList->iFilterPass++;
    }
    return pList->iFilterPass > 0;
}

// FUNCTION: 0x0021C190 _LobbyListRemoveAt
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

// FUNCTION: 0x0021C310 _LobbyListUpdate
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
