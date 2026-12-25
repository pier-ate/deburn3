// EA online SDK: BuddyApi, the public layer of the buddy client (.text 0x210DE0-0x213000, config/tu_split_eaonline.csv ea1).
// Non-/GL C compiled as C++ with C linkage (tools/srcsets.py).
#include <string.h>
#include "eaonline/buddyapi.h"
#include "eaonline/buddyclient.h"

extern "C" {

int BuddyListCount(void *pList);                                    // 0x1B35F0 (ICF-folded getter of list +0x18)
void *LobbyListGet(void *pList, int iIndex);                        // 0x21C240
void LobbyListDestroy(void *pList);                                 // 0x21C030
void *LobbyListCreate(int iInitial, int iGrowA, int iGrowB);        // 0x21BFF0
int LobbyListSetMode(void *pList, int bMode);                       // 0x21C2F0
// the buddy client's functions are declared in include/eaonline/buddyclient.h (ea17e). BuddyApi's callbacks keep
// their BuddyApi argument types and are cast to the client's callback types where they are registered.
int TagFieldSetString(char *pRecord, int iLength, const char *pName, const char *pValue); // 0x213970
int TagFieldSetNumber(char *pRecord, int iLength, const char *pName, int iValue);        // 0x213630
int TagFieldGetNumber(const char *pData, int iDefval);                                   // 0x213DA0
int sprintf(char *pBuf, const char *pFormat, ...);                  // 0x243215 (CRT)

char *BuddyUtf8ToAnsi(char *pOut, int iSize, const char *pText, int iLen, int iArg); // 0x2205E0
const char *TagFieldFind(const char *pRecord, const char *pName);   // 0x2134B0
int TagFieldGetString(const char *pData, char *pBuf, int iLength, const char *pDefault); // 0x214040
void LobbyListSetSort(void *pList, void *pSortA, int iSortB, void *pSort); // 0x21C270
int LobbyListAdvance(void *pList, int bAdvance);                    // 0x21C2D0
int LobbyListUpdate(void *pList);                                   // 0x21C310
void *LobbyListRemoveAt(void *pList, int iIndex);                   // 0x21C190
void *LobbyListAdd(void *pList, void *pData);                       // 0x21C0C0
void *DirtyMemAlloc(int iSize);                                     // 0x1B9070
void DirtyMemFree(void *pMem);                                      // 0x1B9050

// (p1x) the bits of BuddyRecT::uFlags that say what the user is to us; a request sets or clears one of them (iFlags).
// The meanings come from the game's own texts for them: its menu for a user (0x95510: "REVOKE FRIEND REQUEST", "ADD AS
// FRIEND", ..) and the prompts of the actions (0x942B0 "Blocking messages..", 0x944B0, 0x94690). Several function names
// in this file are older guesses and say something else: see their comments.
enum
{
    BUDDY_FRIEND = 0x4,             // on the server's list B (at most iLimit90)
    BUDDY_MUTED = 0x200,            // on the server's list I: its messages are blocked (at most iLimit98)
    BUDDY_ASKED_US = 0x40000,       // its friend request waits for our answer
    BUDDY_ASKED = 0x80000,          // our friend request waits for its answer
    BUDDY_TEMP = 0x100000,          // only in this roster, on no list (at most iLimit94)
    BUDDY_PADD = 0x800000,          // goes with BUDDY_TEMP: the client sends 'PADD' when it is set, 'PDEL' when cleared
    BUDDY_NO_REPLY = 0x2000000      // a chat message from it had NOREPLY=1: 0x2120C0, 0x2129F0 and 0x211DA0 return -2
};

// (p1x) more bits of BuddyRecT::uFlags: the game invite between the user and the buddy, also the change code of a
// 'ginv' event. The client (BuddyClientApplyFlags 0x21DA70) makes four of them from the Xbox friend flags named here.
enum
{
    BUDDY_GAME_ACCEPTED = 0x8,      // XONLINE_FRIENDSTATE_FLAG_INVITEACCEPTED
    BUDDY_GAME_REJECTED = 0x400,    // XONLINE_FRIENDSTATE_FLAG_INVITEREJECTED
    BUDDY_GAME_OVER = 0x800,        // none of the four Xbox flags is set any more
    BUDDY_GAME_READY = 0x8000,      // the presence of the awaited user has come (0x21D550)
    BUDDY_GAME_SENT = 0x20000,      // XONLINE_FRIENDSTATE_FLAG_SENTINVITE
    BUDDY_GAME_RECEIVED = 0x400000, // XONLINE_FRIENDSTATE_FLAG_RECEIVEDINVITE
    BUDDY_GAME_TIMEOUT = 0x4000000, // accepted 600 seconds ago, and the user has not come (BuddyApiFlush)
    BUDDY_GAME_BITS = BUDDY_GAME_ACCEPTED | BUDDY_GAME_REJECTED | BUDDY_GAME_OVER | BUDDY_GAME_READY | BUDDY_GAME_SENT
                      | BUDDY_GAME_RECEIVED | BUDDY_GAME_TIMEOUT
};

// (p1x) a buddy to be added with BUDDY_TEMP as soon as the connection is up (the elements of BuddyApiT::pEntries)
typedef struct BuddyWaitT
{
    char aName[0x24];               // +0x00 (0x21 bytes are copied)
    int iMarks;                     // +0x24 for BuddyEntryT::usMark
} BuddyWaitT;                       // 0x28 bytes

// ea11e: the module's inline roster tests. The SDK expands them inside its own functions (0x211C80, 0x211CD0,
// 0x212320, 0x212450); the exported getters (0x211340, 0x211360, 0x211390, 0x211C80) are separate copies. The friend
// test keeps the exported getter's null check: an inlined two-return function leaves its result in a stack home,
// the game's dead `mov [esp+N], reg` store (ltcg-matching.md "ea11e").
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

// inline copy of BuddyApiFindEx 0x211920: sets the pending callback, returns pName's record or 0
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

// 1 while logged in (iState 2)
static __inline int BuddyApiOnline(BuddyApiT *pApi)
{
    return pApi != 0 && pApi->iState == 2;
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

// FUNCTION: 0x00211310 _BuddyRosterName
const char *BuddyRosterName(BuddyEntryT *pEntry)
{
    return pEntry->pRec->aName;
}

// FUNCTION: 0x00211380 _BuddyGetPresence
const char *BuddyGetPresence(BuddyEntryT *pEntry)
{
    return pEntry->pRec->aPresence;
}

// FUNCTION: 0x00211680 _BuddyApiSetSort
void BuddyApiSetSort(BuddyApiT *pApi, void *pSort)
{
    pApi->pSort = pSort;
}

// FUNCTION: 0x00211460 _BuddyRosterHasMessage
int BuddyRosterHasMessage(BuddyEntryT *pEntry)
{
    return pEntry->pRec->iMsg;
}

// FUNCTION: 0x00211270 _BuddyApiNameAt
const char *BuddyApiNameAt(BuddyApiT *pApi, int iIndex)
{
    return BuddyClientNameAt(pApi->pClient, iIndex);
}

// FUNCTION: 0x002114A0 _BuddyRosterMsgCount
int BuddyRosterMsgCount(BuddyEntryT *pEntry)
{
    void *pMsgs = pEntry->pMsgs;

    return BuddyListCount(pMsgs);
}

// FUNCTION: 0x002116D0 _BuddyApiLogin
void BuddyApiLogin(BuddyApiT *pApi, const char *pPass, const char *pLocale)
{
    BuddyClientLogin(pApi->pClient, pPass, pLocale);
}

// FUNCTION: 0x00211320 _BuddyRosterFlag
// BUDDY_MUTED: the user's messages are blocked
int BuddyRosterFlag(BuddyEntryT *pEntry)
{
    return (pEntry->pRec->uFlags >> 9) & 1;
}

// FUNCTION: 0x00211340 _BuddyRosterIsInvited
// BUDDY_ASKED_US: the user wants to be a friend
int BuddyRosterIsInvited(BuddyEntryT *pEntry)
{
    return (pEntry->pRec->uFlags >> 18) & 1;
}

// FUNCTION: 0x00211360 _BuddyRosterIsBlocked
// BUDDY_ASKED: our friend request is not answered yet
int BuddyRosterIsBlocked(BuddyEntryT *pEntry)
{
    return (pEntry->pRec->uFlags >> 19) & 1;
}

// FUNCTION: 0x002113D0 _BuddyRosterIsJoinable
int BuddyRosterIsJoinable(BuddyEntryT *pEntry)
{
    return (pEntry->pRec->uFlags >> 13) & 1;
}

// FUNCTION: 0x00211440 _BuddyRosterKind
// BUDDY_NO_REPLY: no message goes back to this user
int BuddyRosterKind(BuddyEntryT *pEntry)
{
    return (pEntry->pRec->uFlags >> 25) & 1;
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

// FUNCTION: 0x002115F0 _BuddyApiRosterCount
int BuddyApiRosterCount(BuddyApiT *pApi)
{
    int iCount = 0;
    void *pRoster = pApi->pRoster;

    if (pRoster != 0)
    {
        iCount = BuddyListCount(pRoster);
    }
    return iCount;
}

// FUNCTION: 0x00210E50 _BuddyApiSetUnk10
void BuddyApiSetUnk10(BuddyApiT *pApi, int iValue)
{
    if (iValue == 0)
    {
        pApi->iUnk10 = -1;
    }
    else
    {
        pApi->iUnk10 = iValue;
    }
}

// FUNCTION: 0x002120A0 _BuddyApiRemove
int BuddyApiRemove(BuddyApiT *pApi, const char *pName)
{
    return BuddyApiRequest(pApi, pName, BUDDY_TEMP, 0, 0);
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

// FUNCTION: 0x00211BC0 _BuddyApiDisconnect
void BuddyApiDisconnect(BuddyApiT *pApi)
{
    BuddyClientDisconnect(pApi->pClient);
    BuddyApiReset(pApi);
    pApi->iState = 0;
}

// FUNCTION: 0x00210E70 _BuddyApiNotifyReady
void BuddyApiNotifyReady(BuddyApiT *pApi)
{
    pApi->iUnk40 = 1;
    if (pApi->pEventCb != 0)
    {
        pApi->pEventCb(pApi, 5, 0, pApi->pEventUser);
    }
}

// FUNCTION: 0x00211D70 _BuddyApiUninvite
// unblocks the messages of pName
int BuddyApiUninvite(BuddyApiT *pApi, const char *pName, BuddyApiCallbackT pCb, void *pUser)
{
    return BuddyApiRequest(pApi, pName, BUDDY_MUTED, pCb, pUser);
}

// FUNCTION: 0x00211B40 _BuddyRosterCompare
// sort callback over two records: by roster state (state 1 sorts first), then by name; the first two stack
// arguments (the sorter's context) are unused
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

// FUNCTION: 0x00211E70 _BuddyApiLookup
// friend requests: answers the one from pName (iAnswer 0 accept, 1 reject, 3 block), or takes ours to pName back (2);
// the server's reply goes to pCb(pApi, ..., pUser)
int BuddyApiLookup(BuddyApiT *pApi, const char *pName, int iAnswer, BuddyApiCallbackT pCb, void *pUser)
{
    BuddyRecT *pInner;
    int iResult;

    pInner = BuddyApiFindRec(pApi, pName, pCb, pUser);
    if (pInner == 0)
    {
        return -8;
    }
    iResult = BuddyClientRequest(pApi->pClient, pInner, iAnswer, (BuddyReqReplyT)BuddyApiAddCb, pApi, pApi->iUnkAC);
    if (iResult == 0)
    {
        pApi->iUnk10 = -1;
        return 0;
    }
    pApi->iUnk10 = iResult;
    return iResult;
}

// FUNCTION: 0x002117A0 _BuddyRosterClearFlags
// ea24e: returns the masked flags (the game's callers 0x9565E, 0xBB496, 0x1BE5A5 read EAX; the SDK header names it
// BuddyRosterGetFlags): the live return value keeps the `and eax,K` ahead of the test. pEntry->pRec at both uses gives
// the memory `and` (a pRec local made VC reuse the loaded flags).
// the state of the game invite with this buddy (BUDDY_GAME_*); one that timed out is reported once, then forgotten
unsigned int BuddyRosterClearFlags(BuddyEntryT *pEntry)
{
    unsigned int uFlags = pEntry->pRec->uFlags & BUDDY_GAME_BITS;

    if ((uFlags & BUDDY_GAME_TIMEOUT) > 0)
    {
        pEntry->pRec->uFlags &= ~BUDDY_GAME_BITS;
    }
    return uFlags;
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

// FUNCTION: 0x002117D0 _BuddyRosterFree
void BuddyRosterFree(BuddyEntryT *pEntry)
{
    if (pEntry != 0)
    {
        BuddyRosterSetMark(pEntry, 0);
        LobbyListDestroy(pEntry->pMsgs);
        pEntry->pMsgs = 0;
        pEntry->pOwner->pFree(pEntry);
    }
}

// FUNCTION: 0x00211220 _BuddyApiSetProduct
int BuddyApiSetProduct(BuddyApiT *pApi, const char *pTitle, int iSku, const char *pLocale)
{
    if (pApi == 0)
    {
        return -8;
    }
    return BuddyClientSetProduct(pApi->pClient, pTitle, iSku, pLocale, 1, 1);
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

// FUNCTION: 0x00212A50 _BuddyApiInvite
// removes the friend pName (also when he is only in the roster)
int BuddyApiInvite(BuddyApiT *pApi, const char *pName, BuddyApiCallbackT pCb, void *pUser)
{
    BuddyApiRequest(pApi, pName, BUDDY_TEMP, 0, 0);
    return BuddyApiRequest(pApi, pName, BUDDY_FRIEND, pCb, pUser);
}

// FUNCTION: 0x00211690 _BuddyApiUpdate
int BuddyApiUpdate(BuddyApiT *pApi)
{
    if (pApi->pRoster != 0)
    {
        LobbyListSetSort(pApi->pRoster, pApi, 0, pApi->pSort);
        LobbyListAdvance(pApi->pRoster, 1);
        LobbyListUpdate(pApi->pRoster);
    }
    return 0;
}

// FUNCTION: 0x00211920 _BuddyApiFindEx
const char *BuddyApiFindEx(BuddyApiT *pApi, const char *pName, BuddyApiCallbackT pCb, void *pUser)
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

// FUNCTION: 0x00211750 _BuddyApiSetPresence
int BuddyApiSetPresence(BuddyApiT *pApi, int iPresence)
{
    BuddyClientSetPresence(pApi->pClient, iPresence);
    if (pApi->iState != 2)
    {
        return -4;
    }
    if (pApi->iUnkB0 == 0)
    {
        BuddyClientSendIdle(pApi->pClient, 0, pApi->iUnk14, 0);
    }
    return 0;
}

// FUNCTION: 0x00211C80 _BuddyRosterIsInGame
// 1 for a user that is only in the roster
int BuddyRosterIsInGame(BuddyEntryT *pEntry)
{
    return BuddyEntryIsTemp(pEntry);
}

// FUNCTION: 0x002125A0 _BuddyApiProbeAll
// frees one queued message: the oldest read one of a user that is no friend, else his oldest, else the same of any user
int BuddyApiProbeAll(BuddyApiT *pApi)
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

// FUNCTION: 0x00212FB0 _BuddyApiConnect
int BuddyApiConnect(BuddyApiT *pApi, int iAddr, int iPort, const char *pUser, const char *pPath)
{
    if (pApi == 0 || pApi->pClient == 0)
    {
        return -3;
    }
    pApi->iState = 1;
    pApi->iMsgTotal = 0;
    return BuddyClientConnect(pApi->pClient, (const char *)iAddr, iPort, pApi->iUnkA8, pUser, pPath,
                              (BuddyClientEventT)BuddyApiConnectCb, pApi);
}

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

// FUNCTION: 0x002114B0 _BuddyRosterFreeMsg (ea17e: the list in a local, as the inlined BuddyEntryDropMsg has it)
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

// FUNCTION: 0x00210EA0 _BuddyApiFreeEntries
void BuddyApiFreeEntries(BuddyApiT *pApi)
{
    int iIndex;
    void *pNode;

    if (pApi != 0 && pApi->pEntries != 0)
    {
        for (iIndex = BuddyListCount(pApi->pEntries) - 1; iIndex >= 0; iIndex--)
        {
            pNode = LobbyListRemoveAt(pApi->pEntries, iIndex);
            if (pNode != 0)
            {
                pApi->pFree(pNode);
            }
        }
        LobbyListDestroy(pApi->pEntries);
    }
}

// FUNCTION: 0x00210DE0 _BuddyApiEventCode (ea21e: the last return in an `else` gives the game's layout, 'brdc' jumping back to the first `mov eax,7; ret`; 15 -> MATCH, found by the permuter)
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

// FUNCTION: 0x002123D0 _BuddyApiCanRequest
// 1 while there is room for one more buddy of the kind iFlags
int BuddyApiCanRequest(BuddyApiT *pApi, int iFlags)
{
    if (iFlags == BUDDY_TEMP)
    {
        if (BuddyApiCountFlag(pApi, iFlags) >= pApi->iLimit94 && BuddyApiProbeLimit(pApi) != 0)
        {
            return 0;
        }
    }
    else if (iFlags == BUDDY_MUTED)
    {
        if (BuddyApiCountFlag(pApi, iFlags) >= pApi->iLimit98)
        {
            return 0;
        }
    }
    else if (iFlags == BUDDY_FRIEND)
    {
        if (BuddyApiCountFlag(pApi, iFlags) >= pApi->iLimit90)
        {
            return 0;
        }
    }
    return 1;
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
        iTotal = BuddyListCount(pApi->pRoster);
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

// FUNCTION: 0x00211610 _BuddyApiSetFlags
int BuddyApiSetFlags(BuddyApiT *pApi, const char *pName, unsigned int uMask)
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
                    pApi->iUnk40 = 1;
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

// FUNCTION: 0x00211C20 _BuddyApiAdd
// searches the server for users with this name ('USCH')
void BuddyApiAdd(BuddyApiT *pApi, const char *pName, BuddyApiCallbackT pCb, void *pUser)
{
    int iId;

    pApi->pFindCb = pCb;
    pApi->pFindUser = pUser;
    if (pApi->pRoster != 0)
    {
        BuddyClientFind(pApi->pClient, pName);
    }
    iId = BuddyClientAdd(pApi->pClient, pName, (BuddyReqReplyT)BuddyApiAddCb, pApi, pApi->iUnkAC);
    if (iId == 0)
    {
        pApi->iUnk10 = -1;
    }
    else
    {
        pApi->iUnk10 = iId;
    }
}

// FUNCTION: 0x002129F0 _BuddyApiNamedRequest
// blocks the messages of pName
int BuddyApiNamedRequest(BuddyApiT *pApi, const char *pName, BuddyApiCallbackT pCb, void *pUser)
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
    return BuddyApiRequestEx(pApi, pName, BUDDY_MUTED, 0, pCb, pUser);
}

// FUNCTION: 0x00211020 _BuddyApiMakeEntry (ea11e: 67 -> MATCH with the entry cleared by memset; field by field +8 and
// +0xA are two half-word stores. p1x: the NONMATCHING note was stale)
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
    LobbyListSetMode(pList, 1);
    pEntry->pMsgs = pList;
    pEntry->pOwner = pApi;
    pEntry->pRec = pRec;
    pRec->pEntry = pEntry;
    return pEntry;
}

// FUNCTION: 0x002116E0 _BuddyApiPresence
// ea24e: the "re-read" stack slots were three different parameters: arg3 is the presence (the game callers pass
// m_presence there), arg5 the SendIdle delay; ea17e's two separate `return -4` ifs kept.
int BuddyApiPresence(BuddyApiT *pApi, int iState, int iPresence, int iArg, int iDelay)
{
    if (pApi == 0)
    {
        return -4;
    }
    if (pApi->iState != 2)
    {
        return -4;
    }
    BuddyClientSetUnk(pApi->pClient, (const char *)iArg);
    if (iPresence != -1)
    {
        BuddyClientSetPresence(pApi->pClient, iPresence);
    }
    pApi->iUnk14 = iState;
    if (pApi->iUnkB0 == 0)
    {
        BuddyClientSendIdle(pApi->pClient, 0, iState, iDelay);
    }
    return 0;
}

// FUNCTION: 0x00212A90 _BuddyApiRemoveAll
// the connection is up: adds the buddies that were asked for before (BuddyApiAddEntry) and empties their list
void BuddyApiRemoveAll(BuddyApiT *pApi)
{
    int iIndex;
    BuddyWaitT *pWait;

    if (pApi != 0 && pApi->pEntries != 0)
    {
        for (iIndex = BuddyListCount(pApi->pEntries) - 1; iIndex >= 0; iIndex--)
        {
            pWait = (BuddyWaitT *)LobbyListGet(pApi->pEntries, iIndex);
            if (pWait != 0)
            {
                BuddyApiRequestEx(pApi, pWait->aName, BUDDY_TEMP, pWait->iMarks, 0, 0);
                LobbyListRemoveAt(pApi->pEntries, iIndex);
                pApi->pFree(pWait);
            }
        }
    }
}

// FUNCTION: 0x00211500 _BuddyRosterSetMark (ea21e: 16 -> MATCH with the message list read into a local for the LobbyListGet call, the ea17e BuddyRosterFreeMsg lever; found by the permuter's introduce_temp; ea11e wrote the removal as the inline BuddyEntryDropMsg)
void BuddyRosterSetMark(BuddyEntryT *pEntry, int iMark)
{
    int iIndex;
    BuddyMsgT *pMsg;

    if (pEntry != 0 && pEntry->pMsgs != 0)
    {
        for (iIndex = BuddyListCount(pEntry->pMsgs) - 1; iIndex >= 0; iIndex--)
        {
            void *pList = pEntry->pMsgs;
            pMsg = (BuddyMsgT *)LobbyListGet(pList, iIndex);
            if (pMsg != 0 && (iMark == 0 || (pMsg->uFlags & 1) != 0))
            {
                BuddyEntryDropMsg(pEntry, iIndex);
                pEntry->pOwner->iMsgTotal--;
            }
        }
    }
}

// FUNCTION: 0x00211800 _BuddyApiReset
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
            iCount = BuddyListCount(pApi->pRoster);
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
                        BuddyRosterSetMark(pEntry, 0);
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

// FUNCTION: 0x00211390 _BuddyRosterIsPending
// BUDDY_FRIEND
int BuddyRosterIsPending(BuddyEntryT *pEntry)
{
    if (pEntry != 0)
    {
        return (pEntry->pRec->uFlags >> 2) & 1;
    }
    return 0;
}

// ---- ea11e: the rest of the module ----

// FUNCTION: 0x00210F50 _BuddyApiAddCb
// reply callback of every buddy request: 'full' becomes -5, the code goes to iUnk10 (-1 -> -999), then the pending
// request callback gets (api, event number, code)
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
        bSkip = (pApi->iUnkB4 == 0);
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
        pApi->iUnk10 = iCode;
    }
    if (pApi != 0 && pApi->pFindCb != 0)
    {
        pApi->pFindCb(pApi, BuddyApiEventCode(pMsg->iType), pMsg->iCode, pApi->pFindUser);
        pApi->pFindCb = 0;
    }
}

// FUNCTION: 0x00211090 _BuddyApiApply
// ea24e: the error arm (`pApi->iUnk10 = iResult; return 0;`) is the else of `if (iResult == 0)`, so it is laid out
// after the MakeEntry tail and shares the `return 0` epilogue with the pRec != 0 exit (45 -> MATCH).
// sends the changed record tNew to the client (tOld = the roster's copy before the change) and returns its entry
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
        iResult = BuddyClientUpdateRec(pApi->pClient, &tNew, (BuddyReqReplyT)BuddyApiAddCb, pApi, pApi->iUnkAC);
        if (iResult == 0)
        {
            pApi->iUnk10 = -1;
            if (pRec != 0)
            {
                return 0;
            }
            pRec = BuddyClientFind(pApi->pClient, tNew.aName);
        }
        else
        {
            pApi->iUnk10 = iResult;
            return 0;
        }
    }
    return BuddyApiMakeEntry(pApi, pRec);
}

// FUNCTION: 0x00211150 _BuddyRosterOldestMsg (ea21e: 53 -> 26 with the list read into a local for LobbyListGet, then MATCH with the `uBest < max ? uBest : *pTime` ternary order; ea11e had tried both orders without the local)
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
    iCount = BuddyListCount(pEntry->pMsgs);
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

// FUNCTION: 0x00211880 _BuddyApiRosterCb
// the client's roster has loaded: wrap every record in an entry, report the ones with BUDDY_GAME_READY, then event 5
void BuddyApiRosterCb(void *pClient, int iUnused, BuddyApiT *pApi)
{
    int iIndex = 0;
    int iCount;
    BuddyRecT *pRec;

    if (pApi->pRoster != 0)
    {
        iCount = BuddyListCount(pApi->pRoster);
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
    pApi->iUnk40 = 1;
    if (pApi->pEventCb != 0)
    {
        pApi->pEventCb(pApi, 5, 0, pApi->pEventUser);
    }
}

// FUNCTION: 0x00211960 _BuddyApiRequest
// clears the flag iFlags of buddy pName: takes the name off that list, or out of the roster (BUDDY_TEMP)
int BuddyApiRequest(BuddyApiT *pApi, const char *pName, int iFlags, BuddyApiCallbackT pCb, void *pUser)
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
        if (pApi->iUnk10 == -1)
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
        iResult = BuddyClientDropRec(pApi->pClient, &tRec, (BuddyReqReplyT)BuddyApiAddCb, pApi, pApi->iUnkAC);
        if (iResult == 0)
        {
            pApi->iUnk10 = -1;
        }
        else
        {
            pApi->iUnk10 = iResult;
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
            BuddyApiNotifyReady(pApi);
        }
    }
    return iResult;
}

