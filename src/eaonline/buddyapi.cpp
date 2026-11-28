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
int BuddyApiRequestEx(BuddyApiT *pApi, const char *pName, int iFlags, int iArg, BuddyApiCallbackT pCb, void *pUser); // 0x2125F0
int BuddyApiProbeLimit(BuddyApiT *pApi);                            // 0x212320
int BuddyClientAdd(void *pClient, const char *pName, void *pCb, BuddyApiT *pApi, int iId); // 0x21E1E0
void BuddyClientClear(void *pClient);                               // 0x21DE90
void BuddyClientSetUnk(void *pClient, int iArg);                    // 0x21E320
void BuddyApiAddCb(void);                                           // 0x210F50
void *LobbyListCreate(int iInitial, int iGrowA, int iGrowB);        // 0x21BFF0
int LobbyListSetMode(void *pList, int bMode);                       // 0x21C2F0
int BuddyApiRequest(BuddyApiT *pApi, const char *pName, int iFlags, BuddyApiCallbackT pCb, void *pUser); // 0x211960

BuddyRecT *BuddyClientFind(void *pClient, const char *pName);       // 0x21E1A0
void BuddyClientDestroy(void *pClient);                             // 0x21EB80
void BuddyClientSetPresence(void *pClient, int iPresence);          // 0x21E390
void BuddyClientSendIdle(void *pClient, int iA, int iB, int iC);    // 0x21E3A0
int BuddyClientConnect(void *pClient, int iAddr, int iPort, int iId, const char *pUser, const char *pPath,
                       void *pCb, BuddyApiT *pApi);                 // 0x21EBD0
BuddyApiT *BuddyApiInit(BuddyApiT *pApi, const char *pProduct, const char *pVersion); // 0x212E60
int BuddyApiSend(BuddyApiT *pApi, int iA, int iB);                  // 0x212450
char *BuddyClientCopyText(char *pOut, int iSize, const char *pText, int iLen, int iArg); // 0x2205E0
void BuddyApiConnectCb(void);                                       // 0x212B00
void BuddyApiChatDispatch(BuddyApiT *pApi, char *pUser, BuddyMsgT *pMsg); // 0x212C60
const char *TagFieldFind(const char *pRecord, const char *pName);   // 0x2134B0
int TagFieldGetString(const char *pData, char *pBuf, int iLength, const char *pDefault); // 0x214040
void LobbyListSetSort(void *pList, void *pSortA, int iSortB, void *pSort); // 0x21C270
int LobbyListAdvance(void *pList, int bAdvance);                    // 0x21C2D0
int LobbyListUpdate(void *pList);                                   // 0x21C310
void *LobbyListRemoveAt(void *pList, int iIndex);                   // 0x21C190
void *LobbyListAdd(void *pList, void *pData);                       // 0x21C0C0
void *DirtyMemAlloc(int iSize);                                     // 0x1B9070
void DirtyMemFree(void *pMem);                                      // 0x1B9050
void *EaMemCpy(void *pDst, const void *pSrc, int iSize);            // 0x243880
int BuddyClientRequest(void *pClient, void *pRec, int iArg, void (*pCb)(void), BuddyApiT *pApi, int iUnk); // 0x2202C0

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

