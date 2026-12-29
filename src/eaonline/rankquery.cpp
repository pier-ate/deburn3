// EA online SDK: RankQuery asks the server for parts of its leaderboards and keeps the answers in slots.
// C code, compiled without /GL (see tagfield.cpp).
#include <string.h>
#include <stdlib.h>   // atoi 0x243A41 (CRT)
#include "eaonline/rankquery.h"
#include "eaonline/lobbyapi.h"
#include "eaonline/lobbylist.h"
#include "eaonline/tagfield.h"

extern "C" int _snprintf(char *pBuf, unsigned int uCount, const char *pFormat, ...);   // 0x243816

extern "C" {

void *DirtyMemAlloc(int iSize);                             // 0x1B9070
void DirtyMemFree(void *pMem);                              // 0x1B9050
// LobbyApiCloseList 0x2163B0 / LobbyApiCancel 0x217010 come from eaonline/lobbyapi.h

// the tables of a view: groups -> subgroups -> entries, the leaderboards (RankQueryT +0x20, one allocation)
typedef struct RankNodeT
{
    char aName[0x20];
    void *pChild;               // +0x20 the next level's table
    int iCount;                 // +0x24 its length
} RankNodeT;                    // 0x28 bytes

typedef struct RankLeafT
{
    char aName[0x20];
    int iValue;                 // +0x20
    int aParam[8];              // +0x24
    int iParams;                // +0x44
} RankLeafT;                    // 0x48 bytes

// what the next item of the "R" list is
enum
{
    VIEWFIELD_GROUP_NAME = 0,
    VIEWFIELD_GROUP_SUBS = 1,       // the number of its subgroups
    VIEWFIELD_SUB_NAME = 2,
    VIEWFIELD_SUB_ENTRIES = 3,      // the number of the subgroup's entries
    VIEWFIELD_ENTRY_NAME = 4,
    VIEWFIELD_ENTRY_VALUE = 5,      // the board's number
    VIEWFIELD_ENTRY_PARAMS = 6,     // the number of its parameters
    VIEWFIELD_ENTRY_PARAM = 7       // one of them; repeats
};

// FUNCTION: 0x00219B40 _RankQueryViewDone
// the reply to RankQueryOpen's 'cate' request. "CC" / "IC" / "VC" are the numbers of groups, subgroups and entries,
// "R" lists them depth first: name, count, then the children; an entry is name, value, count, parameters. When "R" ends too
// early nobody is told
void RankQueryViewDone(LobbyApiT *pApi, LobbyApiEventT *pEvent, void *pUser)
{
    RankQueryT *pQuery = (RankQueryT *)pUser;
    void *pBuf;
    RankNodeT *pGroup;
    RankNodeT *pSub;
    RankLeafT *pLeaf;
    const char *pList;
    char aItem[0x40];
    int iGroups;
    int iSubs;
    int iLeaves;
    int iParam = 0;
    int iItem;
    int iField;
    int bLast;

    pQuery->pRequestId = 0;
    if (pQuery->iState != RANKSTATE_VIEW)
    {
        return;
    }
    pQuery->iState = RANKSTATE_NONE;
    if (pEvent->iArg != 0)
    {
        switch (pEvent->iArg)
        {
        default:
            pQuery->iStatus = -7;
            break;
        case 'uviw':
            pQuery->iStatus = -4;
            break;
        case 'time':
            pQuery->iStatus = -8;
            break;
        }
        if (pQuery->pfNotify != 0)
        {
            pEvent->iArg = pQuery->iStatus;
            pQuery->pfNotify(pQuery, (int *)pEvent, pQuery->pUser);
        }
        return;
    }
    iGroups = TagFieldGetNumber(TagFieldFind((const char *)pEvent->pData, "CC"), 1);
    iSubs = TagFieldGetNumber(TagFieldFind((const char *)pEvent->pData, "IC"), 1);
    iLeaves = TagFieldGetNumber(TagFieldFind((const char *)pEvent->pData, "VC"), 1);
    pBuf = DirtyMemAlloc((iGroups + iSubs) * sizeof(RankNodeT) + iLeaves * sizeof(RankLeafT));
    if (pBuf == 0)
    {
        pQuery->iStatus = -9;
        if (pQuery->pfNotify != 0)
        {
            pEvent->iArg = pQuery->iStatus;
            pQuery->pfNotify(pQuery, (int *)pEvent, pQuery->pUser);
        }
        return;
    }
    pQuery->iGroups = iGroups;
    pQuery->pBuf = pBuf;
    pGroup = (RankNodeT *)pBuf;     // must be another variable than the allocation's
    pSub = pGroup + iGroups;
    pLeaf = (RankLeafT *)(pSub + iSubs);
    iField = VIEWFIELD_GROUP_NAME;
    pList = TagFieldFind((const char *)pEvent->pData, "R");
    for (iItem = 0;; iItem++)
    {
        bLast = 0;
        if (TagFieldGetListItem(pList, aItem, sizeof(aItem), "", iItem, ',') <= 0 || aItem[0] == 0)
        {
            return;
        }
        switch (iField)
        {
        case VIEWFIELD_GROUP_NAME:
            strncpy(pGroup->aName, aItem, sizeof(pGroup->aName));
            iField = VIEWFIELD_GROUP_SUBS;
            break;
        case VIEWFIELD_GROUP_SUBS:
            iSubs = atoi(aItem);
            pGroup->iCount = iSubs;
            pGroup->pChild = pSub;
            iField = VIEWFIELD_SUB_NAME;
            break;
        case VIEWFIELD_SUB_NAME:
            strncpy(pSub->aName, aItem, sizeof(pSub->aName));
            iField = VIEWFIELD_SUB_ENTRIES;
            break;
        case VIEWFIELD_SUB_ENTRIES:
            iLeaves = atoi(aItem);
            pSub->iCount = iLeaves;
            pSub->pChild = pLeaf;
            iField = VIEWFIELD_ENTRY_NAME;
            break;
        case VIEWFIELD_ENTRY_NAME:
            strncpy(pLeaf->aName, aItem, sizeof(pLeaf->aName));
            iField = VIEWFIELD_ENTRY_VALUE;
            break;
        case VIEWFIELD_ENTRY_VALUE:
            pLeaf->iValue = atoi(aItem);
            iField = VIEWFIELD_ENTRY_PARAMS;
            break;
        case VIEWFIELD_ENTRY_PARAMS:
            pLeaf->iParams = atoi(aItem);
            iParam = 0;
            if (iParam == pLeaf->iParams)
            {
                bLast = 1;
            }
            iField = VIEWFIELD_ENTRY_PARAM;
            break;
        case VIEWFIELD_ENTRY_PARAM:
            pLeaf->aParam[iParam] = atoi(aItem);
            iParam++;
            if (iParam == pLeaf->iParams)
            {
                bLast = 1;
            }
            iField = VIEWFIELD_ENTRY_PARAM;
            break;
        }
        // the entry is complete: the next one, or the next subgroup, or the next group
        if (bLast)
        {
            pLeaf++;
            if (--iLeaves != 0)
            {
                iField = VIEWFIELD_ENTRY_NAME;
            }
            else
            {
                pSub++;
                if (--iSubs != 0)
                {
                    iField = VIEWFIELD_SUB_NAME;
                }
                else
                {
                    pGroup++;
                    if (--iGroups == 0)
                    {
                        pQuery->uFlags |= 1;
                        if (pQuery->pfNotify != 0)
                        {
                            pQuery->pfNotify(pQuery, (int *)pEvent, pQuery->pUser);
                        }
                        return;
                    }
                    iField = VIEWFIELD_GROUP_NAME;
                }
            }
        }
    }
}

// FUNCTION: 0x00219EB0 _RankQueryNotify
// a slot's list has changed (LobbyApiListPoll): once all rows of the answer are there, the owner is told ('list')
void RankQueryNotify(int iUnused0, int iUnused1, RankSlotT *pSlot)
{
    RankQueryT *pQuery;
    RankNotifyT pfNotify;
    void *pUser;

    (void)iUnused0;
    (void)iUnused1;
    pQuery = pSlot->pQuery;
    if (LobbyListTotal((LobbyListT *)pSlot->pList) == pSlot->uRows)
    {
        int aEvent[5];

        pSlot->iState = -1;
        pfNotify = pQuery->pfNotify;
        if (pfNotify != 0)
        {
            pUser = pQuery->pUser;
            aEvent[4] = aEvent[3] = 0;
            aEvent[2] = 'list';
            pfNotify(pQuery, aEvent, pUser);
        }
    }
}

// one column of a leaderboard (RankSlotT::pData, uCols entries of 0x84 bytes)
typedef struct RankColT
{
    char aName[0x20];           // +0x00 COLNAMEn
    char aDesc[0x40];           // +0x20 COLDESCn
    char aParam[0x20];          // +0x60 COLPARAMn
    int iWidth;                 // +0x80 COLWIDTHn (default 0x38)
} RankColT;

// FUNCTION: 0x00219F10 _RankQueryListDone
// the callback of RankQueryRequest's 'snap' request: reads the reply record into the slot (CHAN = slot + 6, SEQN, RANGE,
// DESC, CC, FC, COLn..). The rows follow as '+snp' messages, which LobbyApi puts into the slot's list; the owner is told
// now only when there are none, or after an error. Every code of the switch must have a body of its own
void RankQueryListDone(LobbyApiT *pApi, LobbyApiEventT *pEvent, void *pUser)
{
    RankQueryT *pQuery = (RankQueryT *)pUser;
    RankSlotT *pSlot;
    RankColT *pCol;
#define pRec ((const char *)pEvent->pData)
    int iIndex;
    int iStatus;
    int i;
    char aTag[16];

    (void)pApi;
    pQuery->pRequestId = 0;
    if (pQuery->iState == RANKSTATE_ROWS)
    {
        pQuery->iState = RANKSTATE_NONE;
        if (pEvent->iArg != 0)
        {
            switch (pEvent->iArg)
            {
            case 'iper':
                pQuery->iStatus = -7;
                break;
            case 'strt':
                pQuery->iStatus = -7;
                break;
            case 'ulst':
                pQuery->iStatus = -7;
                break;
            case 'time':
                pQuery->iStatus = -8;
                break;
            default:
                pQuery->iStatus = -7;
                break;
            }
        }
        else
        {
            iIndex = TagFieldGetNumber(TagFieldFind(pRec, "CHAN"), -1);
            if (iIndex < 0)
            {
                pQuery->iStatus = -7;
                goto notify;
            }
            iIndex -= 6;
            if ((unsigned int)iIndex >= (unsigned int)pQuery->iSlots)
            {
                pQuery->iStatus = -7;
                goto notify;
            }
            pSlot = &pQuery->pSlots[iIndex];
            if (TagFieldGetNumber(TagFieldFind(pRec, "SEQN"), -1) != pSlot->iState)
            {
                return;
            }
            pSlot->uRows = (unsigned short)TagFieldGetNumber(TagFieldFind(pRec, "RANGE"), 0);
            TagFieldGetString(TagFieldFind(pRec, "DESC"), pSlot->aDesc, 0x20, "");
            pSlot->uCols = (unsigned short)TagFieldGetNumber(TagFieldFind(pRec, "CC"), 0);
            pSlot->uMax = (unsigned short)TagFieldGetNumber(TagFieldFind(pRec, "FC"), 0);
            if (pSlot->pList != 0)
            {
                LobbyApiCloseList((LobbyApiT *)pQuery->pApi, iIndex + 6, (LobbyListT *)pSlot->pList);
                pSlot->pList = 0;
            }
            if (pSlot->pList == 0)
            {
                pSlot->pList = LobbyApiOpenList((LobbyApiT *)pQuery->pApi, iIndex + 6, (int)RankQueryNotify, (int)pSlot);
                if (pSlot->pList == 0)
                {
                    pQuery->iStatus = -7;
                    goto notify;
                }
            }
            if (pSlot->pData != 0)
            {
                DirtyMemFree(pSlot->pData);
                pSlot->pData = 0;
            }
            if (pSlot->pData == 0)
            {
                pSlot->pData = DirtyMemAlloc(pSlot->uCols * sizeof(RankColT));
                if (pSlot->pData == 0)
                {
                    pQuery->iStatus = -7;
                    goto notify;
                }
                for (i = 0; i != pSlot->uCols; i++)
                {
                    pCol = (RankColT *)pSlot->pData + i;
                    _snprintf(aTag, sizeof(aTag), "COLNAME%d", i);
                    TagFieldGetString(TagFieldFind(pRec, aTag), pCol->aName, sizeof(pCol->aName), "");
                    _snprintf(aTag, sizeof(aTag), "COLDESC%d", i);
                    TagFieldGetString(TagFieldFind(pRec, aTag), pCol->aDesc, sizeof(pCol->aDesc), "");
                    _snprintf(aTag, sizeof(aTag), "COLPARAM%d", i);
                    TagFieldGetString(TagFieldFind(pRec, aTag), pCol->aParam, sizeof(pCol->aParam), "");
                    _snprintf(aTag, sizeof(aTag), "COLWIDTH%d", i);
                    pCol->iWidth = TagFieldGetNumber(TagFieldFind(pRec, aTag), 0x38);
                }
            }
            pQuery->iStatus = 0;
            if (pSlot->uRows != 0)
            {
                return;
            }
            pSlot->iState = -1;
        }
    notify:
        if (pQuery->pfNotify != 0)
        {
            pEvent->iCmd = 0x6C697374; // 'list'
            iStatus = pQuery->iStatus;
            pEvent->iArg = iStatus;
            pQuery->pfNotify(pQuery, (int *)pEvent, pQuery->pUser);
        }
    }
}

// goes on with the hash uHash over a name; case and spaces don't count
// FUNCTION: 0x0021A280 _RankHashStr
static unsigned int RankHashStr(unsigned int uHash, const char *pStr)
{
    char c;

    for (c = *pStr; c != 0; c = *++pStr)
    {
        if (c > ' ')
        {
            uHash = uHash * 0x83 + (c & 0x5F);
        }
    }
    return uHash;
}

// ONLY-MATCHING: the same hash once more, for RankQuerySet, which has it expanded where others call it
static __inline unsigned int RankHashStrInline(unsigned int uHash, const char *pStr)
{
    char c;

    for (c = *pStr; c != 0; c = *++pStr)
    {
        if (c > ' ')
        {
            uHash = uHash * 0x83 + (c & 0x5F);
        }
    }
    return uHash;
}

// FUNCTION: 0x0021A2B0 _RankQueryStepIndex
// the new index in a list of iCount for the command iCmd: -99 first, -98 last, -97 next or stay at the last, -94 previous
// (from the first to the last), -100 the same; 0 and up = that one; -1 = no such. -95 is next, but from the last it gives
// iCount, one past the end, and only from there the first
int RankQueryStepIndex(RankQueryT *pQuery, int iCur, int iCmd, int iCount)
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

// empties the slot of the board number uId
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
        LobbyApiCloseList((LobbyApiT *)pQuery->pApi, uIndex + 6, (LobbyListT *)pSlot->pList);
        pSlot->pList = 0;
    }
    pSlot->uGroup = 0xFFFF;
    pSlot->uSub = 0xFFFF;
    pSlot->uEntry = 0xFFFF;
    pSlot->sFirst = -1;
    pSlot->sCount = -1;
    pSlot->sNames = -1;
}

