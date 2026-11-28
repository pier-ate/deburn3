// EA online SDK: LobbySession, the lobby client's state machine record (.text 0x21AFE0-0x21B830,
// config/tu_split_eaonline.csv ea9). Non-/GL C compiled as C++ with C linkage (tools/srcsets.py).
#include <string.h>
#include "eaonline/lobbysession.h"

extern "C" {

void LobbyApiFn_2162F0(void *pApi, int hReq);   // 0x2162F0 (lobbyapi: releases a request handle)
void EaFree(void *pMem);                        // 0x1FEDC0

// FUNCTION: 0x0021B0A0 _LobbySessionDestroy
void LobbySessionDestroy(LobbySessionT *pSession)
{
    LobbyApiFn_2162F0(pSession->pApi, pSession->hReq68);
    LobbyApiFn_2162F0(pSession->pApi, pSession->hReq6C);
    EaFree(pSession);
}

// FUNCTION: 0x0021B0D0 _LobbySessionGetResult
int LobbySessionGetResult(LobbySessionT *pSession, int iState)
{
    if (pSession->aState[pSession->iDepth] == iState)
    {
        return pSession->iStatus;
    }
    return 3;
}

// FUNCTION: 0x0021B0F0 _LobbySessionGetState
int LobbySessionGetState(LobbySessionT *pSession)
{
    return pSession->aState[pSession->iDepth];
}

// FUNCTION: 0x0021B100 _LobbySessionGetInfo
void LobbySessionGetInfo(LobbySessionT *pSession, LobbySessionInfoT *pInfo)
{
    memset(pInfo, 0, sizeof(*pInfo));
    pInfo->iInfo294 = pSession->iInfo294;
    pInfo->iInfo298 = pSession->iInfo298;
    pInfo->pName = pSession->aName;
}

// FUNCTION: 0x0021B140 _LobbySessionPoll
void LobbySessionPoll(int iA, int iB, LobbySessionT *pSession)
{
    int iResult;

    if (pSession->pCallback == 0 || pSession->iPending == -1)
    {
        return;
    }
    if (pSession->aState[pSession->iDepth] == pSession->iPending)
    {
        iResult = pSession->iStatus;
    }
    else
    {
        iResult = 3;
    }
    if (iResult == 3 || iResult == 2)
    {
        pSession->pCallback(pSession, pSession->iPending, iResult, pSession->pUser);
        if (iResult == 3 || pSession->iUnk64 == -1)
        {
            pSession->pCallback = 0;
            pSession->iPending = -1;
        }
    }
}

// FUNCTION: 0x0021B1A0 _LobbySessionSetState
void LobbySessionSetState(LobbySessionT *pSession, int iState, int iAdvance)
{
    if (iState >= 7 && iState != 0x1000)
    {
        return;
    }
    if (iState == 0x1000)
    {
        if (pSession->iDepth > 0)
        {
            pSession->iDepth--;
        }
        return;
    }
    if (iState == 0)
    {
        while (pSession->aState[pSession->iDepth] != 0)
        {
            LobbySessionSetState(pSession, 0x1000, 1);
        }
        return;
    }
    if (pSession->iDepth >= 15)
    {
        return;
    }
    if (iAdvance == 1)
    {
        pSession->iDepth++;
    }
    pSession->aState[pSession->iDepth] = iState;
}

}
