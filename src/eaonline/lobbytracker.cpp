// EA online SDK: LobbyTracker, stats/tracker table views (.text 0x21B830-0x21BEC0, config/tu_split_eaonline.csv ea10).
// Non-/GL C compiled as C++ with C linkage (tools/srcsets.py).
#include "eaonline/lobbytracker.h"

extern "C" {

void DirtyMemFree(void *pMem);                              // 0x1B9050
void *EaMemCpy(void *pDst, const void *pSrc, int iSize);    // 0x243880

// FUNCTION: 0x0021BC20 _LobbyTrackerReset
void LobbyTrackerReset(LobbyTrackerT *pView)
{
    pView->iUnk08 = 0;
}

// FUNCTION: 0x0021BC30 _LobbyTrackerFree
void LobbyTrackerFree(LobbyTrackerT *pView)
{
    DirtyMemFree(pView->pNames);
    DirtyMemFree(pView);
}

// FUNCTION: 0x0021BE10 _LobbyTrackerGetRowSize
int LobbyTrackerGetRowSize(LobbyTrackerT *pView, unsigned int uCol)
{
    if (uCol >= pView->uCols)
    {
        return -5;
    }
    if (pView->iRowSize == 0)
    {
        return pView->pCols[uCol].iWidth;
    }
    return pView->iRowSize;
}

// FUNCTION: 0x0021BE40 _LobbyTrackerGetCell
char *LobbyTrackerGetCell(LobbyTrackerT *pView, unsigned int uCol, unsigned int uRow, void *pDst, int iSize)
{
    LobbyTrackerColT *pCol;
    char *pCell;

    if (uCol >= pView->uCols)
    {
        return 0;
    }
    pCol = &pView->pCols[uCol];
    if (pCol->iWidth == 0)
    {
        return 0;
    }
    if (uRow >= pView->uRows)
    {
        return 0;
    }
    pCell = pCol->pData + uRow * 32;
    if (pDst != 0)
    {
        EaMemCpy(pDst, pCell, iSize);
    }
    return pCell;
}

// FUNCTION: 0x0021BEA0 _LobbyTrackerGetRows
int LobbyTrackerGetRows(LobbyTrackerT *pView)
{
    if (pView->uFlags & 2)
    {
        return pView->uRows;
    }
    if (pView->uFlags & 1)
    {
        return 0;
    }
    return pView->iRowSize;
}

}