// FUNCTION: 0x0021A3C0 _RankQueryMatch
// does the slot already hold this request?
int RankQueryMatch(RankQueryT *pQuery, RankSlotT *pSlot, int iFirst, int iCount, const char **apNames, int iNames)
{
    unsigned int uHash;
    int iResult;
    int i;

    if (pQuery->iGroup != pSlot->uGroup)
    {
        return 0;
    }
    if (pQuery->iSub != pSlot->uSub)
    {
        return 0;
    }
    if (pQuery->iEntry != pSlot->uEntry)
    {
        return 0;
    }
    if (pQuery->iBoard != pSlot->uBoard)
    {
        return 0;
    }
    if (pSlot->sFirst != iFirst)
    {
        return 0;
    }
    if (pSlot->sCount != iCount)
    {
        return 0;
    }
    iResult = 0;
    if (pSlot->sNames == iNames)
    {
        uHash = 0;
        i = 0;
        while (i != iNames)
        {
            uHash = RankHashStr(uHash, apNames[i++]);
        }
        iResult = pSlot->uHash == uHash;
    }
    return iResult;
}

// FUNCTION: 0x0021A460 _RankQuerySet
// notes in the slot what is asked for
void RankQuerySet(RankQueryT *pQuery, RankSlotT *pSlot, int iFirst, int iCount, const char **apNames, int iNames)
{
    unsigned int uHash;
    int i;

    pSlot->uGroup = (unsigned short)pQuery->iGroup;
    pSlot->uSub = (unsigned short)pQuery->iSub;
    pSlot->uEntry = (unsigned short)pQuery->iEntry;
    pSlot->uBoard = (unsigned short)pQuery->iBoard;
    pSlot->sFirst = (short)iFirst;
    pSlot->sCount = (short)iCount;
    pSlot->sNames = (short)iNames;
    uHash = 0;
    for (i = 0; i != iNames; i++)
    {
        uHash = RankHashStrInline(uHash, apNames[i]);
    }
    pSlot->uHash = uHash;
}