// FUNCTION: 0x00211CD0 _BuddyRosterSend
// joins a friend who plays another title (Xbox command 'N'; bit 12 set, bit 13 = this title clear). 0x1BE680 calls it
// after accepting his invite, and the game says "Insert %1 disc"
int BuddyRosterSend(BuddyEntryT *pEntry, BuddyApiCallbackT pCb, void *pUser)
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
    if (BuddyApiFindEx(pApi, pEntry->pRec->aName, pCb, pUser) == 0)
    {
        return -8;
    }
    iResult = BuddyClientRosterSend(pApi->pClient, pEntry->pRec, (BuddyReqReplyT)BuddyApiAddCb, pApi, pApi->iUnkAC);
    BuddyApiSetUnk10(pApi, iResult);
    if (iResult == 0)
    {
        pApi->iDoneCode = 9;
        pApi->iDoneArg = iResult;
    }
    return iResult;
}

// FUNCTION: 0x00211DA0 _BuddyApiBlock
// asks pName to become a friend ('RADM'; the record gets BUDDY_ASKED)
int BuddyApiBlock(BuddyApiT *pApi, const char *pName, BuddyApiCallbackT pCb, void *pUser)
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
    iResult = BuddyClientBlockRec(pApi->pClient, &tRec, (BuddyReqReplyT)BuddyApiAddCb, pApi, pApi->iUnkAC);
    if (iResult == 0)
    {
        pApi->iUnk10 = -1;
        return iResult;
    }
    pApi->iUnk10 = iResult;
    return iResult;
}

