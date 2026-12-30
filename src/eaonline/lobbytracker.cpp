// EA online SDK: LobbyTracker, a table of statistics that the lobby server sends: one row per statistic, one column per player.
// C code, compiled without /GL (see tagfield.cpp).
#include <string.h>
#include <stdlib.h>   // atoi 0x243A41 (CRT); strncpy 0x243880 comes from string.h
#include "eaonline/lobbytracker.h"
#include "eaonline/lobbyapi.h"
#include "eaonline/tagfield.h"

extern "C" {

void DirtyMemFree(void *pMem);                              // 0x1B9050
void *DirtyMemAlloc(int iSize);                             // 0x1B9070
// LobbyApi* come from eaonline/lobbyapi.h; LobbyTrackerT::pApi is untyped
void LobbyTrackerOnColumn(void *pApi, LobbyApiEventT *pMsg, LobbyTrackerT *pView);     // 0x21BA90 (reply to the column request)

// gives each column its cells. A mistake of the original, it seems: they start 32 bytes apart, the size of one cell, but a
// column has one for each row
// FUNCTION: 0x0021B830 _LobbyTrackerSetCells
void LobbyTrackerSetCells(LobbyTrackerT *pView, char *pBase)
{
    unsigned int uCols;
    unsigned int i;

    uCols = pView->uCols;
    for (i = 0; i != uCols; i++)
    {
        pView->pCols[i].pData = pBase;
        pBase += 32;
    }
}

// FUNCTION: 0x0021B860 _LobbyTrackerOnView
// the server's reply to a request for a view: the rows' names, descriptions and so on, no numbers yet. The memory is enough
// for the rows and one column of cells. The switch must have its fifth value, with a body of its own (which value
// the original had there is not known)
void LobbyTrackerOnView(void *pApi, LobbyApiEventT *pMsg, LobbyTrackerT *pView)
{
    LobbyTrackerRowT *pRow;
    const char *pNames;
    const char *pDescs;
    const char *pParams;
    const char *pWidths;
    char aTmp[0x14];
    int iCount;
    int iSize;
    int i;

    (void)pApi;
    if (!(pView->iRequest & 1))
    {
        return;
    }
    pView->iRequest ^= 1;
    switch (pMsg->iArg)
    {
    case LOBBYEVENT_NO_ERROR:
        break;
    case 'time':
        pView->iStatus = -7;
        return;
    case 'uviw':
        pView->iStatus = -2;
        return;
    case 'over':
        pView->iStatus = -1;
        return;
    // The original has a fifth code below 'over' with the default's action: it roots the compare tree at 'over' and
    // leaves no compare of its own, so its spelling is lost ('busy' stands in, no effect either way).
    case 'busy':
        pView->iStatus = -1;
        return;
    default:
        pView->iStatus = -1;
        return;
    }
    iCount = TagFieldGetNumber(TagFieldFind((const char *)pMsg->pData, "N"), 0);
    iSize = iCount * 0x88;
    if (pView->pRows != 0)
    {
        DirtyMemFree(pView->pRows);
    }
    pRow = (LobbyTrackerRowT *)DirtyMemAlloc(iSize);
    if (pRow == 0)
    {
        pView->iStatus = -1;
        return;
    }
    pView->pRows = pRow;
    LobbyTrackerSetCells(pView, (char *)(pRow + iCount));
    pNames = TagFieldFind((const char *)pMsg->pData, "NAMES");
    pDescs = TagFieldFind((const char *)pMsg->pData, "DESCS");
    pParams = TagFieldFind((const char *)pMsg->pData, "PARAMS");
    pWidths = TagFieldFind((const char *)pMsg->pData, "WIDTHS");
    for (i = 0; i != iCount; i++)
    {
        pRow = &pView->pRows[i];
        if (TagFieldGetListItem(pNames, pRow->aName, 0x30, "", i, ',') <= 0 || pRow->aName[0] == 0)
        {
            break;
        }
        if (TagFieldGetListItem(pDescs, pRow->aDesc, 0x30, "", i, ',') <= 0 || pRow->aDesc[0] == 0)
        {
            break;
        }
        if (TagFieldGetListItem(pParams, aTmp, 0x14, "", i, ',') <= 0 || aTmp[0] == 0)
        {
            break;
        }
        pRow->iParam = atoi(aTmp);
        if (TagFieldGetListItem(pWidths, aTmp, 0x14, "", i, ',') <= 0 || aTmp[0] == 0)
        {
            break;
        }
        pRow->iWidth = atoi(aTmp);
    }
    pView->uRows = (unsigned short)i;
    pView->iStatus = 0;
    pView->uFlags |= 2;
}

// FUNCTION: 0x0021BA90 _LobbyTrackerOnColumn (the reply to LobbyTrackerSetColumn's 'sdta' request: one cell per row)
void LobbyTrackerOnColumn(void *pApi, LobbyApiEventT *pMsg, LobbyTrackerT *pView)
{
    LobbyTrackerColT *pCol;
    const char *pStats;
    char *pCell;
    int iCol;
    int i;

    (void)pApi;
    if (!(pView->iRequest & 2))
    {
        return;
    }
    pView->iRequest ^= 2;
    switch (pMsg->iArg)
    {
    case LOBBYEVENT_NO_ERROR:
        break;
    case 'iper':
        pView->iStatus = -3;
        return;
    case 'time':
        pView->iStatus = -7;
        return;
    case 'over':
        pView->iStatus = -1;
        return;
    // as in LobbyTrackerOnView: a fifth code below 'iper' with the default's action roots the compare tree at 'iper'
    case 'busy':
        pView->iStatus = -1;
        return;
    default:
        pView->iStatus = -1;
        return;
    }
    iCol = TagFieldGetNumber(TagFieldFind((const char *)pMsg->pData, "SLOT"), -1);
    if (iCol != pView->uCol)
    {
        return;
    }
    pStats = TagFieldFind((const char *)pMsg->pData, "STATS");
    pCol = &pView->pCols[iCol];
    for (i = 0; i != pView->uRows; i++)
    {
        pCell = pCol->pData + i * 32;
        if (TagFieldGetListItem(pStats, pCell, 0x20, "", i, ',') <= 0 || pCell[0] == 0)
        {
            break;
        }
    }
    pCol->iLoaded = 1;
    pView->iStatus = 0;
}

// FUNCTION: 0x0021BBA0 _LobbyTrackerCreate
// uCols = the number of players it can hold (the game, src/cg1/online/lobbyclient.cpp, passes 10)
LobbyTrackerT *LobbyTrackerCreate(void *pApi, unsigned int uCols)
{
    LobbyTrackerT *pView;

    if (uCols == 0 || uCols > 0x400)
    {
        uCols = 10;
    }
    pView = (LobbyTrackerT *)DirtyMemAlloc(sizeof(LobbyTrackerT) + uCols * sizeof(LobbyTrackerColT));
    if (pView != 0)
    {
        pView->pApi = pApi;
        pView->uFlags = 0;
        pView->iRequest = 0;
        pView->iStatus = 0;
        memset(pView->aView, 0, sizeof(pView->aView));
        pView->pCols = (LobbyTrackerColT *)(pView + 1);
        pView->pRows = 0;
        memset(pView->pCols, 0, uCols * sizeof(LobbyTrackerColT));
        pView->uRows = 0;
        pView->uCols = (unsigned short)uCols;
        pView->uCol = 0;
        return pView;
    }
    return 0;
}

// forgets a running request: its reply will be ignored
// FUNCTION: 0x0021BC20 _LobbyTrackerReset
void LobbyTrackerReset(LobbyTrackerT *pView)
{
    pView->iRequest = 0;
}

// FUNCTION: 0x0021BC30 _LobbyTrackerFree
void LobbyTrackerFree(LobbyTrackerT *pView)
{
    DirtyMemFree(pView->pRows);
    DirtyMemFree(pView);
}

// FUNCTION: 0x0021BC50 _LobbyTrackerSetView
// asks the server for the rows of the table pName ('sviw'), unless they are here already or any such request is running.
// -6 = the numbers of a player are being fetched
int LobbyTrackerSetView(LobbyTrackerT *pView, const char *pName)
{
    char aRecord[0x20];

    if (pView->uFlags & 2)
    {
        if (strcmp(pName, pView->aView) == 0)
        {
            return 0;
        }
        pView->uFlags &= ~2;
    }
    if (pView->iRequest == 1 && pView->iStatus == 0)
    {
        return 0;
    }
    if (pView->iRequest == 2)
    {
        return -6;
    }
    aRecord[0] = 0;
    TagFieldSetString(aRecord, 0x20, "VIEW", pName);
    pView->iRequest = 1;
    pView->iStatus = 0;
    pView->uRows = 0;
    strncpy(pView->aView, pName, 11);
    memset(pView->pCols, 0, pView->uCols * sizeof(LobbyTrackerColT));
    LobbyApiRequest((LobbyApiT *)pView->pApi, 'sviw', aRecord, (LobbyApiCallbackT)LobbyTrackerOnView, pView);
    return 0;
}

// FUNCTION: 0x0021BD40 _LobbyTrackerSetColumn
// asks for the numbers of the player pName ("" = the signed-in one) for column uCol ('sdta'). Errors: see iStatus
int LobbyTrackerSetColumn(LobbyTrackerT *pView, unsigned int uCol, const char *pName)
{
    char aRecord[0x40];

    if (!(pView->uFlags & 2))
    {
        return -4;
    }
    if (pView->iRequest & 2)
    {
        return -6;
    }
    if (uCol >= pView->uCols)
    {
        return -5;
    }
    aRecord[0] = 0;
    if (*pName == 0)
    {
        pName = (const char *)LobbyApiGetRecord((LobbyApiT *)pView->pApi, 'pers');
    }
    TagFieldSetString(aRecord, 0x40, "PERS", pName);
    TagFieldSetNumber(aRecord, 0x40, "SLOT", uCol);
    pView->iStatus = 0;
    pView->iRequest = 2;
    pView->uCol = (unsigned short)uCol;
    pView->pCols[uCol].iLoaded = 0;
    LobbyApiRequest((LobbyApiT *)pView->pApi, 'sdta', aRecord, (LobbyApiCallbackT)LobbyTrackerOnColumn, pView);
    return 0;
}

// 1 = the column's numbers are here, 0 = not yet, < 0 = the error of the last request (iStatus)
// FUNCTION: 0x0021BE10 _LobbyTrackerGetStatus
int LobbyTrackerGetStatus(LobbyTrackerT *pView, unsigned int uCol)
{
    if (uCol >= pView->uCols)
    {
        return -5;
    }
    if (pView->iStatus == 0)
    {
        return pView->pCols[uCol].iLoaded;
    }
    return pView->iStatus;
}

// the text of a cell, also copied to pDst if given; 0 = not there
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
    if (pCol->iLoaded == 0)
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
        strncpy((char *)pDst, pCell, iSize);
    }
    return pCell;
}

// the number of rows; without a loaded view the error of the last request, 0 = none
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
    return pView->iStatus;
}

}
