// EA online SDK: LobbyList, the lobby's room and user lists (.text 0x21BEC0-0x21C3E0, config/tu_split_eaonline.csv).
// Non-/GL C compiled as C++ with C linkage (tools/srcsets.py; see src/eaonline/tagfield.cpp).
#include "eaonline/lobbylist.h"

extern "C" {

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

}
