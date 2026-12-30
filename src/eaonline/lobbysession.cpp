// EA online SDK: LobbySession, the steps of connecting to the lobby server and signing in (lobbysession.h).
// C code, compiled without /GL (see tagfield.cpp).
#include <string.h>
#include "eaonline/lobbysession.h"
#include "eaonline/lobbyapi.h"
#include "eaonline/tagfield.h"
#include "eaonline/netutil.h"

extern "C" {

// LobbyApi* come from eaonline/lobbyapi.h; LobbySessionT::pApi is untyped, SESSION_API casts it
#define SESSION_API(p) ((LobbyApiT *)(p))
void OnlineFree(void *pMem);                        // 0x1FEDC0
void *DirtyMemAlloc(int iSize);                 // 0x1B9070
int NetConnStatus(unsigned int uSelect, void *pBuf, int iBufSize);   // 0x2155A0
const char *LobbyGetMachineId(void);            // 0x2157E0
int sscanf(const char *pText, const char *pFormat, ...);                   // 0x243B8E (CRT)
unsigned int SocketInTextGetAddr(const char *pText);                      // 0x214C90
int SocketControl(int iTag, int iA, int iB, int iC);                   // 0x220F90 (the game passes four arguments)
void LobbySessionOnReply(void *pApi, LobbyApiEventT *pMsg, LobbySessionT *pSession);       // 0x21B2A0
void LobbySessionOnSendReply(void *pApi, LobbyApiEventT *pMsg, LobbySessionT *pSession);   // 0x21B220

// the four PERSONAS names the lobby sent (+0x80 of the session) and their count
typedef struct LobbyPersonaListT
{
    char aName[4][0x20];
    int iCount;                 // +0x80
} LobbyPersonaListT;

// one XBOX_REMAP entry (0x41CE00: eight and an empty one as the end): a rule for the sockets, SocketXmapT in buddyclient.cpp
typedef struct LobbyHostT
{
    unsigned int uAddr;     // addresses of this network ..
    unsigned int uMask;
    int iKey;               // .. become this address, that of EA's server
} LobbyHostT;
LobbyHostT g_aLobbyHosts[9];                    // 0x41CE00

// FUNCTION: 0x0021AE50 _LobbySessionParseList
// Reads up to four items of at most 0x1F characters.
static void LobbySessionParseList(LobbyPersonaListT *pList, const char *pName, const char *pRecord)
{
    int i;

    for (i = 0; i < 4; i++)
    {
        if (TagFieldGetListItem(TagFieldFind(pRecord, pName), pList->aName[i], 0x20, "", i, 0x2C) < 1)
        {
            break;
        }
    }
    pList->iCount = i;
}

// FUNCTION: 0x0021AEB0 _LobbyRemapInit
// Loads the XBOX_REMAP list ("network mask title id", the last is not used) of the server's configuration into g_aLobbyHosts
// and gives it to the socket layer; host names are answered with the first network's address, so they end at EA's server too
static void LobbyRemapInit(LobbySessionT *pSession)
{
    char aC[0x40];
    char aItem[0x40];
    char aB[0x40];
    char aA[0x40];
    const char *pRecord;
    const char *pList;
    int iCount;
    int i;

    pRecord = (const char *)LobbyApiGetRecord(SESSION_API(pSession->pApi), 'conf');
    if (pRecord == 0)
    {
        return;
    }
    pList = TagFieldFind(pRecord, "XBOX_REMAP");
    if (pList == 0)
    {
        pList = "10.40.0.0 255.255.0.0 45410000,159.153.224.0 255.255.240.0 45410000";
    }
    memset(g_aLobbyHosts, 0, sizeof(g_aLobbyHosts));
    i = 0;
    iCount = 0;
    for (; iCount < 8; i++)
    {
        if (TagFieldGetListItem(pList, aItem, 0x40, "", i, 0x2C) <= 0)
        {
            break;
        }
        if (sscanf(aItem, "%s %s %s,", aA, aB, aC) == 3)
        {
            g_aLobbyHosts[iCount].uAddr = SocketInTextGetAddr(aA);
            g_aLobbyHosts[iCount].uMask = SocketInTextGetAddr(aB);
            g_aLobbyHosts[iCount].iKey = NetConnStatus('host', 0, 0);
            iCount++;
        }
    }
    if (iCount > 0)
    {
        if (NetConnStatus('secu', 0, 0) != 0)
        {
            SocketControl('xmap', 0, (int)g_aLobbyHosts, 0);
            SocketControl('xdns', g_aLobbyHosts[0].uAddr, 0, 0);
        }
    }
}

// FUNCTION: 0x0021AFE0 _LobbySessionAddInfo
// Adds the fields that tell the server which Xbox Live user this is: the user id (as XUID and as MID), the flags that come
// with it (bit 17: he may not buy, by its name) and this Xbox's MAC address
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
    LobbyApiDelHandler(SESSION_API(pSession->pApi),pSession->iMsgHandler);
    LobbyApiDelHandler(SESSION_API(pSession->pApi),pSession->iPollHandler);
    OnlineFree(pSession);
}

