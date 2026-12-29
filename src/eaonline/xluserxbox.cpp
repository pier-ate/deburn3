// EA online SDK: XlUser, the Xbox Live accounts on this console and signing in with one of them.
// C code, compiled without /GL (see tagfield.cpp).
#include "eaonline/xluserxbox.h"
#include "eaonline/netconnxbox.h"
#include "eaonline/tagfield.h"

#include <string.h>   // memset: an intrinsic under /O2

extern "C" {

// state and NetConn status of the XlUser destroyed last, for XlUserLaunch (.bss 0x41CD30: state, 0x41CD34: tag).
// They must be static, with an initialiser, which keeps them in this order in memory
static int g_XlUserLastState = 0;
static unsigned int g_XlUserLastTag = 0;

// FUNCTION: 0x00210710 _XlUserSignIn
// signs in with the account pCfg, or asks for its pass code first
static void XlUserSignIn(XlUserRefT *pRef, void *pCfg)
{
    const char *pSrc;
    char *pDst;
    int iResult;

    NetConnClose();
    pSrc = ((const NetConnConfigT *)pCfg)->aName;
    pDst = pRef->aName;
    while ((*pDst++ = *pSrc++) != '\0')
    {
    }
    iResult = NetConnConnect(pCfg, pRef->aServer);
    if (iResult > 0)
    {
        pRef->iError = XLUSERSTATUS_SIGNING_IN;
        pRef->iPending = XLUSERWAIT_SIGN_IN;
    }
    else
    {
        if (iResult == 0)
        {
            pRef->iState = XLUSERSTATE_PASS_CODE;
        }
        else
        {
            pRef->uTag = '-svc';
            pRef->iError = XLUSERSTATUS_FAILED;
            pRef->iMessage = 0;
        }
        pRef->iPending = XLUSERWAIT_NOTHING;
        pRef->bAutoSignIn = 0;
    }
}

// FUNCTION: 0x002107B0 _XlUserUpdate
// called in every NetConnIdle. Waits for the network (at most 15 seconds), then lists the accounts, over and over, as memory
// units come and go, until one is chosen (XlUserAnswer); then waits for the sign-in. The two flag
// tests must stay an if / else if, not one `||`
void XlUserUpdate(XlUserRefT *pRef)
{
    int iResult;
    int iFlag;
    unsigned int uTag;
    unsigned int aVoice[3];

    if (pRef->iPending == XLUSERWAIT_NETWORK)
    {
        iFlag = 0;
        uTag = NetConnStatus('star', 0, 0);
        pRef->uTag = uTag;
        if (uTag == '+isp')
        {
            iFlag = 1;
        }
        else if ((uTag & 0xff000000) == 0x2d000000)
        {
            iFlag = 1;
        }
        if (((int)(pRef->uTimeout - NetTick()) < 0) || (iFlag == 1))
        {
            pRef->iState = XLUSERSTATE_READING;
            pRef->iError = XLUSERSTATUS_OK;
            pRef->iPending = XLUSERWAIT_ACCOUNTS;
        }
    }
    if (pRef->iPending == XLUSERWAIT_ACCOUNTS)
    {
        iResult = NetConnQuery(0, pRef, 16);
        if (iResult == -3)
        {
            pRef->iError = XLUSERSTATUS_FAILED;
            pRef->iMessage = 8;
            pRef->iPending = XLUSERWAIT_NOTHING;
        }
        else if (iResult == -2)
        {
            pRef->iError = XLUSERSTATUS_MEMORY_UNITS;
        }
        else if (iResult == -1)
        {
            pRef->iState = XLUSERSTATE_CHOOSE;
            pRef->iError = XLUSERSTATUS_OK;
        }
        else
        {
            pRef->iAccounts = iResult;
            if (pRef->bAutoSignIn == 0)
            {
                pRef->iState = XLUSERSTATE_READING;
                pRef->iError = XLUSERSTATUS_OK;
            }
            else
            {
                XlUserSignIn(pRef, pRef);
            }
        }
    }
    if (pRef->iPending == XLUSERWAIT_SIGN_IN)
    {
        pRef->uTag = NetConnStatus('conn', 0, 0);
        if (pRef->uTag == '+onl')
        {
            NetConnStatus('xuid', aVoice, 12);
            pRef->bVoice = (unsigned char)((aVoice[2] >> 16) & 1);
            pRef->iState = XLUSERSTATE_SIGNED_IN;
            pRef->iError = XLUSERSTATUS_OK;
            pRef->bAutoSignIn = 0;
        }
        if ((pRef->uTag & 0xff000000) == 0x2d000000)
        {
            pRef->iError = XLUSERSTATUS_FAILED;
            pRef->iPending = XLUSERWAIT_NOTHING;
        }
    }
}

// FUNCTION: 0x00210940 _XlUserCreate
XlUserRefT *XlUserCreate(OnlineMessageT *pMessages)
{
    XlUserRefT *pRef;

    pRef = (XlUserRefT *)DirtyMemAlloc(sizeof(XlUserRefT));
    if (pRef == 0)
    {
        return 0;
    }
    memset(pRef, 0, sizeof(XlUserRefT));
    pRef->pMessages = pMessages;
    pRef->iState = XLUSERSTATE_STARTING;
    pRef->iError = XLUSERSTATUS_OK;
    pRef->iPending = XLUSERWAIT_NETWORK;
    NetConnIdleAdd((NetConnIdleProcT *)XlUserUpdate, pRef);
    pRef->uTimeout = NetTick() + 15000;
    return pRef;
}

// FUNCTION: 0x002109B0 _XlUserDestroy
void XlUserDestroy(XlUserRefT *pRef)
{
    NetConnIdleDel((NetConnIdleProcT *)XlUserUpdate, pRef);
    g_XlUserLastState = pRef->iState;
    g_XlUserLastTag = pRef->uTag;
    OnlineFree(pRef);
}

// FUNCTION: 0x002109F0 _XlUserStatus
// a record about the state iState, empty when that isn't the current one: before the sign-in the number of accounts and where
// they stand in memory, after it the gamertag and whether its voice is banned. It must read the member
// at every use, without a local pointer
char *XlUserStatus(XlUserRefT *pRef, int iState)
{
    pRef->aStatus[0] = '\0';
    if (iState == pRef->iState)
    {
        if ((iState == XLUSERSTATE_CHOOSE) || (iState == XLUSERSTATE_PASS_CODE))
        {
            TagFieldSetNumber(pRef->aStatus, 128, "NUMUSR", pRef->iAccounts);
            TagFieldSetNumber(pRef->aStatus, 128, "USRPTR", (int)pRef);
        }
        if (iState == XLUSERSTATE_SIGNED_IN)
        {
            TagFieldSetNumber(pRef->aStatus, 128, "VOCBAN", pRef->bVoice);
            TagFieldSetString(pRef->aStatus, 128, "GAMERTAG", pRef->aName);
        }
    }
    return pRef->aStatus;
}

// FUNCTION: 0x00210A80 _XlUserAnswer
// the answer to what the state iState asks: the chosen account (NETCFG), or the account with its pass code (PASSCODE).
// A wrong pass code gives the message '-pin'. Returns 0, or -1 when iState isn't the current state
int XlUserAnswer(XlUserRefT *pRef, int iState, const char *pRecord)
{
    char *pCfg;

    if (iState != pRef->iState)
    {
        return -1;
    }
    if (iState == XLUSERSTATE_CHOOSE)
    {
        pCfg = (char *)TagFieldGetNumber(TagFieldFind(pRecord, "NETCFG"), 0);
        if (pCfg != 0)
        {
            TagFieldGetString(TagFieldFind(pRecord, "SERVICEID"), pRef->aServer, 16, "dev");
            XlUserSignIn(pRef, pCfg);
        }
        return 0;
    }
    if (iState == XLUSERSTATE_PASS_CODE)
    {
        pCfg = (char *)TagFieldGetNumber(TagFieldFind(pRecord, "NETCFG"), 0);
        if (pCfg != 0)
        {
            int iResult;

            TagFieldGetString(TagFieldFind(pRecord, "PASSCODE"), pCfg + 0x44, 60, "");
            iResult = NetConnConnect(pCfg, pRef->aServer);
            if (iResult > 0)
            {
                pRef->iError = XLUSERSTATUS_SIGNING_IN;
                pRef->iPending = XLUSERWAIT_SIGN_IN;
                return 0;
            }
            else if (iResult == 0)
            {
                pRef->iError = XLUSERSTATUS_FAILED;
                pRef->uTag = '-pin';
            }
            else
            {
                pRef->iError = XLUSERSTATUS_FAILED;
                pRef->uTag = '-svc';
                pRef->iMessage = 0;
            }
        }
    }
    return 0;
}

// The NetConn status of each entry of the message table (XlUserDefaultConfig), 0 = the last one (.rdata 0x36F7E4). With
// '-svc', which the search below does not compare
static const unsigned int _XlUser_aTags[9] =
{
    '-svc', '-upd', '-bsy', '-act', '-msg', '-inv', '-pin', '-dup', 0
};

// FUNCTION: 0x00210BB0 _XlUserGetMessage
// the message for a failure in the state iState, if that is the current one: until the accounts are read the one iMessage names,
// then the one for the NetConn status ("Error Loading" when it has none). With that the failure counts as dealt with
OnlineMessageT *XlUserGetMessage(XlUserRefT *pRef, int iState)
{
    OnlineMessageT *pEntry = 0;
    unsigned int uIndex;

    if (iState != pRef->iState)
    {
        return pEntry;
    }
    if ((iState == XLUSERSTATE_STARTING) || (iState == XLUSERSTATE_READING))
    {
        pEntry = pRef->pMessages + pRef->iMessage;
    }
    if ((iState == XLUSERSTATE_CHOOSE) || (iState == XLUSERSTATE_PASS_CODE))
    {
        uIndex = 0;
        if (pRef->uTag != '-svc')
        {
            // both sides must be read afresh, each into a register, in every round: that takes volatile and the
            // assignment together
            unsigned int uTag;

            while ((uIndex < 8) && ((uTag = *(volatile unsigned int *)&pRef->uTag) !=
                                    ((const volatile unsigned int *)_XlUser_aTags)[++uIndex]))
            {
            }
        }
        pEntry = pRef->pMessages + uIndex;
    }
    pRef->iError = XLUSERSTATUS_OK;
    pRef->bAutoSignIn = 0;
    return pEntry;
}

// FUNCTION: 0x00210C40 _XlUserMessageIndex
int XlUserMessageIndex(XlUserRefT *pRef, OnlineMessageT *pEntry)
{
    return (int)(pEntry - pRef->pMessages);
}

// FUNCTION: 0x00210C60 _XlUserGetError
int XlUserGetError(XlUserRefT *pRef, int iState)
{
    if (pRef->iState == iState)
    {
        return pRef->iError;
    }
    return XLUSERSTATUS_OTHER_STATE;
}

// FUNCTION: 0x00210C80 _XlUserSetState
void XlUserSetState(XlUserRefT *pRef, int iState)
{
    if (iState < XLUSERSTATE_END)
    {
        if (iState == XLUSERSTATE_READING)
        {
            pRef->iPending = XLUSERWAIT_ACCOUNTS;
        }
        pRef->iState = iState;
    }
}

// FUNCTION: 0x00210CB0 _XlUserGetState
int XlUserGetState(XlUserRefT *pRef)
{
    return pRef->iState;
}

// what the dashboard gets (the XDK's LD_LAUNCH_DASHBOARD, 0xC00 bytes): [0] the reason, which page to open, [1] a value the
// game gets back afterwards, here the reason again, [4] the caller's argument, in the part the XDK calls reserved
typedef struct XlUserLaunchT
{
    unsigned int uCode;
    unsigned int uCode2;
    unsigned int aPad[2];
    unsigned int uArg;
    unsigned int aRest[0x2FB];
} XlUserLaunchT;

int __stdcall XLaunchNewImageA(const char *pPath, XlUserLaunchT *pData);   // 0x1CFF88 (XAPI)
int __stdcall XOnlineTitleUpdate(int iFlags);                         // 0x31AAD1 (XONLINE: starts the update of this game)
int __stdcall XOnlineFriendsGetAcceptedGameInvite(void *pInfo);                        // 0x31ABF3 (XONLINE)

// the XDK's XONLINE_ACCEPTED_GAMEINVITE, which starts with the friend's XONLINE_FRIEND
typedef struct XlUserInviteT
{
    char aUnk00[0x34];
    unsigned char uStateSize;       // +0x34 StateDataSize
    char aState[32];                // +0x35 StateData: what the friend's game stored
    char aUnk55[0x9C - 0x55];
} XlUserInviteT;

// FUNCTION: 0x00210CC0 _XlUserLaunch
// leave the game for the dashboard, at the page that helps with the failed sign-in: 6 = network settings, 8 = the account
// (not current, or Xbox Live has a message), 7 = a new account; '-upd' starts the game's update. pRef 0 = the state of the
// XlUser destroyed last
void XlUserLaunch(XlUserRefT *pRef, const unsigned int *pArg)
{
    XlUserLaunchT launch;
    int iState;
    unsigned int uTag;

    if (pRef != 0)
    {
        iState = pRef->iState;
        uTag = pRef->uTag;
    }
    else
    {
        iState = g_XlUserLastState;
        uTag = g_XlUserLastTag;
    }
    if (uTag != '-upd')
    {
        memset(&launch, 0, sizeof(launch));
        if (pArg != 0)
        {
            launch.uArg = *pArg;
        }
        if ((iState == XLUSERSTATE_STARTING) || (uTag == '-svc'))
        {
            launch.uCode = 6;
            XOnlineCleanup();
        }
        else if ((uTag == '-act') || (uTag == '-inv') || (uTag == '-msg'))
        {
            launch.uCode = 8;
        }
        else
        {
            launch.uCode = 7;
            XOnlineCleanup();
        }
        launch.uCode2 = launch.uCode;
        XLaunchNewImageA(0, &launch);
    }
    else
    {
        XOnlineTitleUpdate(4);
    }
}

// FUNCTION: 0x00210D80 _XlUserGetAcceptedInvite
// a game invitation was accepted before the game started: the state text of the friend who invited goes into pOut (its size
// is not checked against uSize); 1 when there is one, 0 for none, else the error
int XlUserGetAcceptedInvite(char *pOut, unsigned int uSize)
{
    XlUserInviteT invite;
    int iErr;
    int iResult = 0;

    iErr = XOnlineFriendsGetAcceptedGameInvite(&invite);
    if (iErr == 0)
    {
        if ((pOut != 0) && (uSize >= 1))
        {
            strncpy(pOut, invite.aState, invite.uStateSize);
        }
        iResult = 1;
    }
    else if (iErr != 1)
    {
        iResult = iErr;
    }
    return iResult;
}

}
