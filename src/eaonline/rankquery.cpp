// EA online SDK: RankQuery, leaderboard queries (.text 0x219F10-0x21AE50, config/tu_split_eaonline.csv ea7).
// Non-/GL C compiled as C++ with C linkage (tools/srcsets.py).
#include <string.h>
#include "eaonline/rankquery.h"

extern "C" {

void *DirtyMemAlloc(int iSize);                             // 0x1B9070
void DirtyMemFree(void *pMem);                              // 0x1B9050
void LobbyApiCloseList(void *pApi, int iSlot, void *pList); // 0x2163B0

// FUNCTION: 0x0021A2B0 _RankQuerySelect
int RankQuerySelect(RankQueryT *pQuery, int iCur, int iCmd, int iCount)
{
    int iNext;

    (void)pQuery;
    switch (iCmd)
    {
    case -100:
        return iCur;
    case -97:
        iNext = iCur + 1;
        if (iNext == iCount)
        {
            iNext = iCur;
        }
        return iNext;
    case -99:
        iCur = iCount;
    case -95:
        if (iCur == iCount)
        {
            return 0;
        }
        return iCur + 1;
    case -98:
        iCur = 0;
    case -94:
        if (iCur == 0)
        {
            iCur = iCount;
        }
        return iCur - 1;
    case -93:
    case -92:
    case -91:
        return -1;
    default:
        if (iCmd < 0)
        {
            return -1;
        }
        if ((unsigned int)iCmd < (unsigned int)iCount)
        {
            return iCmd;
        }
        return -1;
    }
}

// FUNCTION: 0x0021A330 _RankQueryFreeSlot
void RankQueryFreeSlot(RankQueryT *pQuery, unsigned int uId)
{
    unsigned int uIndex;
    RankSlotT *pSlot;

    uIndex = uId % pQuery->iSlots;
    pSlot = &pQuery->pSlots[uIndex];
    if (pSlot->pData != 0)
    {
        DirtyMemFree(pSlot->pData);
        pSlot->pData = 0;
    }
    if (pSlot->pList != 0)
    {
        LobbyApiCloseList(pQuery->pApi, uIndex + 6, pSlot->pList);
        pSlot->pList = 0;
    }
    pSlot->uKey0 = 0xFFFF;
    pSlot->uKey1 = 0xFFFF;
    pSlot->uKey2 = 0xFFFF;
    pSlot->sRange0 = -1;
    pSlot->sRange1 = -1;
    pSlot->sRange2 = -1;
}

// FUNCTION: 0x0021A500 _RankQueryCreate (NONMATCHING EDX/ECX/EBX register homes: the game keeps the query in EDX, a zero in ECX and the slot base in EBX across the memsets and the slot loop; tried: indexed loop on aSlot, pSlot++ loop over pQuery->pSlots, a local slot base (86); suspect: a different zeroing source form; best score 44)
RankQueryT *RankQueryCreate(void *pApi)
{
    RankQueryT *pQuery;
    int i;

    pQuery = (RankQueryT *)DirtyMemAlloc(sizeof(RankQueryT));
    if (pQuery == 0)
    {
        return 0;
    }
    pQuery->pApi = pApi;
    pQuery->iSlots = 4;
    pQuery->iUnk10 = 0;
    pQuery->iUnk18 = 0;
    pQuery->iUnk1C = 0;
    pQuery->iUnk20 = 0;
    pQuery->iUnk2C = 0;
    pQuery->iKey0 = 0;
    pQuery->iKey1 = 0;
    pQuery->iKey2 = 0;
    pQuery->iUnk40 = 0;
    pQuery->pSlots = pQuery->aSlot;
    memset(pQuery->aProduct, 0, sizeof(pQuery->aProduct));
    memset(pQuery->pSlots, 0, pQuery->iSlots * sizeof(RankSlotT));
    for (i = 0; i != pQuery->iSlots; i++)
    {
        pQuery->aSlot[i].pQuery = pQuery;
        pQuery->aSlot[i].uKey3 = 0xFFFF;
        pQuery->aSlot[i].uKey0 = 0xFFFF;
        pQuery->aSlot[i].uKey1 = 0xFFFF;
        pQuery->aSlot[i].uKey2 = 0xFFFF;
        pQuery->aSlot[i].sRange0 = -1;
        pQuery->aSlot[i].sRange1 = -1;
        pQuery->aSlot[i].sRange2 = -1;
    }
    return pQuery;
}

}