// FUNCTION: 0x0021A500 _RankQueryCreate
// the slots must be reached through the local pSlots
RankQueryT *RankQueryCreate(void *pApi)
{
    RankQueryT *pQuery;
    RankSlotT *pSlots;
    int i;

    pQuery = (RankQueryT *)DirtyMemAlloc(sizeof(RankQueryT));
    if (pQuery == 0)
    {
        return 0;
    }
    pQuery->pApi = pApi;
    pQuery->iSlots = 4;
    pQuery->pfNotify = 0;
    pQuery->uFlags = 0;
    pQuery->iState = RANKSTATE_NONE;
    pQuery->pBuf = 0;
    pQuery->iGroups = 0;
    pQuery->iGroup = 0;
    pQuery->iSub = 0;
    pQuery->iEntry = 0;
    pQuery->iSeq = 0;
    pSlots = pQuery->aSlot;
    pQuery->pSlots = pSlots;
    memset(pQuery->aProduct, 0, sizeof(pQuery->aProduct));
    memset(pSlots, 0, pQuery->iSlots * sizeof(RankSlotT));
    for (i = 0; i != pQuery->iSlots; i++)
    {
        pSlots[i].pQuery = pQuery;
        pSlots[i].uBoard = 0xFFFF;
        pSlots[i].uGroup = 0xFFFF;
        pSlots[i].uSub = 0xFFFF;
        pSlots[i].uEntry = 0xFFFF;
        pSlots[i].sFirst = -1;
        pSlots[i].sCount = -1;
        pSlots[i].sNames = -1;
    }
    return pQuery;
}

