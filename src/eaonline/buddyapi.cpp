// EA online SDK: BuddyApi, the public layer of the buddy client (.text 0x210DE0-0x213000, config/tu_split_eaonline.csv ea1).
// Non-/GL C compiled as C++ with C linkage (tools/srcsets.py).
#include <string.h>
#include "eaonline/buddyapi.h"

extern "C" {

int BuddyListCount(void *pList);                                    // 0x1B35F0 (ICF-folded getter of list +0x18)
const char *BuddyClientNameAt(void *pClient, int iIndex);           // 0x21E2D0
void BuddyClientLogin(void *pClient, const char *pPass, const char *pLocale); // 0x21E350

void BuddyClientDisconnect(void *pClient);                          // 0x21E5F0
void BuddyClientSetDebug(void *pClient, int iLevel, void *pCb);     // 0x21DDE0
int BuddyClientSetProduct(void *pClient, const char *pTitle, int iSku, const char *pLocale, int iA, int iB); // 0x21DE00
void *LobbyListGet(void *pList, int iIndex);                        // 0x21C240
void LobbyListDestroy(void *pList);                                 // 0x21C030
int BuddyClientAdd(void *pClient, const char *pName, void *pCb, BuddyApiT *pApi, int iId); // 0x21E1E0
void BuddyClientClear(void *pClient);                               // 0x21DE90
void BuddyClientSetUnk(void *pClient, int iArg);                    // 0x21E320
void *LobbyListCreate(int iInitial, int iGrowA, int iGrowB);        // 0x21BFF0
int LobbyListSetMode(void *pList, int bMode);                       // 0x21C2F0
// ea11e: buddy client requests (src/eaonline/buddyclient.cpp; reply callback, its user, timeout)
typedef void (*BuddyReplyT)(void *pClient, BuddyMsgT *pMsg, BuddyApiT *pApi);
int BuddyClientUpdateRec(void *pClient, BuddyRecT *pRec, BuddyReplyT pCb, BuddyApiT *pApi, int iSecs); // 0x21EFA0
int BuddyClientDropRec(void *pClient, BuddyRecT *pRec, BuddyReplyT pCb, BuddyApiT *pApi, int iSecs);   // 0x21F3A0
int BuddyClientBlockRec(void *pClient, BuddyRecT *pRec, BuddyReplyT pCb, BuddyApiT *pApi, int iSecs);  // 0x21F210 (BuddyClientFn21F210)
int BuddyClientRosterSend(void *pClient, BuddyRecT *pRec, BuddyReplyT pCb, BuddyApiT *pApi, int iSecs); // 0x21F320 (BuddyClientFn21F320)
int BuddyClientAction(void *pClient, const char *pName, BuddyReplyT pCb, BuddyApiT *pApi, int iSecs, int iArg); // 0x21F290 (BuddyClientFn21F290)
int BuddyClientInviteReply(void *pClient, BuddyRecT *pRec, int iAnswer, BuddyReplyT pCb, BuddyApiT *pApi, int iSecs, int iArg); // 0x220460
int BuddyClientSend(void *pClient, const char *pRec, BuddyReplyT pCb, BuddyApiT *pApi, int iSecs);      // 0x21E490
int BuddyClientBroadcast(void *pClient, const char *pRec, BuddyReplyT pCb, BuddyApiT *pApi, int iSecs); // 0x21E4C0
char *BuddyClientGetBuf(void *pClient);                             // 0x21DDD0 (the login name "user/resource")
unsigned int BuddyClientUpdate(void *pClient);                      // 0x21F630 (returns the client clock)
void *BuddyClientCreate(void *(*pAlloc)(int), void (*pFree)(void *), const char *pProduct, const char *pVersion); // 0x21DD10
void BuddyClientSet8D0(void *pClient, void (*pCb)(void *, BuddyMsgT *, BuddyApiT *), BuddyApiT *pApi); // 0x21E550 message handler
void BuddyClientSet8E8(void *pClient, void (*pCb)(void *, BuddyRecT *, int, int, BuddyApiT *), BuddyApiT *pApi); // 0x21E570 roster event handler
void BuddyClientResetLogin(void *pClient);                          // 0x21E300
void *BuddyClientRosterOpen(void *pClient, void (*pCb)(void *, int, BuddyApiT *), BuddyApiT *pApi); // 0x21DF60 (returns the roster list)
int TagFieldSetString(char *pRecord, int iLength, const char *pName, const char *pValue); // 0x213970
int TagFieldSetNumber(char *pRecord, int iLength, const char *pName, int iValue);        // 0x213630
int TagFieldGetNumber(const char *pData, int iDefval);                                   // 0x213DA0
int sprintf(char *pBuf, const char *pFormat, ...);                  // 0x243215 (CRT)

BuddyRecT *BuddyClientFind(void *pClient, const char *pName);       // 0x21E1A0
void BuddyClientDestroy(void *pClient);                             // 0x21EB80
void BuddyClientSetPresence(void *pClient, int iPresence);          // 0x21E390
void BuddyClientSendIdle(void *pClient, int iA, int iB, int iC);    // 0x21E3A0
int BuddyClientConnect(void *pClient, int iAddr, int iPort, int iId, const char *pUser, const char *pPath,
                       void *pCb, BuddyApiT *pApi);                 // 0x21EBD0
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
int BuddyClientRequest(void *pClient, void *pRec, int iArg, BuddyReplyT pCb, BuddyApiT *pApi, int iUnk); // 0x2202C0

// ea11e: the module's inline roster tests. The SDK expands them inside its own functions (0x211C80, 0x211CD0,
// 0x212320, 0x212450); the exported getters (0x211340, 0x211360, 0x211390, 0x211C80) are separate copies. The pending
// test keeps the exported getter's null check: an inlined two-return function leaves its result in a stack home,
// the game's dead `mov [esp+N], reg` store (ltcg-matching.md "ea11e").
static __inline int BuddyFlagBlocked(unsigned int uFlags)
{
    return (uFlags >> 19) & 1;
}

static __inline int BuddyFlagInvited(unsigned int uFlags)
{
    return (uFlags >> 18) & 1;
}

static __inline int BuddyFlagBusy(unsigned int uFlags)
{
    return (uFlags >> 9) & 1;
}

static __inline int BuddyFlagPending(unsigned int uFlags)
{
    return (uFlags >> 2) & 1;
}

static __inline int BuddyEntryPending(BuddyEntryT *pEntry)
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

// inline copy of BuddyRosterFreeMsg 0x2114B0
static __inline void BuddyEntryFreeMsg(BuddyEntryT *pEntry, int iIndex)
{
    if (LobbyListGet(pEntry->pMsgs, iIndex) != 0 && pEntry->pOwner != 0)
    {
        pEntry->pOwner->iMsgTotal--;
    }
    BuddyEntryDropMsg(pEntry, iIndex);
}

// 1 while logged in (iState 2)
static __inline int BuddyApiOnline(BuddyApiT *pApi)
{
    return pApi != 0 && pApi->iState == 2;
}

// 1 when the buddy is neither blocked/invited nor pending/busy
static __inline int BuddyEntryInGame(BuddyEntryT *pEntry)
{
    int iIn = 1;
    unsigned int uFlags = pEntry->pRec->uFlags;

    if (((BuddyFlagBlocked(uFlags) || BuddyFlagInvited(uFlags)) ? 1 : 0)
        | ((BuddyEntryPending(pEntry) || BuddyFlagBusy(uFlags)) ? 1 : 0))
    {
        iIn = 0;
    }
    return iIn;
}

// FUNCTION: 0x00211310 _BuddyRosterName
const char *BuddyRosterName(BuddyEntryT *pEntry)
{
    return (const char *)pEntry->pRec;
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
int BuddyRosterFlag(BuddyEntryT *pEntry)
{
    return (pEntry->pRec->uFlags >> 9) & 1;
}

// FUNCTION: 0x00211340 _BuddyRosterIsInvited
int BuddyRosterIsInvited(BuddyEntryT *pEntry)
{
    return (pEntry->pRec->uFlags >> 18) & 1;
}

// FUNCTION: 0x00211360 _BuddyRosterIsBlocked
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
    return BuddyApiRequest(pApi, pName, 0x100000, 0, 0);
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
int BuddyApiUninvite(BuddyApiT *pApi, const char *pName, BuddyApiCallbackT pCb, void *pUser)
{
    return BuddyApiRequest(pApi, pName, 0x200, pCb, pUser);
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
// look the buddy pName up at the client and ask for its record; the answer goes to pCb(pApi, ..., pUser)
int BuddyApiLookup(BuddyApiT *pApi, const char *pName, int iArg, BuddyApiCallbackT pCb, void *pUser)
{
    BuddyRecT *pInner;
    int iResult;

    pInner = BuddyApiFindRec(pApi, pName, pCb, pUser);
    if (pInner == 0)
    {
        return -8;
    }
    iResult = BuddyClientRequest(pApi->pClient, pInner, iArg, BuddyApiAddCb, pApi, pApi->iUnkAC);
    if (iResult == 0)
    {
        pApi->iUnk10 = -1;
        return 0;
    }
    pApi->iUnk10 = iResult;
    return iResult;
}

// FUNCTION: 0x002117A0 _BuddyRosterClearFlags (NONMATCHING the game keeps `and eax,0x4428C08` before the test, ours folds it away (test eax,0x4000000 on the raw flags); tried: one-expression, masked local, `> 0` (gives the game's jbe); suspect: bitfield or separate mask read in the original; best score 12)
void BuddyRosterClearFlags(BuddyEntryT *pEntry)
{
    BuddyRecT *pRec = pEntry->pRec;

    unsigned int uFlags = pRec->uFlags & 0x4428C08;

    if ((uFlags & 0x4000000) > 0)
    {
        pRec->uFlags &= ~0x4428C08;
    }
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
void *BuddyRosterGetMsg(BuddyEntryT *pEntry, int iIndex, int iPeek)
{
    void *pList = pEntry->pMsgs;
    int *pMsg = (int *)LobbyListGet(pList, iIndex);

    if (pMsg == 0)
    {
        return 0;
    }
    if (iPeek != 0)
    {
        pMsg[4] |= 1;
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
int BuddyApiInvite(BuddyApiT *pApi, const char *pName, BuddyApiCallbackT pCb, void *pUser)
{
    BuddyApiRequest(pApi, pName, 0x100000, 0, 0);
    return BuddyApiRequest(pApi, pName, 4, pCb, pUser);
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
int BuddyRosterIsInGame(BuddyEntryT *pEntry)
{
    return BuddyEntryInGame(pEntry);
}

// FUNCTION: 0x002125A0 _BuddyApiProbeAll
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
        BuddyUtf8ToAnsi(pOut, 0x64, (char *)pEntry->pRec + 0x35, 0x2A, pEntry->pOwner->iStatusArg);
        return;
    }
    strncpy(pOut, (char *)pEntry->pRec + 0x35, 0x64);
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
    return BuddyClientConnect(pApi->pClient, iAddr, iPort, pApi->iUnkA8, pUser, pPath, (void *)BuddyApiConnectCb, pApi);
}

// FUNCTION: 0x00212E10 _BuddyApiHandleMsg
void BuddyApiHandleMsg(void *pUnused, BuddyMsgT *pMsg, BuddyApiT *pApi)
{
    char aUser[16];

    TagFieldGetString(TagFieldFind(pMsg->pText, "USER"), aUser, 16, "Not Present");
    if (pMsg->iType == 0x63686174)
    {
        BuddyApiChatDispatch(pApi, aUser, pMsg);
    }
}

// FUNCTION: 0x002114B0 _BuddyRosterFreeMsg (NONMATCHING 2 regalloc: the game pushes the node's text pointer from eax, ours from ecx; tried: no local, `void *pText` local; suspect: register tie; best score 2)
void BuddyRosterFreeMsg(BuddyEntryT *pEntry, int iIndex)
{
    if (LobbyListGet(pEntry->pMsgs, iIndex) != 0 && pEntry->pOwner != 0)
    {
        pEntry->pOwner->iMsgTotal--;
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

// FUNCTION: 0x00210DE0 _BuddyApiEventCode (NONMATCHING block order: the game tests 'send' first and 'brdc' jumps back to the first `mov eax,7; ret`, ours puts a shared 7 at the end; tried: `||` form, two separate ifs; best score 15)
int BuddyApiEventCode(int iCmd)
{
    if (iCmd == 0x73656E64)
    {
        return 7;
    }
    if (iCmd == 0x62726463)
    {
        return 7;
    }
    if (iCmd == 0x61646475)
    {
        return 2;
    }
    if (iCmd == 0x64656C75)
    {
        return 3;
    }
    if (iCmd == 1)
    {
        return 1;
    }
    if (iCmd == 0x75736572)
    {
        return 6;
    }
    if (iCmd == 0x65707374)
    {
        return 8;
    }
    if (iCmd == 0x696E7674)
    {
        return 9;
    }
    return (iCmd != 0x67696E76) + 9;
}

// FUNCTION: 0x002123D0 _BuddyApiCanRequest
int BuddyApiCanRequest(BuddyApiT *pApi, int iFlags)
{
    if (iFlags == 0x100000)
    {
        if (BuddyApiCountFlag(pApi, iFlags) >= pApi->iLimit94 && BuddyApiProbeLimit(pApi) != 0)
        {
            return 0;
        }
    }
    else if (iFlags == 0x200)
    {
        if (BuddyApiCountFlag(pApi, iFlags) >= pApi->iLimit98)
        {
            return 0;
        }
    }
    else if (iFlags == 4)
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
void BuddyApiAdd(BuddyApiT *pApi, const char *pName, BuddyApiCallbackT pCb, void *pUser)
{
    int iId;

    pApi->pFindCb = pCb;
    pApi->pFindUser = pUser;
    if (pApi->pRoster != 0)
    {
        BuddyClientFind(pApi->pClient, pName);
    }
    iId = BuddyClientAdd(pApi->pClient, pName, (void *)BuddyApiAddCb, pApi, pApi->iUnkAC);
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
            if (pEntry != 0 && (pEntry->pRec->uFlags & 0x2000000) != 0)
            {
                return -2;
            }
        }
    }
    return BuddyApiRequestEx(pApi, pName, 0x200, 0, pCb, pUser);
}

// FUNCTION: 0x00211020 _BuddyApiMakeEntry (NONMATCHING the game tests with `test`, zeroes the five words through ecx=esi from eax=0 (the same zero is pushed for LobbyListCreate), stores owner after the call; ours has a zero register in edi and a half-word store pair for +8/+0xA (make +8 an int); tried: one form; best score 67)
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

// FUNCTION: 0x002116E0 _BuddyApiPresence (NONMATCHING the game re-reads the last stack argument from memory at each use and has the error return in the fall-through; ours caches it in edi and has the early return at the end; the conv probe says the game reads one more stack slot (+0xC); suspect: signature has another parameter; tried: one form; best score 54)
int BuddyApiPresence(BuddyApiT *pApi, int iState, int iUnused, int iArg, int iPresence)
{
    if (pApi == 0 || pApi->iState != 2)
    {
        return -4;
    }
    BuddyClientSetUnk(pApi->pClient, iArg);
    if (iPresence != -1)
    {
        BuddyClientSetPresence(pApi->pClient, iPresence);
    }
    pApi->iUnk14 = iState;
    if (pApi->iUnkB0 == 0)
    {
        BuddyClientSendIdle(pApi->pClient, 0, iState, iPresence);
    }
    return 0;
}

// FUNCTION: 0x00212A90 _BuddyApiRemoveAll
void BuddyApiRemoveAll(BuddyApiT *pApi)
{
    int iIndex;
    int *pNode;

    if (pApi != 0 && pApi->pEntries != 0)
    {
        for (iIndex = BuddyListCount(pApi->pEntries) - 1; iIndex >= 0; iIndex--)
        {
            pNode = (int *)LobbyListGet(pApi->pEntries, iIndex);
            if (pNode != 0)
            {
                BuddyApiRequestEx(pApi, (const char *)pNode, 0x100000, pNode[9], 0, 0);
                LobbyListRemoveAt(pApi->pEntries, iIndex);
                pApi->pFree(pNode);
            }
        }
    }
}

// FUNCTION: 0x00211500 _BuddyRosterSetMark (NONMATCHING 16 regalloc: the game has ebx = owner, ebp = node, esi = index, edi = entry; ours has the entry in ebp and the node in edi (16 rows, all register names); ea11e wrote the removal as the inline BuddyEntryDropMsg (23 -> 16); best score 16)
void BuddyRosterSetMark(BuddyEntryT *pEntry, int iMark)
{
    int iIndex;
    BuddyMsgT *pMsg;

    if (pEntry != 0 && pEntry->pMsgs != 0)
    {
        for (iIndex = BuddyListCount(pEntry->pMsgs) - 1; iIndex >= 0; iIndex--)
        {
            pMsg = (BuddyMsgT *)LobbyListGet(pEntry->pMsgs, iIndex);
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

// FUNCTION: 0x00211090 _BuddyApiApply (NONMATCHING 45 (ea11e): the equal-flags case jumps to the shared MakeEntry tail at the end in the game, ours calls it in place; tried: early return, if/else on the client result, one outer `if (pRec == 0 || old != new)` block (45); best score 45)
// sends the changed record tNew to the client (tOld = the roster's copy before the change) and returns its entry
BuddyEntryT *BuddyApiApply(BuddyApiT *pApi, BuddyRecT tOld, BuddyRecT tNew)
{
    BuddyRecT *pRec = BuddyClientFind(pApi->pClient, tNew.aName);
    int iResult;

    if (pRec == 0 || tOld.uFlags != tNew.uFlags)
    {
        if (pRec != 0 && (tOld.uFlags & 0x100000) && (tNew.uFlags & 0x204))
        {
            tNew.uFlags &= ~0x100000;
            pRec->uFlags &= ~0x100000;
        }
        iResult = BuddyClientUpdateRec(pApi->pClient, &tNew, BuddyApiAddCb, pApi, pApi->iUnkAC);
        if (iResult != 0)
        {
            pApi->iUnk10 = iResult;
            return 0;
        }
        pApi->iUnk10 = -1;
        if (pRec != 0)
        {
            return 0;
        }
        pRec = BuddyClientFind(pApi->pClient, tNew.aName);
    }
    return BuddyApiMakeEntry(pApi, pRec);
}

// FUNCTION: 0x00211150 _BuddyRosterOldestMsg (NONMATCHING 53 (ea11e): the loop body matches; the game has two *pTime tails (store uBest / store *pTime back) with `jae` to the second, ours one `jb` tail; tried: both ternary orders, index zeroed before the count call (61 -> 53); best score 53)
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
        pMsg = (BuddyMsgT *)LobbyListGet(pEntry->pMsgs, iIndex);
        if (pMsg != 0 && (bReadOnly == 0 || (pMsg->uFlags & 1) != 0) && pMsg->uTime < uBest)
        {
            uBest = pMsg->uTime;
            iBest = iIndex;
        }
    }
    *pTime = (uBest >= 0xFFFFFFFF) ? *pTime : uBest;
    return iBest;
}

// FUNCTION: 0x00211880 _BuddyApiRosterCb
// the client's roster has loaded: wrap every record in an entry, report the ones with bit 15, then event 5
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
            if ((pRec->uFlags & 0x8000) && pApi->pRosterCb != 0)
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
// clears the flags iFlags of buddy pName at the server (0x100000 = remove from the roster)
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
        if (iFlags == 0x100000)
        {
            tRec.uFlags |= 0x800000;
        }
        iResult = BuddyClientDropRec(pApi->pClient, &tRec, BuddyApiAddCb, pApi, pApi->iUnkAC);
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
            if (iFlags == 0x100000)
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
// accepts the pending buddy request of the entry's record (pending, bit 12 set, bit 13 clear)
int BuddyRosterSend(BuddyEntryT *pEntry, BuddyApiCallbackT pCb, void *pUser)
{
    BuddyApiT *pApi;
    int iResult;

    if (pEntry == 0 || (pApi = pEntry->pOwner) == 0)
    {
        return -8;
    }
    if (BuddyEntryPending(pEntry) == 0 || (pEntry->pRec->uFlags & 0x1000) == 0 || (pEntry->pRec->uFlags & 0x2000) != 0)
    {
        return -110;
    }
    if (BuddyApiFindEx(pApi, pEntry->pRec->aName, pCb, pUser) == 0)
    {
        return -8;
    }
    iResult = BuddyClientRosterSend(pApi->pClient, pEntry->pRec, BuddyApiAddCb, pApi, pApi->iUnkAC);
    BuddyApiSetUnk10(pApi, iResult);
    if (iResult == 0)
    {
        pApi->iDoneCode = 9;
        pApi->iDoneArg = iResult;
    }
    return iResult;
}

// FUNCTION: 0x00211DA0 _BuddyApiBlock
int BuddyApiBlock(BuddyApiT *pApi, const char *pName, BuddyApiCallbackT pCb, void *pUser)
{
    BuddyRecT *pFound;
    int iResult;
    BuddyRecT tRec;

    if (pApi->pRoster != 0 && (pFound = BuddyClientFind(pApi->pClient, pName)) != 0 && pFound->pEntry != 0
        && (pFound->pEntry->pRec->uFlags & 0x2000000) != 0)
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
    iResult = BuddyClientBlockRec(pApi->pClient, &tRec, BuddyApiAddCb, pApi, pApi->iUnkAC);
    if (iResult == 0)
    {
        pApi->iUnk10 = -1;
        return iResult;
    }
    pApi->iUnk10 = iResult;
    return iResult;
}

// FUNCTION: 0x00211EF0 _BuddyApiRespond
// answers a game invite from pName (iAnswer 2 = decline: also clears the pending invite)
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
    iResult = BuddyClientInviteReply(pApi->pClient, pRec, iAnswer, BuddyApiAddCb, pApi, pApi->iUnkAC, pApi->iUnk8C);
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
// game invite to a pending buddy; -1 while another invite is pending
int BuddyApiSendAction(BuddyApiT *pApi, const char *pName, BuddyApiCallbackT pCb, void *pUser)
{
    BuddyRecT *pFound;
    const char *pRecName;
    int iResult;

    if (BuddyEntryPending(BuddyApiFindEntry(pApi, pName)) == 0)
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
    iResult = BuddyClientAction(pApi->pClient, pRecName, BuddyApiAddCb, pApi, pApi->iUnkAC, pApi->iUnk8C);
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
        && (pFound->pEntry->pRec->uFlags & 0x2000000) != 0)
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
        iResult = BuddyClientSend(pApi->pClient, aRecord, BuddyApiAddCb, pApi, pApi->iUnkAC);
    }
    else
    {
        iResult = BuddyClientBroadcast(pApi->pClient, aRecord, BuddyApiAddCb, pApi, pApi->iUnkAC);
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
// removes the first roster buddy that is not in a game; -5 if every one is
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
            if (BuddyEntryInGame(pEntry))
            {
                BuddyApiRequest(pApi, pEntry->pRec->aName, 0x100000, 0, 0);
                return 0;
            }
        }
    }
    return -5;
}

// FUNCTION: 0x00212450 _BuddyApiDropOldest (NONMATCHING 116 (ea11e): the game zeroes/sets six locals before the roster test (esi = -1 returned on the early exits, edi = pBest, ebp = best index, ebx = uBest then the 0 result, index in a stack slot) and tests the count once; ours re-tests the count before the loop; tried: the inline BuddyEntryFreeMsg (230), iResult local + declaration order (211), separate early returns (255); best score 116)
// frees the oldest queued message over the roster (bInGameOnly: only buddies in a game; bReadOnly: only read ones)
int BuddyApiDropOldest(BuddyApiT *pApi, int bInGameOnly, int bReadOnly)
{
    int iIndex;
    int iCount;
    int iMsg;
    int iBestMsg = -1;
    unsigned int uTime = 0xFFFFFFFF;
    unsigned int uBest = 0xFFFFFFFF;
    BuddyEntryT *pBest = 0;
    BuddyEntryT *pEntry;
    BuddyRecT *pRec;
    BuddyApiT *pOwner;
    void *pList;
    BuddyMsgT *pNode;

    if (pApi->pRoster == 0 || (iCount = BuddyListCount(pApi->pRoster)) <= 0)
    {
        return -1;
    }
    for (iIndex = 0; iIndex < iCount; iIndex++)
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
        if (bInGameOnly != 0 && !BuddyEntryInGame(pEntry))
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
    if (pBest == 0)
    {
        return -1;
    }
    if (LobbyListGet(pBest->pMsgs, iBestMsg) != 0 && pBest->pOwner != 0)
    {
        pBest->pOwner->iMsgTotal--;
    }
    pList = pBest->pMsgs;
    pOwner = pBest->pOwner;
    if (iBestMsg >= 0)
    {
        pNode = (BuddyMsgT *)LobbyListRemoveAt(pList, iBestMsg);
        if (pNode != 0)
        {
            pOwner->pFree((void *)pNode->pText);
            pOwner->pFree(pNode);
        }
    }
    return 0;
}

// FUNCTION: 0x00210F00 _BuddyApiAddEntry (static: api in EAX)
// remembers a name (+ its mark bits) to remove once the connection is up (the pEntries list, BuddyApiRemoveAll)
static void BuddyApiAddEntry(BuddyApiT *pApi, const char *pName, int iArg)
{
    char *pNode;

    if (pApi != 0 && pApi->pEntries != 0)
    {
        pNode = (char *)pApi->pAlloc(0x28);
        strncpy(pNode, pName, 0x21);
        ((int *)pNode)[9] = iArg;
        if (pApi->pEntries != 0)
        {
            LobbyListAdd(pApi->pEntries, pNode);
        }
    }
}

// FUNCTION: 0x002125F0 _BuddyApiRequestEx (NONMATCHING 130 (ea11e): first draft from the disassembly, not iterated (control flow and the two 0x108-byte by-value copies agree; block order and the CanRequest branch placement differ); best score 130)
// sets the flags iFlags of buddy pName (0x100000 = add to the roster, iArg = its mark bits)
int BuddyApiRequestEx(BuddyApiT *pApi, const char *pName, int iFlags, int iArg, BuddyApiCallbackT pCb, void *pUser)
{
    BuddyRecT *pFound;
    BuddyEntryT *pEntry;
    unsigned short uOld;
    BuddyMsgT tMsg;
    BuddyRecT tNew;
    BuddyRecT tOld;

    memset(&tOld, 0, sizeof(tOld));
    if (pApi == 0 || pApi->iState != 2)
    {
        if (iFlags != 0x100000)
        {
            return -4;
        }
        BuddyApiAddEntry(pApi, pName, iArg);
    }
    pEntry = 0;
    if (pApi->pRoster != 0 && (pFound = BuddyClientFind(pApi->pClient, pName)) != 0 && pFound->pEntry != 0)
    {
        pEntry = pFound->pEntry;
        if (iFlags == 0x100000)
        {
            uOld = pEntry->usMark;
            pEntry->usMark = (unsigned short)(uOld | iArg);
            if ((iArg & uOld) == 0)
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
    if (iFlags == 0x100000)
    {
        tNew.uFlags = 0x900000;
    }
    pEntry = BuddyApiApply(pApi, tOld, tNew);
    if (pEntry != 0 && iFlags == 0x100000)
    {
        pEntry->usMark |= (unsigned short)iArg;
        tMsg.iType = 'addu';
        tMsg.iCode = 0;
        tMsg.pText = 0;
        BuddyApiAddCb(pApi->pClient, &tMsg, pApi);
        BuddyApiNotifyReady(pApi);
    }
    return 0;
}

// FUNCTION: 0x002127F0 _BuddyApiRosterEventCb
// the client's roster event handler: 'pget' to pPgetCb; 'ginv' game invites (0x4000000 received, 8 sent: 600 s
// deadline + name, 0x8000/0x800/0x400 ended, 0x400 also declines), then pRosterCb and event 5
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
    if (iWhat == 0x4000000)
    {
        pEntry->pRec->uFlags |= 0x4000000;
    }
    else if (iWhat == 8)
    {
        pApi->uInviteTime = pApi->uTick + 600000;
        strncpy(pApi->aInviteName, pEntry->pRec->aName, 0x20);
    }
    else if (iWhat == 0x8000 || iWhat == 0x800 || iWhat == 0x400)
    {
        pApi->uInviteTime = 0;
        if (iWhat == 0x400)
        {
            BuddyClientInviteReply(pApi->pClient, pEntry->pRec, 2, 0, 0, 0, pApi->iUnk8C);
        }
    }
    if (pApi->pRosterCb != 0)
    {
        pApi->pRosterCb(pApi, pEntry, iWhat, pApi->pRosterUser);
        if (iWhat == 0x4000000)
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
                pEntry->pRec->uFlags |= 0x4000000;
                if (pApi->pRosterCb != 0)
                {
                    pApi->pRosterCb(pApi, pEntry, 0x4000000, pApi->pRosterUser);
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

// FUNCTION: 0x00212B00 _BuddyApiConnectCb (NONMATCHING 151 (ea11e): first draft, not iterated: the game keeps 1 in ebx for the state compares and the 'auth' code switch is a compare tree with jump threading into the Reset tail; best score 151)
// connection / login progress: iState 1 connecting, 2 online, 3 bad login, 4 bad user, 5 network, 6 other, 7 ..
void BuddyApiConnectCb(void *pClient, BuddyMsgT *pMsg, BuddyApiT *pApi)
{
    char aText[0x80];

    if (pMsg->iType == 'auth')
    {
        switch (pMsg->iCode)
        {
        case 0:
            if (pApi->iState == 1)
            {
                pApi->iState = 2;
            }
            break;
        case 'auth':
            pApi->iState = 3;
            break;
        case 'user':
            pApi->iState = 4;
            break;
        case 'netw':
            pApi->iState = 5;
            break;
        case 'miss':
        case 'bsod':
        case 'msrc':
        default:
            pApi->iState = 6;
            break;
        }
    }
    else if (pMsg->iType == 'conn')
    {
        switch (pMsg->iArg04)
        {
        case 0:
        case 5:
            break;
        case 1:
            pApi->iState = 1;
            break;
        case 2:
        case 4:
            pApi->iState = 5;
            break;
        case 3:
            pApi->iState = 7;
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
    }
    else
    {
        sprintf(aText, "Received unknown response '%c%c%c%c'", 0, 0, 0, (char)pMsg->iType);
    }
    if (pApi->iState != 1)
    {
        BuddyApiReset(pApi);
        if (pApi->iState == 2)
        {
            pApi->iUnk10 = 0;
            pApi->iUnk14 = 1;
            pApi->pRoster = BuddyClientRosterOpen(pApi->pClient, BuddyApiRosterCb, pApi);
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
    BuddyApiRequestEx(pApi, pUser, 0x100000, 1, 0, 0);
    if (pApi->pRoster == 0 || (pFound = BuddyClientFind(pApi->pClient, pUser)) == 0 || (pEntry = pFound->pEntry) == 0
        || pEntry->pMsgs == 0)
    {
        return;
    }
    if ((BuddyRosterIsInGame(pEntry) != 0 || (pEntry->pRec->uFlags & 0x40000) != 0) && iNoReply == 0)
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
        pEntry->pRec->uFlags |= 0x2000000;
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
        BuddyClientSet8D0(pApi->pClient, BuddyApiHandleMsg, pApi);
        BuddyClientSet8E8(pApi->pClient, BuddyApiRosterEventCb, pApi);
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
