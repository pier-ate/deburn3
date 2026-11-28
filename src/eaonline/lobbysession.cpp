// EA online SDK: LobbySession, the lobby client's state machine record (.text 0x21AFE0-0x21B830,
// config/tu_split_eaonline.csv ea9). Non-/GL C compiled as C++ with C linkage (tools/srcsets.py).
#include <string.h>
#include "eaonline/lobbysession.h"

extern "C" {

void LobbyApiFn_2162F0(void *pApi, int hReq);   // 0x2162F0 (lobbyapi: releases a request handle)
void EaFree(void *pMem);                        // 0x1FEDC0
void *DirtyMemAlloc(int iSize);                 // 0x1B9070
int NetConnStatus(unsigned int uSelect, void *pBuf, int iBufSize);   // 0x2155A0
const char *LobbyGetMachineId(void);            // 0x2157E0
int TagFieldCopyStr(char *pDst, int iLength, const char *pSrc);      // 0x2135F0
const char *TagFieldFind(const char *pRecord, const char *pName);    // 0x2134B0
int TagFieldSetNumber(char *pRecord, int iLength, const char *pName, int iValue);        // 0x213630
int TagFieldSetString(char *pRecord, int iLength, const char *pName, const char *pValue);  // 0x213970
int TagFieldSetHex(char *pRecord, int iLength, const char *pName, const void *pData, int iDataLen);  // 0x213AB0
int TagFieldSetText(char *pRecord, int iLength, const char *pName, const char *pValue);  // 0x213D00
int TagFieldGetString(const char *pData, char *pBuf, int iLength, const char *pDefault);  // 0x214040
int TagFieldGetNumber(const char *pData, int iDefval);               // 0x213DA0
int LobbyApiSetHandler(void *pApi, int iCmd, void *pCallback, void *pUser);   // 0x216290
int LobbyApiRequest(void *pApi, int iTag, const char *pRecord, void *pCallback, void *pUser);  // 0x216500
int LobbyApiConnect(void *pApi, const char *pName, int iPort, int iA, int iB, int iTime);  // 0x216F50
void LobbySessionOnReply(void);                 // 0x21B2A0 (request completion callback; not in this batch)

// FUNCTION: 0x0021AFE0 _LobbySessionAddInfo
// Static helper: the compiler gives it the register convention, pRecord in EDI and iLength in ESI.
static void LobbySessionAddInfo(char *pRecord, int iLength)
{
    unsigned char aRev[12];
    struct { unsigned char aXuid[8]; unsigned int uFlags; } info;

    NetConnStatus('xuid', &info, 12);
    aRev[0] = info.aXuid[7];
    aRev[1] = info.aXuid[6];
    aRev[2] = info.aXuid[5];
    aRev[3] = info.aXuid[4];
    aRev[4] = info.aXuid[3];
    aRev[5] = info.aXuid[2];
    aRev[6] = info.aXuid[1];
    aRev[7] = info.aXuid[0];
    TagFieldSetHex(pRecord, iLength, "XUID", aRev, 8);
    TagFieldSetHex(pRecord, iLength, "MID", aRev, 8);
    TagFieldSetNumber(pRecord, iLength, "PURCHBAN", (info.uFlags >> 17) & 1);
    TagFieldSetNumber(pRecord, iLength, "XFLAGS", info.uFlags);
    TagFieldSetString(pRecord, iLength, "MAC", LobbyGetMachineId());
}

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

// FUNCTION: 0x0021B470 _LobbySessionOnMsg
void LobbySessionOnMsg(void *pApi, LobbySessionMsgT *pMsg, LobbySessionT *pSession)
{
    char *pRecord;

    (void)pApi;
    if (pMsg->pText != 0)
    {
        TagFieldCopyStr(pSession->aName, 0x200, pMsg->pText);
    }
    else
    {
        pSession->aName[0] = 0;
    }
    pSession->iInfo298 = pMsg->iCode;
    if (pMsg->iType == 'conn')
    {
        if (pSession->cFlag8F5 == 1)
        {
            pRecord = pSession->aRequest;
            *pRecord = 0;
            TagFieldSetString(pRecord, 0x200, "GTAG", pSession->aGtag);
            LobbySessionAddInfo(pRecord, 0x200);
            pSession->hReq70 = LobbyApiRequest(pSession->pApi, 'auth', pRecord, (void *)LobbySessionOnReply, pSession);
            pSession->iStatus = 1;
        }
        else
        {
            if (pSession->iDepth < 15)
            {
                pSession->iDepth++;
                pSession->aState[pSession->iDepth] = 2;
            }
            pSession->iStatus = 0;
        }
    }
    if (pMsg->iType == 'disc')
    {
        pSession->iStatus = 2;
        pSession->iUnk64 = 0;
        if (pMsg->iCode != 'down' && pMsg->iCode != 'time')
        {
            pSession->iInfo298 = 'disc';
        }
    }
}

// FUNCTION: 0x0021B560 _LobbySessionCreate
LobbySessionT *LobbySessionCreate(void *pApi, int iArg)
{
    LobbySessionT *pSession;

    pSession = (LobbySessionT *)DirtyMemAlloc(sizeof(LobbySessionT));
    if (pSession == 0)
    {
        return 0;
    }
    memset(pSession, 0, sizeof(LobbySessionT));
    pSession->pApi = pApi;
    pSession->aState[0] = 0;
    pSession->iDepth = 0;
    pSession->iStatus = 0;
    pSession->iUnk08 = iArg;
    pSession->hReq68 = LobbyApiSetHandler(pApi, 3, (void *)LobbySessionOnMsg, pSession);
    pSession->hReq6C = LobbyApiSetHandler(pApi, 5, (void *)LobbySessionPoll, pSession);
    return pSession;
}

// FUNCTION: 0x0021B5D0 _LobbySessionSend
int LobbySessionSend(LobbySessionT *pSession, int iState, const char *pParam, LobbySessionCbT pCallback, void *pUser)
{
    char aName[0x40];
    int iPort;
    int iTime;

    if (iState != pSession->aState[pSession->iDepth])
    {
        return -1;
    }
    if (pSession->iStatus != 0)
    {
        return -2;
    }
    if (iState == 1)
    {
        TagFieldGetString(TagFieldFind(pParam, "NAME"), aName, 0x40, "");
        iPort = TagFieldGetNumber(TagFieldFind(pParam, "PORT"), 0);
        iTime = TagFieldGetNumber(TagFieldFind(pParam, "TIME"), 120000);
        if (LobbyApiConnect(pSession->pApi, aName, iPort, 0, 0, iTime) < 0)
        {
            return -1;
        }
        pSession->iStatus = 1;
    }
    else
    {
        if (iState == 2)
        {
            TagFieldCopyStr(pSession->aRequest, 0x200, pParam);
            LobbySessionAddInfo(pSession->aRequest, 0x200);
            pSession->hReq70 = LobbyApiRequest(pSession->pApi, 'auth', pSession->aRequest, (void *)LobbySessionOnReply, pSession);
            pSession->iStatus = 1;
        }
        else if (iState == 3)
        {
            TagFieldSetText(pSession->aRequest, 0x200, "TOS", pParam);
            if (pSession->iInfo298 == 'tosa')
            {
                pSession->hReq70 = LobbyApiRequest(pSession->pApi, 'auth', pSession->aRequest, (void *)LobbySessionOnReply, pSession);
                pSession->iStatus = 1;
            }
            else if (pSession->iDepth < 15)
            {
                pSession->aState[pSession->iDepth] = 4;
            }
        }
        else if (iState == 4)
        {
            TagFieldSetText(pSession->aRequest, 0x200, "SPAM", pParam);
            TagFieldSetNumber(pSession->aRequest, 0x200, "SHARE", 1);
            pSession->hReq70 = LobbyApiRequest(pSession->pApi, 'auth', pSession->aRequest, (void *)LobbySessionOnReply, pSession);
            pSession->iStatus = 1;
        }
    }
    if (pSession->iStatus != 1 && pSession->aState[pSession->iDepth] == iState)
    {
        pSession->iPending = -1;
        return 0;
    }
    pSession->iPending = iState;
    pSession->pCallback = pCallback;
    pSession->pUser = pUser;
    return 0;
}

// Event table: three accepted events per state; the table is the game's .rdata 0x3702F4.
static const signed char s_aTransition[7][3] =
{
    {1, -1, -1}, {-1, -1, -1}, {2, -1, -1}, {-1, -1, -1}, {-1, -1, -1}, {0, 0, 0}, {0, 0, 0}
};

// FUNCTION: 0x0021B7D0 _LobbySessionTransition (NONMATCHING: the game leaves the search loop straight to the epilogue
// when no entry matches; ours tests `i >= 3` after the loop (an extra cmp/jge) and swaps ECX/EDX; tried (coordinator):
// the found arm inside the loop body (0x68 bytes, worse); ea3b claimed a MATCH that the harness does not confirm)
void LobbySessionTransition(LobbySessionT *pSession, int iEvent)
{
    int iState;
    int i;

    iState = pSession->aState[pSession->iDepth];
    if (iEvent != 0x1000)
    {
        for (i = 0; i < 3; i++)
        {
            if (s_aTransition[iState][i] == iEvent)
            {
                break;
            }
        }
        if (i >= 3)
        {
            return;
        }
        if (iState == 3)
        {
            LobbySessionSetState(pSession, iEvent, 0);
            return;
        }
    }
    LobbySessionSetState(pSession, iEvent, 1);
}

}