// FUNCTION: 0x00211EF0 _BuddyApiRespond
// game invites: answers the one from pName (iAnswer 0 accept, 1 decline), or takes ours to pName back (2)
int BuddyApiRespond(BuddyApiT *pApi, const char *pName, int iAnswer, BuddyApiCallbackT pCb, void *pUser)
{
    BuddyRecT *pRec;
    int iResult;

    pRec = BuddyApiFindRec(pApi, pName, pCb, pUser);
    if (pRec == 0 && iAnswer != 2)
    {
        return -8;
    }
    if (iAnswer == 2)
    {
        pApi->uInviteTime = 0;
        pApi->aInviteName[0] = 0;
    }
    iResult = BuddyClientInviteReply(pApi->pClient, pRec, iAnswer, (BuddyReqReplyT)BuddyApiAddCb, pApi, pApi->iUnkAC,
                                     pApi->iUnk8C);
    if (iResult == 0)
    {
        pApi->iUnk10 = -1;
    }
    else
    {
        pApi->iUnk10 = iResult;
    }
    pApi->iDoneCode = 9;
    pApi->iDoneArg = iResult;
    pApi->iUnk40 = 1;
    if (pApi->pEventCb != 0)
    {
        pApi->pEventCb(pApi, 5, 0, pApi->pEventUser);
    }
    return iResult;
}