// FUNCTION: 0x0021A5D0 _RankQueryOpen
// asks for the view of a product (11 characters at most, 'cate'): 0, or -4 name too long, -10 not sent, -11 already opening.
// pfNotify hears of the end
int RankQueryOpen(RankQueryT *pQuery, const char *pProduct, RankNotifyT pfNotify, void *pUser)
{
    char aRecord[0x20];
    int iId;

    if (strlen(pProduct) > 11)
    {
        return -4;
    }
    if (strcmp(pProduct, pQuery->aProduct) != 0)
    {
        if (pQuery->iState == RANKSTATE_VIEW)
        {
            return -11;
        }
        if (pQuery->uFlags & 1)
        {
            pQuery->uFlags &= ~1;
            DirtyMemFree(pQuery->pBuf);
            pQuery->pBuf = 0;
        }
        aRecord[0] = 0;
        TagFieldSetString(aRecord, sizeof(aRecord), "VIEW", pProduct);
        pQuery->pfNotify = pfNotify;
        pQuery->pUser = pUser;
        pQuery->iState = RANKSTATE_VIEW;
        iId = LobbyApiRequest((LobbyApiT *)pQuery->pApi, 'cate', aRecord, RankQueryViewDone, pQuery);
        pQuery->pRequestId = (void *)iId;
        if (iId < 0)
        {
            pQuery->iState = RANKSTATE_NONE;
            return -10;
        }
        pQuery->iStatus = -5;
    }
    return 0;
}

