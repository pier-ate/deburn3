// EA online SDK: LobbyApi core (create, send, update) (.text 0x215A30-0x219020, config/tu_split_eaonline.csv ea5).
// Non-/GL C compiled as C++ with C linkage (tools/srcsets.py). ea2b: the cdecl entry points that do not depend on
// the register-convention statics of 0x217360.
#include <stdio.h>
#include <string.h>   // memset / memcpy / memcmp / strcmp / strcpy: intrinsics under /O2
#include "eaonline/lobbyapi.h"
#include "eaonline/tagfield.h"

extern "C" {

// EaTable* / EaCacheDestroy (eaonline_221e80.h), ProtoAriesDestroy (protoaries.h), LobbyListSetUser/GetUser
// (lobbylist.h) come in through lobbyapi.h
void DirtyMemFree(void *pMem);                  // 0x1B9050
void *DirtyMemAlloc(int iSize);                 // 0x1B9070
// 0x243210 is NetConnElapsed (netconnxbox.h, a jmp to the tick at 0x1D2238); this module passes it the transport
int ProtoAriesTick(ProtoAriesT *pAries);        // 0x243210
int NetConnElapsed(void);                       // 0x243210
void EaCacheUpdate(EaCacheT *pCache);           // 0x222450 (not done)
int TagFieldMerge(char *pRecord, int iLength, const char *pFields);    // 0x213D40 (copies name=value fields in)
int TagFieldSetCrypt(char *pRecord, int iLength, const char *pName, const char *pKey, const char *pValue); // 0x213B70
void CryptArc4Text(char *pOut, int iLen, const char *pSeed, const char *pKey, int iKeyLen, int iIter); // 0x2229C0
int BuddyHexFormat(char *pDst, const unsigned __int64 *pValue);        // 0x220700
int TagFieldSetAddress(char *pRecord, int iLength, const char *pName, unsigned int uAddr); // 0x213770
int TagFieldGetHex(const char *pData, void *pOut, int iSize);         // 0x2141D0
int TagFieldGetStruct(const char *pData, void *pOut, int iSize, const char *pFormat); // 0x2142B0 ("l*")
int CryptStrCmpI(const char *pA, const char *pB);                      // 0x222E60

// ---- static helpers: register conventions of their own (ea3e) ----

// FUNCTION: 0x00215A30 _LobbyApiReqNew (static: api in EBX)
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
        pReq->iTime = ProtoAriesTick(pApi->pProto);
    }
    return pReq;
}

// FUNCTION: 0x00215AC0 _LobbyApiReqPop (static: cmd in EAX, out in EDX, api in EBX)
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

// FUNCTION: 0x00215B20 _LobbyApiPingTake (static: address in EBX, (char *)-1 = any timed out)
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

// FUNCTION: 0x00215BB0 _LobbyApiSetRoomCount (static: api in EBX, room id in ECX)
static void LobbyApiSetRoomCount(LobbyApiT *pApi, int iRoom, int iCount)
{
    void **pHandle;
    char *pRoom;

    if (pApi->aList[0].pQueue != 0)
    {
        pHandle = (void **)EaTableFindInt(pApi->aList[0].pQueue, iRoom);
        if (pHandle != 0)
        {
            pRoom = (char *)LobbyListFn_21C180(pApi->aList[0].pList, pHandle);
            if (pRoom != 0 && iCount != *(int *)(pRoom + 0x10))
            {
                *(int *)(pRoom + 0x10) = iCount;
                sprintf(pRoom + 0x14, "%d", iCount);
                LobbyListNotify(pApi->aList[0].pList, (int *)pHandle, (int)pRoom);
            }
        }
    }
}

// FUNCTION: 0x00215C20 _LobbyApiDispatch (static: event in EDI)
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

// FUNCTION: 0x00215C60 _LobbyApiListPoll (static: api in EBX)
static void LobbyApiListPoll(LobbyApiT *pApi)
{
    LobbyApiEventT Event;
    LobbyApiListSlotT *pSlot;
    int i;

    for (i = 0; i < 16; i++)
    {
        pSlot = &pApi->aList[i];
        if (pSlot->pQueue != 0 && pSlot->iArg0 != 0 && LobbyListUpdate(pSlot->pList) > 0)
        {
            Event.iId = 0;
            Event.iKind = 2;
            Event.iCmd = i;
            Event.iArg = 0;
            Event.pData = pSlot->pList;
            ((LobbyApiCallbackT)pSlot->iArg0)(pApi, &Event, (void *)pSlot->iArg1);
        }
    }
}