// FUNCTION: 0x00211FC0 _BuddyApiSendAction
// invites the friend pName into the game; -110 if he is no friend, -1 while another one that accepted is awaited
int BuddyApiSendAction(BuddyApiT *pApi, const char *pName, BuddyApiCallbackT pCb, void *pUser)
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
    pRecName = BuddyApiFindEx(pApi, pName, pCb, pUser);
    if (pRecName == 0)
    {
        return -8;
    }
    iResult = BuddyClientAction(pApi->pClient, (BuddyRecT *)pRecName, (BuddyReqReplyT)BuddyApiAddCb, pApi, pApi->iUnkAC,
                                pApi->iUnk8C);
    if (iResult == 0)
    {
        pApi->iUnk10 = -1;
    }
    else
    {
        pApi->iUnk10 = iResult;
    }
    pApi->iDoneCode = 9;
    pApi->iDoneArg = iResult;
    pApi->iUnk40 = 1;
    if (pApi->pEventCb != 0)
    {
        pApi->pEventCb(pApi, 5, 0, pApi->pEventUser);
    }
    return iResult;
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
    if (pApi->iState != 2)
    {
        return -4;
    }
    aRecord[0] = 0;
    TagFieldSetString(aRecord, sizeof(aRecord), "TYPE", "C");
    if (strchr(pName, '/') == 0)
    {
        if (*BuddyClientGetBuf(pApi->pClient) == '/')
        {
            strcpy(aResource, BuddyClientGetBuf(pApi->pClient) + 1);
        }
        else
        {
            strcpy(aResource, BuddyClientGetBuf(pApi->pClient));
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
        iResult = BuddyClientSend(pApi->pClient, aRecord, (BuddyReqReplyT)BuddyApiAddCb, pApi, pApi->iUnkAC);
    }
    else
    {
        iResult = BuddyClientBroadcast(pApi->pClient, aRecord, (BuddyReqReplyT)BuddyApiAddCb, pApi, pApi->iUnkAC);
    }
    if (pCb != 0)
    {
        pApi->iUnkB4 = 1;
    }
    if (pApi->iUnkB4 != 0)
    {
        if (iResult == 0)
        {
            pApi->iUnk10 = -1;
        }
        else
        {
            pApi->iUnk10 = iResult;
        }
    }
    return iResult;
}