// FUNCTION: 0x0021A6E0 _RankQueryStatus
// 'cate': 1 = the view is here, else iStatus. 'list': 1 = all rows of the selected board's answer have come, 0 = not yet, -6 =
// no board is selected. It is the test of iState that waits for the rows; the one with their number is true before that, too
int RankQueryStatus(RankQueryT *pQuery, int iTag)
{
    RankSlotT *pSlot;

    switch (iTag)
    {
    case 'list':
        if (pQuery->uFlags & 2)
        {
            pSlot = &pQuery->pSlots[(unsigned int)pQuery->iBoard % pQuery->iSlots];
            if (pSlot->pList == 0)
            {
                return 0;
            }
            if (pSlot->iState > 0)
            {
                return 0;
            }
            return pSlot->uRows >= (unsigned int)LobbyListTotal((LobbyListT *)pSlot->pList);
        }
        return -6;
    case 'cate':
        if (pQuery->uFlags & 1)
        {
            return 1;
        }
        if (pQuery->uFlags == 1)
        {
            return 0;
        }
        return pQuery->iStatus;
    }
    return -7;
}

// FUNCTION: 0x0021A770 _RankQuerySelectBoard
// selects a leaderboard by group / subgroup / entry, each an index or a command of RankQueryStepIndex: 0, or -1 / -2 / -3 for
// the level where there is none. iGroup -90 = the other two aren't looked up in the view but sent to the server as they are
int RankQuerySelectBoard(RankQueryT *pQuery, int iGroup, int iSub, int iEntry)
{
    RankNodeT *pGroup;
    RankNodeT *pSub;
    int iValue;

    if (iGroup == -90)
    {
        if (iSub < 0)
        {
            return -2;
        }
        if (iEntry < 0)
        {
            return -3;
        }
        pQuery->iBoard = 0;
        iValue = 0;
    }
    else
    {
        iGroup = RankQueryStepIndex(pQuery, pQuery->iGroup, iGroup, pQuery->iGroups);
        if (iGroup < 0)
        {
            return -1;
        }
        pGroup = &((RankNodeT *)pQuery->pBuf)[iGroup];
        iSub = RankQueryStepIndex(pQuery, pQuery->iSub, iSub, pGroup->iCount);
        if (iSub < 0)
        {
            return -2;
        }
        pSub = &((RankNodeT *)pGroup->pChild)[iSub];
        iEntry = RankQueryStepIndex(pQuery, pQuery->iEntry, iEntry, pSub->iCount);
        if (iEntry < 0)
        {
            return -3;
        }
        pQuery->iBoard = ((RankLeafT *)pSub->pChild)[iEntry].iValue;
        iValue = 0;
    }
    pQuery->iEntry = iEntry;
    pQuery->iSub = iSub;
    pQuery->iGroup = iGroup;
    pQuery->uFlags |= 2;
    pQuery->iState &= ~RANKSTATE_ROWS;
    *(unsigned short *)&pQuery->aUnk4C[0] = (unsigned short)iValue;
    *(unsigned short *)&pQuery->aUnk4C[2] = (unsigned short)iValue;
    return 0;
}

