// EA online SDK: LobbyApi, the client of the lobby server: connecting, sending requests, and decoding what the server sends
// about rooms, players and games. C code, compiled without /GL (see tagfield.cpp).
#include <stdio.h>
#include <string.h>   // memset / memcpy / memcmp / strcmp / strcpy: intrinsics under /O2
#include "eaonline/lobbyapi.h"
#include "eaonline/tagfield.h"
#include "eaonline/cryptarc4.h"     // CryptArc4Text 0x2229C0 (returns int 0; the result is unused here)

extern "C" {

// EaTable* / PingManagerDestroy (hashtable.h), ProtoAriesDestroy (protoaries.h), LobbyListSetUser/GetUser
// (lobbylist.h) come in through lobbyapi.h
void DirtyMemFree(void *pMem);                  // 0x1B9050
void *DirtyMemAlloc(int iSize);                 // 0x1B9070
// a jmp to the tick at 0x1D2238 (netconnxbox.h: no parameter); the request timers of this module and of the buddy client
// pass it the transport all the same
int NetTick(...);                               // 0x243210
void PingManagerUpdate(PingManagerT *pCache);           // 0x222450
int TagFieldSetMulti(char *pRecord, int iLength, const char *pFields);    // 0x213D40 (copies name=value fields in)
int TagFieldSetCrypt(char *pRecord, int iLength, const char *pName, const char *pKey, const char *pValue); // 0x213B70
int BuddyHexFormat(char *pDst, const unsigned __int64 *pValue);        // 0x220700
int TagFieldSetAddress(char *pRecord, int iLength, const char *pName, unsigned int uAddr); // 0x213770
int TagFieldGetHex(const char *pData, void *pOut, int iSize);         // 0x2141D0
int TagFieldGetStruct(const char *pData, void *pOut, int iSize, const char *pFormat); // 0x2142B0 ("l*")
int CryptStrCmpI(const char *pA, const char *pB);                      // 0x222E60

// .data 0x3C5DA8: the server's refusal codes, each with a zero. Nothing in the game reads the table (public, or the
// compiler would drop it), so which file of 0x2147A0-0x21C3E0 holds it is open: none of the others has initialised data.
// The codes stand in the order of the texts in LobbySessionMessages (lobbymessages.cpp).
typedef struct LobbyErrT
{
    int iErr;
    int iTag;
} LobbyErrT;
extern LobbyErrT g_aLobbyErr[14];
LobbyErrT g_aLobbyErr[14] =
{
    { 0, 'none' }, { 0, 'dber' }, { 0, 'filt' }, { 0, 'imst' }, { 0, 'miss' }, { 0, 'logn' }, { 0, 'lock' },
    { 0, 'rsrv' }, { 0, 'time' }, { 0, 'down' }, { 0, 'disc' }, { 0, 'cdev' }, { 0, '+pas' }, { 0, '+nfo' }
};

// ---- static helpers ----

// a new record at the end of the requests that wait for an answer
// FUNCTION: 0x00215A30 _LobbyApiReqNew
static LobbyApiReqT *LobbyApiReqNew(LobbyApiT *pApi, int iCmd, LobbyApiCallbackT pCallback, void *pUser)
{
    LobbyApiReqT *pReq;
    LobbyApiReqT **ppLink;
    LobbyApiReqT *pNext;

    pReq = (LobbyApiReqT *)DirtyMemAlloc(sizeof(*pReq));
    if (pReq != 0)
    {
        memset(pReq, 0, sizeof(*pReq));
        pReq->iCmd = iCmd;
        pReq->pCallback = pCallback;
        pReq->pUser = pUser;
        pReq->iId = pApi->iNextId;
        pApi->iNextId = (pApi->iNextId + 1) & 0x7FFFFFFF;
        // queued in front of the first 'ping'
        for (ppLink = &pApi->pReqList; *ppLink != 0 && (*ppLink)->iCmd != 'ping'; ppLink = &(*ppLink)->pNext)
        {
        }
        pNext = *ppLink;
        *ppLink = pReq;
        pReq->pNext = pNext;
        pReq->iTime = NetTick(pApi->pProto);
    }
    return pReq;
}

// takes the oldest request out into *pOut if it is an iCmd ('DQUE' = any), else *pOut is all 0: the server answers in order.
// Returns 1 when requests are left
// FUNCTION: 0x00215AC0 _LobbyApiReqPop
static int LobbyApiReqPop(LobbyApiT *pApi, int iCmd, LobbyApiReqT *pOut)
{
    LobbyApiReqT *pReq;

    memset(pOut, 0, sizeof(*pOut));
    pReq = pApi->pReqList;
    if (pReq != 0 && (pReq->iCmd == iCmd || iCmd == 'DQUE'))
    {
        pApi->pReqList = pReq->pNext;
        memcpy(pOut, pReq, sizeof(*pOut));
        DirtyMemFree(pReq);
    }
    return pApi->pReqList != 0;
}

// FUNCTION: 0x00215B20 _LobbyApiPingTake
// takes the 'ping' request for pAddr out into *pOut, or with pAddr -1 the first that has timed out; 0 = none. Nothing in the
// library makes 'ping' requests: the ping cache (hashtable.cpp) does that work
static int LobbyApiPingTake(LobbyApiT *pApi, const char *pAddr, LobbyApiReqT *pOut, int iTime)
{
    LobbyApiReqT **ppLink;
    LobbyApiReqT *pReq;

    for (ppLink = &pApi->pReqList; *ppLink != 0; ppLink = &pReq->pNext)
    {
        pReq = *ppLink;
        if (pReq->iCmd != 'ping')
        {
            continue;
        }
        if (pAddr != (const char *)-1)
        {
            if (memcmp(pReq, pAddr, 20) != 0)
            {
                continue;
            }
        }
        else if (iTime <= pReq->iExpire)
        {
            continue;
        }
        *ppLink = pReq->pNext;
        memcpy(pOut, pReq, sizeof(*pOut));
        DirtyMemFree(pReq);
        pApi->iReqCount--;
        return 1;
    }
    return 0;
}

// sets the number of users of a room in the room list
// FUNCTION: 0x00215BB0 _LobbyApiSetRoomCount
static void LobbyApiSetRoomCount(LobbyApiT *pApi, int iRoom, int iCount)
{
    void **pHandle;
    LobbyApiRoomInfoT *pRoom;

    if (pApi->aList[0].pTable != 0)
    {
        pHandle = (void **)EaTableFindInt(pApi->aList[0].pTable, iRoom);
        if (pHandle != 0)
        {
            pRoom = (LobbyApiRoomInfoT *)LobbyListRecord(pApi->aList[0].pList, pHandle);
            if (pRoom != 0 && iCount != pRoom->iCount)
            {
                pRoom->iCount = iCount;
                sprintf(pRoom->aCount, "%d", iCount);
                LobbyListNotify(pApi->aList[0].pList, (int *)pHandle, (int)pRoom);
            }
        }
    }
}

// calls every handler that takes events of this kind
// FUNCTION: 0x00215C20 _LobbyApiDispatch
static void LobbyApiDispatch(LobbyApiT *pApi, LobbyApiEventT *pEvent)
{
    int i;

    if (pEvent->iKind >= 0 && pEvent->iKind < 6)
    {
        for (i = 0; i < 32; i++)
        {
            if (pApi->aHandler[i].iCmd == pEvent->iKind)
            {
                ((LobbyApiCallbackT)pApi->aHandler[i].pCallback)(pApi, pEvent, pApi->aHandler[i].pUser);
            }
        }
    }
}

// brings the lists that have a callback up to date and calls it for those that have changed
// FUNCTION: 0x00215C60 _LobbyApiListPoll
static void LobbyApiListPoll(LobbyApiT *pApi)
{
    LobbyApiEventT Event;
    LobbyApiListSlotT *pSlot;
    int i;

    for (i = 0; i < 16; i++)
    {
        pSlot = &pApi->aList[i];
        if (pSlot->pTable != 0 && pSlot->iCallback != 0 && LobbyListUpdate(pSlot->pList) > 0)
        {
            Event.iId = 0;
            Event.iKind = 2;
            Event.iCmd = i;
            Event.iArg = 0;
            Event.pData = pSlot->pList;
            ((LobbyApiCallbackT)pSlot->iCallback)(pApi, &Event, (void *)pSlot->iCallbackArg);
        }
    }
}

// FUNCTION: 0x00215CD0 _LobbyApiUpdatePing
// the pings: moves the ping cache on, answers 'ping' requests that have timed out (PING 0), then asks the cache for the ping
// of one user of our room (LobbyApiUserT), the next one each time, by his address (+0x198, aMAddr), and writes it as text into
// his record (+0x18, aPing)
static void LobbyApiUpdatePing(LobbyApiT *pApi)
{
    LobbyApiReqT Req;
    char aRecord[0x200];
    int iTime;
    char *pUser;
    int iPing;

    PingManagerUpdate(pApi->pPing);
    iTime = NetTick(pApi->pProto);
    while (LobbyApiPingTake(pApi, (const char *)-1, &Req, iTime))
    {
        if (Req.pCallback != 0)
        {
            LobbyApiEventT Event;

            Event.iId = Req.iId;
            Event.iKind = 0;
            Event.iCmd = 'ping';
            Event.iArg = -1;
            Event.pData = aRecord;
            aRecord[0] = 0;
            TagFieldSetString(aRecord, 0x200, "NAME", Req.aName);
            TagFieldSetString(aRecord, 0x200, "ADDR", Req.aAddr);
            TagFieldSetNumber(aRecord, 0x200, "PING", 0);
            Req.pCallback(pApi, &Event, Req.pUser);
        }
    }
    if (pApi->aList[1].pTable != 0)
    {
        pUser = (char *)LobbyListGet(pApi->aList[1].pList, pApi->iPingIndex);
        if (pUser == 0)
        {
            pApi->iPingIndex = 0;
            pUser = (char *)LobbyListGet(pApi->aList[1].pList, 0);
            if (pUser == 0)
            {
                return;
            }
        }
        iPing = PingManagerPingAddress(pApi->pPing, (const EaKeyT *)(pUser + 0x198), 0, 0);
        if (iPing > 0)
        {
            char aText[32];

            sprintf(aText, "%d", iPing);
            if (strcmp(pUser + 0x18, aText) != 0)
            {
                strcpy(pUser + 0x18, aText);
                LobbyListDirty(pApi->aList[1].pList, 1);
            }
        }
        pApi->iPingIndex++;
    }
}

// the ping of EA's server has ended: iResult in ms; the next one comes in 30 seconds. 0 = no answer: tried again at once, at
// most three times in a row. The cache drops failed pings, so in fact it never calls this with 0
// FUNCTION: 0x00215EB0 _LobbyApiPingDone (PingManagerPingServer callback)
void LobbyApiPingDone(int iUnused, int iResult, LobbyApiT *pApi)
{
    if (iResult == 0)
    {
        if (++pApi->iPingTries != 3)
        {
            pApi->uPingTime = NetTick();
            return;
        }
    }
    else
    {
        pApi->iPingResult = iResult;
        pApi->uPingTime = NetTick() + 30000;
    }
    pApi->iPingTries = 0;
}

// FUNCTION: 0x00215EF0 _LobbyApiPingStart
static void LobbyApiPingStart(LobbyApiT *pApi)
{
    PingManagerPingServer(pApi->pPing, pApi->uServAddr, (int)LobbyApiPingDone, (int)pApi);
}

// FUNCTION: 0x00215F10 _LobbyApiMoved
// the player is now in room iRoom: keeps its name and flags, tells the handlers ('move') and empties the lists that belong to
// a room, its users (1) and its open games (5)
static void LobbyApiMoved(LobbyApiT *pApi, int iRoom, int iCount, const char *pName, int iFlags)
{
    LobbyApiEventT Event;
    void *pNode;

    pApi->iRoomId = iRoom;
    LobbyApiSetRoomCount(pApi, iRoom, iCount);
    strncpy(pApi->aRoom, pName, sizeof(pApi->aRoom));
    pApi->iRoomFlags = iFlags;
    Event.iId = 0;
    Event.iKind = 4;
    Event.iCmd = 'move';
    Event.iArg = 0;
    Event.pData = pApi->aRoom;
    LobbyApiDispatch(pApi, &Event);
    if (pApi->aList[1].pTable != 0)
    {
        while ((pNode = EaTablePop(pApi->aList[1].pTable)) != 0)
        {
            DirtyMemFree(LobbyListRemove(pApi->aList[1].pList, (void **)pNode));
        }
    }
    if (pApi->aList[5].pTable != 0)
    {
        while ((pNode = EaTablePop(pApi->aList[5].pTable)) != 0)
        {
            DirtyMemFree(LobbyListRemove(pApi->aList[5].pList, (void **)pNode));
        }
    }
}

// reads a '+uss' or '+ust' record, which describes a set of users, probably
// FUNCTION: 0x00216000 _LobbyApiUserSetDecode
static void LobbyApiUserSetDecode(LobbyApiUserSetT *pServ, const char *pRecord)
{
    pServ->iIdent = TagFieldGetNumber(TagFieldFind(pRecord, "I"), 0);
    pServ->iT = TagFieldGetNumber(TagFieldFind(pRecord, "T"), 0);
    pServ->iSFlags = TagFieldGetFlags(TagFieldFind(pRecord, "SF"), 0);
    pServ->iCFlags = TagFieldGetFlags(TagFieldFind(pRecord, "CF"), 0);
    TagFieldGetString(TagFieldFind(pRecord, "O"), pServ->aO, sizeof(pServ->aO), "");
    pServ->iS = TagFieldGetNumber(TagFieldFind(pRecord, "S"), 0);
    TagFieldGetString(TagFieldFind(pRecord, "N"), pServ->aName, sizeof(pServ->aName), "");
    TagFieldGetString(TagFieldFind(pRecord, "D"), pServ->aD, sizeof(pServ->aD), "");
    TagFieldGetString(TagFieldFind(pRecord, "P"), pServ->aP, sizeof(pServ->aP), "");
}

// FUNCTION: 0x00216120 _LobbyApiConfigCb
// the answer to the 'news' request that LobbyApiUpdate sends after connecting: news number 7 ('new7') is the server's
// configuration ('conf'). Only now do the handlers hear that the connection stands ('conn')
void LobbyApiConfigCb(LobbyApiT *pApi, LobbyApiEventT *pEvent, void *pUser)
{
    LobbyApiEventT Event;

    if (pEvent->iArg == 'new7')
    {
        TagFieldCopyStr(pApi->aConf, sizeof(pApi->aConf), (const char *)pEvent->pData);
    }
    Event.iId = 0;
    Event.iKind = 3;
    Event.iCmd = 'conn';
    Event.iArg = 0;
    Event.pData = 0;
    LobbyApiDispatch(pApi, &Event);
}

// FUNCTION: 0x00216190 _LobbyApiDisconnect
// disconnects: tells the handlers ('disc' with iCmd as the reason), empties all lists and drops the open requests
int LobbyApiDisconnect(LobbyApiT *pApi, int iCmd)
{
    LobbyApiEventT Event;
    LobbyApiListSlotT *pSlot;
    LobbyApiReqT *pReq;
    void *pNode;
    int i;

    if (pApi->iState != 'offl')
    {
        pApi->iState = 'offl';
        Event.iId = 0;
        Event.iKind = 3;
        Event.iCmd = 'disc';
        Event.iArg = iCmd;
        Event.pData = 0;
        LobbyApiDispatch(pApi, &Event);
    }
    ProtoAriesDisconnect(pApi->pProto);
    for (i = 0; i < 16; i++)
    {
        pSlot = &pApi->aList[i];
        if (pSlot->pTable != 0)
        {
            while ((pNode = EaTablePop(pSlot->pTable)) != 0)
            {
                DirtyMemFree(LobbyListRemove(pSlot->pList, (void **)pNode));
            }
        }
    }
    while (pApi->pReqList != 0)
    {
        pReq = pApi->pReqList;
        pApi->pReqList = pReq->pNext;
        DirtyMemFree(pReq);
    }
    pApi->uPingTime = 0;
    pApi->iPingResult = -1;
    pApi->iPingTries = 0;
    pApi->iReqCount = 0;
    pApi->iNextId = 0;
    memset(&pApi->Self, 0, sizeof(pApi->Self));
    return 0;
}

// adds a callback for the events of kind iCmd (LobbyApiEventT::iKind). Returns its id, -1 when all 32 places are taken
// FUNCTION: 0x00216290 _LobbyApiSetHandler
int LobbyApiSetHandler(LobbyApiT *pApi, int iCmd, void *pCallback, void *pUser)
{
    int i;

    for (i = 0; i < 32; i++)
    {
        if (pApi->aHandler[i].iCmd == -1)
        {
            pApi->aHandler[i].iCmd = iCmd;
            pApi->aHandler[i].pCallback = pCallback;
            pApi->aHandler[i].pUser = pUser;
            return i | 0x1000;
        }
    }
    return -1;
}

// FUNCTION: 0x002162F0 _LobbyApiDelHandler
int LobbyApiDelHandler(LobbyApiT *pApi, int iHandler)
{
    int i = iHandler & ~0x1000;

    if (i < 0 || i >= 32)
    {
        return 0;
    }
    if (pApi->aHandler[i].iCmd == -1)
    {
        return 0;
    }
    pApi->aHandler[i].iCmd = -1;
    return 1;
}

// makes list iSlot (LobbyApiT::aList); what the server sends for it is kept only from here on. iCallback hears of changes and
// gets iCallbackArg as its last argument. The game opens 0, 1, 4 and 5 (cg1/online/lobbyclient.cpp), its rankings 6 to 9
// (rankquery.cpp)
// FUNCTION: 0x00216330 _LobbyApiOpenList
LobbyListT *LobbyApiOpenList(LobbyApiT *pApi, int iSlot, int iCallback, int iCallbackArg)
{
    LobbyListT *pList = 0;

    if (iSlot >= 0 && iSlot < 16)
    {
        pApi->aList[iSlot].iCallback = iCallback;
        pApi->aList[iSlot].iCallbackArg = iCallbackArg;
        pApi->aList[iSlot].pTable = EaTableCreate(1000, 2000);
        pApi->aList[iSlot].pList = LobbyListCreate(100, 100, 0);
        LobbyListSetUser(pApi->aList[iSlot].pList, pApi->aList[iSlot].pTable);
        pList = pApi->aList[iSlot].pList;
    }
    return pList;
}

// FUNCTION: 0x002163B0 _LobbyApiCloseList
void LobbyApiCloseList(LobbyApiT *pApi, int iSlot, LobbyListT *pList)
{
    EaTableT *pQueue;
    void *pNode;

    if (iSlot < 0 || iSlot >= 16)
    {
        return;
    }
    if (pList == 0)
    {
        return;
    }
    pQueue = (EaTableT *)LobbyListGetUser(pList);
    while ((pNode = EaTablePop(pQueue)) != 0)
    {
        DirtyMemFree(LobbyListRemove(pList, (void **)pNode));
    }
    EaTableDestroy(pQueue);
    LobbyListDestroy(pList);
    if (pApi->aList[iSlot].pList == pList)
    {
        pApi->aList[iSlot].pTable = 0;
        pApi->aList[iSlot].pList = 0;
    }
    pApi->aList[iSlot].iCallback = 0;
    pApi->aList[iSlot].iCallbackArg = 0;
}

// FUNCTION: 0x00216460 _LobbyApiGetRecord
// the part of the api record that iTag names (the player's account, persona, room, the server's configuration, ..), or 0
void *LobbyApiGetRecord(LobbyApiT *pApi, int iTag)
{
    if (iTag == 'user' || iTag == 'acct')
    {
        return pApi->aUser;
    }
    if (iTag == 'pers')
    {
        return pApi->Self.aName;
    }
    if (iTag == 'room')
    {
        return pApi->aRoom;
    }
    if (iTag == 'conf')
    {
        return pApi->aConf;
    }
    if (iTag == 'autd')
    {
        return pApi->aAutd;
    }
    if (iTag == 'perd')
    {
        return pApi->aPerd;
    }
    if (iTag == 'self')
    {
        return &pApi->Self;
    }
    if (iTag == 'serv')
    {
        return &pApi->iStats;
    }
    return 0;
}

// FUNCTION: 0x00216500 _LobbyApiRequest
// sends the request iCmd with the fields of pRecord; pCallback gets the answer. Signing in, 'snap' and 'move' get some
// treatment of their own. Returns the request's id, -1 when not connected, -2 without memory
int LobbyApiRequest(LobbyApiT *pApi, int iCmd, const char *pRecord, LobbyApiCallbackT pCallback, void *pUser)
{
    LobbyApiReqT *pReq;
    char aText[0x24];
    char aBuffer[0x200];
    void **pHandle;
    char *pRoom;
    int iChan;
    void *pNode;
    LobbyApiListSlotT *pSlot;

    if (pApi->iState != 'idle' && pApi->iState != 'auth' && pApi->iState != 'acct' && pApi->iState != 'skey')
    {
        return -1;
    }
    pReq = LobbyApiReqNew(pApi, iCmd, pCallback, pUser);
    if (pReq == 0)
    {
        return -2;
    }
    if (iCmd == 'auth' || iCmd == 'acct' || iCmd == 'pass')
    {
        // the version fields, the caller's fields, and the password: enciphered with the server's session key and a '~' in
        // front, or before there is one with the redirector's MASK
        TagFieldCopyStr(aBuffer, sizeof(aBuffer), pApi->aVers);
        TagFieldSetMulti(aBuffer, sizeof(aBuffer), pRecord);
        TagFieldGetString(TagFieldFind(aBuffer, "PASS"), aText + 1, 0x1F, "");
        if (pApi->aKey[0] == 0)
        {
            TagFieldSetCrypt(aBuffer, sizeof(aBuffer), "PASS", pApi->aMask, aText + 1);
            TagFieldSetNumber(aBuffer, sizeof(aBuffer), "MASK", pApi->iSess);
        }
        else
        {
            aText[0] = '~';
            CryptArc4Text(aText + 1, 0x1F, aText + 1, (const unsigned char *)pApi->aKey, 0x10, 0x10);
            TagFieldSetString(aBuffer, sizeof(aBuffer), "PASS", aText);
        }
        pRecord = aBuffer;
    }
    if (iCmd == 'snap')
    {
        iChan = TagFieldGetNumber(TagFieldFind(pRecord, "CHAN"), 0);
        if (iChan >= 6 && iChan <= 9)
        {
            pSlot = &pApi->aList[iChan];
            if (pSlot->pTable != 0)
            {
                while ((pNode = EaTablePop(pSlot->pTable)) != 0)
                {
                    DirtyMemFree(LobbyListRemove(pApi->aList[iChan].pList, (void **)pNode));
                }
            }
        }
        pApi->iSnapChan = 0;
        pApi->iSnapSeq++;
    }
    else if (iCmd == 'move')
    {
        // a move by room name gets the room's IDENT
        if (pApi->aList[0].pTable != 0)
        {
            TagFieldGetString(TagFieldFind(pRecord, "NAME"), aText, sizeof(aText), "");
            if (aText[0] != 0)
            {
                EaTableIterReset(pApi->aList[0].pTable);
                while ((pHandle = (void **)EaTableIterNext(pApi->aList[0].pTable, 0)) != 0)
                {
                    pRoom = (char *)LobbyListRecord(pApi->aList[0].pList, pHandle);
                    if (_stricmp(pRoom + 0x1C, aText) == 0)     // LobbyApiRoomInfoT::aName
                    {
                        TagFieldCopyStr(aBuffer, sizeof(aBuffer), pRecord);
                        TagFieldSetNumber(aBuffer, sizeof(aBuffer), "IDENT", *(int *)pRoom);
                        pRecord = aBuffer;
                        break;
                    }
                }
            }
        }
    }
    ProtoAriesSend(pApi->pProto, iCmd, 0, pRecord, -1);
    return pReq->iId;
}

// reads the record of a game: its settings, COUNT players and NUMPART parts (nobody checks that they fit the arrays of 8 and
// 2). Without SESS the session's name is made of the first two players and WHEN
// FUNCTION: 0x00216810 _LobbyApiGameDecode
void LobbyApiGameDecode(LobbyApiGameT *pGame, const char *pRecord)
{
    char aName[32];
    const char *pSess;
    int i;

    memset(pGame, 0, sizeof(*pGame));
    pGame->iIdent = TagFieldGetNumber(TagFieldFind(pRecord, "IDENT"), -1);
    TagFieldGetString(TagFieldFind(pRecord, "NAME"), pGame->aName, sizeof(pGame->aName), "");
    TagFieldGetString(TagFieldFind(pRecord, "SELF"), pGame->aSelf, sizeof(pGame->aSelf), "");
    TagFieldGetString(TagFieldFind(pRecord, "HOST"), pGame->aHost, sizeof(pGame->aHost), "");
    TagFieldGetString(TagFieldFind(pRecord, "PARAMS"), pGame->aParams, sizeof(pGame->aParams), "");
    pGame->iRoom = TagFieldGetNumber(TagFieldFind(pRecord, "ROOM"), 0);
    pGame->iCustFlags = TagFieldGetNumber(TagFieldFind(pRecord, "CUSTFLAGS"), 0);
    pGame->iSysFlags = TagFieldGetNumber(TagFieldFind(pRecord, "SYSFLAGS"), 0);
    pGame->iCount = TagFieldGetNumber(TagFieldFind(pRecord, "COUNT"), 0);
    pGame->iMinSize = TagFieldGetNumber(TagFieldFind(pRecord, "MINSIZE"), 0);
    pGame->iMaxSize = TagFieldGetNumber(TagFieldFind(pRecord, "MAXSIZE"), 0);
    pGame->iNumPart = TagFieldGetNumber(TagFieldFind(pRecord, "NUMPART"), 0);
    pGame->iSeed = TagFieldGetNumber(TagFieldFind(pRecord, "SEED"), 0);
    pGame->uWhen = TagFieldGetTime(TagFieldFind(pRecord, "WHEN"), 0);
    TagFieldGetString(TagFieldFind(pRecord, "AUTH"), pGame->aAuth, sizeof(pGame->aAuth), "");
    for (i = 0; i < pGame->iCount; i++)
    {
        sprintf(aName, "OPID%d", i);
        pGame->aOpp[i].iId = TagFieldGetNumber(TagFieldFind(pRecord, aName), 0);
        sprintf(aName, "OPPO%d", i);
        TagFieldGetString(TagFieldFind(pRecord, aName), pGame->aOpp[i].aName, sizeof(pGame->aOpp[i].aName), "");
        sprintf(aName, "ADDR%d", i);
        pGame->aOpp[i].uAddr = TagFieldGetAddress(TagFieldFind(pRecord, aName), 0);
        sprintf(aName, "LADDR%d", i);
        pGame->aOpp[i].uLAddr = TagFieldGetAddress(TagFieldFind(pRecord, aName), 0);
        sprintf(aName, "MADDR%d", i);
        TagFieldGetString(TagFieldFind(pRecord, aName), pGame->aOpp[i].aMAddr, sizeof(pGame->aOpp[i].aMAddr), "");
        sprintf(aName, "OPPART%d", i);
        pGame->aOpp[i].iPart = TagFieldGetNumber(TagFieldFind(pRecord, aName), 0);
        sprintf(aName, "OPPARAM%d", i);
        TagFieldGetString(TagFieldFind(pRecord, aName), pGame->aOpp[i].aParam, sizeof(pGame->aOpp[i].aParam), "");
        sprintf(aName, "OPFLAG%d", i);
        pGame->aOpp[i].iFlag = TagFieldGetNumber(TagFieldFind(pRecord, aName), 0);
    }
    for (i = 0; i < pGame->iNumPart; i++)
    {
        sprintf(aName, "PARTSIZE%d", i);
        pGame->aPart[i].iSize = TagFieldGetNumber(TagFieldFind(pRecord, aName), 0);
        sprintf(aName, "PARTPARAMS%d", i);
        TagFieldGetString(TagFieldFind(pRecord, aName), pGame->aPart[i].aParams, sizeof(pGame->aPart[i].aParams), 0);
    }
    pSess = TagFieldFind(pRecord, "SESS");
    if (pSess != 0)
    {
        TagFieldGetString(pSess, pGame->aSess, sizeof(pGame->aSess), "");
        return;
    }
    sprintf(pGame->aSess, "%s-%s-%08x", pGame->aOpp[0].aName, pGame->aOpp[1].aName, pGame->uWhen);
}

// FUNCTION: 0x00216C90 _LobbyApiExpandColor (9-bit RGB, 3 bits each, 0 = white, into R G B 0xFF)
void LobbyApiExpandColor(unsigned char *pRgba, int iColor)
{
    unsigned char uR;
    unsigned char uG;
    unsigned char uB;

    if (iColor == 0)
    {
        iColor = 0x1FF;
    }
    uR = (unsigned char)((iColor >> 6) & 7);
    uG = (unsigned char)((iColor >> 3) & 7);
    uB = (unsigned char)(iColor & 7);
    pRgba[0] = (unsigned char)((((uR << 3) | uR) << 2) | (uR >> 1));
    pRgba[1] = (unsigned char)((((uG << 3) | uG) << 2) | (uG >> 1));
    pRgba[2] = (unsigned char)((((uB << 3) | uB) << 2) | (uB >> 1));
    pRgba[3] = 0xFF;
}

// FUNCTION: 0x00216CF0 _LobbyApiOnceHandler (the handler LobbyApiOnce registers: calls once, then unregisters)
void LobbyApiOnceHandler(LobbyApiT *pApi, LobbyApiEventT *pEvent, LobbyApiReqT *pOnce)
{
    int i;

    pOnce->pCallback(pApi, pEvent, pOnce->pUser);
    i = pOnce->iId & ~0x1000;
    if (i >= 0 && i < 32 && pApi->aHandler[i].iCmd != -1)
    {
        pApi->aHandler[i].iCmd = -1;
    }
    DirtyMemFree(pOnce);
}

// FUNCTION: 0x00216D50 _LobbyApiOnce
// adds a handler for events of kind iKind that is called once; returns its id, < 0 = failed. The two tests of pOnce must stay
// apart
int LobbyApiOnce(LobbyApiT *pApi, int iKind, LobbyApiCallbackT pCallback, void *pUser)
{
    LobbyApiReqT *pOnce;

    pOnce = (LobbyApiReqT *)DirtyMemAlloc(sizeof(*pOnce));
    if (pOnce != 0)
    {
        memset(pOnce, 0, sizeof(*pOnce));
        pOnce->pCallback = pCallback;
        pOnce->iCmd = 'once';
        pOnce->pUser = pUser;
    }
    if (pOnce == 0)
    {
        return -1;
    }
    pOnce->iId = LobbyApiSetHandler(pApi, iKind, (void *)LobbyApiOnceHandler, pOnce);
    return pOnce->iId;
}

// FUNCTION: 0x00216DB0 _LobbyApiCancelOnce
// A mistake of the original: the id is checked against 0..5 and the record freed is &aHandler[id & 0x1000].pUser, so a
// real handler id (| 0x1000) gives 0
static int LobbyApiCancelOnce(LobbyApiT *pApi, int iId)
{
    void *pOnce;
    int i;

    if (iId < 0 || iId >= 6)
    {
        return 0;
    }
    pOnce = &pApi->aHandler[iId & 0x1000].pUser;
    i = iId & ~0x1000;
    if (i >= 0 && i < 32 && pApi->aHandler[i].iCmd != -1)
    {
        pApi->aHandler[i].iCmd = -1;
    }
    DirtyMemFree(pOnce);
    return 1;
}

// pVers is sent to the redirector ('@dir') and when signing in ('auth', 'acct', 'pass'): a version text (becomes VERS=..) or a
// whole record
// FUNCTION: 0x00216E10 _LobbyApiCreate
LobbyApiT *LobbyApiCreate(const char *pVers, int iArg2, int iArg3)
{
    LobbyApiT *pApi;
    int i;

    pApi = (LobbyApiT *)DirtyMemAlloc(sizeof(*pApi));
    if (pApi != 0)
    {
        memset(pApi, 0, sizeof(*pApi));
        if (pVers != 0)
        {
            if (strchr(pVers, '=') != 0)
            {
                TagFieldCopyStr(pApi->aVers, sizeof(pApi->aVers), pVers);
            }
            else
            {
                TagFieldSetString(pApi->aVers, sizeof(pApi->aVers), "VERS", pVers);
            }
        }
        pApi->pProto = ProtoAriesCreate(0x8000);
        pApi->pPing = PingManagerCreate(0x100);
        pApi->iCreate1290 = iArg2;
        pApi->iCreate1294 = iArg3;
        pApi->iConnectTimeout = 120000;
        pApi->iIdleTimeout = 60000;
        pApi->iRequestTimeout = 30000;
        for (i = 0; i < 32; i++)
        {
            pApi->aHandler[i].iCmd = -1;
        }
        LobbyApiDisconnect(pApi, 0);
        pApi->uServerTime = TagFieldGetTime(0, 0);
    }
    return pApi;
}

// FUNCTION: 0x00216EF0 _LobbyApiDestroy
void LobbyApiDestroy(LobbyApiT *pApi)
{
    int i;

    LobbyApiDisconnect(pApi, 'term');
    for (i = 0; i < 16; i++)
    {
        if (pApi->aList[i].pTable != 0)
        {
            EaTableDestroy(pApi->aList[i].pTable);
            LobbyListDestroy(pApi->aList[i].pList);
        }
    }
    PingManagerDestroy(pApi->pPing);
    ProtoAriesDestroy(pApi->pProto);
    DirtyMemFree(pApi);
}

// FUNCTION: 0x00216F50 _LobbyApiConnect
// starts connecting by way of the redirector pName : iPort, which names the lobby server; LobbyApiUpdate does the rest.
// pCallback gets the first connection event ('conn' or 'disc'). iTimeout: ms to reach the redirector in; from then on each
// packet, the first of them the one that says "connected", gives another iIdleTimeout.
// The loop that empties the list must test it twice in each pass
int LobbyApiConnect(LobbyApiT *pApi, const char *pName, int iPort, LobbyApiCallbackT pCallback, void *pUser, int iTimeout)
{
    LobbyApiReqT *pReq;
    int iResult = 0;

    pApi->iPort = iPort;
    pApi->iRedirPort = iPort;
    pApi->uServAddr = 0;
    pApi->iConnectTimeout = iTimeout;
    do
    {
        pReq = pApi->pReqList;
        if (pApi->pReqList != 0)
        {
            pApi->pReqList = pReq->pNext;
            DirtyMemFree(pReq);
        }
    } while (pApi->pReqList != 0);
    pApi->iSnapSeq = 0;
    pApi->uPingTime = 0;
    pApi->iPingResult = -1;
    pApi->iPingTries = 0;
    if (pCallback != 0)
    {
        iResult = LobbyApiOnce(pApi, 3, pCallback, pUser);
        if (iResult < 0)
        {
            return iResult;
        }
    }
    strncpy(pApi->aHostName, pName, sizeof(pApi->aHostName));
    pApi->aHostName[sizeof(pApi->aHostName) - 1] = 0;
    pApi->iState = 'init';
    return iResult;
}

// drops the callback of the request iId; returns 1 if it was still open. A mistake of the original: every number with the bit
// 0x1000 is taken for a handler's id, so also every request id with that bit, from 0x1000 on, and the -1 that should mean all
// FUNCTION: 0x00217010 _LobbyApiCancel (a request id: its callback is dropped, -1 = all; a handler id: LobbyApiCancelOnce)
int LobbyApiCancel(LobbyApiT *pApi, int iId)
{
    LobbyApiReqT **ppLink;
    int iResult = 0;

    if (iId & 0x1000)
    {
        return LobbyApiCancelOnce(pApi, iId);
    }
    for (ppLink = &pApi->pReqList; *ppLink != 0; ppLink = &(*ppLink)->pNext)
    {
        if ((*ppLink)->iId == iId || iId == -1)
        {
            (*ppLink)->pCallback = 0;
            iResult = 1;
        }
    }
    return iResult;
}

// reads the record of a user ('+usr', '+who'). Without MA the address text is made of the 8 bytes from uAddr on
// FUNCTION: 0x00217070 _LobbyApiUserDecode
void LobbyApiUserDecode(LobbyApiUserT *pUser, const char *pRecord)
{
    int i;

    memset(pUser, 0, sizeof(*pUser));
    pUser->iIdent = TagFieldGetNumber(TagFieldFind(pRecord, "I"), 0);
    TagFieldGetString(TagFieldFind(pRecord, "N"), pUser->aName, sizeof(pUser->aName), "");
    pUser->iFlags = TagFieldGetFlags(TagFieldFind(pRecord, "F"), 0);
    pUser->uAddr = TagFieldGetAddress(TagFieldFind(pRecord, "A"), 0);
    TagFieldGetString(TagFieldFind(pRecord, "P"), pUser->aPing, sizeof(pUser->aPing), "");
    TagFieldGetString(TagFieldFind(pRecord, "S"), pUser->aStats, sizeof(pUser->aStats), "");
    TagFieldGetString(TagFieldFind(pRecord, "X"), pUser->aExtra, sizeof(pUser->aExtra), "");
    pUser->iG = TagFieldGetNumber(TagFieldFind(pRecord, "G"), 0);
    pUser->iAttr = TagFieldGetFlags(TagFieldFind(pRecord, "AT"), 0);
    LobbyApiExpandColor(pUser->aColor, TagFieldGetNumber(TagFieldFind(pRecord, "CL"), 0));
    pUser->iLevel = TagFieldGetNumber(TagFieldFind(pRecord, "LV"), 0);
    pUser->iMode = TagFieldGetNumber(TagFieldFind(pRecord, "MD"), 0);
    pUser->iWT = TagFieldGetNumber(TagFieldFind(pRecord, "WT"), -1);
    pUser->iWI = TagFieldGetNumber(TagFieldFind(pRecord, "WI"), -1);
    pUser->iRank = TagFieldGetNumber(TagFieldFind(pRecord, "R"), 0);
    for (i = 0; i < 4; i++)
    {
        TagFieldGetListItem(TagFieldFind(pRecord, "US"), pUser->aUS[i], sizeof(pUser->aUS[i]), "", i, ',');
        if (pUser->aUS[i][0] == 0)
        {
            break;
        }
    }
    pUser->iHW = TagFieldGetNumber(TagFieldFind(pRecord, "HW"), 0);
    pUser->iRP = TagFieldGetNumber(TagFieldFind(pRecord, "RP"), 0);
    sprintf(pUser->aRP, "%03d", pUser->iRP);
    TagFieldGetString(TagFieldFind(pRecord, "MA"), pUser->aMAddr, sizeof(pUser->aMAddr), "");
    pUser->uLAddr = TagFieldGetAddress(TagFieldFind(pRecord, "LA"), 0);
    if (pUser->aMAddr[0] == 0)
    {
        BuddyHexFormat(pUser->aMAddr, (const unsigned __int64 *)&pUser->uAddr);
    }
}

// FUNCTION: 0x00217360 _LobbyApiUpdate
// The lobby's message pump (docs/research/game-architecture.md "EA online SDK"): connection state machine
// ('init' -> 'rdir' redirector -> 'conn' lobby server -> 'skey' -> 'idle'), timeouts and the server clock, then
// every queued ProtoAries packet: matched to the oldest pending request, offered to the handlers, then decoded by
// kind into the api record and the list slots. The local bSnap must stay.
void LobbyApiUpdate(LobbyApiT *pApi)
{
    ProtoAriesT *pProto;
    int bSnap;
    char *pData;
    int iKind;
    void **pHandle;
    int iType;
    LobbyApiEventT Event;
    int iTime;
    void *pOld;
    char aName[0x24];
    char aBuffer[0x100];
    LobbyApiReqT Req;
    char aText[0x200];
    int iLen;
    int bSecure;
    const char *pName;
    int i;

    pProto = pApi->pProto;
    if (pProto == 0)
    {
        return;
    }
    if (pApi->iState == 'init')
    {
        // connect to the redirector; a leading '*' asks for the secure port (+1)
        bSecure = (pApi->aHostName[0] == '*');
        pName = bSecure ? &pApi->aHostName[1] : pApi->aHostName;
        ProtoAriesDisconnect(pProto);
        if (bSecure && ProtoAriesStatus(pApi->pProto, 'cryp') == 0)
        {
            ProtoAriesConnect(pApi->pProto, pName, 0, pApi->iRedirPort + 1);
            ProtoAriesSecure(pApi->pProto, 1);
        }
        else
        {
            ProtoAriesConnect(pApi->pProto, pName, 0, pApi->iRedirPort);
        }
        pApi->iState = 'rdir';
        pApi->iDeadline = NetTick(pApi->pProto) + pApi->iConnectTimeout;
    }
    iTime = NetTick(pApi->pProto);
    if (pApi->iState != 'offl')
    {
        // a gap of more than 5 seconds between two updates moves the deadline out. Too late, or no answer to the oldest request
        // for 30 seconds: disconnected
        if (pApi->iLastTick != 0 && iTime - pApi->iLastTick > 5000)
        {
            pApi->iDeadline += iTime - pApi->iLastTick;
        }
        if (pApi->iDeadline - iTime < 0)
        {
            LobbyApiDisconnect(pApi, 'time');
        }
        if (pApi->pReqList != 0 && iTime - pApi->pReqList->iTime > pApi->iRequestTimeout)
        {
            LobbyApiDisconnect(pApi, 'time');
        }
    }
    pApi->iLastTick = iTime;
    // the server clock (seconds)
    if (pApi->uClockTick == 0)
    {
        pApi->uClockTick = iTime;
    }
    pApi->uClockMs += iTime - pApi->uClockTick;
    pApi->uClockTick = iTime;
    pApi->uServerTime += pApi->uClockMs / 1000;
    pApi->uClockMs %= 1000;
    if (pApi->iState == 'term' || pApi->iState == 'offl')
    {
        return;
    }
    LobbyApiUpdatePing(pApi);
    // each packet: iKind = what it is, iType = 0 or the 4cc of an error ('new0' + n in the answer to 'news' number n).
    // (-1, -1) = connected, (-1, 0xFEFEFEFE) = connection lost
    while ((iLen = ProtoAriesPeek(pApi->pProto, (unsigned int *)&iKind, (unsigned int *)&iType, &pData)) >= 0)
    {
        pApi->iDeadline = pApi->iIdleTimeout + iTime;
        if (iKind == '~png')
        {
            // server ping: echoed, with our last ping result as TIME; REF sets the server clock
            if (pApi->iPingResult != -1)
            {
                TagFieldCopyStr(aBuffer, sizeof(aBuffer), pData);
                TagFieldSetNumber(aBuffer, sizeof(aBuffer), "TIME", pApi->iPingResult);
                pData = aBuffer;
                iLen = -1;
            }
            pApi->uServerTime = TagFieldGetTime(TagFieldFind(pData, "REF"), 0);
            pApi->uClockTick = 0;
            pApi->uClockMs = 0;
            iType = 0;
            ProtoAriesSend(pApi->pProto, iKind, 0, pData, iLen);
        }
        else
        {
            LobbyApiReqPop(pApi, iKind, &Req);
            Event.iId = Req.iId;
            Event.iKind = 0;
            Event.iCmd = iKind;
            Event.iArg = iType;
            Event.pData = pData;
            LobbyApiDispatch(pApi, &Event);
            if (Req.pCallback != 0)
            {
                Req.pCallback(pApi, &Event, Req.pUser);
            }
            if (pApi->iState == 'rdir')
            {
                // the redirector: '@tic' = key and ticket for enciphered packets, '@dir' = where the lobby server is
                if (iKind == -1 && iType == -1)
                {
                    TagFieldCopyStr(aBuffer, sizeof(aBuffer), pApi->aVers);
                    ProtoAriesSend(pApi->pProto, '@tic', 0, "RC4+MD5-V2", -1);
                    ProtoAriesSend(pApi->pProto, '@dir', 0, aBuffer, -1);
                }
                if (iKind == '@tic')
                {
                    ProtoAriesSetKey(pApi->pProto, pData, iLen);
                }
                if (iKind == '@dir')
                {
                    pApi->uLocalAddr = ProtoAriesStatus(pApi->pProto, 'ladr');
                    if (TagFieldFind(pData, "DIRECT") == 0)
                    {
                        pApi->uServAddr = TagFieldGetAddress(TagFieldFind(pData, "ADDR"), 0);
                        pApi->iPort = TagFieldGetNumber(TagFieldFind(pData, "PORT"), 0);
                    }
                    pApi->iSess = TagFieldGetNumber(TagFieldFind(pData, "SESS"), 0);
                    TagFieldGetString(TagFieldFind(pData, "MASK"), pApi->aMask, sizeof(pApi->aMask), "");
                    ProtoAriesDisconnect(pApi->pProto);
                    if (pApi->uServAddr != 0)
                    {
                        pApi->iState = 'conn';
                        LobbyApiPingStart(pApi);
                        ProtoAriesConnect(pApi->pProto, 0, pApi->uServAddr, pApi->iPort);
                        break;
                    }
                    // no server: the redirector says why (DOWN)
                    TagFieldGetString(TagFieldFind(pData, "DOWN"), aBuffer, sizeof(aBuffer), "");
                    Event.iId = 0;
                    Event.iKind = 3;
                    Event.iCmd = 'disc';
                    Event.iArg = 'down';
                    Event.pData = aBuffer;
                    LobbyApiDispatch(pApi, &Event);
                }
                if (iKind == -1 && iType == (int)0xFEFEFEFE && ProtoAriesStatus(pApi->pProto, 'cryp') != 0)
                {
                    // lost while enciphered: drop the old ticket and start over
                    ProtoAriesSetKey(pApi->pProto, 0, 0);
                    pApi->iState = 'init';
                    return;
                }
                iKind = 0;
            }
            else if (iKind == -1 && iType == -1)
            {
                // connected to the lobby server: sends our address, asks for the session key and for the configuration (news 7)
                int iPort = ProtoAriesStatus(pApi->pProto, 'lprt');

                aBuffer[0] = 0;
                TagFieldSetAddress(aBuffer, sizeof(aBuffer), "ADDR", pApi->uLocalAddr);
                TagFieldSetNumber(aBuffer, sizeof(aBuffer), "PORT", iPort);
                ProtoAriesSend(pApi->pProto, 'addr', 0, aBuffer, -1);
                aBuffer[0] = 0;
                TagFieldSetHex(aBuffer, sizeof(aBuffer), "SKEY", "Public Key", 10);
                ProtoAriesSend(pApi->pProto, 'skey', 0, aBuffer, -1);
                pApi->iMore = 1;
                pApi->iState = 'skey';
                iKind = 'conn';
                iType = 0;
                if (LobbyApiReqNew(pApi, 'news', (LobbyApiCallbackT)LobbyApiConfigCb, 0) != 0)
                {
                    ProtoAriesSend(pApi->pProto, 'news', 0, "NAME=7", -1);
                }
            }
            if (pApi->iState == 'skey' && (iKind == 'skey' || iKind == 'sele') && iType == 0)
            {
                if (iKind == 'skey')
                {
                    TagFieldGetHex(TagFieldFind(pData, "SKEY"), pApi->aKey, sizeof(pApi->aKey));
                }
                pApi->iState = 'idle';
                iKind = 'conn';
                iType = 0;
                pApi->uPingTime = iTime;
            }
            if (iKind == -1 && iType == (int)0xFEFEFEFE && pApi->iState != 'conn')
            {
                LobbyApiDisconnect(pApi, 'serv');
            }
            if (iType == 'auth')
            {
                LobbyApiDisconnect(pApi, 'auth');
            }
            if (iKind == 'auth' && iType == 0)
            {
                pApi->iState = 'auth';
                TagFieldGetString(TagFieldFind(pData, "NAME"), pApi->aUser, sizeof(pApi->aUser), "");
                pApi->uAddr = TagFieldGetAddress(TagFieldFind(pData, "ADDR"), 0);
            }
            if (iKind == 'acct' && iType == 0)
            {
                pApi->iState = iKind;
            }
            bSnap = (iKind == 'snap' && --pApi->iSnapSeq == 0 && iType == 0);
            if (bSnap)
            {
                pApi->iSnapChan = TagFieldGetNumber(TagFieldFind(pData, "CHAN"), 0);
            }
            if (iKind == 'auth')
            {
                TagFieldCopyStr(pApi->aAutd, sizeof(pApi->aAutd), pData);
            }
            if (iKind == 'pers')
            {
                TagFieldCopyStr(pApi->aPerd, sizeof(pApi->aPerd), pData);
            }
            if (iKind == 'sele' && iType == 0)
            {
                pApi->iMore = TagFieldGetNumber(TagFieldFind(pData, "MORE"), 0);
                pApi->iSlots = TagFieldGetNumber(TagFieldFind(pData, "SLOTS"), 0);
                if (TagFieldGetNumber(TagFieldFind(pData, "STATS"), 0) == 0)
                {
                    pApi->iStatsValid = 0;
                    pApi->iStats = 0;
                }
                else
                {
                    if (pApi->iStats == 0)
                    {
                        pApi->iStatsValid = 0;
                    }
                    pApi->iStats = 1;
                }
            }
            if (iKind == 'pers' && iType == 0)
            {
                TagFieldGetString(TagFieldFind(pData, "PERS"), pApi->Self.aName, sizeof(pApi->Self.aName), "");
                pApi->uPingTime = iTime;
            }
            if (iKind == '+ses')
            {
                // a game starts: its record, which the game keeps (LobbyPlayCallback)
                Event.iId = 0;
                Event.iKind = 4;
                Event.iCmd = 'play';
                Event.iArg = 0;
                Event.pData = pData;
                LobbyApiDispatch(pApi, &Event);
            }
            if (iKind == '+mgm')
            {
                // probably the game we are in ('sele' asks for it with MYGAME); Burnout does not listen to 'game'
                Event.iId = 0;
                Event.iKind = 4;
                Event.iCmd = 'game';
                Event.iArg = 0;
                Event.pData = pData;
                LobbyApiDispatch(pApi, &Event);
            }
            if (iKind == '+msg')
            {
                // chat: F bit 2 = broadcast, bit 16 = private
                Event.iId = 0;
                Event.iKind = 1;
                Event.iCmd = 'chat';
                Event.iArg = 0;
                Event.pData = pData;
                Event.iArg = TagFieldGetFlags(TagFieldFind(pData, "F"), 0);
                if (Event.iArg & 4)
                {
                    Event.iCmd = 'cast';
                }
                if (Event.iArg & 0x10000)
                {
                    Event.iCmd = 'priv';
                }
                LobbyApiDispatch(pApi, &Event);
            }
            if (iKind == '+who')
            {
                // our own user record; RI / RT = the room we are in
                int iRoom;
                int iCount;

                LobbyApiUserDecode(&pApi->Self, pData);
                TagFieldGetStruct(TagFieldFind(pData, "C"), pApi->aRoomC, sizeof(pApi->aRoomC), "l*");
                iRoom = TagFieldGetNumber(TagFieldFind(pData, "RI"), 0);
                iCount = TagFieldGetNumber(TagFieldFind(pData, "RT"), 0);
                Event.iId = 0;
                Event.iKind = 4;
                Event.iCmd = 'user';
                Event.iArg = 0;
                Event.pData = pData;
                LobbyApiDispatch(pApi, &Event);
                if (iRoom != pApi->iRoomId)
                {
                    TagFieldGetString(TagFieldFind(pData, "RM"), aName, sizeof(aName), "");
                    LobbyApiMoved(pApi, iRoom, iCount, aName, TagFieldGetFlags(TagFieldFind(pData, "RF"), 0));
                }
            }
            if (iKind == '+rom' && pApi->aList[0].pTable != 0)
            {
                // a room of the room list: added / updated, or removed (no N). A ping that begins with a digit, a measured one, is
                // kept, but nothing measures the pings of rooms: those of the server read "~%dms" or "---"
                int iIdent = TagFieldGetNumber(TagFieldFind(pData, "I"), -1);

                if (iIdent >= 0)
                {
                    if (TagFieldFind(pData, "N") != 0)
                    {
                        LobbyApiRoomInfoT *pRoom;
                        LobbyApiRoomInfoT *pPrev;
                        char *pPing;
                        int iPing;

                        pRoom = (LobbyApiRoomInfoT *)DirtyMemAlloc(sizeof(*pRoom));
                        memset(pRoom, 0, sizeof(*pRoom));
                        pRoom->iIdent = iIdent;
                        TagFieldGetString(TagFieldFind(pData, "N"), pRoom->aName, sizeof(pRoom->aName), "");
                        TagFieldGetString(TagFieldFind(pData, "H"), pRoom->aHost, sizeof(pRoom->aHost), "");
                        TagFieldGetString(TagFieldFind(pData, "D"), pRoom->aDesc, sizeof(pRoom->aDesc), "");
                        pRoom->iFlags = TagFieldGetFlags(TagFieldFind(pData, "F"), -1);
                        pRoom->uAddr = TagFieldGetAddress(TagFieldFind(pData, "A"), 0);
                        pRoom->iCount = TagFieldGetNumber(TagFieldFind(pData, "T"), 0);
                        pRoom->iL = TagFieldGetNumber(TagFieldFind(pData, "L"), 0);
                        sprintf(pRoom->aCount, "%d", pRoom->iCount);
                        strcpy(pRoom->aOpen, (pRoom->iFlags & 0x10000) ? "No" : "Yes");
                        TagFieldGetStruct(TagFieldFind(pData, "C"), pRoom->aC, sizeof(pRoom->aC), "l*");
                        pPing = pRoom->aPing;
                        *pPing = 0;
                        iPing = TagFieldGetNumber(TagFieldFind(pData, "P"), -1);
                        if (iPing == 0)
                        {
                            strcpy(pPing, "---");
                        }
                        else if (iPing > 0)
                        {
                            sprintf(pPing, "~%dms", iPing);
                        }
                        pHandle = (void **)EaTableFindInt(pApi->aList[0].pTable, pRoom->iIdent);
                        if (pHandle != 0)
                        {
                            pPrev = (LobbyApiRoomInfoT *)LobbyListRecord(pApi->aList[0].pList, pHandle);
                            if (pPrev != 0 && pPrev->aPing[0] >= '0' && pPrev->aPing[0] <= '9')
                            {
                                strcpy(pRoom->aPing, pPrev->aPing);
                            }
                            DirtyMemFree(pPrev);
                            LobbyListNotify(pApi->aList[0].pList, (int *)pHandle, (int)pRoom);
                        }
                        else
                        {
                            EaTableInsertInt(pApi->aList[0].pTable, pRoom->iIdent, LobbyListAdd(pApi->aList[0].pList, pRoom));
                        }
                    }
                    else
                    {
                        void **pGone = (void **)EaTableFindInt(pApi->aList[0].pTable, iIdent);

                        if (pGone != 0)
                        {
                            EaTableRemoveInt(pApi->aList[0].pTable, iIdent);
                            DirtyMemFree(LobbyListRemove(pApi->aList[0].pList, pGone));
                        }
                    }
                }
            }
            if (iKind == '+pop' && pApi->aList[0].pTable != 0)
            {
                // room populations: Z = "room,count,room,count..."
                char *p;
                int iRoom;
                int iCount;
                LobbyApiRoomInfoT *pRoom;

                TagFieldGetString(TagFieldFind(pData, "Z"), aText, sizeof(aText), "");
                p = aText;
                if (*p != 0)
                {
                    do
                    {
                        iRoom = 0;
                        while (*p >= '0' && *p <= '9')
                        {
                            iRoom = iRoom * 10 + (*p++ & 15);
                        }
                        if (iRoom == 0)
                        {
                            break;
                        }
                        if (*p != 0)
                        {
                            p++;
                        }
                        iCount = 0;
                        while (*p >= '0' && *p <= '9')
                        {
                            iCount = iCount * 10 + (*p++ & 15);
                        }
                        if (*p != 0)
                        {
                            p++;
                        }
                        if (iRoom != pApi->iRoomId && pApi->aList[0].pTable != 0)
                        {
                            pHandle = (void **)EaTableFindInt(pApi->aList[0].pTable, iRoom);
                            if (pHandle != 0)
                            {
                                pRoom = (LobbyApiRoomInfoT *)LobbyListRecord(pApi->aList[0].pList, pHandle);
                                if (pRoom != 0 && iCount != pRoom->iCount)
                                {
                                    pRoom->iCount = iCount;
                                    sprintf(pRoom->aCount, "%d", iCount);
                                    LobbyListNotify(pApi->aList[0].pList, (int *)pHandle, (int)pRoom);
                                }
                            }
                        }
                    } while (*p != 0);
                }
            }
            if (iKind == '+usr' && pApi->aList[1].pTable != 0)
            {
                // a user of our room: added / updated (F bit 21 = ourselves), or removed (no N)
                int iIdent = TagFieldGetNumber(TagFieldFind(pData, "I"), -1);

                if (iIdent >= 0)
                {
                    if (TagFieldFind(pData, "N") != 0)
                    {
                        LobbyApiUserT *pUser;

                        pUser = (LobbyApiUserT *)DirtyMemAlloc(sizeof(*pUser));
                        memset(pUser, 0, sizeof(*pUser));
                        LobbyApiUserDecode(pUser, pData);
                        pHandle = (void **)EaTableFindInt(pApi->aList[1].pTable, pUser->iIdent);
                        if (pHandle != 0)
                        {
                            pOld = LobbyListRecord(pApi->aList[1].pList, pHandle);
                            *(LobbyApiUserT *)pOld = *pUser;
                            LobbyListNotify(pApi->aList[1].pList, (int *)pHandle, (int)pOld);
                            DirtyMemFree(pUser);
                            pUser = (LobbyApiUserT *)pOld;
                        }
                        else
                        {
                            EaTableInsertInt(pApi->aList[1].pTable, pUser->iIdent, LobbyListAdd(pApi->aList[1].pList, pUser));
                        }
                        if (pUser->iFlags & 0x200000)
                        {
                            pApi->Self = *pUser;
                        }
                    }
                    else
                    {
                        void **pGone = (void **)EaTableFindInt(pApi->aList[1].pTable, iIdent);

                        if (pGone != 0)
                        {
                            EaTableRemoveInt(pApi->aList[1].pTable, iIdent);
                            DirtyMemFree(LobbyListRemove(pApi->aList[1].pList, pGone));
                        }
                    }
                    LobbyApiSetRoomCount(pApi, pApi->iRoomId, TagFieldGetNumber(TagFieldFind(pData, "T"), 0));
                }
            }
            if (iKind == '+uss')
            {
                // a row of list slot 10, keyed by name
                LobbyApiUserSetT *pServ = (LobbyApiUserSetT *)DirtyMemAlloc(sizeof(LobbyApiUserSetT));

                LobbyApiUserSetDecode(pServ, pData);
                if (pApi->aList[10].pTable != 0)
                {
                    pHandle = (void **)EaTableFind(pApi->aList[10].pTable, pServ->aName);
                    if (pHandle == 0)
                    {
                        EaTableInsert(pApi->aList[10].pTable, pServ->aName, LobbyListAdd(pApi->aList[10].pList, pServ));
                    }
                    else
                    {
                        pOld = LobbyListRecord(pApi->aList[10].pList, pHandle);
                        *(LobbyApiUserSetT *)pOld = *pServ;
                        LobbyListNotify(pApi->aList[10].pList, (int *)pHandle, (int)pOld);
                        DirtyMemFree(pServ);
                    }
                }
            }
            if (iKind == '+ust')
            {
                // one of our four user sets ('uset'), probably, by its number I (a free row if new; cleared when N is missing)
                int iIdent = TagFieldGetNumber(TagFieldFind(pData, "I"), 0);

                if (TagFieldFind(pData, "N") != 0)
                {
                    int iSlot = -1;

                    for (i = 0; i < 4; i++)
                    {
                        if (pApi->aUserSet[i].iIdent == 0)
                        {
                            iSlot = i;
                        }
                        if (pApi->aUserSet[i].iIdent == iIdent)
                        {
                            iSlot = i;
                            break;
                        }
                    }
                    if (iSlot != -1)
                    {
                        LobbyApiUserSetDecode(&pApi->aUserSet[iSlot], pData);
                    }
                }
                else
                {
                    for (i = 0; i < 4; i++)
                    {
                        if (pApi->aUserSet[i].iIdent == iIdent)
                        {
                            memset(&pApi->aUserSet[i], 0, sizeof(pApi->aUserSet[i]));
                            break;
                        }
                    }
                }
                Event.iId = 0;
                Event.iKind = 4;
                Event.iCmd = 'uset';
                Event.iArg = 0;
                Event.pData = pData;
                for (i = 0; i < 32; i++)
                {
                    if (pApi->aHandler[i].iCmd == Event.iKind)
                    {
                        ((LobbyApiCallbackT)pApi->aHandler[i].pCallback)(pApi, &Event, pApi->aHandler[i].pUser);
                    }
                }
            }
            if (iKind == '+usm')
            {
                // a member of user set S (0..3), a row of list slot 11 + S; no N = removed. The row: his number, his name (16
                // bytes), F and G as in LobbyApiUserT
                int iSlot = TagFieldGetNumber(TagFieldFind(pData, "S"), -1);

                if (iSlot >= 0 && iSlot < 4 && pApi->aList[11 + iSlot].pTable != 0)
                {
                    int iIdent = TagFieldGetNumber(TagFieldFind(pData, "I"), 0);
                    LobbyApiListSlotT *pSlot = &pApi->aList[11 + iSlot];

                    if (TagFieldFind(pData, "N") != 0)
                    {
                        int *pRow = (int *)DirtyMemAlloc(0x1C);

                        memset(pRow, 0, 0x1C);
                        pRow[0] = iIdent;
                        TagFieldGetString(TagFieldFind(pData, "N"), (char *)&pRow[1], 0x10, "");
                        pRow[5] = TagFieldGetFlags(TagFieldFind(pData, "F"), 0);
                        pRow[6] = TagFieldGetNumber(TagFieldFind(pData, "G"), 0);
                        pHandle = (void **)EaTableFindInt(pSlot->pTable, pRow[0]);
                        if (pHandle != 0)
                        {
                            LobbyListT **ppList = &pApi->aList[11 + iSlot].pList;

                            pOld = LobbyListRecord(*ppList, pHandle);
                            memcpy(pOld, pRow, 0x1C);
                            LobbyListNotify(*ppList, (int *)pHandle, (int)pOld);
                            DirtyMemFree(pRow);
                        }
                        else
                        {
                            EaTableInsertInt(pSlot->pTable, pRow[0], LobbyListAdd(pApi->aList[11 + iSlot].pList, pRow));
                        }
                    }
                    else
                    {
                        void **pGone = (void **)EaTableFindInt(pSlot->pTable, iIdent);

                        if (pGone != 0)
                        {
                            EaTableRemoveInt(pSlot->pTable, iIdent);
                            DirtyMemFree(LobbyListRemove(pApi->aList[11 + iSlot].pList, pGone));
                        }
                    }
                }
            }
            if (iKind == '+rnk' && pApi->aList[2].pTable != 0)
            {
                // a rank row (D = -2: the list is cleared; A < 1 removes)
                if (TagFieldGetNumber(TagFieldFind(pData, "D"), 0) == -2)
                {
                    while ((pOld = EaTablePop(pApi->aList[2].pTable)) != 0)
                    {
                        DirtyMemFree(LobbyListRemove(pApi->aList[2].pList, (void **)pOld));
                    }
                }
                else
                {
                    LobbyApiRankT *pRank = (LobbyApiRankT *)DirtyMemAlloc(sizeof(LobbyApiRankT));

                    pRank->iRank = 0;
                    pRank->iFlags = 0;
                    pRank->iValue = TagFieldGetNumber(TagFieldFind(pData, "A"), 0);
                    TagFieldGetString(TagFieldFind(pData, "N"), pRank->aName, sizeof(pRank->aName), "");
                    TagFieldGetString(TagFieldFind(pData, "S"), pRank->aStats, sizeof(pRank->aStats), "");
                    pHandle = (void **)EaTableFind(pApi->aList[2].pTable, pRank->aName);
                    // must be one `&&`, not nested ifs
                    if (pHandle == 0 && pRank->iValue > 0)
                    {
                        EaTableInsert(pApi->aList[2].pTable, pRank->aName, LobbyListAdd(pApi->aList[2].pList, pRank));
                    }
                    else if (pHandle != 0 && pRank->iValue > 0)
                    {
                        pOld = LobbyListRecord(pApi->aList[2].pList, pHandle);
                        *(LobbyApiRankT *)pOld = *pRank;
                        LobbyListNotify(pApi->aList[2].pList, (int *)pHandle, (int)pOld);
                        DirtyMemFree(pRank);
                    }
                    else if (pHandle != 0 && pRank->iValue < 1)
                    {
                        DirtyMemFree(LobbyListRemove(pApi->aList[2].pList, (void **)EaTableRemove(pApi->aList[2].pTable, pRank->aName)));
                        DirtyMemFree(pRank);
                    }
                    else
                    {
                        DirtyMemFree(pRank);
                    }
                }
            }
            if (iKind == '+snp' && pApi->iSnapChan >= 6 && pApi->iSnapChan <= 9 && pApi->aList[pApi->iSnapChan].pTable != 0)
            {
                // a 'snap' (ranking snapshot) row into channel slot iSnapChan
                LobbyApiRankT *pSnap = (LobbyApiRankT *)DirtyMemAlloc(sizeof(LobbyApiRankT));

                pSnap->iRank = TagFieldGetNumber(TagFieldFind(pData, "R"), 0);
                pSnap->iValue = TagFieldGetNumber(TagFieldFind(pData, "P"), 0);
                pSnap->iFlags = 0;
                if (TagFieldGetNumber(TagFieldFind(pData, "O"), 0) != 0)
                {
                    pSnap->iFlags |= 4;
                }
                TagFieldGetString(TagFieldFind(pData, "N"), pSnap->aName, sizeof(pSnap->aName), "");
                TagFieldGetString(TagFieldFind(pData, "S"), pSnap->aStats, sizeof(pSnap->aStats), "");
                if (CryptStrCmpI(pSnap->aName, pApi->Self.aName) == 0)
                {
                    pSnap->iFlags |= 1;
                }
                pHandle = (void **)EaTableFind(pApi->aList[pApi->iSnapChan].pTable, pSnap->aName);
                if (pHandle == 0)
                {
                    EaTableInsert(pApi->aList[pApi->iSnapChan].pTable, pSnap->aName,
                                  LobbyListAdd(pApi->aList[pApi->iSnapChan].pList, pSnap));
                }
                else
                {
                    pOld = LobbyListRecord(pApi->aList[pApi->iSnapChan].pList, pHandle);
                    *(LobbyApiRankT *)pOld = *pSnap;
                    LobbyListNotify(pApi->aList[pApi->iSnapChan].pList, (int *)pHandle, (int)pOld);
                    DirtyMemFree(pSnap);
                }
            }
            if (iKind == '+agm' && pApi->aList[5].pTable != 0)
            {
                // an open game of list slot 5, keyed by IDENT; no NAME = removed
                int iIdent = TagFieldGetNumber(TagFieldFind(pData, "IDENT"), -1);

                if (iIdent >= 0)
                {
                    if (TagFieldFind(pData, "NAME") != 0)
                    {
                        LobbyApiGameT *pGame = (LobbyApiGameT *)DirtyMemAlloc(sizeof(LobbyApiGameT));

                        memset(pGame, 0, sizeof(*pGame));
                        LobbyApiGameDecode(pGame, pData);
                        pHandle = (void **)EaTableFindInt(pApi->aList[5].pTable, iIdent);
                        if (pHandle != 0)
                        {
                            pOld = LobbyListRecord(pApi->aList[5].pList, pHandle);
                            *(LobbyApiGameT *)pOld = *pGame;
                            LobbyListNotify(pApi->aList[5].pList, (int *)pHandle, (int)pOld);
                            DirtyMemFree(pGame);
                        }
                        else
                        {
                            EaTableInsertInt(pApi->aList[5].pTable, iIdent, LobbyListAdd(pApi->aList[5].pList, pGame));
                        }
                    }
                    else
                    {
                        void **pGone = (void **)EaTableFindInt(pApi->aList[5].pTable, iIdent);

                        if (pGone != 0)
                        {
                            EaTableRemoveInt(pApi->aList[5].pTable, iIdent);
                            DirtyMemFree(LobbyListRemove(pApi->aList[5].pList, pGone));
                        }
                    }
                }
            }
            if (iKind == '+gam' && pApi->aList[4].pTable != 0)
            {
                // a game of list slot 4, the results of a 'gsea' search; no NAME = removed (by IDENT)
                if (TagFieldFind(pData, "NAME") != 0)
                {
                    LobbyApiGameT *pGame = (LobbyApiGameT *)DirtyMemAlloc(sizeof(LobbyApiGameT));

                    memset(pGame, 0, sizeof(*pGame));
                    LobbyApiGameDecode(pGame, pData);
                    pHandle = (void **)EaTableFindInt(pApi->aList[4].pTable, pGame->iIdent);
                    if (pHandle != 0)
                    {
                        pOld = LobbyListRecord(pApi->aList[4].pList, pHandle);
                        *(LobbyApiGameT *)pOld = *pGame;
                        LobbyListNotify(pApi->aList[4].pList, (int *)pHandle, (int)pOld);
                        DirtyMemFree(pGame);
                    }
                    else
                    {
                        EaTableInsertInt(pApi->aList[4].pTable, pGame->iIdent, LobbyListAdd(pApi->aList[4].pList, pGame));
                    }
                }
                else
                {
                    int iIdent = TagFieldGetNumber(TagFieldFind(pData, "IDENT"), -1);
                    void **pGone = (void **)EaTableFindInt(pApi->aList[4].pTable, iIdent);

                    if (pGone != 0)
                    {
                        EaTableRemoveInt(pApi->aList[4].pTable, iIdent);
                        DirtyMemFree(LobbyListRemove(pApi->aList[4].pList, pGone));
                    }
                }
            }
            if (iKind == '+sst')
            {
                // server statistics, probably how many users and games there are (each field keeps its value when missing)
                pApi->iStatsValid = 1;
                pApi->aServStat[0] = TagFieldGetNumber(TagFieldFind(pData, "UIL"), pApi->aServStat[0]);
                pApi->aServStat[1] = TagFieldGetNumber(TagFieldFind(pData, "UIR"), pApi->aServStat[1]);
                pApi->aServStat[2] = TagFieldGetNumber(TagFieldFind(pData, "UIG"), pApi->aServStat[2]);
                pApi->aServStat[3] = TagFieldGetNumber(TagFieldFind(pData, "GIP"), pApi->aServStat[3]);
                pApi->aServStat[4] = TagFieldGetNumber(TagFieldFind(pData, "GCR"), pApi->aServStat[4]);
                pApi->aServStat[5] = TagFieldGetNumber(TagFieldFind(pData, "GCM"), pApi->aServStat[5]);
                Event.iId = 0;
                Event.iKind = 4;
                Event.iCmd = 'stat';
                Event.iArg = 0;
                Event.pData = pData;
                for (i = 0; i < 32; i++)
                {
                    if (pApi->aHandler[i].iCmd == Event.iKind)
                    {
                        ((LobbyApiCallbackT)pApi->aHandler[i].pCallback)(pApi, &Event, pApi->aHandler[i].pUser);
                    }
                }
            }
            if ((iKind == 'move' || iKind == 'room') && iType == 0)
            {
                // our move / room reply: the room we left (LIDENT / LCOUNT), the one we are in now
                int iLeft = TagFieldGetNumber(TagFieldFind(pData, "LIDENT"), -1);
                int iRoom;
                int iCount;

                if (iLeft >= 0)
                {
                    LobbyApiSetRoomCount(pApi, iLeft, TagFieldGetNumber(TagFieldFind(pData, "LCOUNT"), 0));
                }
                iRoom = TagFieldGetNumber(TagFieldFind(pData, "IDENT"), 0);
                iCount = TagFieldGetNumber(TagFieldFind(pData, "COUNT"), 0);
                if (iRoom != pApi->iRoomId)
                {
                    TagFieldGetString(TagFieldFind(pData, "NAME"), aName, sizeof(aName), "");
                    LobbyApiMoved(pApi, iRoom, iCount, aName, TagFieldGetFlags(TagFieldFind(pData, "FLAGS"), 0));
                }
            }
            if (iKind == '+bud')
            {
                // something about friends, passed on as it is ('budd')
                Event.iId = 0;
                Event.iKind = 4;
                Event.iCmd = 'budd';
                Event.iArg = iType;
                Event.pData = pData;
                for (i = 0; i < 32; i++)
                {
                    if (pApi->aHandler[i].iCmd == Event.iKind)
                    {
                        ((LobbyApiCallbackT)pApi->aHandler[i].pCallback)(pApi, &Event, pApi->aHandler[i].pUser);
                    }
                }
            }
            if ((iKind & 0xFF000000) == ('$' << 24))
            {
                // '$...' kinds go to the kind-4 handlers as they are
                Event.iId = 0;
                Event.iKind = 4;
                Event.iCmd = iKind;
                Event.iArg = iType;
                Event.pData = pData;
                for (i = 0; i < 32; i++)
                {
                    if (pApi->aHandler[i].iCmd == Event.iKind)
                    {
                        ((LobbyApiCallbackT)pApi->aHandler[i].pCallback)(pApi, &Event, pApi->aHandler[i].pUser);
                    }
                }
            }
        }
        ProtoAriesRecv(pApi->pProto, 0, 0, 0, 0);
    }
    LobbyApiListPoll(pApi);
    // the ping of EA's server, every 30 seconds
    if (pApi->uPingTime != 0 && (unsigned int)iTime >= pApi->uPingTime)
    {
        PingManagerPingServer(pApi->pPing, pApi->uServAddr, (int)LobbyApiPingDone, (int)pApi);
        pApi->uPingTime = iTime + 30000;
    }
    Event.iId = 0;
    Event.iKind = 5;
    Event.iCmd = 0;
    Event.iArg = 0;
    Event.pData = 0;
    LobbyApiDispatch(pApi, &Event);
}

}
