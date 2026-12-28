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
void LobbyTrackerOnColumn(void *pApi, LobbyTrackerMsgT *pMsg, LobbyTrackerT *pView);     // 0x21BA90 (reply to the column request)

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
void LobbyTrackerOnView(void *pApi, LobbyTrackerMsgT *pMsg, LobbyTrackerT *pView)
{
    LobbyTrackerNameT *pCol;
    const char *pNames;
    const char *pDescs;
    const char *pParams;
    const char *pWidths;
    char aTmp[0x14];
    int iCount;
    int iSize;
    int i;

    (void)pApi;
    if (!(pView->iUnk08 & 1))
    {
        return;
    }
    pView->iUnk08 ^= 1;
    switch (pMsg->iCode)
    {
    case 0:
        break;
    case 'time':
        pView->iRowSize = -7;
        return;
    case 'uviw':
        pView->iRowSize = -2;
        return;
    case 'over':
        pView->iRowSize = -1;
        return;
    // The original has a fifth code below 'over' with the default's action: it roots the compare tree at 'over' and
    // leaves no compare of its own, so its spelling is lost ('busy' stands in, no effect either way).
    case 'busy':
        pView->iRowSize = -1;
        return;
    default:
        pView->iRowSize = -1;
        return;
    }
    iCount = TagFieldGetNumber(TagFieldFind(pMsg->pText, "N"), 0);
    iSize = iCount * 0x88;
    if (pView->pNames != 0)
    {
        DirtyMemFree(pView->pNames);
    }
    pCol = (LobbyTrackerNameT *)DirtyMemAlloc(iSize);
    if (pCol == 0)
    {
        pView->iRowSize = -1;
        return;
    }
    pView->pNames = pCol;
    LobbyTrackerSetCells(pView, (char *)(pCol + iCount));
    pNames = TagFieldFind(pMsg->pText, "NAMES");
    pDescs = TagFieldFind(pMsg->pText, "DESCS");
    pParams = TagFieldFind(pMsg->pText, "PARAMS");
    pWidths = TagFieldFind(pMsg->pText, "WIDTHS");
    for (i = 0; i != iCount; i++)
    {
        pCol = &pView->pNames[i];
        if (TagFieldGetListItem(pNames, pCol->aName, 0x30, "", i, ',') <= 0 || pCol->aName[0] == 0)
        {
            break;
        }
        if (TagFieldGetListItem(pDescs, pCol->aDesc, 0x30, "", i, ',') <= 0 || pCol->aDesc[0] == 0)
        {
            break;
        }
        if (TagFieldGetListItem(pParams, aTmp, 0x14, "", i, ',') <= 0 || aTmp[0] == 0)
        {
            break;
        }
        pCol->iParam = atoi(aTmp);
        if (TagFieldGetListItem(pWidths, aTmp, 0x14, "", i, ',') <= 0 || aTmp[0] == 0)
        {
            break;
        }
        pCol->iWidth = atoi(aTmp);
    }
    pView->uRows = (unsigned short)i;
    pView->iRowSize = 0;
    pView->uFlags |= 2;
}

// FUNCTION: 0x0021BA90 _LobbyTrackerOnColumn (the reply to LobbyTrackerSetColumn's 'sdta' request: one cell per row)
void LobbyTrackerOnColumn(void *pApi, LobbyTrackerMsgT *pMsg, LobbyTrackerT *pView)
{
    LobbyTrackerColT *pCol;
    const char *pStats;
    char *pCell;
    int iCol;
    int i;

    (void)pApi;
    if (!(pView->iUnk08 & 2))
    {
        return;
    }
    pView->iUnk08 ^= 2;
    switch (pMsg->iCode)
    {
    case 0:
        break;
    case 'iper':
        pView->iRowSize = -3;
        return;
    case 'time':
        pView->iRowSize = -7;
        return;
    case 'over':
        pView->iRowSize = -1;
        return;
    // as in LobbyTrackerOnView: a fifth code below 'iper' with the default's action roots the compare tree at 'iper'
    case 'busy':
        pView->iRowSize = -1;
        return;
    default:
        pView->iRowSize = -1;
        return;
    }
    iCol = TagFieldGetNumber(TagFieldFind(pMsg->pText, "SLOT"), -1);
    if (iCol != pView->uCol)
    {
        return;
    }
    pStats = TagFieldFind(pMsg->pText, "STATS");
    pCol = &pView->pCols[iCol];
    for (i = 0; i != pView->uRows; i++)
    {
        pCell = pCol->pData + i * 32;
        if (TagFieldGetListItem(pStats, pCell, 0x20, "", i, ',') <= 0 || pCell[0] == 0)
        {
            break;
        }
    }
    pCol->iWidth = 1;
    pView->iRowSize = 0;
}

// FUNCTION: 0x0021BBA0 _LobbyTrackerCreate
// uCols = the number of players it can hold (the callers 0x1B9625 / 0x1BA58F pass 10)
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
        pView->iUnk08 = 0;
        pView->iRowSize = 0;
        memset(pView->aView, 0, sizeof(pView->aView));
        pView->pCols = (LobbyTrackerColT *)(pView + 1);
        pView->pNames = 0;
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
    pView->iUnk08 = 0;
}

// FUNCTION: 0x0021BC30 _LobbyTrackerFree
void LobbyTrackerFree(LobbyTrackerT *pView)
{
    DirtyMemFree(pView->pNames);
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
    if (pView->iUnk08 == 1 && pView->iRowSize == 0)
    {
        return 0;
    }
    if (pView->iUnk08 == 2)
    {
        return -6;
    }
    aRecord[0] = 0;
    TagFieldSetString(aRecord, 0x20, "VIEW", pName);
    pView->iUnk08 = 1;
    pView->iRowSize = 0;
    pView->uRows = 0;
    strncpy(pView->aView, pName, 11);
    memset(pView->pCols, 0, pView->uCols * sizeof(LobbyTrackerColT));
    LobbyApiRequest((LobbyApiT *)pView->pApi, 'sviw', aRecord, (LobbyApiCallbackT)LobbyTrackerOnView, pView);
    return 0;
}

// FUNCTION: 0x0021BD40 _LobbyTrackerSetColumn
// asks for the numbers of the player pName ("" = the signed-in one) for column uCol ('sdta'). Errors: see iRowSize
int LobbyTrackerSetColumn(LobbyTrackerT *pView, unsigned int uCol, const char *pName)
{
    char aRecord[0x40];

    if (!(pView->uFlags & 2))
    {
        return -4;
    }
    if (pView->iUnk08 & 2)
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
    pView->iRowSize = 0;
    pView->iUnk08 = 2;
    pView->uCol = (unsigned short)uCol;
    pView->pCols[uCol].iWidth = 0;
    LobbyApiRequest((LobbyApiT *)pView->pApi, 'sdta', aRecord, (LobbyApiCallbackT)LobbyTrackerOnColumn, pView);
    return 0;
}

// no size: 1 = the column's numbers are here, 0 = not yet, < 0 = the error of the last request (iRowSize)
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
    return pView->iRowSize;
}

}