// forgets the answers for the selected board, or for all with iAll
// FUNCTION: 0x0021A860 _RankQueryReset
void RankQueryReset(RankQueryT *pQuery, int iAll)
{
    unsigned int i;

    if (pQuery->uFlags & 2)
    {
        if (iAll != 0)
        {
            for (i = 0; i != (unsigned int)pQuery->iSlots; i++)
            {
                RankQueryFreeSlot(pQuery, i);
            }
        }
        else
        {
            RankQueryFreeSlot(pQuery, pQuery->iBoard);
        }
    }
}

// FUNCTION: 0x0021A8B0 _RankQueryRequest
// asks for rows of the selected board ('snap'): iCount rows from iFirst on; the iNames players named
// (an empty name = the player himself); or, with one name and iFirst -93 or iCount 1, iCount rows around that player. Without
// a name -93 goes to the server as the first row; the game asks in this way for the rows around the player himself.
// 0 = sent, or already held, then pfNotify is called at once; -6 no board selected, -9 names too long, -10 not sent
int RankQueryRequest(RankQueryT *pQuery, int iUnused, int iFirst, int iCount, const char **apNames, int iNames,
                     RankNotifyT pfNotify, void *pUser)
{
    RankSlotT *pSlot;
    unsigned int uIndex;
    int aEvent[5];
    char aRecord[0x720];
    char *pOut;
    const char *pName;
    int iRemain;
    int iLen;
    int i;

    (void)iUnused;
    if (!(pQuery->uFlags & 2))
    {
        return -6;
    }
    uIndex = (unsigned int)pQuery->iBoard % pQuery->iSlots;
    pSlot = &pQuery->pSlots[uIndex];
    aRecord[0] = 0;
    if (RankQueryMatch(pQuery, pSlot, iFirst, iCount, apNames, iNames))
    {
        if (pfNotify != 0)
        {
            aEvent[3] = 0;
            aEvent[4] = 0;
            aEvent[2] = 'list';
            pfNotify(pQuery, aEvent, pUser);
        }
        return 0;
    }
    TagFieldSetNumber(aRecord, sizeof(aRecord), "CHAN", uIndex + 6);
    TagFieldSetNumber(aRecord, sizeof(aRecord), "CI", pQuery->iGroup);
    TagFieldSetNumber(aRecord, sizeof(aRecord), "II", pQuery->iSub);
    TagFieldSetNumber(aRecord, sizeof(aRecord), "VI", pQuery->iEntry);
    TagFieldSetNumber(aRecord, sizeof(aRecord), "SEQN", ++pQuery->iSeq);
    TagFieldSetNumber(aRecord, sizeof(aRecord), "COLS", 1);
    pSlot->iState = pQuery->iSeq;
    if (iNames == 1 && (iFirst == -93 || iCount == iNames))
    {
        pName = *apNames;
        if (*pName == 0)
        {
            pName = "$";
        }
        TagFieldSetString(aRecord, sizeof(aRecord), "FIND", pName);
        if (iCount >= 0)
        {
            TagFieldSetNumber(aRecord, sizeof(aRecord), "RANGE", iCount);
        }
    }
    else if (iNames > 0)
    {
        TagFieldSetString(aRecord, sizeof(aRecord), "BUDDIES", "");
        pOut = (char *)TagFieldFind(aRecord, "BUDDIES");
        iRemain = aRecord + sizeof(aRecord) - pOut;
        for (i = 0; i != iNames; i++)
        {
            pName = apNames[i];
            iLen = strlen(pName);
            if (iLen == 0)
            {
                pName = "$";
                iLen = 1;
            }
            if (iLen + 2 > iRemain)
            {
                return -9;
            }
            if (i > 0)
            {
                *pOut++ = ',';
                iRemain--;
            }
            strncpy(pOut, pName, iLen);
            pOut += iLen;
            iRemain -= iLen;
        }
        *pOut = 0;
    }
    else
    {
        if (iCount >= 0)
        {
            TagFieldSetNumber(aRecord, sizeof(aRecord), "RANGE", iCount);
        }
        TagFieldSetNumber(aRecord, sizeof(aRecord), "START", iFirst);
    }
    RankQuerySet(pQuery, pSlot, iFirst, iCount, apNames, iNames);
    pQuery->pfNotify = pfNotify;
    pQuery->pUser = pUser;
    pQuery->iState = RANKSTATE_ROWS;
    pQuery->pRequestId = (void *)LobbyApiRequest((LobbyApiT *)pQuery->pApi, 'snap', aRecord, RankQueryListDone, pQuery);
    if ((int)pQuery->pRequestId < 0)
    {
        pQuery->iState = RANKSTATE_NONE;
        return -10;
    }
    return 0;
}