// FUNCTION: 0x00212320 _BuddyApiProbeLimit
// makes room for one more: removes the first user that is only in the roster; -5 if there is none
int BuddyApiProbeLimit(BuddyApiT *pApi)
{
    int iIndex = 0;
    int iCount;
    BuddyEntryT *pEntry;
    BuddyRecT *pRec;

    if (pApi->pRoster != 0)
    {
        iCount = BuddyListCount(pApi->pRoster);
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
                BuddyApiRequest(pApi, pEntry->pRec->aName, BUDDY_TEMP, 0, 0);
                return 0;
            }
        }
    }
    return -5;
}

// FUNCTION: 0x00212450 _BuddyApiDropOldest (k1s 58 -> MATCH: iResult = 0 before the free, -1 in an else arm, one
// return; the initialisers in the order message / time / best; the list pointer a local in BuddyEntryFreeMsg.
// Earlier notes: ea24e, was 116: block layout now the game's: one
// `if (roster && count > 0)` block with the early exit (`return iResult`, -1) after it, `int iIndex = 0;` + `for (;`
// (the count tested once), `if (pBest != 0) { return free; } return -1;` (the -1 block after the tail), and
// BuddyEntryFreeMsg __forceinline (a plain __inline stays out of line here: 101 insns); left: register homes: the game
// keeps the -1 in ESI (pushed at entry, returned by the early exit; ours: EBP, ESI pushed lazily) and the 0 result in
// EBX across the free calls (`xor ebx,ebx`; ours `xor eax,eax` at the end); tried: a chained -1 init (59), an
// `int iResult = 0` result in the inline (58), separate early returns (166), iResult = 0 + one return (single register)
// ; ea11e: the inline (230), declaration order (211); best score 58)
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

    if (pApi->pRoster != 0 && (iCount = BuddyListCount(pApi->pRoster)) > 0)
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