// FUNCTION: 0x00215CD0 _LobbyApiIdle (static: api in ESI): ping timeouts, then one address-cache touch of a slot-1 user
static void LobbyApiIdle(LobbyApiT *pApi)
{
    LobbyApiReqT Req;
    char aRecord[0x200];
    int iTime;
    char *pUser;
    int iPing;

    EaCacheUpdate(pApi->pIdle);
    iTime = ProtoAriesTick(pApi->pProto);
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
    if (pApi->aList[1].pQueue != 0)
    {
        pUser = (char *)LobbyListGet(pApi->aList[1].pList, pApi->iPollIndex);
        if (pUser == 0)
        {
            pApi->iPollIndex = 0;
            pUser = (char *)LobbyListGet(pApi->aList[1].pList, 0);
            if (pUser == 0)
            {
                return;
            }
        }
        iPing = EaCacheTouch(pApi->pIdle, (const EaKeyT *)(pUser + 0x198), 0, 0);
        if (iPing > 0)
        {
            char aText[32];

            sprintf(aText, "%d", iPing);
            if (strcmp(pUser + 0x18, aText) != 0)
            {
                strcpy(pUser + 0x18, aText);
                LobbyListSetMode(pApi->aList[1].pList, 1);
            }
        }
        pApi->iPollIndex++;
    }
}

// FUNCTION: 0x00215EB0 _LobbyApiPingDone (EaCacheStart callback)
void LobbyApiPingDone(int iUnused, int iResult, LobbyApiT *pApi)
{
    if (iResult == 0)
    {
        if (++pApi->iPingTries != 3)
        {
            pApi->uPingTime = NetConnElapsed();
            return;
        }
    }
    else
    {
        pApi->iPingResult = iResult;
        pApi->uPingTime = NetConnElapsed() + 30000;
    }
    pApi->iPingTries = 0;
}

// FUNCTION: 0x00215EF0 _LobbyApiPingStart (static: api in EAX)
static void LobbyApiPingStart(LobbyApiT *pApi)
{
    EaCacheStart(pApi->pIdle, pApi->uServAddr, (int)LobbyApiPingDone, (int)pApi);
}

// FUNCTION: 0x00215F10 _LobbyApiMoved (static: count in EAX, room in ECX, api in EDX): now in room iRoom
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
    if (pApi->aList[1].pQueue != 0)
    {
        while ((pNode = EaTablePop(pApi->aList[1].pQueue)) != 0)
        {
            DirtyMemFree(LobbyListRemove(pApi->aList[1].pList, (void **)pNode));
        }
    }
    if (pApi->aList[5].pQueue != 0)
    {
        while ((pNode = EaTablePop(pApi->aList[5].pQueue)) != 0)
        {
            DirtyMemFree(LobbyListRemove(pApi->aList[5].pList, (void **)pNode));
        }
    }
}

// FUNCTION: 0x00216000 _LobbyApiServDecode (static: out in EAX, record in ESI)
static void LobbyApiServDecode(LobbyApiServT *pServ, const char *pRecord)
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

// FUNCTION: 0x00216120 _LobbyApiOnConnect (kind-3 handler: keeps the 'new7' text, then a 'conn' event)
void LobbyApiOnConnect(LobbyApiT *pApi, LobbyApiEventT *pEvent, void *pUser)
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