// FUNCTION: 0x00211E70 _BuddyApiLookup (NONMATCHING block order: the game has the shared `return -8` inline after the
// last pointer test and the success tail after it, ours puts -8 at the end; tried: `||` chain + early returns (best, ~15), `&&` chain
// with the success in the block (45), separate ifs; best score ~15)
// look the buddy pName up at the client and ask for its record; the answer goes to pCb(pApi, ..., pUser)
int BuddyApiLookup(BuddyApiT *pApi, const char *pName, int iArg, BuddyApiCallbackT pCb, void *pUser)
{
    BuddyRecT *pRec;
    BuddyRecT *pInner;
    int iResult;

    pApi->pFindCb = pCb;
    pApi->pFindUser = pUser;
    if ((pApi->pRoster == 0) || ((pRec = BuddyClientFind(pApi->pClient, pName)) == 0) || (pRec->pEntry == 0)
        || ((pInner = pRec->pEntry->pRec) == 0))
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
int BuddyApiSetRosterCallback(BuddyApiT *pApi, BuddyApiCallbackT pCb, void *pUser)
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

// FUNCTION: 0x00211C80 _BuddyRosterIsInGame (NONMATCHING the game computes the 0xC0000 test and the pending bit through branches (xor/mov 1) and writes the pending bit back into the parameter slot; ours uses neg/sbb and registers; tried: expression form, if/else form with locals; suspect: inlined BuddyRosterIsPending/IsBlocked on the parameter; best score 52)
int BuddyRosterIsInGame(BuddyEntryT *pEntry)
{
    unsigned int uFlags = pEntry->pRec->uFlags;
    int iIn = 1;
    int iHidden;
    int iWait;
    int iPending;

    if (uFlags & 0xC0000)
    {
        iHidden = 1;
    }
    else
    {
        iHidden = 0;
    }
    iPending = (uFlags >> 2) & 1;
    if (iPending || (uFlags & 0x200))
    {
        iWait = 1;
    }
    else
    {
        iWait = 0;
    }
    if (iHidden | iWait)
    {
        iIn = 0;
    }
    return iIn;
}

// FUNCTION: 0x002125A0 _BuddyApiProbeAll
int BuddyApiProbeAll(BuddyApiT *pApi)
{
    int iRet = BuddyApiSend(pApi, 1, 1);

    if (iRet != 0)
    {
        iRet = BuddyApiSend(pApi, 1, 0);
        if (iRet != 0)
        {
            iRet = BuddyApiSend(pApi, 0, 1);
            if (iRet != 0)
            {
                iRet = BuddyApiSend(pApi, 0, 0);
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
        BuddyClientCopyText(pOut, 0x64, (char *)pEntry->pRec + 0x35, 0x2A, pEntry->pOwner->iStatusArg);
        return;
    }
    EaMemCpy(pOut, (char *)pEntry->pRec + 0x35, 0x64);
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
    BuddyApiT *pOwner;
    void *pList;
    int *pNode;

    if (LobbyListGet(pEntry->pMsgs, iIndex) != 0 && pEntry->pOwner != 0)
    {
        pEntry->pOwner->iMsgTotal--;
    }
    pList = pEntry->pMsgs;
    pOwner = pEntry->pOwner;
    if (iIndex >= 0)
    {
        pNode = (int *)LobbyListRemoveAt(pList, iIndex);
        if (pNode != 0)
        {
            void *pText = (void *)pNode[5];

            pOwner->pFree(pText);
            pOwner->pFree(pNode);
        }
    }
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

// FUNCTION: 0x00211AD0 _BuddyApiCountFlag (NONMATCHING register allocation: the game keeps total in ebx, index in esi, saves ebp/esi/edi at entry and ebx after the roster test; ours rotates the set; tried: zero-init locals; suspect: total declared after the roster branch; best score 44)
int BuddyApiCountFlag(BuddyApiT *pApi, unsigned int uMask)
{
    int iCount = 0;
    int iIndex;
    int iTotal = 0;
    BuddyRecT *pRec;

    if (pApi->pRoster != 0)
    {
        iTotal = BuddyListCount(pApi->pRoster);
        for (iIndex = 0; iIndex < iTotal; iIndex++)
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
    pEntry->pRec = 0;
    pEntry->iUnk04 = 0;
    pEntry->usUnk08 = 0;
    pEntry->usMark = 0;
    pEntry->pMsgs = 0;
    pEntry->pOwner = 0;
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

// FUNCTION: 0x00211500 _BuddyRosterSetMark (NONMATCHING 16 regalloc: the game has ebx = owner, ebp = node, esi = index, edi = entry (an inlined BuddyRosterFreeMsg-like block); ours swaps registers; tried: one form; best score 23)
void BuddyRosterSetMark(BuddyEntryT *pEntry, int iMark)
{
    int iIndex;
    int *pMsg;
    int *pNode;
    BuddyApiT *pOwner;

    if (pEntry != 0 && pEntry->pMsgs != 0)
    {
        for (iIndex = BuddyListCount(pEntry->pMsgs) - 1; iIndex >= 0; iIndex--)
        {
            pMsg = (int *)LobbyListGet(pEntry->pMsgs, iIndex);
            if (pMsg != 0 && (iMark == 0 || (pMsg[4] & 1) != 0))
            {
                pOwner = pEntry->pOwner;
                if (iIndex >= 0)
                {
                    pNode = (int *)LobbyListRemoveAt(pEntry->pMsgs, iIndex);
                    if (pNode != 0)
                    {
                        pOwner->pFree((void *)pNode[5]);
                        pOwner->pFree(pNode);
                    }
                }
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

}