// flags of a row: 1 = the player himself, 4 = the record's O was set, probably online
// FUNCTION: 0x0021ABF0 _RankQueryGetFlags
int RankQueryGetFlags(RankQueryT *pQuery, int iRow, unsigned int *pFlags)
{
    RankSlotT *pSlot;
    LobbyApiRankT *pEntry;
    unsigned int uFlags;
    unsigned int uOut;

    uOut = 0;
    if (!(pQuery->uFlags & 2))
    {
        return -6;
    }
    if (pQuery->iState == RANKSTATE_ROWS)
    {
        return -6;
    }
    pSlot = &pQuery->pSlots[(unsigned int)pQuery->iBoard % pQuery->iSlots];
    pEntry = (LobbyApiRankT *)LobbyListGet((LobbyListT *)pSlot->pList, iRow);
    if (pEntry == 0)
    {
        return -13;
    }
    uFlags = pEntry->iFlags;
    if (uFlags & 1)
    {
        uOut = 1;
    }
    if (uFlags & 4)
    {
        uOut |= 4;
    }
    *pFlags = uOut;
    return 0;
}

// FUNCTION: 0x0021AC60 _RankQueryCount
int RankQueryCount(RankQueryT *pQuery)
{
    RankSlotT *pSlot;

    if (!(pQuery->uFlags & 2))
    {
        return -6;
    }
    if (pQuery->iState == RANKSTATE_ROWS)
    {
        return -6;
    }
    pSlot = &pQuery->pSlots[(unsigned int)pQuery->iBoard % pQuery->iSlots];
    return LobbyListTotal((LobbyListT *)pSlot->pList);
}

