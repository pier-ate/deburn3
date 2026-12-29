// EA online SDK: BuddyApi, the layer over the buddy client that the game calls: the roster of friends, blocked users and
// recent players, their messages and game invitations. C code, compiled without /GL (see tagfield.cpp).
#include <string.h>
#include "eaonline/buddyapi.h"
#include "eaonline/buddyclient.h"

extern "C" {

int LobbyListTotal(void *pList);                                    // 0x1B35F0 (ICF-folded getter of list +0x18)
void *LobbyListGet(void *pList, int iIndex);                        // 0x21C240
void LobbyListDestroy(void *pList);                                 // 0x21C030
void *LobbyListCreate(int iInitial, int iGrowA, int iGrowB);        // 0x21BFF0
int LobbyListDirty(void *pList, int bMode);                       // 0x21C2F0
// the buddy client's functions are declared in include/eaonline/buddyclient.h. BuddyApi's callbacks keep
// their BuddyApi argument types and are cast to the client's callback types where they are registered.
int TagFieldSetString(char *pRecord, int iLength, const char *pName, const char *pValue); // 0x213970
int TagFieldSetNumber(char *pRecord, int iLength, const char *pName, int iValue);        // 0x213630
int TagFieldGetNumber(const char *pData, int iDefval);                                   // 0x213DA0
int sprintf(char *pBuf, const char *pFormat, ...);                  // 0x243215 (CRT)

char *BuddyUtf8ToAnsi(char *pOut, int iSize, const char *pText, int iDefault, int iTable); // 0x2205E0 (iDefault = the character that
                                                                    // stands for those the table does not have)
const char *TagFieldFind(const char *pRecord, const char *pName);   // 0x2134B0
int TagFieldGetString(const char *pData, char *pBuf, int iLength, const char *pDefault); // 0x214040
void LobbyListSetSort(void *pList, void *pSortA, int iSortB, void *pSort); // 0x21C270
int LobbyListChange(void *pList, int bMark);                    // 0x21C2D0
int LobbyListUpdate(void *pList);                                   // 0x21C310
void *LobbyListRemoveAt(void *pList, int iIndex);                   // 0x21C190
void *LobbyListAdd(void *pList, void *pData);                       // 0x21C0C0
void *DirtyMemAlloc(int iSize);                                     // 0x1B9070
void DirtyMemFree(void *pMem);                                      // 0x1B9050

// The module's inline roster tests. The SDK expands them inside its own functions (0x211C80, 0x211CD0,
// 0x212320, 0x212450); the exported getters (0x211340, 0x211360, 0x211390, 0x211C80) are separate copies. The friend
// test must keep its test for a null pointer.
static __inline int BuddyFlagAsked(unsigned int uFlags)     // BUDDY_ASKED
{
    return (uFlags >> 19) & 1;
}

static __inline int BuddyFlagAskedUs(unsigned int uFlags)   // BUDDY_ASKED_US
{
    return (uFlags >> 18) & 1;
}

static __inline int BuddyFlagMuted(unsigned int uFlags)     // BUDDY_MUTED
{
    return (uFlags >> 9) & 1;
}

static __inline int BuddyEntryIsFriend(BuddyEntryT *pEntry) // BUDDY_FRIEND
{
    if (pEntry != 0)
    {
        return (pEntry->pRec->uFlags >> 2) & 1;
    }
    return 0;
}

// inline copy of BuddyApiFind 0x211580: the roster entry of pName or 0
static __inline BuddyEntryT *BuddyApiFindEntry(BuddyApiT *pApi, const char *pName)
{
    BuddyEntryT *pEntry = 0;
    BuddyRecT *pRec;

    if (pApi->pRoster != 0)
    {
        pRec = BuddyClientFind(pApi->pClient, pName);
        if (pRec != 0 && pRec->pEntry != 0)
        {
            pEntry = pRec->pEntry;
        }
    }
    return pEntry;
}

// inline copy of BuddyApiFindSetCallback 0x211920: sets the pending callback, returns pName's record or 0
static __inline BuddyRecT *BuddyApiFindRec(BuddyApiT *pApi, const char *pName, BuddyApiCallbackT pCb, void *pUser)
{
    BuddyEntryT *pEntry = 0;
    BuddyRecT *pRec;

    pApi->pFindCb = pCb;
    pApi->pFindUser = pUser;
    if (pApi->pRoster != 0)
    {
        pRec = BuddyClientFind(pApi->pClient, pName);
        if (pRec != 0)
        {
            pEntry = pRec->pEntry;
        }
    }
    if (pEntry == 0)
    {
        return 0;
    }
    return pEntry->pRec;
}

// removes and frees queued message iIndex of the entry (the second half of BuddyRosterFreeMsg 0x2114B0)
static __inline void BuddyEntryDropMsg(BuddyEntryT *pEntry, int iIndex)
{
    void *pList = pEntry->pMsgs;
    BuddyApiT *pOwner = pEntry->pOwner;
    BuddyMsgT *pNode;

    if (iIndex >= 0)
    {
        pNode = (BuddyMsgT *)LobbyListRemoveAt(pList, iIndex);
        if (pNode != 0)
        {
            pOwner->pFree((void *)pNode->pText);
            pOwner->pFree(pNode);
        }
    }
}

// inline copy of BuddyRosterFreeMsg 0x2114B0 (in BuddyApiDropOldest 0x212450, where a plain __inline stays out of line)
static __forceinline int BuddyEntryFreeMsg(BuddyEntryT *pEntry, int iIndex)
{
    void *pList = pEntry->pMsgs;

    if (LobbyListGet(pList, iIndex) != 0 && pEntry->pOwner != 0)
    {
        pEntry->pOwner->iMsgTotal--;
    }
    BuddyEntryDropMsg(pEntry, iIndex);
    return 0;
}

// 1 while logged in
static __inline int BuddyApiOnline(BuddyApiT *pApi)
{
    return pApi != 0 && pApi->iState == BUDDYAPISTATE_ONLINE;
}

// 1 for a user that is only in the roster (somebody who sent a message, say): no friend, not asked, not muted
static __inline int BuddyEntryIsTemp(BuddyEntryT *pEntry)
{
    int iTemp = 1;
    unsigned int uFlags = pEntry->pRec->uFlags;

    if (((BuddyFlagAsked(uFlags) || BuddyFlagAskedUs(uFlags)) ? 1 : 0)
        | ((BuddyEntryIsFriend(pEntry) || BuddyFlagMuted(uFlags)) ? 1 : 0))
    {
        iTemp = 0;
    }
    return iTemp;
}

// FUNCTION: 0x00210DE0 _BuddyApiEventCode
// the number of the event for a message's tag. The last return must stand in an `else`
int BuddyApiEventCode(int iCmd)
{
    if (iCmd == 'send')
    {
        return 7;
    }
    if (iCmd == 'brdc')
    {
        return 7;
    }
    if (iCmd == 'addu')
    {
        return 2;
    }
    if (iCmd == 'delu')
    {
        return 3;
    }
    if (iCmd == 1)
    {
        return 1;
    }
    if (iCmd == 'user')
    {
        return 6;
    }
    if (iCmd == 'epst')
    {
        return 8;
    }
    if (iCmd == 'invt')
    {
        return 9;
    }
    else
    {
        return (iCmd != 'ginv') + 9;    // 9, or 10 for a type it does not know
    }
}

// The result of starting a request: 0 (started) is kept as -1, "it still runs".
// FUNCTION: 0x00210E50 _BuddyApiSetLastOpState
void BuddyApiSetLastOpState(BuddyApiT *pApi, int iValue)
{
    if (iValue == 0)
    {
        pApi->iLastResult = -1;
    }
    else
    {
        pApi->iLastResult = iValue;
    }
}

// event 5: the roster has changed
// FUNCTION: 0x00210E70 _BuddyApiSignalListChanged
void BuddyApiSignalListChanged(BuddyApiT *pApi)
{
    pApi->bRosterChanged = 1;
    if (pApi->pEventCb != 0)
    {
        pApi->pEventCb(pApi, 5, 0, pApi->pEventUser);
    }
}

// FUNCTION: 0x00210EA0 _BuddyApiFreeEntries
void BuddyApiFreeEntries(BuddyApiT *pApi)
{
    int iIndex;
    void *pNode;

    if (pApi != 0 && pApi->pWaiting != 0)
    {
        for (iIndex = LobbyListTotal(pApi->pWaiting) - 1; iIndex >= 0; iIndex--)
        {
            pNode = LobbyListRemoveAt(pApi->pWaiting, iIndex);
            if (pNode != 0)
            {
                pApi->pFree(pNode);
            }
        }
        LobbyListDestroy(pApi->pWaiting);
    }
}

// FUNCTION: 0x00210F00 _BuddyApiAddEntry
// remembers a name (+ its mark bits) to add once the connection is up (the pWaiting list, BuddyApiAddWaiting)
static void BuddyApiAddEntry(BuddyApiT *pApi, const char *pName, int iMarks)
{
    BuddyWaitT *pWait;

    if (pApi != 0 && pApi->pWaiting != 0)
    {
        pWait = (BuddyWaitT *)pApi->pAlloc(sizeof(BuddyWaitT));
        strncpy(pWait->aName, pName, 0x21);
        pWait->iMarks = iMarks;
        if (pApi->pWaiting != 0)
        {
            LobbyListAdd(pApi->pWaiting, pWait);
        }
    }
}

// FUNCTION: 0x00210F50 _BuddyApiAddCb
// reply callback of every buddy request: 'full' becomes -5, the code goes to iLastResult (-1 -> -999; of a chat text only
// if bTextReply), then the pending request callback gets (api, event number, code)
void BuddyApiAddCb(void *pClient, BuddyMsgT *pMsg, BuddyApiT *pApi)
{
    int iCode;
    int bSkip = 1;

    switch (pMsg->iType)
    {
    case 'send':
    case 'brdc':
        if (pMsg->iCode == 'full')
        {
            pMsg->iCode = -5;
        }
        bSkip = (pApi->bTextReply == 0);
        break;
    case 'addu':
    case 'delu':
    case 'epst':
    case 'ginv':
    case 'invt':
    case 'user':
        if (pMsg->iCode == 'full')
        {
            pMsg->iCode = -5;
        }
        bSkip = 0;
        break;
    }
    if (!bSkip)
    {
        iCode = pMsg->iCode;
        if (iCode == -1)
        {
            iCode = -999;
        }
        pApi->iLastResult = iCode;
    }
    if (pApi != 0 && pApi->pFindCb != 0)
    {
        pApi->pFindCb(pApi, BuddyApiEventCode(pMsg->iType), pMsg->iCode, pApi->pFindUser);
        pApi->pFindCb = 0;
    }
}

// FUNCTION: 0x00211020 _BuddyApiMakeEntry
// the roster entry that wraps pRec, made at the first call; 0 without a record
BuddyEntryT *BuddyApiMakeEntry(BuddyApiT *pApi, BuddyRecT *pRec)
{
    BuddyEntryT *pEntry;
    void *pList;

    if (pRec == 0)
    {
        return 0;
    }
    if (pRec->pEntry != 0)
    {
        return pRec->pEntry;
    }
    pEntry = (BuddyEntryT *)pApi->pAlloc(sizeof(BuddyEntryT));
    memset(pEntry, 0, sizeof(BuddyEntryT));
    pList = LobbyListCreate(5, 5, 0);
    LobbyListDirty(pList, 1);
    pEntry->pMsgs = pList;
    pEntry->pOwner = pApi;
    pEntry->pRec = pRec;
    pRec->pEntry = pEntry;
    return pEntry;
}

// FUNCTION: 0x00211090 _BuddyApiApply
// sends the changed record tNew to the client (tOld = the roster's copy before the change). Returns the entry of a user who
// is new or unchanged, 0 for a changed one or on failure (iLastResult)
BuddyEntryT *BuddyApiApply(BuddyApiT *pApi, BuddyRecT tOld, BuddyRecT tNew)
{
    BuddyRecT *pRec = BuddyClientFind(pApi->pClient, tNew.aName);
    int iResult;

    if (pRec == 0 || tOld.uFlags != tNew.uFlags)
    {
        if (pRec != 0 && (tOld.uFlags & BUDDY_TEMP) && (tNew.uFlags & (BUDDY_FRIEND | BUDDY_MUTED)))
        {
            tNew.uFlags &= ~BUDDY_TEMP;
            pRec->uFlags &= ~BUDDY_TEMP;
        }
        iResult = BuddyClientUpdateRec(pApi->pClient, &tNew, (BuddyReqReplyT)BuddyApiAddCb, pApi, pApi->iRequestTimeout);
        if (iResult == 0)
        {
            pApi->iLastResult = -1;
            if (pRec != 0)
            {
                return 0;
            }
            pRec = BuddyClientFind(pApi->pClient, tNew.aName);
        }
        else
        {
            pApi->iLastResult = iResult;
            return 0;
        }
    }
    return BuddyApiMakeEntry(pApi, pRec);
}

// FUNCTION: 0x00211150 _BuddyRosterOldestMsg
// index of the entry's oldest queued message (bReadOnly: only read ones), its time in *pTime; -1 if none
int BuddyRosterOldestMsg(BuddyEntryT *pEntry, int bReadOnly, unsigned int *pTime)
{
    int iBest = -1;
    unsigned int uBest = 0xFFFFFFFF;
    int iCount;
    int iIndex;
    BuddyMsgT *pMsg;

    if (pEntry == 0 || pEntry->pMsgs == 0)
    {
        return -1;
    }
    iIndex = 0;
    iCount = LobbyListTotal(pEntry->pMsgs);
    for (; iIndex < iCount; iIndex++)
    {
        void *pList = pEntry->pMsgs;
        pMsg = (BuddyMsgT *)LobbyListGet(pList, iIndex);
        if (pMsg != 0 && (bReadOnly == 0 || (pMsg->uFlags & 1) != 0) && pMsg->uTime < uBest)
        {
            uBest = pMsg->uTime;
            iBest = iIndex;
        }
    }
    *pTime = (uBest < 0xFFFFFFFF) ? uBest : *pTime;
    return iBest;
}

// FUNCTION: 0x002111F0 _BuddyApiSetDebug
void BuddyApiSetDebug(BuddyApiT *pApi, int iLevel, void *pCb)
{
    if (pApi != 0 && pCb != 0)
    {
        pApi->pDebugCb = pCb;
        BuddyClientSetDebug(pApi->pClient, iLevel, pCb);
    }
}

// FUNCTION: 0x00211220 _BuddyApiSetProduct
int BuddyApiSetProduct(BuddyApiT *pApi, const char *pTitle, int iSku, const char *pLanguages)
{
    if (pApi == 0)
    {
        return -8;
    }
    return BuddyClientSetProduct(pApi->pClient, pTitle, iSku, pLanguages, 1, 1);
}

// FUNCTION: 0x00211250 _BuddyApiSetStateCallback
int BuddyApiSetStateCallback(BuddyApiT *pApi, BuddyApiCallbackT pCb, void *pUser)
{
    if (pApi == 0)
    {
        return -3;
    }
    pApi->pStateCb = pCb;
    pApi->pStateUser = pUser;
    return 0;
}

// FUNCTION: 0x00211270 _BuddyApiNameAt
const char *BuddyApiNameAt(BuddyApiT *pApi, int iIndex)
{
    return BuddyClientNameAt(pApi->pClient, iIndex);
}

// FUNCTION: 0x00211280 _BuddyApiSetMsgCallback
int BuddyApiSetMsgCallback(BuddyApiT *pApi, BuddyApiCallbackT pCb, void *pUser)
{
    if (pApi->pMsgCb != 0 && pCb != 0)
    {
        return -5;
    }
    pApi->pMsgCb = pCb;
    pApi->pMsgUser = pUser;
    return 0;
}

// FUNCTION: 0x002112B0 _BuddyApiSetEventCallback
int BuddyApiSetEventCallback(BuddyApiT *pApi, BuddyApiCallbackT pCb, void *pUser)
{
    if (pApi->pEventCb != 0 && pCb != 0)
    {
        return -5;
    }
    pApi->pEventCb = pCb;
    pApi->pEventUser = pUser;
    return 0;
}

// FUNCTION: 0x002112E0 _BuddyApiSetRosterCallback
int BuddyApiSetRosterCallback(BuddyApiT *pApi, BuddyRosterCallbackT pCb, void *pUser)
{
    if (pApi->pRosterCb != 0 && pCb != 0)
    {
        return -5;
    }
    pApi->pRosterCb = pCb;
    pApi->pRosterUser = pUser;
    return 0;
}

// FUNCTION: 0x00211310 _BuddyRosterName
const char *BuddyRosterName(BuddyEntryT *pEntry)
{
    return pEntry->pRec->aName;
}

// FUNCTION: 0x00211320 _BuddyRosterIsMuted
// BUDDY_MUTED: the user's messages are blocked
int BuddyRosterIsMuted(BuddyEntryT *pEntry)
{
    return (pEntry->pRec->uFlags >> 9) & 1;
}

// FUNCTION: 0x00211340 _BuddyRosterAskedUs
// BUDDY_ASKED_US: the user wants to be a friend
int BuddyRosterAskedUs(BuddyEntryT *pEntry)
{
    return (pEntry->pRec->uFlags >> 18) & 1;
}

// FUNCTION: 0x00211360 _BuddyRosterIsAsked
// BUDDY_ASKED: our friend request is not answered yet
int BuddyRosterIsAsked(BuddyEntryT *pEntry)
{
    return (pEntry->pRec->uFlags >> 19) & 1;
}

// FUNCTION: 0x00211380 _BuddyGetPresence
const char *BuddyGetPresence(BuddyEntryT *pEntry)
{
    return pEntry->pRec->aPresence;
}

// FUNCTION: 0x00211390 _BuddyRosterIsFriend
// BUDDY_FRIEND
int BuddyRosterIsFriend(BuddyEntryT *pEntry)
{
    if (pEntry != 0)
    {
        return (pEntry->pRec->uFlags >> 2) & 1;
    }
    return 0;
}

// FUNCTION: 0x002113B0 _BuddyRosterState
int BuddyRosterState(BuddyEntryT *pEntry)
{
    if (pEntry != 0)
    {
        return pEntry->pRec->cState;
    }
    return 0;
}

// 1 if his presence had a PROD field, which is this game's status text
// FUNCTION: 0x002113D0 _BuddyRosterIsSameProduct
int BuddyRosterIsSameProduct(BuddyEntryT *pEntry)
{
    return (pEntry->pRec->uFlags >> 13) & 1;
}

// FUNCTION: 0x002113F0 _BuddyRosterStatusText
void BuddyRosterStatusText(BuddyEntryT *pEntry, char *pOut)
{
    if (pEntry != 0 && pEntry->pOwner != 0 && pEntry->pOwner->iStatusArg != 0)
    {
        BuddyUtf8ToAnsi(pOut, 100, pEntry->pRec->aStatus, 42, pEntry->pOwner->iStatusArg);
        return;
    }
    strncpy(pOut, pEntry->pRec->aStatus, 100);
}

// FUNCTION: 0x00211440 _BuddyRosterIsNoReply
// BUDDY_NO_REPLY: no message goes back to this user
int BuddyRosterIsNoReply(BuddyEntryT *pEntry)
{
    return (pEntry->pRec->uFlags >> 25) & 1;
}

// the number of his presence (STAT EX), nothing about messages
// FUNCTION: 0x00211460 _BuddyRosterPresence
int BuddyRosterPresence(BuddyEntryT *pEntry)
{
    return pEntry->pRec->iPresence;
}

// FUNCTION: 0x00211470 _BuddyRosterGetMsg
// queued message iIndex of the entry (a BuddyMsgT) or 0; bMarkRead: it counts as read from now on
void *BuddyRosterGetMsg(BuddyEntryT *pEntry, int iIndex, int bMarkRead)
{
    void *pList = pEntry->pMsgs;
    BuddyMsgT *pMsg = (BuddyMsgT *)LobbyListGet(pList, iIndex);

    if (pMsg == 0)
    {
        return 0;
    }
    if (bMarkRead != 0)
    {
        pMsg->uFlags |= 1;
    }
    return pMsg;
}

// FUNCTION: 0x002114A0 _BuddyRosterMsgCount
int BuddyRosterMsgCount(BuddyEntryT *pEntry)
{
    void *pMsgs = pEntry->pMsgs;

    return LobbyListTotal(pMsgs);
}

// FUNCTION: 0x002114B0 _BuddyRosterFreeMsg
// removes one queued message of the entry (the list must be read into a local)
void BuddyRosterFreeMsg(BuddyEntryT *pEntry, int iIndex)
{
    void *pList = pEntry->pMsgs;

    if (LobbyListGet(pList, iIndex) != 0)
    {
        if (pEntry->pOwner != 0)
        {
            pEntry->pOwner->iMsgTotal--;
        }
    }
    BuddyEntryDropMsg(pEntry, iIndex);
}

// frees the entry's queued messages: all of them (bReadOnly 0) or only the read ones
// FUNCTION: 0x00211500 _BuddyRosterFreeMsgs
void BuddyRosterFreeMsgs(BuddyEntryT *pEntry, int bReadOnly)
{
    int iIndex;
    BuddyMsgT *pMsg;

    if (pEntry != 0 && pEntry->pMsgs != 0)
    {
        for (iIndex = LobbyListTotal(pEntry->pMsgs) - 1; iIndex >= 0; iIndex--)
        {
            void *pList = pEntry->pMsgs;
            pMsg = (BuddyMsgT *)LobbyListGet(pList, iIndex);
            if (pMsg != 0 && (bReadOnly == 0 || (pMsg->uFlags & 1) != 0))
            {
                BuddyEntryDropMsg(pEntry, iIndex);
                pEntry->pOwner->iMsgTotal--;
            }
        }
    }
}

// FUNCTION: 0x00211580 _BuddyApiFind
BuddyEntryT *BuddyApiFind(BuddyApiT *pApi, const char *pName)
{
    BuddyEntryT *pEntry = 0;
    BuddyRecT *pRec;

    if (pApi->pRoster != 0)
    {
        pRec = BuddyClientFind(pApi->pClient, pName);
        if (pRec != 0 && pRec->pEntry != 0)
        {
            pEntry = pRec->pEntry;
        }
    }
    return pEntry;
}

// FUNCTION: 0x002115C0 _BuddyApiGetRoster
BuddyEntryT *BuddyApiGetRoster(BuddyApiT *pApi, int iIndex)
{
    BuddyEntryT *pEntry = 0;
    BuddyRecT *pRec;

    if (pApi->pRoster != 0)
    {
        pRec = (BuddyRecT *)LobbyListGet(pApi->pRoster, iIndex);
        if (pRec != 0 && pRec->pEntry != 0)
        {
            pEntry = pRec->pEntry;
        }
    }
    return pEntry;
}

// FUNCTION: 0x002115F0 _BuddyApiRosterCount
int BuddyApiRosterCount(BuddyApiT *pApi)
{
    int iCount = 0;
    void *pRoster = pApi->pRoster;

    if (pRoster != 0)
    {
        iCount = LobbyListTotal(pRoster);
    }
    return iCount;
}

// clears mark bits of the entry of pName; event 5 if one was set
// FUNCTION: 0x00211610 _BuddyApiClearMarks
int BuddyApiClearMarks(BuddyApiT *pApi, const char *pName, unsigned int uMask)
{
    BuddyRecT *pRec;
    BuddyEntryT *pEntry;
    unsigned short uOld;

    if (pApi->pRoster != 0)
    {
        pRec = BuddyClientFind(pApi->pClient, pName);
        if (pRec != 0)
        {
            pEntry = pRec->pEntry;
            if (pEntry != 0)
            {
                uOld = pEntry->usMark;
                pEntry->usMark = (unsigned short)(uOld & ~uMask);
                if ((uMask & uOld) != 0)
                {
                    pApi->bRosterChanged = 1;
                    if (pApi->pEventCb != 0)
                    {
                        pApi->pEventCb(pApi, 5, 0, pApi->pEventUser);
                    }
                }
            }
        }
    }
    return 0;
}

// FUNCTION: 0x00211680 _BuddyApiSetSort
void BuddyApiSetSort(BuddyApiT *pApi, void *pSort)
{
    pApi->pSort = pSort;
}

// sorts the roster with the callback of BuddyApiSetSort
// FUNCTION: 0x00211690 _BuddyApiUpdate
int BuddyApiUpdate(BuddyApiT *pApi)
{
    if (pApi->pRoster != 0)
    {
        LobbyListSetSort(pApi->pRoster, pApi, 0, pApi->pSort);
        LobbyListChange(pApi->pRoster, 1);
        LobbyListUpdate(pApi->pRoster);
    }
    return 0;
}

// sets the status text that others see, for the two-letter language pLanguage (sent with the next presence)
// FUNCTION: 0x002116D0 _BuddyApiPresenceDiff
void BuddyApiPresenceDiff(BuddyApiT *pApi, const char *pText, const char *pLanguage)
{
    BuddyClientPresDiff(pApi->pClient, pText, pLanguage);
}

// FUNCTION: 0x002116E0 _BuddyApiPresence
// tells the server the player's state (iState, an index of s_apShow: 0 gone, 1 there, 5 in a race); iPresence is the presence
// number (the game passes m_hasHeadset, -1 keeps the old one), iArg the status text for users of this game (a pointer), iDelay
// how many ms to wait before an unchanged state is sent again. The two separate `return -4` must stay
int BuddyApiPresence(BuddyApiT *pApi, int iState, int iPresence, int iArg, int iDelay)
{
    if (pApi == 0)
    {
        return -4;
    }
    if (pApi->iState != BUDDYAPISTATE_ONLINE)
    {
        return -4;
    }
    BuddyClientPresSame(pApi->pClient, (const char *)iArg);
    if (iPresence != -1)
    {
        BuddyClientSetPresence(pApi->pClient, iPresence);
    }
    pApi->iShow = iState;
    if (pApi->bHoldPresence == 0)
    {
        BuddyClientSendIdle(pApi->pClient, 0, iState, iDelay);
    }
    return 0;
}

// FUNCTION: 0x00211750 _BuddyApiSetPresence
int BuddyApiSetPresence(BuddyApiT *pApi, int iPresence)
{
    BuddyClientSetPresence(pApi->pClient, iPresence);
    if (pApi->iState != BUDDYAPISTATE_ONLINE)
    {
        return -4;
    }
    if (pApi->bHoldPresence == 0)
    {
        BuddyClientSendIdle(pApi->pClient, 0, pApi->iShow, 0);
    }
    return 0;
}

// FUNCTION: 0x002117A0 _BuddyRosterGetFlags
// the state of the game invite with this buddy (BUDDY_GAME_*); one that timed out is reported once, then forgotten.
// pEntry->pRec must be read at both uses
unsigned int BuddyRosterGetFlags(BuddyEntryT *pEntry)
{
    unsigned int uFlags = pEntry->pRec->uFlags & BUDDY_GAME_BITS;

    if ((uFlags & BUDDY_GAME_TIMEOUT) > 0)
    {
        pEntry->pRec->uFlags &= ~BUDDY_GAME_BITS;
    }
    return uFlags;
}

// FUNCTION: 0x002117D0 _BuddyRosterFree
void BuddyRosterFree(BuddyEntryT *pEntry)
{
    if (pEntry != 0)
    {
        BuddyRosterFreeMsgs(pEntry, 0);
        LobbyListDestroy(pEntry->pMsgs);
        pEntry->pMsgs = 0;
        pEntry->pOwner->pFree(pEntry);
    }
}

// FUNCTION: 0x00211800 _BuddyApiReset
// empties the roster: frees every entry with its messages, then the client's lists
void BuddyApiReset(BuddyApiT *pApi)
{
    int iIndex;
    int iCount;
    BuddyRecT *pRec;
    BuddyEntryT *pEntry;

    if (pApi != 0)
    {
        iCount = 0;
        if (pApi->pRoster != 0)
        {
            iCount = LobbyListTotal(pApi->pRoster);
        }
        for (iIndex = iCount - 1; iIndex >= 0; iIndex--)
        {
            if (pApi->pRoster != 0)
            {
                pRec = (BuddyRecT *)LobbyListGet(pApi->pRoster, iIndex);
                if (pRec != 0)
                {
                    pEntry = pRec->pEntry;
                    if (pEntry != 0)
                    {
                        BuddyRosterFreeMsgs(pEntry, 0);
                        LobbyListDestroy(pEntry->pMsgs);
                        pEntry->pMsgs = 0;
                        pEntry->pOwner->pFree(pEntry);
                    }
                }
            }
        }
        BuddyClientClear(pApi->pClient);
        pApi->pRoster = 0;
        pApi->iMsgTotal = 0;
    }
}

// FUNCTION: 0x00211880 _BuddyApiRosterCb
// the client's roster has loaded, changed or been emptied: wrap every new record in an entry, report the ones with BUDDY_GAME_READY, then event 5
void BuddyApiRosterCb(void *pClient, int iUnused, BuddyApiT *pApi)
{
    int iIndex = 0;
    int iCount;
    BuddyRecT *pRec;

    if (pApi->pRoster != 0)
    {
        iCount = LobbyListTotal(pApi->pRoster);
        for (; iIndex < iCount; iIndex++)
        {
            pRec = (BuddyRecT *)LobbyListGet(pApi->pRoster, iIndex);
            if (pRec != 0 && pRec->pEntry == 0)
            {
                BuddyApiMakeEntry(pApi, pRec);
            }
            if ((pRec->uFlags & BUDDY_GAME_READY) && pApi->pRosterCb != 0)
            {
                pApi->pRosterCb(pApi, pRec->pEntry, 1, pApi->pRosterUser);
            }
        }
    }
    pApi->bRosterChanged = 1;
    if (pApi->pEventCb != 0)
    {
        pApi->pEventCb(pApi, 5, 0, pApi->pEventUser);
    }
}

// FUNCTION: 0x00211920 _BuddyApiFindSetCallback
const char *BuddyApiFindSetCallback(BuddyApiT *pApi, const char *pName, BuddyApiCallbackT pCb, void *pUser)
{
    BuddyEntryT *pEntry = 0;
    BuddyRecT *pRec;

    pApi->pFindCb = pCb;
    pApi->pFindUser = pUser;
    if (pApi->pRoster != 0)
    {
        pRec = BuddyClientFind(pApi->pClient, pName);
        if (pRec != 0)
        {
            pEntry = pRec->pEntry;
        }
    }
    if (pEntry == 0)
    {
        return 0;
    }
    return (const char *)pEntry->pRec;
}

// FUNCTION: 0x00211960 _BuddyApiDropFlag
// clears the flag iFlags of buddy pName: takes the name off that list, or out of the roster (BUDDY_TEMP); 0 also when it was
// not set, -1 while another request runs
int BuddyApiDropFlag(BuddyApiT *pApi, const char *pName, int iFlags, BuddyApiCallbackT pCb, void *pUser)
{
    int iResult = 0;
    BuddyRecT *pFound;
    BuddyEntryT *pEntry;
    BuddyMsgT tMsg;
    char aName[0x10];
    BuddyRecT tRec;

    if (BuddyApiOnline(pApi) == 0)
    {
        return -4;
    }
    memset(&tRec, 0, sizeof(tRec));
    strncpy(tRec.aName, pName, 0x21);
    tRec.uFlags = iFlags;
    if (pApi->pRoster != 0 && (pFound = BuddyClientFind(pApi->pClient, pName)) != 0 && (pEntry = pFound->pEntry) != 0
        && (pEntry->pRec->uFlags & tRec.uFlags) != 0)
    {
        if (pApi->iLastResult == -1)
        {
            return -1;
        }
        if (pCb != 0)
        {
            pApi->pFindCb = pCb;
            pApi->pFindUser = pUser;
        }
        strncpy(aName, pEntry->pRec->aName, 0x10);
        if (iFlags == BUDDY_TEMP)
        {
            tRec.uFlags |= BUDDY_PADD;
        }
        iResult = BuddyClientDropRec(pApi->pClient, &tRec, (BuddyReqReplyT)BuddyApiAddCb, pApi, pApi->iRequestTimeout);
        if (iResult == 0)
        {
            pApi->iLastResult = -1;
        }
        else
        {
            pApi->iLastResult = iResult;
        }
        if (iResult == 0)
        {
            if (BuddyClientFind(pApi->pClient, aName) == 0)
            {
                BuddyRosterFree(pEntry);
            }
            if (iFlags == BUDDY_TEMP)
            {
                tMsg.iCode = 0;
                tMsg.iType = 'delu';
                tMsg.pText = 0;
                BuddyApiAddCb(pApi->pClient, &tMsg, pApi);
            }
            BuddyApiSignalListChanged(pApi);
        }
    }
    return iResult;
}

// FUNCTION: 0x00211AD0 _BuddyApiCountFlag
int BuddyApiCountFlag(BuddyApiT *pApi, unsigned int uMask)
{
    int iCount = 0;
    int iIndex = 0;
    int iTotal;
    BuddyRecT *pRec;

    if (pApi->pRoster != 0)
    {
        iTotal = LobbyListTotal(pApi->pRoster);
        for (; iIndex < iTotal; iIndex++)
        {
            if (pApi->pRoster != 0)
            {
                pRec = (BuddyRecT *)LobbyListGet(pApi->pRoster, iIndex);
                if (pRec != 0 && pRec->pEntry != 0 && pRec->pEntry->pRec != 0 && (pRec->pEntry->pRec->uFlags & uMask) > 0)
                {
                    iCount++;
                }
            }
        }
    }
    return iCount;
}

// FUNCTION: 0x00211B40 _BuddyRosterCompare
// sort callback over two records: by roster state (1 first, then the highest down to 0 = offline), then by name; the first two
// stack arguments (the sorter's context) are unused. The game sets its own instead (BuddyCompareEntries 0x1BE780)
int BuddyRosterCompare(int iCtxA, int iCtxB, BuddyRecT *pA, BuddyRecT *pB)
{
    BuddyEntryT *pEntryA = pA->pEntry;
    BuddyEntryT *pEntryB = pB->pEntry;
    int iStateA = (pEntryA != 0) ? pEntryA->pRec->cState : 0;
    int iStateB = (pEntryB != 0) ? pEntryB->pRec->cState : 0;

    if (iStateA == iStateB)
    {
        return _stricmp(pA->aName, pB->aName);
    }
    if ((iStateA != 1) && (iStateB != 1))
    {
        return (iStateA <= iStateB) ? 1 : -1;
    }
    return (iStateA != 1) ? 1 : -1;
}

// FUNCTION: 0x00211BC0 _BuddyApiDisconnect
void BuddyApiDisconnect(BuddyApiT *pApi)
{
    BuddyClientDisconnect(pApi->pClient);
    BuddyApiReset(pApi);
    pApi->iState = BUDDYAPISTATE_OFFLINE;
}

// FUNCTION: 0x00211BE0 _BuddyApiDestroy
void BuddyApiDestroy(BuddyApiT *pApi)
{
    if (pApi != 0)
    {
        if (pApi->pRoster != 0 || pApi->pClient != 0)
        {
            BuddyApiReset(pApi);
        }
        if (pApi->pClient != 0)
        {
            BuddyClientDestroy(pApi->pClient);
        }
        BuddyApiFreeEntries(pApi);
        pApi->pFree(pApi);
    }
}

// FUNCTION: 0x00211C20 _BuddyApiFindUser
// searches the server for users with this name ('USCH')
void BuddyApiFindUser(BuddyApiT *pApi, const char *pName, BuddyApiCallbackT pCb, void *pUser)
{
    int iId;

    pApi->pFindCb = pCb;
    pApi->pFindUser = pUser;
    if (pApi->pRoster != 0)
    {
        BuddyClientFind(pApi->pClient, pName);
    }
    iId = BuddyClientFindUsers(pApi->pClient, pName, (BuddyReqReplyT)BuddyApiAddCb, pApi, pApi->iRequestTimeout);
    if (iId == 0)
    {
        pApi->iLastResult = -1;
    }
    else
    {
        pApi->iLastResult = iId;
    }
}

// FUNCTION: 0x00211C80 _BuddyRosterIsTemp
// 1 for a user that is only in the roster
int BuddyRosterIsTemp(BuddyEntryT *pEntry)
{
    return BuddyEntryIsTemp(pEntry);
}

// FUNCTION: 0x00211CD0 _BuddyRosterJoinGame
// joins a friend who plays another title (Xbox command 'N'; bit 12 = can be joined set, bit 13 = this title clear). 0x1BE680 calls it
// after accepting his invite, and the game says "Insert %1 disc"
int BuddyRosterJoinGame(BuddyEntryT *pEntry, BuddyApiCallbackT pCb, void *pUser)
{
    BuddyApiT *pApi;
    int iResult;

    if (pEntry == 0 || (pApi = pEntry->pOwner) == 0)
    {
        return -8;
    }
    if (BuddyEntryIsFriend(pEntry) == 0 || (pEntry->pRec->uFlags & 0x1000) == 0
        || (pEntry->pRec->uFlags & 0x2000) != 0)
    {
        return -110;
    }
    if (BuddyApiFindSetCallback(pApi, pEntry->pRec->aName, pCb, pUser) == 0)
    {
        return -8;
    }
    iResult = BuddyClientJoinGame(pApi->pClient, pEntry->pRec, (BuddyReqReplyT)BuddyApiAddCb, pApi, pApi->iRequestTimeout);
    BuddyApiSetLastOpState(pApi, iResult);
    if (iResult == 0)
    {
        pApi->iDoneCode = 9;
        pApi->iDoneArg = iResult;
    }
    return iResult;
}

// FUNCTION: 0x00211D70 _BuddyApiUnmute
// unblocks the messages of pName
int BuddyApiUnmute(BuddyApiT *pApi, const char *pName, BuddyApiCallbackT pCb, void *pUser)
{
    return BuddyApiDropFlag(pApi, pName, BUDDY_MUTED, pCb, pUser);
}

// FUNCTION: 0x00211DA0 _BuddyApiAskFriend
// asks pName to become a friend ('RADM'; the record gets BUDDY_ASKED)
int BuddyApiAskFriend(BuddyApiT *pApi, const char *pName, BuddyApiCallbackT pCb, void *pUser)
{
    BuddyRecT *pFound;
    int iResult;
    BuddyRecT tRec;

    if (pApi->pRoster != 0 && (pFound = BuddyClientFind(pApi->pClient, pName)) != 0 && pFound->pEntry != 0
        && (pFound->pEntry->pRec->uFlags & BUDDY_NO_REPLY) != 0)
    {
        return -2;
    }
    memset(&tRec, 0, sizeof(tRec));
    pApi->pFindCb = pCb;
    pApi->pFindUser = pUser;
    if (pApi->pRoster != 0)
    {
        BuddyClientFind(pApi->pClient, pName);
    }
    strncpy(tRec.aName, pName, 0x21);
    iResult = BuddyClientBuddyInvite(pApi->pClient, &tRec, (BuddyReqReplyT)BuddyApiAddCb, pApi, pApi->iRequestTimeout);
    if (iResult == 0)
    {
        pApi->iLastResult = -1;
        return iResult;
    }
    pApi->iLastResult = iResult;
    return iResult;
}

// FUNCTION: 0x00211E70 _BuddyApiAnswerFriend
// friend requests: answers the one from pName (iAnswer is a BUDDYANSWER_..), or takes ours to pName back;
// the server's reply goes to pCb(pApi, ..., pUser)
int BuddyApiAnswerFriend(BuddyApiT *pApi, const char *pName, int iAnswer, BuddyApiCallbackT pCb, void *pUser)
{
    BuddyRecT *pInner;
    int iResult;

    pInner = BuddyApiFindRec(pApi, pName, pCb, pUser);
    if (pInner == 0)
    {
        return -8;
    }
    iResult = BuddyClientRespondBuddy(pApi->pClient, pInner, iAnswer, (BuddyReqReplyT)BuddyApiAddCb, pApi, pApi->iRequestTimeout);
    if (iResult == 0)
    {
        pApi->iLastResult = -1;
        return 0;
    }
    pApi->iLastResult = iResult;
    return iResult;
}

// FUNCTION: 0x00211EF0 _BuddyApiRespond
// game invites: answers the one from pName (iAnswer is a BUDDYANSWER_..), or takes ours to pName back
int BuddyApiRespond(BuddyApiT *pApi, const char *pName, int iAnswer, BuddyApiCallbackT pCb, void *pUser)
{
    BuddyRecT *pRec;
    int iResult;

    pRec = BuddyApiFindRec(pApi, pName, pCb, pUser);
    if (pRec == 0 && iAnswer != BUDDYANSWER_TAKE_BACK)
    {
        return -8;
    }
    if (iAnswer == BUDDYANSWER_TAKE_BACK)
    {
        pApi->uInviteTime = 0;
        pApi->aInviteName[0] = 0;
    }
    iResult = BuddyClientRespondGame(pApi->pClient, pRec, iAnswer, (BuddyReqReplyT)BuddyApiAddCb, pApi, pApi->iRequestTimeout,
                                     pApi->iInviteArg);
    if (iResult == 0)
    {
        pApi->iLastResult = -1;
    }
    else
    {
        pApi->iLastResult = iResult;
    }
    pApi->iDoneCode = 9;
    pApi->iDoneArg = iResult;
    pApi->bRosterChanged = 1;
    if (pApi->pEventCb != 0)
    {
        pApi->pEventCb(pApi, 5, 0, pApi->pEventUser);
    }
    return iResult;
}

// FUNCTION: 0x00211FC0 _BuddyApiInviteToGame
// invites the friend pName into the game; -110 if he is no friend, -1 while another one that accepted is awaited
int BuddyApiInviteToGame(BuddyApiT *pApi, const char *pName, BuddyApiCallbackT pCb, void *pUser)
{
    BuddyRecT *pFound;
    const char *pRecName;
    int iResult;

    if (BuddyEntryIsFriend(BuddyApiFindEntry(pApi, pName)) == 0)
    {
        return -110;
    }
    if (pApi->uInviteTime != 0)
    {
        return -1;
    }
    pRecName = BuddyApiFindSetCallback(pApi, pName, pCb, pUser);
    if (pRecName == 0)
    {
        return -8;
    }
    iResult = BuddyClientGameInvite(pApi->pClient, (BuddyRecT *)pRecName, (BuddyReqReplyT)BuddyApiAddCb, pApi, pApi->iRequestTimeout,
                                pApi->iInviteArg);
    if (iResult == 0)
    {
        pApi->iLastResult = -1;
    }
    else
    {
        pApi->iLastResult = iResult;
    }
    pApi->iDoneCode = 9;
    pApi->iDoneArg = iResult;
    pApi->bRosterChanged = 1;
    if (pApi->pEventCb != 0)
    {
        pApi->pEventCb(pApi, 5, 0, pApi->pEventUser);
    }
    return iResult;
}

// FUNCTION: 0x002120A0 _BuddyApiRemove
int BuddyApiRemove(BuddyApiT *pApi, const char *pName)
{
    return BuddyApiDropFlag(pApi, pName, BUDDY_TEMP, 0, 0);
}

// FUNCTION: 0x002120C0 _BuddyApiSendText
// chat message: TYPE=C USER=name[/resource] BODY=text (at most iTextMax) SECS=259200; a ',' in the name broadcasts
int BuddyApiSendText(BuddyApiT *pApi, const char *pName, const char *pText, BuddyApiCallbackT pCb, void *pUser)
{
    BuddyRecT *pFound;
    char *pSlash;
    int iResult;
    char aResource[0x64];
    char aText[0xCC];
    char aRecord[0x1168];

    if (pApi->pRoster != 0 && (pFound = BuddyClientFind(pApi->pClient, pName)) != 0 && pFound->pEntry != 0
        && (pFound->pEntry->pRec->uFlags & BUDDY_NO_REPLY) != 0)
    {
        return -2;
    }
    if (pApi->iState != BUDDYAPISTATE_ONLINE)
    {
        return -4;
    }
    aRecord[0] = 0;
    TagFieldSetString(aRecord, sizeof(aRecord), "TYPE", "C");
    if (strchr(pName, '/') == 0)
    {
        if (*BuddyClientResource(pApi->pClient) == '/')
        {
            strcpy(aResource, BuddyClientResource(pApi->pClient) + 1);
        }
        else
        {
            strcpy(aResource, BuddyClientResource(pApi->pClient));
        }
        pSlash = strchr(aResource, '/');
        if (pSlash != 0)
        {
            *pSlash = 0;
        }
        sprintf(aText, "%s/%s", pName, aResource);
        TagFieldSetString(aRecord, sizeof(aRecord), "USER", aText);
    }
    else
    {
        TagFieldSetString(aRecord, sizeof(aRecord), "USER", pName);
    }
    strncpy(aText, pText, pApi->iTextMax);
    aText[pApi->iTextMax] = 0;
    TagFieldSetString(aRecord, sizeof(aRecord), "BODY", aText);
    TagFieldSetNumber(aRecord, sizeof(aRecord), "SECS", 259200);
    pApi->pFindCb = pCb;
    pApi->pFindUser = pUser;
    if (pApi->pRoster != 0)
    {
        BuddyClientFind(pApi->pClient, pName);
    }
    if (strchr(pName, ',') == 0)
    {
        iResult = BuddyClientSend(pApi->pClient, aRecord, (BuddyReqReplyT)BuddyApiAddCb, pApi, pApi->iRequestTimeout);
    }
    else
    {
        iResult = BuddyClientBroadcast(pApi->pClient, aRecord, (BuddyReqReplyT)BuddyApiAddCb, pApi, pApi->iRequestTimeout);
    }
    if (pCb != 0)
    {
        pApi->bTextReply = 1;
    }
    if (pApi->bTextReply != 0)
    {
        if (iResult == 0)
        {
            pApi->iLastResult = -1;
        }
        else
        {
            pApi->iLastResult = iResult;
        }
    }
    return iResult;
}

// FUNCTION: 0x00212320 _BuddyApiRemoveFirstTemp
// makes room for one more: removes the first user that is only in the roster; -5 if there is none
int BuddyApiRemoveFirstTemp(BuddyApiT *pApi)
{
    int iIndex = 0;
    int iCount;
    BuddyEntryT *pEntry;
    BuddyRecT *pRec;

    if (pApi->pRoster != 0)
    {
        iCount = LobbyListTotal(pApi->pRoster);
        for (; iIndex < iCount; iIndex++)
        {
            pEntry = 0;
            if (pApi->pRoster != 0)
            {
                pRec = (BuddyRecT *)LobbyListGet(pApi->pRoster, iIndex);
                if (pRec != 0 && pRec->pEntry != 0)
                {
                    pEntry = pRec->pEntry;
                }
            }
            if (BuddyEntryIsTemp(pEntry))
            {
                BuddyApiDropFlag(pApi, pEntry->pRec->aName, BUDDY_TEMP, 0, 0);
                return 0;
            }
        }
    }
    return -5;
}

// FUNCTION: 0x002123D0 _BuddyApiCanRequest
// 1 while there is room for one more buddy of the kind iFlags
int BuddyApiCanRequest(BuddyApiT *pApi, int iFlags)
{
    if (iFlags == BUDDY_TEMP)
    {
        if (BuddyApiCountFlag(pApi, iFlags) >= pApi->iMaxTemp && BuddyApiRemoveFirstTemp(pApi) != 0)
        {
            return 0;
        }
    }
    else if (iFlags == BUDDY_MUTED)
    {
        if (BuddyApiCountFlag(pApi, iFlags) >= pApi->iMaxMuted)
        {
            return 0;
        }
    }
    else if (iFlags == BUDDY_FRIEND)
    {
        if (BuddyApiCountFlag(pApi, iFlags) >= pApi->iMaxFriends)
        {
            return 0;
        }
    }
    return 1;
}

// FUNCTION: 0x00212450 _BuddyApiDropOldest
// frees the oldest queued message over the roster (bTempOnly: only of users that are no friends; bReadOnly: only read
// ones); 0, or -1 if there is none
int BuddyApiDropOldest(BuddyApiT *pApi, int bTempOnly, int bReadOnly)
{
    // the order of these initialisers decides which register each -1 gets
    int iBestMsg = -1;
    unsigned int uTime = 0xFFFFFFFF;
    unsigned int uBest = 0xFFFFFFFF;
    int iIndex = 0;
    BuddyEntryT *pBest = 0;
    int iResult = -1;
    int iCount;
    int iMsg;
    BuddyEntryT *pEntry;
    BuddyRecT *pRec;

    if (pApi->pRoster != 0 && (iCount = LobbyListTotal(pApi->pRoster)) > 0)
    {
        for (; iIndex < iCount; iIndex++)
        {
            pEntry = 0;
            if (pApi->pRoster != 0)
            {
                pRec = (BuddyRecT *)LobbyListGet(pApi->pRoster, iIndex);
                if (pRec != 0 && pRec->pEntry != 0)
                {
                    pEntry = pRec->pEntry;
                }
            }
            if (bTempOnly != 0 && !BuddyEntryIsTemp(pEntry))
            {
                continue;
            }
            iMsg = BuddyRosterOldestMsg(pEntry, bReadOnly, &uTime);
            if (iMsg > -1 && uTime <= uBest)
            {
                uBest = uTime;
                pBest = pEntry;
                iBestMsg = iMsg;
            }
        }
        if (pBest != 0)
        {
            iResult = 0;
            BuddyEntryFreeMsg(pBest, iBestMsg);
        }
        else
        {
            iResult = -1;
        }
    }
    return iResult;
}

// FUNCTION: 0x002125A0 _BuddyApiJettisonOldMsg
// frees one queued message: the oldest read one of a user that is no friend, else his oldest, else the same of any user
int BuddyApiJettisonOldMsg(BuddyApiT *pApi)
{
    int iRet = BuddyApiDropOldest(pApi, 1, 1);

    if (iRet != 0)
    {
        iRet = BuddyApiDropOldest(pApi, 1, 0);
        if (iRet != 0)
        {
            iRet = BuddyApiDropOldest(pApi, 0, 1);
            if (iRet != 0)
            {
                iRet = BuddyApiDropOldest(pApi, 0, 0);
            }
        }
    }
    return iRet;
}

// FUNCTION: 0x002125F0 _BuddyApiAddFlag
// sets the flag iFlags of buddy pName: puts the name on that list, or only into the roster (BUDDY_TEMP; iMarks = its
// mark bits, and without a connection the name also waits for one)
int BuddyApiAddFlag(BuddyApiT *pApi, const char *pName, int iFlags, int iMarks, BuddyApiCallbackT pCb, void *pUser)
{
    BuddyRecT *pFound;
    BuddyEntryT *pEntry;
    unsigned int uOld;
    BuddyMsgT tMsg;
    BuddyRecT tNew;
    BuddyRecT tOld;

    memset(&tOld, 0, sizeof(tOld));
    if (!BuddyApiOnline(pApi))
    {
        if (iFlags == BUDDY_TEMP)
        {
            BuddyApiAddEntry(pApi, pName, iMarks);
        }
        else
        {
            return -4;
        }
    }
    pEntry = 0;
    if (pApi->pRoster != 0 && (pFound = BuddyClientFind(pApi->pClient, pName)) != 0 && pFound->pEntry != 0)
    {
        pEntry = pFound->pEntry;
        if (iFlags == BUDDY_TEMP)
        {
            uOld = pEntry->usMark;
            pEntry->usMark |= iMarks;
            if ((uOld & iMarks) == 0)
            {
                pApi->bRosterChanged = 1;
                if (pApi->pEventCb != 0)
                {
                    pApi->pEventCb(pApi, 5, 0, pApi->pEventUser);
                }
            }
            return 0;
        }
        if ((pEntry->pRec->uFlags & iFlags) != 0)
        {
            return 0;
        }
    }
    else if (BuddyApiCanRequest(pApi, iFlags) == 0)
    {
        return -5;
    }
    if (pApi->iLastResult == -1)
    {
        return -1;
    }
    if (pCb != 0)
    {
        pApi->pFindCb = pCb;
        pApi->pFindUser = pUser;
    }
    if (pEntry != 0)
    {
        tOld = *pEntry->pRec;
    }
    tNew = tOld;
    strncpy(tNew.aName, pName, 0x21);
    tNew.uFlags = iFlags;
    if (iFlags == BUDDY_TEMP)
    {
        tNew.uFlags = BUDDY_TEMP | BUDDY_PADD;
    }
    pEntry = BuddyApiApply(pApi, tOld, tNew);
    if (pEntry != 0 && iFlags == BUDDY_TEMP)
    {
        pEntry->usMark |= (unsigned short)iMarks;
        tMsg.iType = 'addu';
        tMsg.iCode = 0;
        tMsg.pText = 0;
        BuddyApiAddCb(pApi->pClient, &tMsg, pApi);
        BuddyApiSignalListChanged(pApi);
    }
    return 0;
}

// FUNCTION: 0x002127F0 _BuddyApiRosterEventCb
// the client's roster event handler. 'pget' (a presence changed) goes to pPgetCb. 'ginv' (a game invite changed, iWhat
// = BUDDY_GAME_*): once it is accepted the other user has 600 s to come; ready, over and rejected end that wait,
// rejected also takes the invite back; then pRosterCb and event 5.
void BuddyApiRosterEventCb(void *pClient, BuddyRecT *pRec, int iKind, int iWhat, BuddyApiT *pApi)
{
    BuddyEntryT *pEntry = pRec->pEntry;

    if (pEntry == 0)
    {
        return;
    }
    if (iKind == 'pget')
    {
        if (pApi->pPgetCb != 0)
        {
            pApi->pPgetCb(pApi, pEntry, iWhat, pApi->pPgetUser);
        }
        return;
    }
    if (iKind != 'ginv')
    {
        return;
    }
    if (iWhat == BUDDY_GAME_TIMEOUT)
    {
        pEntry->pRec->uFlags |= BUDDY_GAME_TIMEOUT;
    }
    else if (iWhat == BUDDY_GAME_ACCEPTED)
    {
        pApi->uInviteTime = pApi->uTick + 600000;
        strncpy(pApi->aInviteName, pEntry->pRec->aName, 0x20);
    }
    else if (iWhat == BUDDY_GAME_READY || iWhat == BUDDY_GAME_OVER || iWhat == BUDDY_GAME_REJECTED)
    {
        pApi->uInviteTime = 0;
        if (iWhat == BUDDY_GAME_REJECTED)
        {
            BuddyClientRespondGame(pApi->pClient, pEntry->pRec, BUDDYANSWER_TAKE_BACK, 0, 0, 0, pApi->iInviteArg);
        }
    }
    if (pApi->pRosterCb != 0)
    {
        pApi->pRosterCb(pApi, pEntry, iWhat, pApi->pRosterUser);
        if (iWhat == BUDDY_GAME_TIMEOUT)
        {
            BuddyApiRespond(pApi, pEntry->pRec->aName, BUDDYANSWER_TAKE_BACK, 0, 0);
        }
    }
    pApi->bRosterChanged = 1;
    if (pApi->pEventCb != 0)
    {
        pApi->pEventCb(pApi, 5, 0, pApi->pEventUser);
    }
}

// FUNCTION: 0x00212910 _BuddyApiFlush
// per-frame update: runs the client, takes our game invite back when the friend who accepted it has not come within 600 s,
// delivers a deferred completion
void BuddyApiFlush(BuddyApiT *pApi)
{
    BuddyEntryT *pFound;
    BuddyEntryT *pEntry;

    if (pApi == 0)
    {
        return;
    }
    pApi->uTick = BuddyClientUpdate(pApi->pClient);
    if (pApi->uInviteTime != 0 && pApi->uTick > pApi->uInviteTime)
    {
        pFound = BuddyApiFind(pApi, pApi->aInviteName);
        pApi->aInviteName[0] = 0;
        pApi->uInviteTime = 0;
        if (pFound != 0)
        {
            pEntry = pFound->pRec->pEntry;
            if (pEntry != 0)
            {
                pEntry->pRec->uFlags |= BUDDY_GAME_TIMEOUT;
                if (pApi->pRosterCb != 0)
                {
                    pApi->pRosterCb(pApi, pEntry, BUDDY_GAME_TIMEOUT, pApi->pRosterUser);
                    BuddyApiRespond(pApi, pEntry->pRec->aName, BUDDYANSWER_TAKE_BACK, 0, 0);
                }
                pApi->bRosterChanged = 1;
                if (pApi->pEventCb != 0)
                {
                    pApi->pEventCb(pApi, 5, 0, pApi->pEventUser);
                }
            }
            BuddyApiSignalListChanged(pApi);
        }
    }
    if (pApi->iDoneCode != 0)
    {
        pApi->iLastResult = 0;
        if (pApi->pFindCb != 0)
        {
            pApi->pFindCb(pApi, pApi->iDoneCode, pApi->iDoneArg, pApi->pFindUser);
            pApi->pFindCb = 0;
        }
        pApi->iDoneCode = 0;
    }
}

// FUNCTION: 0x002129F0 _BuddyApiMute
// blocks the messages of pName
int BuddyApiMute(BuddyApiT *pApi, const char *pName, BuddyApiCallbackT pCb, void *pUser)
{
    BuddyRecT *pRec;
    BuddyEntryT *pEntry;

    if (pApi->pRoster != 0)
    {
        pRec = BuddyClientFind(pApi->pClient, pName);
        if (pRec != 0)
        {
            pEntry = pRec->pEntry;
            if (pEntry != 0 && (pEntry->pRec->uFlags & BUDDY_NO_REPLY) != 0)
            {
                return -2;
            }
        }
    }
    return BuddyApiAddFlag(pApi, pName, BUDDY_MUTED, 0, pCb, pUser);
}

// FUNCTION: 0x00212A50 _BuddyApiRemoveFriend
// removes the friend pName (also when he is only in the roster)
int BuddyApiRemoveFriend(BuddyApiT *pApi, const char *pName, BuddyApiCallbackT pCb, void *pUser)
{
    BuddyApiDropFlag(pApi, pName, BUDDY_TEMP, 0, 0);
    return BuddyApiDropFlag(pApi, pName, BUDDY_FRIEND, pCb, pUser);
}

// FUNCTION: 0x00212A90 _BuddyApiAddWaiting
// the connection is up: adds the buddies that were asked for before (BuddyApiAddEntry) and empties their list
void BuddyApiAddWaiting(BuddyApiT *pApi)
{
    int iIndex;
    BuddyWaitT *pWait;

    if (pApi != 0 && pApi->pWaiting != 0)
    {
        for (iIndex = LobbyListTotal(pApi->pWaiting) - 1; iIndex >= 0; iIndex--)
        {
            pWait = (BuddyWaitT *)LobbyListGet(pApi->pWaiting, iIndex);
            if (pWait != 0)
            {
                BuddyApiAddFlag(pApi, pWait->aName, BUDDY_TEMP, pWait->iMarks, 0, 0);
                LobbyListRemoveAt(pApi->pWaiting, iIndex);
                pApi->pFree(pWait);
            }
        }
    }
}

// FUNCTION: 0x00212B00 _BuddyApiConnectCb
// connection / login progress: sets iState. When online it opens the roster; the state callback gets every state but
// BUDDYAPISTATE_CONNECTING
void BuddyApiConnectCb(void *pClient, BuddyMsgT *pMsg, BuddyApiT *pApi)
{
    char aText[0x80];

    switch (pMsg->iType)
    {
    default:
        sprintf(aText, "Received unknown response '%c%c%c%c'", 0, 0, 0, (char)pMsg->iType);
        break;
    case 'conn':
        switch (pMsg->iArg04)
        {
        case BUDDYCLIENTSTATE_IDLE:
        case BUDDYCLIENTSTATE_ONLINE:
            break;
        case BUDDYCLIENTSTATE_CONNECTING:
            pApi->iState = BUDDYAPISTATE_CONNECTING;
            break;
        case BUDDYCLIENTSTATE_TIMEOUT:
            pApi->iState = BUDDYAPISTATE_TIMEOUT;
            break;
        case BUDDYCLIENTSTATE_LOOKUP_FAILED:
        case BUDDYCLIENTSTATE_CONNECT_FAILED:
            pApi->iState = BUDDYAPISTATE_NETWORK;
            break;
        case BUDDYCLIENTSTATE_DISCONNECTED:
            if (pApi->iState == BUDDYAPISTATE_ONLINE)
            {
                pApi->iState = BUDDYAPISTATE_OFFLINE;
            }
            break;
        default:
            pApi->iState = BUDDYAPISTATE_ERROR;
            break;
        }
        break;
    case 'auth':
        switch (pMsg->iCode)
        {
        case 'auth':
            pApi->iState = BUDDYAPISTATE_NOT_AUTHORISED;
            break;
        case BUDDYMSG_NO_ERROR:
            if (pApi->iState == BUDDYAPISTATE_CONNECTING)
            {
                pApi->iState = BUDDYAPISTATE_ONLINE;
            }
            break;
        case 'netw':
            pApi->iState = BUDDYAPISTATE_NETWORK;
            break;
        case 'user':
            pApi->iState = BUDDYAPISTATE_USER_NAME;
            break;
        case 'bsod':
            pApi->iState = BUDDYAPISTATE_ERROR;
            break;
        // The original has one more code between 'bsod' and 'miss' with the default's action: it shapes the compare
        // tree and leaves no compare of its own, so its spelling is lost ('dupl' stands in, no effect either way).
        case 'dupl':
            pApi->iState = BUDDYAPISTATE_ERROR;
            break;
        case 'miss':
        case 'msrc':
            pApi->iState = BUDDYAPISTATE_ERROR;
            break;
        default:
            pApi->iState = BUDDYAPISTATE_ERROR;
            break;
        }
        break;
    }
    if (pApi->iState != BUDDYAPISTATE_CONNECTING)
    {
        BuddyApiReset(pApi);
        if (pApi->iState == BUDDYAPISTATE_ONLINE)
        {
            pApi->iLastResult = 0;
            pApi->iShow = 1;
            pApi->pRoster = BuddyClientRosterOpen(pApi->pClient, (BuddyClientEventT)BuddyApiRosterCb, pApi);
            BuddyApiAddWaiting(pApi);
        }
        if (pApi->pStateCb != 0)
        {
            pApi->pStateCb(pApi, 1, pApi->iState, pApi->pStateUser);
        }
    }
}

// 1 if another message may be queued: at the limit, BuddyApiJettisonOldMsg has to free one first. Must have one
// return.
static __inline int BuddyApiMsgRoom(BuddyApiT *pApi)
{
    int iRoom = 1;

    if (pApi->iMsgTotal >= pApi->iMsgLimit)
    {
        iRoom = (BuddyApiJettisonOldMsg(pApi) == 0);
    }
    return iRoom;
}

// FUNCTION: 0x00212C60 _BuddyApiChatDispatch
// queues a received chat message on the sender's entry (adding the sender to the roster first) and reports it
void BuddyApiChatDispatch(BuddyApiT *pApi, const char *pUser, BuddyMsgT *pMsg)
{
    int iNoReply;
    int iLen;
    BuddyRecT *pFound;
    BuddyEntryT *pEntry;
    BuddyMsgT *pNew;

    iNoReply = TagFieldGetNumber(TagFieldFind(pMsg->pText, "NOREPLY"), 0);
    BuddyApiAddFlag(pApi, pUser, BUDDY_TEMP, 1, 0, 0);
    if (pApi->pRoster == 0 || (pFound = BuddyClientFind(pApi->pClient, pUser)) == 0 || (pEntry = pFound->pEntry) == 0
        || pEntry->pMsgs == 0)
    {
        return;
    }
    // of a user that is no friend only the newest message is kept
    if ((BuddyRosterIsTemp(pEntry) != 0 || (pEntry->pRec->uFlags & BUDDY_ASKED_US) != 0) && iNoReply == 0)
    {
        BuddyRosterFreeMsg(pEntry, iNoReply);
    }
    if (BuddyApiMsgRoom(pApi) == 0)
    {
        return;
    }
    pApi->iMsgTotal++;
    iLen = strlen(pMsg->pText);
    pNew = (BuddyMsgT *)pApi->pAlloc(sizeof(BuddyMsgT));
    *pNew = *pMsg;
    pNew->pText = (const char *)pApi->pAlloc(strlen(pMsg->pText));
    memcpy((char *)pNew->pText, pMsg->pText, iLen);
    if (pEntry->pMsgs != 0)
    {
        LobbyListAdd(pEntry->pMsgs, pNew);
    }
    pEntry->usNewMsg = 1;
    if (iNoReply == 1)
    {
        pEntry->pRec->uFlags |= BUDDY_NO_REPLY;
        BuddyApiSignalListChanged(pApi);
    }
    if (pApi->pMsgCb != 0)
    {
        ((void (*)(BuddyApiT *, BuddyMsgT *, void *))pApi->pMsgCb)(pApi, pMsg, pApi->pMsgUser);
    }
}

// the client's message callback: takes chat messages; those of the administrator ('admn') are dropped here
// FUNCTION: 0x00212E10 _BuddyApiHandleMsg
void BuddyApiHandleMsg(void *pUnused, BuddyMsgT *pMsg, BuddyApiT *pApi)
{
    char aUser[16];

    TagFieldGetString(TagFieldFind(pMsg->pText, "USER"), aUser, 16, "Not Present");
    if (pMsg->iType == 'chat')
    {
        BuddyApiChatDispatch(pApi, aUser, pMsg);
    }
}

// FUNCTION: 0x00212E60 _BuddyApiInit
// makes the client and sets the limits (100 friends, 55 muted, 10 recent users, 100 messages, 60 s to connect); 0 when there
// is no client
BuddyApiT *BuddyApiInit(BuddyApiT *pApi, const char *pProduct, const char *pVersion)
{
    void *pList;

    if (pApi == 0)
    {
        return 0;
    }
    pApi->pSort = (void *)BuddyRosterCompare;
    pApi->pClient = BuddyClientCreate(pApi->pAlloc, pApi->pFree, pProduct, pVersion);
    pApi->iLastResult = -109;
    if (pApi->pClient == 0)
    {
        pApi->pFree(pApi);
        pApi = 0;
    }
    else
    {
        pList = LobbyListCreate(5, 5, 0);
        LobbyListDirty(pList, 1);
        pApi->pWaiting = pList;
        BuddyClientSetMsgCallback(pApi->pClient, (BuddyClientEventT)BuddyApiHandleMsg, pApi);
        BuddyClientSetChangeCallback(pApi->pClient, (BuddyClientChangeT)BuddyApiRosterEventCb, pApi);
        pApi->iMaxFriends = 100;
        pApi->iMsgLimit = 100;
        pApi->iConnectTimeout = 60;
        pApi->iRequestTimeout = 90;
        pApi->iMaxTemp = 10;
        pApi->iTextMax = 200;
        pApi->iMaxMuted = 55;
        BuddyClientSetProduct(pApi->pClient, "unknown", -1, "en", 1, 1);
        BuddyClientPresInit(pApi->pClient);
    }
    return pApi;
}

// FUNCTION: 0x00212F60 _BuddyApiCreate
BuddyApiT *BuddyApiCreate(const char *pProduct, const char *pVersion)
{
    BuddyApiT *pApi = (BuddyApiT *)DirtyMemAlloc(sizeof(BuddyApiT));

    if (pApi != 0)
    {
        memset(pApi, 0, sizeof(BuddyApiT));
        pApi->pAlloc = DirtyMemAlloc;
        pApi->pFree = DirtyMemFree;
    }
    return BuddyApiInit(pApi, pProduct, pVersion);
}

// (host name as a pointer in iAddr, port, login key or "name:password", resource); the result comes to the state callback
// FUNCTION: 0x00212FB0 _BuddyApiConnect
int BuddyApiConnect(BuddyApiT *pApi, int iAddr, int iPort, const char *pUser, const char *pPath)
{
    if (pApi == 0 || pApi->pClient == 0)
    {
        return -3;
    }
    pApi->iState = BUDDYAPISTATE_CONNECTING;
    pApi->iMsgTotal = 0;
    return BuddyClientConnect(pApi->pClient, (const char *)iAddr, iPort, pApi->iConnectTimeout, pUser, pPath,
                              (BuddyClientEventT)BuddyApiConnectCb, pApi);
}

}