// how the step iState is going: iStatus while it is the current one, LOBBYSTEP_DONE when the session is in another
// FUNCTION: 0x0021B0D0 _LobbySessionGetResult
int LobbySessionGetResult(LobbySessionT *pSession, int iState)
{
    if (pSession->aState[pSession->iDepth] == iState)
    {
        return pSession->iStatus;
    }
    return LOBBYSTEP_DONE;
}

// FUNCTION: 0x0021B0F0 _LobbySessionGetState
int LobbySessionGetState(LobbySessionT *pSession)
{
    return pSession->aState[pSession->iDepth];
}

// the last message of the server: its error and its record
// FUNCTION: 0x0021B100 _LobbySessionGetInfo
void LobbySessionGetInfo(LobbySessionT *pSession, LobbySessionInfoT *pInfo)
{
    memset(pInfo, 0, sizeof(*pInfo));
    pInfo->iInfo294 = pSession->iInfo294;
    pInfo->iLastError = pSession->iLastError;
    pInfo->pLastRecord = pSession->aLastRecord;
}

// called in each LobbyApiUpdate (event kind 5): tells the caller of LobbySessionSend that the step has ended or
// failed. A refusal (iError -1) is told once; after a disconnect (iError 0) the callback stays and is called at every event 5.
// These stop when the api is 'offl', so it repeats only while no server was named ('down'), until the api's time limit.
// iA and iB are the api and the event, both unused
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
        iResult = LOBBYSTEP_DONE;
    }
    if (iResult == LOBBYSTEP_DONE || iResult == LOBBYSTEP_FAILED)
    {
        pSession->pCallback(pSession, pSession->iPending, iResult, pSession->pUser);
        if (iResult == LOBBYSTEP_DONE || pSession->iError == -1)
        {
            pSession->pCallback = 0;
            pSession->iPending = -1;
        }
    }
}