// FUNCTION: 0x00210F00 _BuddyApiAddEntry (static: api in EAX)
// remembers a name (+ its mark bits) to add once the connection is up (the pEntries list, BuddyApiRemoveAll)
static void BuddyApiAddEntry(BuddyApiT *pApi, const char *pName, int iMarks)
{
    BuddyWaitT *pWait;

    if (pApi != 0 && pApi->pEntries != 0)
    {
        pWait = (BuddyWaitT *)pApi->pAlloc(sizeof(BuddyWaitT));
        strncpy(pWait->aName, pName, 0x21);
        pWait->iMarks = iMarks;
        if (pApi->pEntries != 0)
        {
            LobbyListAdd(pApi->pEntries, pWait);
        }
    }
}

// FUNCTION: 0x002125F0 _BuddyApiRequestEx (k1s 46 -> MATCH: the first test is the inline BuddyApiOnline, with an
// if / else inside it (the same if / else under the test written out scores 169). j1s 130 -> 46: the old mark in an
// unsigned int, usMark updated with `|=`)
// sets the flag iFlags of buddy pName: puts the name on that list, or only into the roster (BUDDY_TEMP; iMarks = its
// mark bits, and without a connection the name also waits for one)
int BuddyApiRequestEx(BuddyApiT *pApi, const char *pName, int iFlags, int iMarks, BuddyApiCallbackT pCb, void *pUser)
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
                pApi->iUnk40 = 1;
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
    if (pApi->iUnk10 == -1)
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
        BuddyApiNotifyReady(pApi);
    }
    return 0;
}

