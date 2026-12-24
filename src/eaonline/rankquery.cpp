// EA online SDK: RankQuery, leaderboard queries (.text 0x219F10-0x21AE50, config/tu_split_eaonline.csv ea7).
// Non-/GL C compiled as C++ with C linkage (tools/srcsets.py).
#include <string.h>
#include <stdlib.h>   // atoi 0x243A41 (CRT)
#include "eaonline/rankquery.h"
#include "eaonline/lobbyapi.h"
#include "eaonline/lobbylist.h"
#include "eaonline/tagfield.h"

extern "C" int _snprintf(char *pBuf, unsigned int uCount, const char *pFormat, ...);   // 0x243816
extern "C" const char g_lobbyRequestData[];                                            // 0x3830E0 (the empty default text)

extern "C" {

void *DirtyMemAlloc(int iSize);                             // 0x1B9070
void DirtyMemFree(void *pMem);                              // 0x1B9050
// LobbyApiCloseList 0x2163B0 / LobbyApiCancel 0x217010 come from eaonline/lobbyapi.h (ea10e)
int DirtyGetCount(void *pList);                             // 0x1B35F0 (ICF-folded getter: the list's result count)

// FUNCTION: 0x00219EB0 _RankQueryNotify (ea17e: the event block scoped to the if, its two zero words in one chained store; callback of a slot's lobby list request, lies in the protohttp split range)
void RankQueryNotify(int iUnused0, int iUnused1, RankSlotT *pSlot)
{
    RankQueryT *pQuery;
    RankNotifyT pfNotify;
    void *pUser;

    (void)iUnused0;
    (void)iUnused1;
    pQuery = pSlot->pQuery;
    if (DirtyGetCount(pSlot->pList) == pSlot->uSeq)
    {
        int aEvent[5];

        pSlot->iState = -1;
        pfNotify = pQuery->pfNotify;
        if (pfNotify != 0)
        {
            pUser = pQuery->pUser;
            aEvent[4] = aEvent[3] = 0;
            aEvent[2] = 0x6C697374; // 'list'
            pfNotify(pQuery, aEvent, pUser);
        }
    }
}

// one column of a view's result table (RankSlotT::pData, uCount entries of 0x84 bytes)
typedef struct RankColT
{
    char aName[0x20];           // +0x00 COLNAMEn
    char aDesc[0x40];           // +0x20 COLDESCn
    char aParam[0x20];          // +0x60 COLPARAMn
    int iWidth;                 // +0x80 COLWIDTHn (default 0x38)
} RankColT;

// FUNCTION: 0x00219F10 _RankQueryListDone (k1s 48 -> MATCH: one body per code. Earlier notes: only the status switch layout: the game compares all four 4ccs (time, iper, strt, ulst) in a tree, with the -7 default as its own block after the -8 arm, ours merges ulst/default into the -7 block (6 missing, rest are jump offsets); tried: merged / separate default, default with goto notify, case 0 inside the switch; ea21e: every arm `goto notify`, the -7 after the switch instead of a default, the switch in a `static __inline` returning the status (51), the default through `((RankQueryT *)pUser)`, permuter 300 s: all 48 (ours also sends iper / ulst to the CHAN < 0 block: a late pass merges equal `store -7; jmp notify` blocks reached from one compare, the game's doesn't); suspect: switch source form; best score 48; the callback of RankQueryRequest's 'span' request: reads the reply record into the slot (CHAN = slot + 6, SEQN, RANGE, DESC, CC, FC, COLn..) and notifies)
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
    pQuery->pPending = 0;
    if (pQuery->iState == 2)
    {
        pQuery->iState = 0;
        if (pEvent->iArg != 0)
        {
            switch (pEvent->iArg)
            {
            // matching: every code has its own body; shared labels let VC drop the codes that equal the default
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
            pSlot->uSeq = (unsigned short)TagFieldGetNumber(TagFieldFind(pRec, "RANGE"), 0);
            TagFieldGetString(TagFieldFind(pRec, "DESC"), (char *)pSlot + 4, 0x20, g_lobbyRequestData);
            pSlot->uCount = (unsigned short)TagFieldGetNumber(TagFieldFind(pRec, "CC"), 0);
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
                pSlot->pData = DirtyMemAlloc(pSlot->uCount * sizeof(RankColT));
                if (pSlot->pData == 0)
                {
                    pQuery->iStatus = -7;
                    goto notify;
                }
                for (i = 0; i != pSlot->uCount; i++)
                {
                    pCol = (RankColT *)pSlot->pData + i;
                    _snprintf(aTag, sizeof(aTag), "COLNAME%d", i);
                    TagFieldGetString(TagFieldFind(pRec, aTag), pCol->aName, sizeof(pCol->aName), g_lobbyRequestData);
                    _snprintf(aTag, sizeof(aTag), "COLDESC%d", i);
                    TagFieldGetString(TagFieldFind(pRec, aTag), pCol->aDesc, sizeof(pCol->aDesc), g_lobbyRequestData);
                    _snprintf(aTag, sizeof(aTag), "COLPARAM%d", i);
                    TagFieldGetString(TagFieldFind(pRec, aTag), pCol->aParam, sizeof(pCol->aParam), g_lobbyRequestData);
                    _snprintf(aTag, sizeof(aTag), "COLWIDTH%d", i);
                    pCol->iWidth = TagFieldGetNumber(TagFieldFind(pRec, aTag), 0x38);
                }
            }
            pQuery->iStatus = 0;
            if (pSlot->uSeq != 0)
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

// FUNCTION: 0x0021A280 _RankHashStr (static: hash in EAX, string in EDX)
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

// the same hash expanded inline (RankQuerySet; ea14e: a static called at one site and expanded at another is a
// plain static plus a `static __inline` copy)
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
        LobbyApiCloseList((LobbyApiT *)pQuery->pApi, uIndex + 6, (LobbyListT *)pSlot->pList);
        pSlot->pList = 0;
    }
    pSlot->uKey0 = 0xFFFF;
    pSlot->uKey1 = 0xFFFF;
    pSlot->uKey2 = 0xFFFF;
    pSlot->sRange0 = -1;
    pSlot->sRange1 = -1;
    pSlot->sRange2 = -1;
}

// FUNCTION: 0x0021A3C0 _RankQueryMatch (k1s 20 -> MATCH: a while loop with `apNames[i++]` (no iResult variable needed).
// Earlier notes: pure EBX/EBP swap: the game keeps pSlot in EBP and apNames in EBX; tried: || chain, nested ifs, separate ifs (the layout now agrees), permuter 4 min stuck at 17; suspect: declaration order of locals; ea23e: the hash loop in a static __inline helper (with and without a
// uHash local), a pSlot local copy: 20, `if (..) iResult = 1` 54; best score 20; does the slot already hold this
// request?)
int RankQueryMatch(RankQueryT *pQuery, RankSlotT *pSlot, int iFirst, int iLast, const char **apNames, int iNames)
{
    unsigned int uHash;
    int iResult;
    int i;

    if (pQuery->iKey0 != pSlot->uKey0)
    {
        return 0;
    }
    if (pQuery->iKey1 != pSlot->uKey1)
    {
        return 0;
    }
    if (pQuery->iKey2 != pSlot->uKey2)
    {
        return 0;
    }
    if (pQuery->iKey3 != pSlot->uKey3)
    {
        return 0;
    }
    if (pSlot->sRange0 != iFirst)
    {
        return 0;
    }
    if (pSlot->sRange1 != iLast)
    {
        return 0;
    }
    iResult = 0;
    if (pSlot->sRange2 == iNames)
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

// FUNCTION: 0x0021A460 _RankQuerySet (ea23e: 53 -> MATCH; the per-name hash is RankHashStrInline, not the loop written
// out: the helper's own hash variable lets pSlot keep EDI and the sum sit in EDX)
// store a request in the slot
void RankQuerySet(RankQueryT *pQuery, RankSlotT *pSlot, int iFirst, int iLast, const char **apNames, int iNames)
{
    unsigned int uHash;
    int i;

    pSlot->uKey0 = (unsigned short)pQuery->iKey0;
    pSlot->uKey1 = (unsigned short)pQuery->iKey1;
    pSlot->uKey2 = (unsigned short)pQuery->iKey2;
    pSlot->uKey3 = (unsigned short)pQuery->iKey3;
    pSlot->sRange0 = (short)iFirst;
    pSlot->sRange1 = (short)iLast;
    pSlot->sRange2 = (short)iNames;
    uHash = 0;
    for (i = 0; i != iNames; i++)
    {
        uHash = RankHashStrInline(uHash, apNames[i]);
    }
    pSlot->uHash = uHash;
}

// FUNCTION: 0x0021A500 _RankQueryCreate (ea23e: 44 -> MATCH; the slot array in a local pSlots, stored to
// pQuery->pSlots, cleared and indexed `pSlots[i].f` through it: the game's EBX base)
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
    pQuery->iState = 0;
    pQuery->pBuf = 0;
    pQuery->iUnk2C = 0;
    pQuery->iKey0 = 0;
    pQuery->iKey1 = 0;
    pQuery->iKey2 = 0;
    pQuery->iUnk40 = 0;
    pSlots = pQuery->aSlot;
    pQuery->pSlots = pSlots;
    memset(pQuery->aProduct, 0, sizeof(pQuery->aProduct));
    memset(pSlots, 0, pQuery->iSlots * sizeof(RankSlotT));
    for (i = 0; i != pQuery->iSlots; i++)
    {
        pSlots[i].pQuery = pQuery;
        pSlots[i].uKey3 = 0xFFFF;
        pSlots[i].uKey0 = 0xFFFF;
        pSlots[i].uKey1 = 0xFFFF;
        pSlots[i].uKey2 = 0xFFFF;
        pSlots[i].sRange0 = -1;
        pSlots[i].sRange1 = -1;
        pSlots[i].sRange2 = -1;
    }
    return pQuery;
}

// the tables of a finished view: groups -> subgroups -> entries (RankQueryT +0x20, one allocation)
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

// FUNCTION: 0x00219B40 _RankQueryViewDone
// the reply to RankQueryOpen's 'cate' request. "CC" / "IC" / "VC" are the numbers of groups, subgroups and entries,
// "R" lists them depth first: name, count, then the children; an entry is name, value, count, parameters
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

    pQuery->pPending = 0;
    if (pQuery->iState != 1)
    {
        return;
    }
    pQuery->iState = 0;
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
    pQuery->iUnk2C = iGroups;
    pQuery->pBuf = pBuf;
    pGroup = (RankNodeT *)pBuf;     // matching: the walker is not the allocation's variable (103 with one)
    pSub = pGroup + iGroups;
    pLeaf = (RankLeafT *)(pSub + iSubs);
    iField = 0;
    pList = TagFieldFind((const char *)pEvent->pData, "R");
    for (iItem = 0;; iItem++)
    {
        bLast = 0;
        if (TagFieldGetListItem(pList, aItem, sizeof(aItem), g_lobbyRequestData, iItem, ',') <= 0 || aItem[0] == 0)
        {
            return;
        }
        switch (iField)
        {
        case 0:
            strncpy(pGroup->aName, aItem, sizeof(pGroup->aName));
            iField = 1;
            break;
        case 1:
            iSubs = atoi(aItem);
            pGroup->iCount = iSubs;
            pGroup->pChild = pSub;
            iField = 2;
            break;
        case 2:
            strncpy(pSub->aName, aItem, sizeof(pSub->aName));
            iField = 3;
            break;
        case 3:
            iLeaves = atoi(aItem);
            pSub->iCount = iLeaves;
            pSub->pChild = pLeaf;
            iField = 4;
            break;
        case 4:
            strncpy(pLeaf->aName, aItem, sizeof(pLeaf->aName));
            iField = 5;
            break;
        case 5:
            pLeaf->iValue = atoi(aItem);
            iField = 6;
            break;
        case 6:
            pLeaf->iParams = atoi(aItem);
            iParam = 0;
            if (iParam == pLeaf->iParams)
            {
                bLast = 1;
            }
            iField = 7;
            break;
        case 7:
            pLeaf->aParam[iParam] = atoi(aItem);
            iParam++;
            if (iParam == pLeaf->iParams)
            {
                bLast = 1;
            }
            iField = 7;
            break;
        }
        // the entry is complete: the next one, or the next subgroup, or the next group
        if (bLast)
        {
            pLeaf++;
            if (--iLeaves != 0)
            {
                iField = 4;
            }
            else
            {
                pSub++;
                if (--iSubs != 0)
                {
                    iField = 2;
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
                    iField = 0;
                }
            }
        }
    }
}