// FUNCTION: 0x0021B1A0 _LobbySessionSetState
// the states stand on a stack: LOBBYSESSION_BACK goes back one, LOBBYSESSION_NONE goes back to the start, else iState becomes
// the current one (iAdvance 1: on top of the old one)
void LobbySessionSetState(LobbySessionT *pSession, int iState, int iAdvance)
{
    if (iState >= LOBBYSESSION_STATES && iState != LOBBYSESSION_BACK)
    {
        return;
    }
    if (iState == LOBBYSESSION_BACK)
    {
        if (pSession->iDepth > 0)
        {
            pSession->iDepth--;
        }
        return;
    }
    if (iState == LOBBYSESSION_NONE)
    {
        while (pSession->aState[pSession->iDepth] != LOBBYSESSION_NONE)
        {
            LobbySessionSetState(pSession, LOBBYSESSION_BACK, 1);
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

// the answer to the request for the persona ('pers'), the last step: signed in, or an error
// FUNCTION: 0x0021B220 _LobbySessionOnSendReply
void LobbySessionOnSendReply(void *pApi, LobbyApiEventT *pMsg, LobbySessionT *pSession)
{
    (void)pApi;
    if (pMsg->pData != 0)
    {
        TagFieldCopyStr(pSession->aLastRecord, 0x200, (const char *)pMsg->pData);
    }
    else
    {
        pSession->aLastRecord[0] = 0;
    }
    pSession->iLastError = pMsg->iArg;
    if (pMsg->iArg == 0)
    {
        if (pSession->iDepth < 15)
        {
            pSession->iDepth++;
            pSession->aState[pSession->iDepth] = LOBBYSESSION_SIGNED_IN;
        }
        pSession->iStatus = LOBBYSTEP_WAITS;
        pSession->cAutoSignIn = 0;
        return;
    }
    pSession->cAutoSignIn = 0;
    pSession->iStatus = LOBBYSTEP_FAILED;
    pSession->iError = -1;
}

// FUNCTION: 0x0021B2A0 _LobbySessionOnReply
// the answer to the sign-in ('auth'). When it is good, the persona is asked for at once; the refusals 'tosa', 'shar' and
// 'dupl' lead to states of their own
void LobbySessionOnReply(void *pApi, LobbyApiEventT *pMsg, LobbySessionT *pSession)
{
    char aRec[0x100];
    char aTmp[0x100];
    int iCode;

    (void)pApi;
    if (pMsg->pData != 0)
    {
        TagFieldCopyStr(pSession->aLastRecord, 0x200, (const char *)pMsg->pData);
    }
    else
    {
        pSession->aLastRecord[0] = 0;
    }
    pSession->iLastError = pMsg->iArg;
    iCode = pMsg->iArg;
    if (iCode == 0)
    {
        TagFieldGetString(TagFieldFind((const char *)pMsg->pData, "NAME"), pSession->aAccount, 0x14, "");
        LobbySessionParseList((LobbyPersonaListT *)pSession->aPersonas, "PERSONAS", (const char *)pMsg->pData);
        LobbyRemapInit(pSession);
        aRec[0] = 0;
        TagFieldSetString(aRec, 0x100, "GTAG", pSession->aAccount);
        const char *pCpat = TagFieldFind((const char *)pMsg->pData, "CPAT");
        if (pCpat != 0)
        {
            TagFieldGetString(pCpat, aTmp, 0x100, "");
            NetMd5Digest(aTmp, -1, pSession->aCdev, 0x21);
            TagFieldSetString(aRec, 0x100, "CDEV", pSession->aCdev);
        }
        LobbySessionAddInfo(aRec, 0x100);
        pSession->iRequest = LobbyApiRequest(SESSION_API(pSession->pApi), 'pers', aRec, (LobbyApiCallbackT)LobbySessionOnSendReply, pSession);
        pSession->iStatus = LOBBYSTEP_RUNNING;
        return;
    }
    if (iCode == 'tosa')
    {
        if (pSession->iDepth < 15)
        {
            pSession->aState[pSession->iDepth] = LOBBYSESSION_TERMS;
        }
        pSession->iStatus = LOBBYSTEP_WAITS;
        return;
    }
    if (iCode == 'shar')
    {
        if (pSession->iDepth < 15)
        {
            pSession->aState[pSession->iDepth] = LOBBYSESSION_SHARE;
        }
        pSession->iStatus = LOBBYSTEP_WAITS;
        return;
    }
    if (iCode == 'dupl')
    {
        if (pSession->iDepth < 15)
        {
            pSession->iDepth++;
            pSession->aState[pSession->iDepth] = LOBBYSESSION_DUPLICATE;
        }
        pSession->iStatus = LOBBYSTEP_WAITS;
        return;
    }
    pSession->iStatus = LOBBYSTEP_FAILED;
    pSession->iError = -1;
}

// FUNCTION: 0x0021B470 _LobbySessionOnMsg
// the lobby's connection has changed: once connected, signs in with the gamertag (or waits for the caller to
// do it); a disconnect ends the session with an error
void LobbySessionOnMsg(void *pApi, LobbyApiEventT *pMsg, LobbySessionT *pSession)
{
    char *pRecord;

    (void)pApi;
    if (pMsg->pData != 0)
    {
        TagFieldCopyStr(pSession->aLastRecord, 0x200, (const char *)pMsg->pData);
    }
    else
    {
        pSession->aLastRecord[0] = 0;
    }
    pSession->iLastError = pMsg->iArg;
    if (pMsg->iCmd == 'conn')
    {
        if (pSession->cAutoSignIn == 1)
        {
            pRecord = pSession->aRequest;
            *pRecord = 0;
            TagFieldSetString(pRecord, 0x200, "GTAG", pSession->aGtag);
            LobbySessionAddInfo(pRecord, 0x200);
            pSession->iRequest = LobbyApiRequest(SESSION_API(pSession->pApi), 'auth', pRecord, (LobbyApiCallbackT)LobbySessionOnReply, pSession);
            pSession->iStatus = LOBBYSTEP_RUNNING;
        }
        else
        {
            if (pSession->iDepth < 15)
            {
                pSession->iDepth++;
                pSession->aState[pSession->iDepth] = LOBBYSESSION_SIGN_IN;
            }
            pSession->iStatus = LOBBYSTEP_WAITS;
        }
    }
    if (pMsg->iCmd == 'disc')
    {
        pSession->iStatus = LOBBYSTEP_FAILED;
        pSession->iError = 0;
        if (pMsg->iArg != 'down' && pMsg->iArg != 'time')
        {
            pSession->iLastError = 'disc';
        }
    }
}

// a session that has done nothing yet. It hears of the connection and of each update through two handlers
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
    pSession->aState[0] = LOBBYSESSION_NONE;
    pSession->iDepth = 0;
    pSession->iStatus = LOBBYSTEP_WAITS;
    pSession->iMessages = iArg;
    pSession->iMsgHandler = LobbyApiSetHandler(SESSION_API(pApi),3, (void *)LobbySessionOnMsg, pSession);
    pSession->iPollHandler = LobbyApiSetHandler(SESSION_API(pApi),5, (void *)LobbySessionPoll, pSession);
    return pSession;
}

// FUNCTION: 0x0021B5D0 _LobbySessionSend
// carries out what the state iState, which must be the current one, waits for: connect, sign in, answer the terms of
// service, answer the questions about mail; pCallback hears of the end. -1 in another state or when it can't connect, -2
// while a request is open or after an error
int LobbySessionSend(LobbySessionT *pSession, int iState, const char *pParam, LobbySessionCbT pCallback, void *pUser)
{
    char aName[0x40];
    int iPort;
    int iTime;

    if (iState != pSession->aState[pSession->iDepth])
    {
        return -1;
    }
    if (pSession->iStatus != LOBBYSTEP_WAITS)
    {
        return -2;
    }
    if (iState == LOBBYSESSION_CONNECT)
    {
        TagFieldGetString(TagFieldFind(pParam, "NAME"), aName, 0x40, "");
        iPort = TagFieldGetNumber(TagFieldFind(pParam, "PORT"), 0);
        iTime = TagFieldGetNumber(TagFieldFind(pParam, "TIME"), 120000);
        if (LobbyApiConnect(SESSION_API(pSession->pApi), aName, iPort, 0, 0, iTime) < 0)
        {
            return -1;
        }
        pSession->iStatus = LOBBYSTEP_RUNNING;
    }
    else
    {
        if (iState == LOBBYSESSION_SIGN_IN)
        {
            TagFieldCopyStr(pSession->aRequest, 0x200, pParam);
            LobbySessionAddInfo(pSession->aRequest, 0x200);
            pSession->iRequest = LobbyApiRequest(SESSION_API(pSession->pApi), 'auth', pSession->aRequest, (LobbyApiCallbackT)LobbySessionOnReply, pSession);
            pSession->iStatus = LOBBYSTEP_RUNNING;
        }
        else if (iState == LOBBYSESSION_TERMS)
        {
            TagFieldSetText(pSession->aRequest, 0x200, "TOS", pParam);
            if (pSession->iLastError == 'tosa')
            {
                pSession->iRequest = LobbyApiRequest(SESSION_API(pSession->pApi), 'auth', pSession->aRequest, (LobbyApiCallbackT)LobbySessionOnReply, pSession);
                pSession->iStatus = LOBBYSTEP_RUNNING;
            }
            else if (pSession->iDepth < 15)
            {
                pSession->aState[pSession->iDepth] = LOBBYSESSION_SHARE;
            }
        }
        else if (iState == LOBBYSESSION_SHARE)
        {
            TagFieldSetText(pSession->aRequest, 0x200, "SPAM", pParam);
            TagFieldSetNumber(pSession->aRequest, 0x200, "SHARE", 1);
            pSession->iRequest = LobbyApiRequest(SESSION_API(pSession->pApi), 'auth', pSession->aRequest, (LobbyApiCallbackT)LobbySessionOnReply, pSession);
            pSession->iStatus = LOBBYSTEP_RUNNING;
        }
    }
    if (pSession->iStatus != LOBBYSTEP_RUNNING && pSession->aState[pSession->iDepth] == iState)
    {
        pSession->iPending = -1;
        return 0;
    }
    pSession->iPending = iState;
    pSession->pCallback = pCallback;
    pSession->pUser = pUser;
    return 0;
}

// for each state up to three states that the caller may go to, -1 = none; 0x3702F4
static const signed char s_aTransition[7][3] =
{
    {LOBBYSESSION_CONNECT, -1, -1},
    {-1, -1, -1},
    {LOBBYSESSION_SIGN_IN, -1, -1},
    {-1, -1, -1},
    {-1, -1, -1},
    {LOBBYSESSION_NONE, LOBBYSESSION_NONE, LOBBYSESSION_NONE},
    {LOBBYSESSION_NONE, LOBBYSESSION_NONE, LOBBYSESSION_NONE}
};

// FUNCTION: 0x0021B7D0 _LobbySessionTransition
// goes to the state iEvent, if the table allows it from the current one, or with LOBBYSESSION_BACK back one. The search must
// set a flag when it finds it
void LobbySessionTransition(LobbySessionT *pSession, int iEvent)
{
    int iState;
    int i;
    int bFound;

    iState = pSession->aState[pSession->iDepth];
    if (iEvent != LOBBYSESSION_BACK)
    {
        bFound = 0;
        for (i = 0; i < 3; i++)
        {
            if (s_aTransition[iState][i] == iEvent)
            {
                bFound = 1;
                break;
            }
        }
        if (!bFound)
        {
            return;
        }
        if (iState == LOBBYSESSION_TERMS)
        {
            LobbySessionSetState(pSession, iEvent, 0);
            return;
        }
    }
    LobbySessionSetState(pSession, iEvent, 1);
}

}