// FUNCTION: 0x00216190 _LobbyApiLogout
int LobbyApiLogout(LobbyApiT *pApi, int iCmd)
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
        if (pSlot->pQueue != 0)
        {
            while ((pNode = EaTablePop(pSlot->pQueue)) != 0)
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

// FUNCTION: 0x00216330 _LobbyApiOpenList
LobbyListT *LobbyApiOpenList(LobbyApiT *pApi, int iSlot, int iArg0, int iArg1)
{
    LobbyListT *pList = 0;

    if (iSlot >= 0 && iSlot < 16)
    {
        pApi->aList[iSlot].iArg0 = iArg0;
        pApi->aList[iSlot].iArg1 = iArg1;
        pApi->aList[iSlot].pQueue = EaTableCreate(1000, 2000);
        pApi->aList[iSlot].pList = LobbyListCreate(100, 100, 0);
        LobbyListSetUser(pApi->aList[iSlot].pList, pApi->aList[iSlot].pQueue);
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
        pApi->aList[iSlot].pQueue = 0;
        pApi->aList[iSlot].pList = 0;
    }
    pApi->aList[iSlot].iArg0 = 0;
    pApi->aList[iSlot].iArg1 = 0;
}

// FUNCTION: 0x00216EF0 _LobbyApiDestroy
void LobbyApiDestroy(LobbyApiT *pApi)
{
    int i;

    LobbyApiLogout(pApi, 'term');
    for (i = 0; i < 16; i++)
    {
        if (pApi->aList[i].pQueue != 0)
        {
            EaTableDestroy(pApi->aList[i].pQueue);
            LobbyListDestroy(pApi->aList[i].pList);
        }
    }
    EaCacheDestroy(pApi->pIdle);
    ProtoAriesDestroy(pApi->pProto);
    DirtyMemFree(pApi);
}

// FUNCTION: 0x00216460 _LobbyApiGetRecord
void *LobbyApiGetRecord(LobbyApiT *pApi, int iTag)
{
    if (iTag == 'user' || iTag == 'acct')
    {
        return (char *)pApi + 0xD44;
    }
    if (iTag == 'pers')
    {
        return (char *)pApi + 0xD60;
    }
    if (iTag == 'room')
    {
        return (char *)pApi + 0xF10;
    }
    if (iTag == 'conf')
    {
        return (char *)pApi + 0x540;
    }
    if (iTag == 'autd')
    {
        return (char *)pApi + 0x140;
    }
    if (iTag == 'perd')
    {
        return (char *)pApi + 0x340;
    }
    if (iTag == 'self')
    {
        return (char *)pApi + 0xD58;
    }
    if (iTag == 'serv')
    {
        return (char *)pApi + 0x1598;
    }
    return 0;
}

// FUNCTION: 0x00216500 _LobbyApiRequest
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
        // the version fields, the caller's fields, and the password (ciphered when there is a key)
        TagFieldCopyStr(aBuffer, sizeof(aBuffer), pApi->aVers);
        TagFieldMerge(aBuffer, sizeof(aBuffer), pRecord);
        TagFieldGetString(TagFieldFind(aBuffer, "PASS"), aText + 1, 0x1F, "");
        if (pApi->aKey[0] == 0)
        {
            TagFieldSetCrypt(aBuffer, sizeof(aBuffer), "PASS", pApi->aMask, aText + 1);
            TagFieldSetNumber(aBuffer, sizeof(aBuffer), "MASK", pApi->iSess);
        }
        else
        {
            aText[0] = '~';
            CryptArc4Text(aText + 1, 0x1F, aText + 1, pApi->aKey, 0x10, 0x10);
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
            if (pSlot->pQueue != 0)
            {
                while ((pNode = EaTablePop(pSlot->pQueue)) != 0)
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
        if (pApi->aList[0].pQueue != 0)
        {
            TagFieldGetString(TagFieldFind(pRecord, "NAME"), aText, sizeof(aText), "");
            if (aText[0] != 0)
            {
                EaTableIterReset(pApi->aList[0].pQueue);
                while ((pHandle = (void **)EaTableIterNext(pApi->aList[0].pQueue, 0)) != 0)
                {
                    pRoom = (char *)LobbyListFn_21C180(pApi->aList[0].pList, pHandle);
                    if (_stricmp(pRoom + 0x1C, aText) == 0)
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

// FUNCTION: 0x00216810 _LobbyApiRoomDecode
void LobbyApiRoomDecode(LobbyApiRoomT *pRoom, const char *pRecord)
{
    char aName[32];
    const char *pSess;
    int i;

    memset(pRoom, 0, sizeof(*pRoom));
    pRoom->iIdent = TagFieldGetNumber(TagFieldFind(pRecord, "IDENT"), -1);
    TagFieldGetString(TagFieldFind(pRecord, "NAME"), pRoom->aName, sizeof(pRoom->aName), "");
    TagFieldGetString(TagFieldFind(pRecord, "SELF"), pRoom->aSelf, sizeof(pRoom->aSelf), "");
    TagFieldGetString(TagFieldFind(pRecord, "HOST"), pRoom->aHost, sizeof(pRoom->aHost), "");
    TagFieldGetString(TagFieldFind(pRecord, "PARAMS"), pRoom->aParams, sizeof(pRoom->aParams), "");
    pRoom->iRoom = TagFieldGetNumber(TagFieldFind(pRecord, "ROOM"), 0);
    pRoom->iCustFlags = TagFieldGetNumber(TagFieldFind(pRecord, "CUSTFLAGS"), 0);
    pRoom->iSysFlags = TagFieldGetNumber(TagFieldFind(pRecord, "SYSFLAGS"), 0);
    pRoom->iCount = TagFieldGetNumber(TagFieldFind(pRecord, "COUNT"), 0);
    pRoom->iMinSize = TagFieldGetNumber(TagFieldFind(pRecord, "MINSIZE"), 0);
    pRoom->iMaxSize = TagFieldGetNumber(TagFieldFind(pRecord, "MAXSIZE"), 0);
    pRoom->iNumPart = TagFieldGetNumber(TagFieldFind(pRecord, "NUMPART"), 0);
    pRoom->iSeed = TagFieldGetNumber(TagFieldFind(pRecord, "SEED"), 0);
    pRoom->uWhen = TagFieldGetTime(TagFieldFind(pRecord, "WHEN"), 0);
    TagFieldGetString(TagFieldFind(pRecord, "AUTH"), pRoom->aAuth, sizeof(pRoom->aAuth), "");
    for (i = 0; i < pRoom->iCount; i++)
    {
        sprintf(aName, "OPID%d", i);
        pRoom->aOpp[i].iId = TagFieldGetNumber(TagFieldFind(pRecord, aName), 0);
        sprintf(aName, "OPPO%d", i);
        TagFieldGetString(TagFieldFind(pRecord, aName), pRoom->aOpp[i].aName, sizeof(pRoom->aOpp[i].aName), "");
        sprintf(aName, "ADDR%d", i);
        pRoom->aOpp[i].uAddr = TagFieldGetAddress(TagFieldFind(pRecord, aName), 0);
        sprintf(aName, "LADDR%d", i);
        pRoom->aOpp[i].uLAddr = TagFieldGetAddress(TagFieldFind(pRecord, aName), 0);
        sprintf(aName, "MADDR%d", i);
        TagFieldGetString(TagFieldFind(pRecord, aName), pRoom->aOpp[i].aMAddr, sizeof(pRoom->aOpp[i].aMAddr), "");
        sprintf(aName, "OPPART%d", i);
        pRoom->aOpp[i].iPart = TagFieldGetNumber(TagFieldFind(pRecord, aName), 0);
        sprintf(aName, "OPPARAM%d", i);
        TagFieldGetString(TagFieldFind(pRecord, aName), pRoom->aOpp[i].aParam, sizeof(pRoom->aOpp[i].aParam), "");
        sprintf(aName, "OPFLAG%d", i);
        pRoom->aOpp[i].iFlag = TagFieldGetNumber(TagFieldFind(pRecord, aName), 0);
    }
    for (i = 0; i < pRoom->iNumPart; i++)
    {
        sprintf(aName, "PARTSIZE%d", i);
        pRoom->aPart[i].iSize = TagFieldGetNumber(TagFieldFind(pRecord, aName), 0);
        sprintf(aName, "PARTPARAMS%d", i);
        TagFieldGetString(TagFieldFind(pRecord, aName), pRoom->aPart[i].aParams, sizeof(pRoom->aPart[i].aParams), 0);
    }
    pSess = TagFieldFind(pRecord, "SESS");
    if (pSess != 0)
    {
        TagFieldGetString(pSess, pRoom->aSess, sizeof(pRoom->aSess), "");
        return;
    }
    sprintf(pRoom->aSess, "%s-%s-%08x", pRoom->aOpp[0].aName, pRoom->aOpp[1].aName, pRoom->uWhen);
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

// FUNCTION: 0x00216D50 _LobbyApiOnce (NONMATCHING 9: the game pops EDI (the memset's) right after the rep stosd,
// before reading the arguments; ours keeps it to the end, so its argument slots are 4 higher; tried: early
// `return -1` (also moves the fail block), field store orders; the permuter cannot target it (the symbol substring
// also matches LobbyApiOnceHandler); best 9)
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
        pOnce->iId = LobbyApiSetHandler(pApi, iKind, (void *)LobbyApiOnceHandler, pOnce);
        return pOnce->iId;
    }
    return -1;
}

// FUNCTION: 0x00216DB0 _LobbyApiCancelOnce (static: id in ECX, api in EDX). As compiled: the id is checked
// against 0..5 and the record freed is &aHandler[id & 0x1000].pUser, so a real handler id (| 0x1000) gives 0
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
        pApi->pIdle = EaCacheCreate(0x100);
        pApi->iCreate1290 = iArg2;
        pApi->iCreate1294 = iArg3;
        pApi->iTimeout = 120000;
        pApi->iTimeout28 = 60000;
        pApi->iTimeout2C = 30000;
        for (i = 0; i < 32; i++)
        {
            pApi->aHandler[i].iCmd = -1;
        }
        LobbyApiLogout(pApi, 0);
        pApi->uServerTime = TagFieldGetTime(0, 0);
    }
    return pApi;
}

// FUNCTION: 0x00216F50 _LobbyApiConnect (NONMATCHING 29: the game's request-list flush loop is entered through a
// `jmp` over 6 bytes of padding to an aligned head that loads and tests the list, with the port / timeout stores
// scheduled around `xor ebx,ebx` / `push edi`; ours rotates the loop and hoists its first test above the stores;
// tried: `while (head) { p = head; .. }` (Logout's matching form), `while ((p = head) != 0)`, do/if-break,
// chained `iPort2 = iPort = x`, permuter 240 s (22, junk aliases only); best 29)
int LobbyApiConnect(LobbyApiT *pApi, const char *pName, int iPort, LobbyApiCallbackT pCallback, void *pUser, int iTimeout)
{
    LobbyApiReqT *pReq;
    int iResult = 0;

    pApi->iPort = iPort;
    pApi->iPort2 = iPort;
    pApi->uServAddr = 0;
    pApi->iTimeout = iTimeout;
    while ((pReq = pApi->pReqList) != 0)
    {
        pApi->pReqList = pReq->pNext;
        DirtyMemFree(pReq);
    }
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

// FUNCTION: 0x00217070 _LobbyApiUserDecode
void LobbyApiUserDecode(LobbyApiUserT *pUser, const char *pRecord)
{
    int i;

    memset(pUser, 0, sizeof(*pUser));
    pUser->iIdent = TagFieldGetNumber(TagFieldFind(pRecord, "I"), 0);
    TagFieldGetString(TagFieldFind(pRecord, "N"), pUser->aName, sizeof(pUser->aName), "");
    pUser->iFlags = TagFieldGetFlags(TagFieldFind(pRecord, "F"), 0);
    pUser->uAddr = TagFieldGetAddress(TagFieldFind(pRecord, "A"), 0);
    TagFieldGetString(TagFieldFind(pRecord, "P"), pUser->aPers, sizeof(pUser->aPers), "");
    TagFieldGetString(TagFieldFind(pRecord, "S"), pUser->aStats, sizeof(pUser->aStats), "");
    TagFieldGetString(TagFieldFind(pRecord, "X"), pUser->aExtra, sizeof(pUser->aExtra), "");
    pUser->iG = TagFieldGetNumber(TagFieldFind(pRecord, "G"), 0);
    pUser->iAttr = TagFieldGetFlags(TagFieldFind(pRecord, "AT"), 0);
    LobbyApiExpandColor(pUser->aColor, TagFieldGetNumber(TagFieldFind(pRecord, "CL"), 0));
    pUser->iLevel = TagFieldGetNumber(TagFieldFind(pRecord, "LV"), 0);
    pUser->iMode = TagFieldGetNumber(TagFieldFind(pRecord, "MD"), 0);
    pUser->iWT = TagFieldGetNumber(TagFieldFind(pRecord, "WT"), -1);
    pUser->iWI = TagFieldGetNumber(TagFieldFind(pRecord, "WI"), -1);
    pUser->iRoom = TagFieldGetNumber(TagFieldFind(pRecord, "R"), 0);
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

// FUNCTION: 0x00217360 _LobbyApiUpdate (NONMATCHING 1 of 2199 instructions: '+rom' strcpy of the kept ping:
// game `mov [edi+ecx],dl`, ours `[ecx+edi]` (same registers, base/index swapped). protoaries 0x221320's lea of that
// shape was fixed by re-reading the member (ea10e), which has no analogue for an address; tried (ea8e, ea10e, 30
// variants): dst `pPing` / `pRoom->aPing` / `&..[0]` / a new local / pPing assigned late, every mix of local and
// member for the four aPing uses, src in a local (block or comma in the condition), `*pPrev->aPing`, nested ifs,
// a pRoom copy. The '+rnk' row is fixed (flat `&&` chain). best 1)
// The lobby's message pump (docs/research/game-architecture.md "EA online SDK"): connection state machine
// ('init' -> 'rdir' redirector -> 'conn' lobby server -> 'skey' -> 'idle'), timeouts and the server clock, then
// every queued ProtoAries packet: matched to the oldest pending request, offered to the handlers, then decoded by
// kind into the api record and the list slots.
void LobbyApiUpdate(LobbyApiT *pApi)
{
    ProtoAriesT *pProto;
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
            ProtoAriesConnect(pApi->pProto, pName, 0, pApi->iPort2 + 1);
            ProtoAriesControl(pApi->pProto, 1);
        }
        else
        {
            ProtoAriesConnect(pApi->pProto, pName, 0, pApi->iPort2);
        }
        pApi->iState = 'rdir';
        pApi->iDeadline = ProtoAriesTick(pApi->pProto) + pApi->iTimeout;
    }
    iTime = ProtoAriesTick(pApi->pProto);
    if (pApi->iState != 'offl')
    {
        // a long gap between updates (paused title) moves the deadline out
        if (pApi->iLastTick != 0 && iTime - pApi->iLastTick > 5000)
        {
            pApi->iDeadline += iTime - pApi->iLastTick;
        }
        if (pApi->iDeadline - iTime < 0)
        {
            LobbyApiLogout(pApi, 'time');
        }
        if (pApi->pReqList != 0 && iTime - pApi->pReqList->iTime > pApi->iTimeout2C)
        {
            LobbyApiLogout(pApi, 'time');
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
    LobbyApiIdle(pApi);
    while ((iLen = ProtoAriesPeek(pApi->pProto, (unsigned int *)&iKind, (unsigned int *)&iType, &pData)) >= 0)
    {
        pApi->iDeadline = pApi->iTimeout28 + iTime;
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
                // the redirector: (-1, -1) = connected, '@tic' = certificate, '@dir' = where the lobby server is
                if (iKind == -1 && iType == -1)
                {
                    TagFieldCopyStr(aBuffer, sizeof(aBuffer), pApi->aVers);
                    ProtoAriesSend(pApi->pProto, '@tic', 0, "RC4+MD5-V2", -1);
                    ProtoAriesSend(pApi->pProto, '@dir', 0, aBuffer, -1);
                }
                if (iKind == '@tic')
                {
                    ProtoAriesSetCert(pApi->pProto, pData, iLen);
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
                    // the secure connection failed: drop the certificate and start over
                    ProtoAriesSetCert(pApi->pProto, 0, 0);
                    pApi->iState = 'init';
                    return;
                }
                iKind = 0;
            }
            else if (iKind == -1 && iType == -1)
            {
                // connected to the lobby server: our address, the session key request, the news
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
                if (LobbyApiReqNew(pApi, 'news', (LobbyApiCallbackT)LobbyApiOnConnect, 0) != 0)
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
                LobbyApiLogout(pApi, 'serv');
            }
            if (iType == 'auth')
            {
                LobbyApiLogout(pApi, 'auth');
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
            if (iKind == 'snap' && --pApi->iSnapSeq == 0 && iType == 0)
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
                Event.iId = 0;
                Event.iKind = 4;
                Event.iCmd = 'play';
                Event.iArg = 0;
                Event.pData = pData;
                LobbyApiDispatch(pApi, &Event);
            }
            if (iKind == '+mgm')
            {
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
            if (iKind == '+rom' && pApi->aList[0].pQueue != 0)
            {
                // a room of the room list: added / updated (keeps a measured ping), or removed (no N)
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
                        pHandle = (void **)EaTableFindInt(pApi->aList[0].pQueue, pRoom->iIdent);
                        if (pHandle != 0)
                        {
                            pPrev = (LobbyApiRoomInfoT *)LobbyListFn_21C180(pApi->aList[0].pList, pHandle);
                            if (pPrev != 0 && pPrev->aPing[0] >= '0' && pPrev->aPing[0] <= '9')
                            {
                                strcpy(pRoom->aPing, pPrev->aPing);
                            }
                            DirtyMemFree(pPrev);
                            LobbyListNotify(pApi->aList[0].pList, (int *)pHandle, (int)pRoom);
                        }
                        else
                        {
                            EaTableInsertInt(pApi->aList[0].pQueue, pRoom->iIdent, LobbyListAdd(pApi->aList[0].pList, pRoom));
                        }
                    }
                    else
                    {
                        void **pGone = (void **)EaTableFindInt(pApi->aList[0].pQueue, iIdent);

                        if (pGone != 0)
                        {
                            EaTableRemoveInt(pApi->aList[0].pQueue, iIdent);
                            DirtyMemFree(LobbyListRemove(pApi->aList[0].pList, pGone));
                        }
                    }
                }
            }
            if (iKind == '+pop' && pApi->aList[0].pQueue != 0)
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
                        if (iRoom != pApi->iRoomId && pApi->aList[0].pQueue != 0)
                        {
                            pHandle = (void **)EaTableFindInt(pApi->aList[0].pQueue, iRoom);
                            if (pHandle != 0)
                            {
                                pRoom = (LobbyApiRoomInfoT *)LobbyListFn_21C180(pApi->aList[0].pList, pHandle);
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
            if (iKind == '+usr' && pApi->aList[1].pQueue != 0)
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
                        pHandle = (void **)EaTableFindInt(pApi->aList[1].pQueue, pUser->iIdent);
                        if (pHandle != 0)
                        {
                            pOld = LobbyListFn_21C180(pApi->aList[1].pList, pHandle);
                            *(LobbyApiUserT *)pOld = *pUser;
                            LobbyListNotify(pApi->aList[1].pList, (int *)pHandle, (int)pOld);
                            DirtyMemFree(pUser);
                            pUser = (LobbyApiUserT *)pOld;
                        }
                        else
                        {
                            EaTableInsertInt(pApi->aList[1].pQueue, pUser->iIdent, LobbyListAdd(pApi->aList[1].pList, pUser));
                        }
                        if (pUser->iFlags & 0x200000)
                        {
                            pApi->Self = *pUser;
                        }
                    }
                    else
                    {
                        void **pGone = (void **)EaTableFindInt(pApi->aList[1].pQueue, iIdent);

                        if (pGone != 0)
                        {
                            EaTableRemoveInt(pApi->aList[1].pQueue, iIdent);
                            DirtyMemFree(LobbyListRemove(pApi->aList[1].pList, pGone));
                        }
                    }
                    LobbyApiSetRoomCount(pApi, pApi->iRoomId, TagFieldGetNumber(TagFieldFind(pData, "T"), 0));
                }
            }
            if (iKind == '+uss')
            {
                LobbyApiServT *pServ = (LobbyApiServT *)DirtyMemAlloc(sizeof(LobbyApiServT));

                LobbyApiServDecode(pServ, pData);
                if (pApi->aList[10].pQueue != 0)
                {
                    pHandle = (void **)EaTableFind(pApi->aList[10].pQueue, pServ->aName);
                    if (pHandle == 0)
                    {
                        EaTableInsert(pApi->aList[10].pQueue, pServ->aName, LobbyListAdd(pApi->aList[10].pList, pServ));
                    }
                    else
                    {
                        pOld = LobbyListFn_21C180(pApi->aList[10].pList, pHandle);
                        *(LobbyApiServT *)pOld = *pServ;
                        LobbyListNotify(pApi->aList[10].pList, (int *)pHandle, (int)pOld);
                        DirtyMemFree(pServ);
                    }
                }
            }
            if (iKind == '+ust')
            {
                // one of four stat rows, by IDENT (a free row if new; cleared when N is missing)
                int iIdent = TagFieldGetNumber(TagFieldFind(pData, "I"), 0);

                if (TagFieldFind(pData, "N") != 0)
                {
                    int iSlot = -1;

                    for (i = 0; i < 4; i++)
                    {
                        if (pApi->aStat[i].iIdent == 0)
                        {
                            iSlot = i;
                        }
                        if (pApi->aStat[i].iIdent == iIdent)
                        {
                            iSlot = i;
                            break;
                        }
                    }
                    if (iSlot != -1)
                    {
                        LobbyApiServDecode(&pApi->aStat[iSlot], pData);
                    }
                }
                else
                {
                    for (i = 0; i < 4; i++)
                    {
                        if (pApi->aStat[i].iIdent == iIdent)
                        {
                            memset(&pApi->aStat[i], 0, sizeof(pApi->aStat[i]));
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
                // member rows of list slots 11..14 (S = the slot - 11; no N = removed)
                int iSlot = TagFieldGetNumber(TagFieldFind(pData, "S"), -1);

                if (iSlot >= 0 && iSlot < 4 && pApi->aList[11 + iSlot].pQueue != 0)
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
                        pHandle = (void **)EaTableFindInt(pSlot->pQueue, pRow[0]);
                        if (pHandle != 0)
                        {
                            LobbyListT **ppList = &pApi->aList[11 + iSlot].pList;

                            pOld = LobbyListFn_21C180(*ppList, pHandle);
                            memcpy(pOld, pRow, 0x1C);
                            LobbyListNotify(*ppList, (int *)pHandle, (int)pOld);
                            DirtyMemFree(pRow);
                        }
                        else
                        {
                            EaTableInsertInt(pSlot->pQueue, pRow[0], LobbyListAdd(pApi->aList[11 + iSlot].pList, pRow));
                        }
                    }
                    else
                    {
                        void **pGone = (void **)EaTableFindInt(pSlot->pQueue, iIdent);

                        if (pGone != 0)
                        {
                            EaTableRemoveInt(pSlot->pQueue, iIdent);
                            DirtyMemFree(LobbyListRemove(pApi->aList[11 + iSlot].pList, pGone));
                        }
                    }
                }
            }
            if (iKind == '+rnk' && pApi->aList[2].pQueue != 0)
            {
                // a rank row (D = -2: the list is cleared; A < 1 removes)
                if (TagFieldGetNumber(TagFieldFind(pData, "D"), 0) == -2)
                {
                    while ((pOld = EaTablePop(pApi->aList[2].pQueue)) != 0)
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
                    pHandle = (void **)EaTableFind(pApi->aList[2].pQueue, pRank->aName);
                    // one flat `&&` chain (ea10e): the nested form hoists the `push pRank` both arms share
                    if (pHandle == 0 && pRank->iValue > 0)
                    {
                        EaTableInsert(pApi->aList[2].pQueue, pRank->aName, LobbyListAdd(pApi->aList[2].pList, pRank));
                    }
                    else if (pHandle != 0 && pRank->iValue > 0)
                    {
                        pOld = LobbyListFn_21C180(pApi->aList[2].pList, pHandle);
                        *(LobbyApiRankT *)pOld = *pRank;
                        LobbyListNotify(pApi->aList[2].pList, (int *)pHandle, (int)pOld);
                        DirtyMemFree(pRank);
                    }
                    else if (pHandle != 0 && pRank->iValue < 1)
                    {
                        DirtyMemFree(LobbyListRemove(pApi->aList[2].pList, (void **)EaTableRemove(pApi->aList[2].pQueue, pRank->aName)));
                        DirtyMemFree(pRank);
                    }
                    else
                    {
                        DirtyMemFree(pRank);
                    }
                }
            }
            if (iKind == '+snp' && pApi->iSnapChan >= 6 && pApi->iSnapChan <= 9 && pApi->aList[pApi->iSnapChan].pQueue != 0)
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
                pHandle = (void **)EaTableFind(pApi->aList[pApi->iSnapChan].pQueue, pSnap->aName);
                if (pHandle == 0)
                {
                    EaTableInsert(pApi->aList[pApi->iSnapChan].pQueue, pSnap->aName,
                                  LobbyListAdd(pApi->aList[pApi->iSnapChan].pList, pSnap));
                }
                else
                {
                    pOld = LobbyListFn_21C180(pApi->aList[pApi->iSnapChan].pList, pHandle);
                    *(LobbyApiRankT *)pOld = *pSnap;
                    LobbyListNotify(pApi->aList[pApi->iSnapChan].pList, (int *)pHandle, (int)pOld);
                    DirtyMemFree(pSnap);
                }
            }
            if (iKind == '+agm' && pApi->aList[5].pQueue != 0)
            {
                // an open game (room record) of list slot 5, keyed by IDENT; no NAME = removed
                int iIdent = TagFieldGetNumber(TagFieldFind(pData, "IDENT"), -1);

                if (iIdent >= 0)
                {
                    if (TagFieldFind(pData, "NAME") != 0)
                    {
                        LobbyApiRoomT *pGame = (LobbyApiRoomT *)DirtyMemAlloc(sizeof(LobbyApiRoomT));

                        memset(pGame, 0, sizeof(*pGame));
                        LobbyApiRoomDecode(pGame, pData);
                        pHandle = (void **)EaTableFindInt(pApi->aList[5].pQueue, iIdent);
                        if (pHandle != 0)
                        {
                            pOld = LobbyListFn_21C180(pApi->aList[5].pList, pHandle);
                            *(LobbyApiRoomT *)pOld = *pGame;
                            LobbyListNotify(pApi->aList[5].pList, (int *)pHandle, (int)pOld);
                            DirtyMemFree(pGame);
                        }
                        else
                        {
                            EaTableInsertInt(pApi->aList[5].pQueue, iIdent, LobbyListAdd(pApi->aList[5].pList, pGame));
                        }
                    }
                    else
                    {
                        void **pGone = (void **)EaTableFindInt(pApi->aList[5].pQueue, iIdent);

                        if (pGone != 0)
                        {
                            EaTableRemoveInt(pApi->aList[5].pQueue, iIdent);
                            DirtyMemFree(LobbyListRemove(pApi->aList[5].pList, pGone));
                        }
                    }
                }
            }
            if (iKind == '+gam' && pApi->aList[4].pQueue != 0)
            {
                // a game (room record) of list slot 4; no NAME = removed (by IDENT)
                if (TagFieldFind(pData, "NAME") != 0)
                {
                    LobbyApiRoomT *pGame = (LobbyApiRoomT *)DirtyMemAlloc(sizeof(LobbyApiRoomT));

                    memset(pGame, 0, sizeof(*pGame));
                    LobbyApiRoomDecode(pGame, pData);
                    pHandle = (void **)EaTableFindInt(pApi->aList[4].pQueue, pGame->iIdent);
                    if (pHandle != 0)
                    {
                        pOld = LobbyListFn_21C180(pApi->aList[4].pList, pHandle);
                        *(LobbyApiRoomT *)pOld = *pGame;
                        LobbyListNotify(pApi->aList[4].pList, (int *)pHandle, (int)pOld);
                        DirtyMemFree(pGame);
                    }
                    else
                    {
                        EaTableInsertInt(pApi->aList[4].pQueue, pGame->iIdent, LobbyListAdd(pApi->aList[4].pList, pGame));
                    }
                }
                else
                {
                    int iIdent = TagFieldGetNumber(TagFieldFind(pData, "IDENT"), -1);
                    void **pGone = (void **)EaTableFindInt(pApi->aList[4].pQueue, iIdent);

                    if (pGone != 0)
                    {
                        EaTableRemoveInt(pApi->aList[4].pQueue, iIdent);
                        DirtyMemFree(LobbyListRemove(pApi->aList[4].pList, pGone));
                    }
                }
            }
            if (iKind == '+sst')
            {
                // server statistics (each field keeps its value when missing)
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
    if (pApi->uPingTime != 0 && (unsigned int)iTime >= pApi->uPingTime)
    {
        EaCacheStart(pApi->pIdle, pApi->uServAddr, (int)LobbyApiPingDone, (int)pApi);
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