// FUNCTION: 0x0021A5D0 _RankQueryOpen
// opens the view of a product (11 characters at most): 0, or -4 name too long, -10 request failed, -11 already opening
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
        if (pQuery->iState == 1)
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
        pQuery->iState = 1;
        iId = LobbyApiRequest((LobbyApiT *)pQuery->pApi, 'cate', aRecord, RankQueryViewDone, pQuery);
        pQuery->pPending = (void *)iId;
        if (iId < 0)
        {
            pQuery->iState = 0;
            return -10;
        }
        pQuery->iStatus = -5;
    }
    return 0;
}

// FUNCTION: 0x0021A6E0 _RankQueryStatus (ea23e: 12 -> MATCH; the 'list' query without flag 2 returns -6, not 0: a
// behaviour bug the "block layout" note hid)
int RankQueryStatus(RankQueryT *pQuery, int iTag)
{
    RankSlotT *pSlot;

    switch (iTag)
    {
    case 0x6C697374: // 'list'
        if (pQuery->uFlags & 2)
        {
            pSlot = &pQuery->pSlots[(unsigned int)pQuery->iKey3 % pQuery->iSlots];
            if (pSlot->pList == 0)
            {
                return 0;
            }
            if (pSlot->iState > 0)
            {
                return 0;
            }
            return pSlot->uSeq >= (unsigned int)DirtyGetCount(pSlot->pList);
        }
        return -6;
    case 0x63617465: // 'cate'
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

// FUNCTION: 0x0021A770 _RankQuerySetRange
// selects a group / subgroup / entry (-90 clears the selection): 0, or -1 / -2 / -3 for the level that did not resolve
int RankQuerySetRange(RankQueryT *pQuery, int iGroup, int iSub, int iEntry)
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
        pQuery->iKey3 = 0;
        iValue = 0;
    }
    else
    {
        iGroup = RankQuerySelect(pQuery, pQuery->iKey0, iGroup, pQuery->iUnk2C);
        if (iGroup < 0)
        {
            return -1;
        }
        pGroup = &((RankNodeT *)pQuery->pBuf)[iGroup];
        iSub = RankQuerySelect(pQuery, pQuery->iKey1, iSub, pGroup->iCount);
        if (iSub < 0)
        {
            return -2;
        }
        pSub = &((RankNodeT *)pGroup->pChild)[iSub];
        iEntry = RankQuerySelect(pQuery, pQuery->iKey2, iEntry, pSub->iCount);
        if (iEntry < 0)
        {
            return -3;
        }
        pQuery->iKey3 = ((RankLeafT *)pSub->pChild)[iEntry].iValue;
        iValue = 0;
    }
    pQuery->iKey2 = iEntry;
    pQuery->iKey1 = iSub;
    pQuery->iKey0 = iGroup;
    pQuery->uFlags |= 2;
    pQuery->iState &= ~2;
    *(unsigned short *)&pQuery->aUnk4C[0] = (unsigned short)iValue;
    *(unsigned short *)&pQuery->aUnk4C[2] = (unsigned short)iValue;
    return 0;
}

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
            RankQueryFreeSlot(pQuery, pQuery->iKey3);
        }
    }
}