// FUNCTION: 0x002127F0 _BuddyApiRosterEventCb
// the client's roster event handler. 'pget' (a presence changed) goes to pPgetCb. 'ginv' (a game invite changed, iWhat
// = BUDDY_GAME_*): once it is accepted the other user has 600 s to come; ready, over and rejected end that wait,
// rejected also takes the invite back; then pRosterCb and event 5. (p1x: the comment had 0x4000000 as received and 8 as
// sent)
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
            BuddyClientInviteReply(pApi->pClient, pEntry->pRec, 2, 0, 0, 0, pApi->iUnk8C);
        }
    }
    if (pApi->pRosterCb != 0)
    {
        pApi->pRosterCb(pApi, pEntry, iWhat, pApi->pRosterUser);
        if (iWhat == BUDDY_GAME_TIMEOUT)
        {
            BuddyApiRespond(pApi, pEntry->pRec->aName, 2, 0, 0);
        }
    }
    pApi->iUnk40 = 1;
    if (pApi->pEventCb != 0)
    {
        pApi->pEventCb(pApi, 5, 0, pApi->pEventUser);
    }
}

// FUNCTION: 0x00212910 _BuddyApiFlush
// per-frame update: runs the client, times out the pending game invite (declined after 600 s), delivers a deferred
// completion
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
                    BuddyApiRespond(pApi, pEntry->pRec->aName, 2, 0, 0);
                }
                pApi->iUnk40 = 1;
                if (pApi->pEventCb != 0)
                {
                    pApi->pEventCb(pApi, 5, 0, pApi->pEventUser);
                }
            }
            BuddyApiNotifyReady(pApi);
        }
    }
    if (pApi->iDoneCode != 0)
    {
        pApi->iUnk10 = 0;
        if (pApi->pFindCb != 0)
        {
            pApi->pFindCb(pApi, pApi->iDoneCode, pApi->iDoneArg, pApi->pFindUser);
            pApi->pFindCb = 0;
        }
        pApi->iDoneCode = 0;
    }
}

