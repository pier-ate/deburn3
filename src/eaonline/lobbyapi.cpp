// EA online SDK: LobbyApi core (create, send, update) (.text 0x215A30-0x219020, config/tu_split_eaonline.csv ea5).
// Non-/GL C compiled as C++ with C linkage (tools/srcsets.py). ea2b: the cdecl entry points that do not depend on
// the register-convention statics of 0x217360.
#include "eaonline/lobbyapi.h"

extern "C" {

// EaTable* / EaCacheDestroy (eaonline_221e80.h), ProtoAriesDestroy (protoaries.h), LobbyListSetUser/GetUser
// (lobbylist.h) come in through lobbyapi.h
void DirtyMemFree(void *pMem);                  // 0x1B9050
int LobbyApiLogout(LobbyApiT *pApi, int iCmd);   // 0x216190 (sends a bare command)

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

}