// FUNCTION: 0x0021A8B0 _RankQueryRequest (first pass; requests a range of the selected view's list: 0 (already held or sent), -6 not open, -9 names too long, -10 request failed)
int RankQueryRequest(RankQueryT *pQuery, int iUnused, int iFirst, int iLast, const char **apNames, int iNames,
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
    uIndex = (unsigned int)pQuery->iKey3 % pQuery->iSlots;
    pSlot = &pQuery->pSlots[uIndex];
    aRecord[0] = 0;
    if (RankQueryMatch(pQuery, pSlot, iFirst, iLast, apNames, iNames))
    {
        if (pfNotify != 0)
        {
            aEvent[3] = 0;
            aEvent[4] = 0;
            aEvent[2] = 0x6C697374; // 'list'
            pfNotify(pQuery, aEvent, pUser);
        }
        return 0;
    }
    TagFieldSetNumber(aRecord, sizeof(aRecord), "CHAN", uIndex + 6);
    TagFieldSetNumber(aRecord, sizeof(aRecord), "CI", pQuery->iKey0);
    TagFieldSetNumber(aRecord, sizeof(aRecord), "II", pQuery->iKey1);
    TagFieldSetNumber(aRecord, sizeof(aRecord), "VI", pQuery->iKey2);
    TagFieldSetNumber(aRecord, sizeof(aRecord), "SEQN", ++pQuery->iUnk40);
    TagFieldSetNumber(aRecord, sizeof(aRecord), "COLS", 1);
    pSlot->iState = pQuery->iUnk40;
    if (iNames == 1 && (iFirst == -93 || iLast == iNames))
    {
        pName = *apNames;
        if (*pName == 0)
        {
            pName = "$";
        }
        TagFieldSetString(aRecord, sizeof(aRecord), "FIND", pName);
        if (iLast >= 0)
        {
            TagFieldSetNumber(aRecord, sizeof(aRecord), "RANGE", iLast);
        }
    }
    else if (iNames > 0)
    {
        TagFieldSetString(aRecord, sizeof(aRecord), "BUDDIES", g_lobbyRequestData);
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
        if (iLast >= 0)
        {
            TagFieldSetNumber(aRecord, sizeof(aRecord), "RANGE", iLast);
        }
        TagFieldSetNumber(aRecord, sizeof(aRecord), "START", iFirst);
    }
    RankQuerySet(pQuery, pSlot, iFirst, iLast, apNames, iNames);
    pQuery->pfNotify = pfNotify;
    pQuery->pUser = pUser;
    pQuery->iState = 2;
    pQuery->pPending = (void *)LobbyApiRequest((LobbyApiT *)pQuery->pApi, 'snap', aRecord, RankQueryListDone, pQuery);
    if ((int)pQuery->pPending < 0)
    {
        pQuery->iState = 0;
        return -10;
    }
    return 0;
}