// FUNCTION: 0x00212B00 _BuddyApiConnectCb (k1s 36 -> MATCH: the tree has eight values, one of them dropped at its leaf. Earlier notes: ea17e, was 151: the message type is a switch with the unknown-type default first (the game lays the sprintf, 'conn', then 'auth' out in that order), conn bodies 1, 3, 2/4, 6, auth bodies auth, 0, netw, user, miss/bsod/msrc, default; left: the game's code tree still tests 'bsod' (`cmp; jg dflt; je dflt`), ours drops it as a default case (the miss/bsod/msrc body equals the default one before the tree is built in ours, only after it in the game); tried: bsod alone in its own body; ea24e: a 240-s permuter run reached 29 only with an unused stack local (not applied); best score 36)
// connection / login progress: iState 1 connecting, 2 online, 3 bad login, 4 bad user, 5 network, 6 other, 7 ..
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
        case 0:
        case 5:
            break;
        case 1:
            pApi->iState = 1;
            break;
        case 3:
            pApi->iState = 7;
            break;
        case 2:
        case 4:
            pApi->iState = 5;
            break;
        case 6:
            if (pApi->iState == 2)
            {
                pApi->iState = 0;
            }
            break;
        default:
            pApi->iState = 6;
            break;
        }
        break;
    case 'auth':
        switch (pMsg->iCode)
        {
        case 'auth':
            pApi->iState = 3;
            break;
        case 0:
            if (pApi->iState == 1)
            {
                pApi->iState = 2;
            }
            break;
        case 'netw':
            pApi->iState = 5;
            break;
        case 'user':
            pApi->iState = 4;
            break;
        case 'bsod':
            pApi->iState = 6;
            break;
        // The original has one more code between 'bsod' and 'miss' with the default's action: it shapes the compare
        // tree and leaves no compare of its own, so its spelling is lost ('dupl' stands in, no effect either way).
        case 'dupl':
            pApi->iState = 6;
            break;
        case 'miss':
        case 'msrc':
            pApi->iState = 6;
            break;
        default:
            pApi->iState = 6;
            break;
        }
        break;
    }
    if (pApi->iState != 1)
    {
        BuddyApiReset(pApi);
        if (pApi->iState == 2)
        {
            pApi->iUnk10 = 0;
            pApi->iUnk14 = 1;
            pApi->pRoster = BuddyClientRosterOpen(pApi->pClient, (BuddyClientEventT)BuddyApiRosterCb, pApi);
            BuddyApiRemoveAll(pApi);
        }
        if (pApi->pStateCb != 0)
        {
            pApi->pStateCb(pApi, 1, pApi->iState, pApi->pStateUser);
        }
    }
}

// 1 if another message may be queued: at the limit, BuddyApiProbeAll has to free one first (inlined in 0x212C60:
// the two-return inline leaves `!ProbeAll()` in a stack home)
static __inline int BuddyApiMsgRoom(BuddyApiT *pApi)
{
    int iRoom = 1;

    if (pApi->iMsgTotal >= pApi->iMsgLimit)
    {
        iRoom = (BuddyApiProbeAll(pApi) == 0);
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
    BuddyApiRequestEx(pApi, pUser, BUDDY_TEMP, 1, 0, 0);
    if (pApi->pRoster == 0 || (pFound = BuddyClientFind(pApi->pClient, pUser)) == 0 || (pEntry = pFound->pEntry) == 0
        || pEntry->pMsgs == 0)
    {
        return;
    }
    // of a user that is no friend only the newest message is kept
    if ((BuddyRosterIsInGame(pEntry) != 0 || (pEntry->pRec->uFlags & BUDDY_ASKED_US) != 0) && iNoReply == 0)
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
        BuddyApiNotifyReady(pApi);
    }
    if (pApi->pMsgCb != 0)
    {
        ((void (*)(BuddyApiT *, BuddyMsgT *, void *))pApi->pMsgCb)(pApi, pMsg, pApi->pMsgUser);
    }
}

// FUNCTION: 0x00212E60 _BuddyApiInit
BuddyApiT *BuddyApiInit(BuddyApiT *pApi, const char *pProduct, const char *pVersion)
{
    void *pList;

    if (pApi == 0)
    {
        return 0;
    }
    pApi->pSort = (void *)BuddyRosterCompare;
    pApi->pClient = BuddyClientCreate(pApi->pAlloc, pApi->pFree, pProduct, pVersion);
    pApi->iUnk10 = -109;
    if (pApi->pClient == 0)
    {
        pApi->pFree(pApi);
        pApi = 0;
    }
    else
    {
        pList = LobbyListCreate(5, 5, 0);
        LobbyListSetMode(pList, 1);
        pApi->pEntries = pList;
        BuddyClientSet8D0(pApi->pClient, (BuddyClientEventT)BuddyApiHandleMsg, pApi);
        BuddyClientSet8E8(pApi->pClient, (BuddyClientChangeT)BuddyApiRosterEventCb, pApi);
        pApi->iLimit90 = 100;
        pApi->iMsgLimit = 100;
        pApi->iUnkA8 = 60;
        pApi->iUnkAC = 90;
        pApi->iLimit94 = 10;
        pApi->iTextMax = 200;
        pApi->iLimit98 = 55;
        BuddyClientSetProduct(pApi->pClient, "unknown", -1, "en", 1, 1);
        BuddyClientResetLogin(pApi->pClient);
    }
    return pApi;
}

}
