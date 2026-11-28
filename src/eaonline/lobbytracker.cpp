// EA online SDK: LobbyTracker, stats/tracker table views (.text 0x21B830-0x21BEC0, config/tu_split_eaonline.csv ea10).
// Non-/GL C compiled as C++ with C linkage (tools/srcsets.py).
#include <string.h>
#include "eaonline/lobbytracker.h"

extern "C" {

void DirtyMemFree(void *pMem);                              // 0x1B9050
void *EaMemCpy(void *pDst, const void *pSrc, int iSize);    // 0x243880
void *DirtyMemAlloc(int iSize);                             // 0x1B9070
int EaAtoi(const char *pStr);                               // 0x243A41
const char *TagFieldFind(const char *pRecord, const char *pName);                       // 0x2134B0
int TagFieldSetNumber(char *pRecord, int iLength, const char *pName, int iValue);       // 0x213630
int TagFieldSetString(char *pRecord, int iLength, const char *pName, const char *pValue);  // 0x213970
int TagFieldGetNumber(const char *pData, int iDefval);                                  // 0x213DA0
int TagFieldGetListItem(const char *pData, char *pBuf, int iLength, const char *pDefault, int iIndex, int iDelim);  // 0x213EC0
int LobbyApiRequest(void *pApi, int iTag, const char *pRecord, void *pCallback, void *pUser);  // 0x216500
const char *LobbyApiGetRecord(void *pApi, int iTag);                                    // 0x216460
void LobbyTrackerOnColumn(void);                                                        // 0x21BA90 (reply to the column request; not in this batch)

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

// FUNCTION: 0x0021B860 _LobbyTrackerOnView (NONMATCHING only the switch compare tree differs: the game roots it at 'over' (0x6F766572, a 4-node tree 0 / 'over' / 'time' / 'uviw', 'over' sharing the -1 exit), ours roots at 'time' because VC drops a case whose body equals the default; tried: `case 'over': default:`, separate identical 'over' body; suspect: an if-chain or another default; everything after the switch is the same; best score 51)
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
        pCol->iParam = EaAtoi(aTmp);
        if (TagFieldGetListItem(pWidths, aTmp, 0x14, "", i, ',') <= 0 || aTmp[0] == 0)
        {
            break;
        }
        pCol->iWidth = EaAtoi(aTmp);
    }
    pView->uRows = (unsigned short)i;
    pView->iRowSize = 0;
    pView->uFlags |= 2;
}

// FUNCTION: 0x0021BBA0 _LobbyTrackerCreate (NONMATCHING the game keeps the clamped count in EBP and re-reads the argument from the stack for the +0 store, ours keeps the argument in EDI and copies it to EBP; tried: int / unsigned parameter, early return vs `pResult = 0` result variable; suspect: a source form that makes the argument dead after the clamp; best score 67)
LobbyTrackerT *LobbyTrackerCreate(unsigned int uArg)
{
    LobbyTrackerT *pView;
    LobbyTrackerT *pResult;
    unsigned int uCols;

    uCols = uArg;
    if (uCols == 0 || uCols > 0x400)
    {
        uCols = 10;
    }
    pResult = 0;
    pView = (LobbyTrackerT *)DirtyMemAlloc(sizeof(LobbyTrackerT) + uCols * sizeof(LobbyTrackerColT));
    if (pView != 0)
    {
        pView->pApi = (void *)uArg;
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
        pResult = pView;
    }
    return pResult;
}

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
    EaMemCpy(pView->aView, pName, 11);
    memset(pView->pCols, 0, pView->uCols * sizeof(LobbyTrackerColT));
    LobbyApiRequest(pView->pApi, 'sviw', aRecord, (void *)LobbyTrackerOnView, pView);
    return 0;
}

// FUNCTION: 0x0021BD40 _LobbyTrackerSetColumn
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
        pName = LobbyApiGetRecord(pView->pApi, 'pers');
    }
    TagFieldSetString(aRecord, 0x40, "PERS", pName);
    TagFieldSetNumber(aRecord, 0x40, "SLOT", uCol);
    pView->iRowSize = 0;
    pView->iUnk08 = 2;
    pView->uCol = (unsigned short)uCol;
    pView->pCols[uCol].iWidth = 0;
    LobbyApiRequest(pView->pApi, 'sdta', aRecord, (void *)LobbyTrackerOnColumn, pView);
    return 0;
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