// FUNCTION: 0x0021ABF0 _RankQueryGetFlags
int RankQueryGetFlags(RankQueryT *pQuery, int iIndex, unsigned int *pFlags)
{
    RankSlotT *pSlot;
    unsigned int *pEntry;
    unsigned int uFlags;
    unsigned int uOut;

    uOut = 0;
    if (!(pQuery->uFlags & 2))
    {
        return -6;
    }
    if (pQuery->iState == 2)
    {
        return -6;
    }
    pSlot = &pQuery->pSlots[(unsigned int)pQuery->iKey3 % pQuery->iSlots];
    pEntry = (unsigned int *)LobbyListGet((LobbyListT *)pSlot->pList, iIndex);
    if (pEntry == 0)
    {
        return -13;
    }
    uFlags = pEntry[2];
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
    if (pQuery->iState == 2)
    {
        return -6;
    }
    pSlot = &pQuery->pSlots[(unsigned int)pQuery->iKey3 % pQuery->iSlots];
    return DirtyGetCount(pSlot->pList);
}

// FUNCTION: 0x0021ACA0 _RankQueryGetField (k1s 99 -> MATCH, behaviour bug: the second parameter is the field and the
// third the row; ours read row = field = the third (the `[esp+0xc]` after `push esi` is parameter 2, not a reload of
// parameter 3). Earlier notes, wrong: ours keeps iField in EDI across the LobbyListGet call, the game reloads it from [esp+0xc] each time and returns 0 inline for a null entry; tried: if chain (162), switch (99); ea23e: default-first switch in either case order (the game's body order is
// default, -1, -2, -3), the switch in a static __inline helper (225), the list read in a helper: 99; best score 99)
// one field of the selected entry into pOut (-3 name, -2 rank, -1 score, else a list item); pOut, or 0
char *RankQueryGetField(RankQueryT *pQuery, int iField, int iRow, char *pOut, int iSize)
{
    RankSlotT *pSlot;
    int *pEntry;

    if (!(pQuery->uFlags & 2))
    {
        return 0;
    }
    pSlot = &pQuery->pSlots[(unsigned int)pQuery->iKey3 % pQuery->iSlots];
    pEntry = (int *)LobbyListGet((LobbyListT *)pSlot->pList, iRow);
    if (pEntry == 0)
    {
        return 0;
    }
    switch (iField)
    {
    case -3:
        strncpy(pOut, (const char *)(pEntry + 3), iSize);
        return pOut;
    case -2:
        _snprintf(pOut, iSize, "%d", pEntry[0]);
        return pOut;
    case -1:
        _snprintf(pOut, iSize, "%d", pEntry[1]);
        return pOut;
    default:
        if ((unsigned int)iField >= pSlot->uCount)
        {
            return 0;
        }
        TagFieldGetListItem((const char *)(pEntry + 7), pOut, iSize, g_lobbyRequestData, iField, 0x2C);
        return pOut;
    }
}

// FUNCTION: 0x0021AD80 _RankQueryFunc_21AD80 (ea23e: 15 -> MATCH with the switch written default first, then the
// cases in reverse; the selector switch's shape decided where the earlier -6 block went)
int RankQueryFunc_21AD80(RankQueryT *pQuery, int iArg, int iSel)
{
    RankSlotT *pSlot;

    if (!(pQuery->uFlags & 2))
    {
        return -6;
    }
    if (pQuery->iState == 2)
    {
        return -6;
    }
    pSlot = &pQuery->pSlots[(unsigned int)pQuery->iKey3 % pQuery->iSlots];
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
            return pSlot->uSeq;
        }
        return pSlot->uCount;
    }
}

// FUNCTION: 0x0021ADF0 _RankQueryDestroy
void RankQueryDestroy(RankQueryT *pQuery)
{
    int i;

    if (pQuery->pPending != 0)
    {
        LobbyApiCancel((LobbyApiT *)pQuery->pApi, (int)pQuery->pPending); // the request id (RankQueryT::pPending holds an id)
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