// FUNCTION: 0x0021ACA0 _RankQueryGetField
// one field of row iRow into pOut: iField -3 = the name, -2 and -1 = the numbers P and R of its record (place and points in
// some order), from 0 on the columns; returns pOut, 0 = not there
char *RankQueryGetField(RankQueryT *pQuery, int iField, int iRow, char *pOut, int iSize)
{
    RankSlotT *pSlot;
    LobbyApiRankT *pEntry;

    if (!(pQuery->uFlags & 2))
    {
        return 0;
    }
    pSlot = &pQuery->pSlots[(unsigned int)pQuery->iBoard % pQuery->iSlots];
    pEntry = (LobbyApiRankT *)LobbyListGet((LobbyListT *)pSlot->pList, iRow);
    if (pEntry == 0)
    {
        return 0;
    }
    switch (iField)
    {
    case -3:
        strncpy(pOut, pEntry->aName, iSize);
        return pOut;
    case -2:
        _snprintf(pOut, iSize, "%d", pEntry->iValue);
        return pOut;
    case -1:
        _snprintf(pOut, iSize, "%d", pEntry->iRank);
        return pOut;
    default:
        if ((unsigned int)iField >= pSlot->uCols)
        {
            return 0;
        }
        TagFieldGetListItem(pEntry->aStats, pOut, iSize, "", iField, 0x2C);
        return pOut;
    }
}

// FUNCTION: 0x0021AD80 _RankQueryGetSize
// one number about the current list: iSel -98 = its columns or, with iArg, its rows, -92 = uMax, -91 = 0. The
// order of the cases must stay
int RankQueryGetSize(RankQueryT *pQuery, int iArg, int iSel)
{
    RankSlotT *pSlot;

    if (!(pQuery->uFlags & 2))
    {
        return -6;
    }
    if (pQuery->iState == RANKSTATE_ROWS)
    {
        return -6;
    }
    pSlot = &pQuery->pSlots[(unsigned int)pQuery->iBoard % pQuery->iSlots];
    switch (iSel)
    {
    default:
        return -7;
    case -91:
        return 0;
    case -92:
        return pSlot->uMax;
    case -98:
        if (iArg != 0)
        {
            return pSlot->uRows;
        }
        return pSlot->uCols;
    }
}

// FUNCTION: 0x0021ADF0 _RankQueryDestroy
void RankQueryDestroy(RankQueryT *pQuery)
{
    int i;

    if (pQuery->pRequestId != 0)
    {
        LobbyApiCancel((LobbyApiT *)pQuery->pApi, (int)pQuery->pRequestId);
    }
    if (pQuery->uFlags & 2)
    {
        for (i = 0; i != pQuery->iSlots; i++)
        {
            RankQueryFreeSlot(pQuery, i);
        }
    }
    if (pQuery->pBuf != 0)
    {
        DirtyMemFree(pQuery->pBuf);
    }
    DirtyMemFree(pQuery);
}

}
