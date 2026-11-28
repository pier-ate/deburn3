// EA online SDK: XlUser, the Xbox Live user list (.text 0x210710-0x210DE0, config/tu_split_eaonline.csv).
// Non-/GL C compiled as C++ with C linkage (tools/srcsets.py; see src/eaonline/tagfield.cpp).
#include "eaonline/xluserxbox.h"
#include "eaonline/netconnxbox.h"
#include "eaonline/tagfield.h"

#include <string.h>   // memset: an intrinsic under /O2

extern "C" {

// the result of the last NetConn state when an XlUser was destroyed (.bss 0x41CD30: state, 0x41CD34: tag)
unsigned int g_XlUserLastTag;
int g_XlUserLastState;

// FUNCTION: 0x00210710 _XlUserFn_210710 (static: plain /O2 passes the config in EDI and the ref in ESI, ea3e)
static void XlUserFn_210710(XlUserRefT *pRef, void *pCfg)
{
    const char *pSrc;
    char *pDst;
    int iResult;

    NetConnClose();
    pSrc = (const char *)pCfg + 8;
    pDst = pRef->aName;
    while ((*pDst++ = *pSrc++) != '\0')
    {
    }
    iResult = NetConnConnect(pCfg, pRef->aServer);
    if (iResult > 0)
    {
        pRef->iError = 2;
        pRef->iPending = 3;
    }
    else
    {
        if (iResult == 0)
        {
            pRef->iState = 4;
        }
        else
        {
            pRef->uTag = '-svc';
            pRef->iError = 3;
            pRef->iIndex = 0;
        }
        pRef->iPending = 0;
        pRef->bFlag = 0;
    }
}

// FUNCTION: 0x002107B0 _XlUserUpdate (the two flag tests as if / else if, not one `||`: ea3e's permuter run found it)
void XlUserUpdate(XlUserRefT *pRef)
{
    int iResult;
    int iFlag;
    unsigned int uTag;
    unsigned int aVoice[3];

    if (pRef->iPending == 1)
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
        if (((int)(pRef->uTimeout - NetConnElapsed()) < 0) || (iFlag == 1))
        {
            pRef->iState = 2;
            pRef->iError = 0;
            pRef->iPending = 2;
        }
    }
    if (pRef->iPending == 2)
    {
        iResult = NetConnQuery(0, pRef, 16);
        if (iResult == -3)
        {
            pRef->iError = 3;
            pRef->iIndex = 8;
            pRef->iPending = 0;
        }
        else if (iResult == -2)
        {
            pRef->iError = 1;
        }
        else if (iResult == -1)
        {
            pRef->iState = 3;
            pRef->iError = 0;
        }
        else
        {
            pRef->iNetCfg = iResult;
            if (pRef->bFlag == 0)
            {
                pRef->iState = 2;
                pRef->iError = 0;
            }
            else
            {
                XlUserFn_210710(pRef, pRef);
            }
        }
    }
    if (pRef->iPending == 3)
    {
        pRef->uTag = NetConnStatus('conn', 0, 0);
        if (pRef->uTag == '+onl')
        {
            NetConnStatus('xuid', aVoice, 12);
            pRef->bVoice = (unsigned char)((aVoice[2] >> 16) & 1);
            pRef->iState = 5;
            pRef->iError = 0;
            pRef->bFlag = 0;
        }
        if ((pRef->uTag & 0xff000000) == 0x2d000000)
        {
            pRef->iError = 3;
            pRef->iPending = 0;
        }
    }
}

// FUNCTION: 0x00210940 _XlUserCreate
XlUserRefT *XlUserCreate(XlUserEntryT *pUsers)
{
    XlUserRefT *pRef;

    pRef = (XlUserRefT *)DirtyMemAlloc(sizeof(XlUserRefT));
    if (pRef == 0)
    {
        return 0;
    }
    memset(pRef, 0, sizeof(XlUserRefT));
    pRef->pUsers = pUsers;
    pRef->iState = 1;
    pRef->iError = 0;
    pRef->iPending = 1;
    NetConnIdleAdd((NetConnIdleProcT *)XlUserUpdate, pRef);
    pRef->uTimeout = NetConnElapsed() + 15000;
    return pRef;
}

// FUNCTION: 0x002109B0 _XlUserDestroy (NONMATCHING the game loads both fields, then pushes the free argument, then stores;
// ours stores between; tried: locals for both fields, global order; best score 8)
void XlUserDestroy(XlUserRefT *pRef)
{
    NetConnIdleDel((NetConnIdleProcT *)XlUserUpdate, pRef);
    g_XlUserLastState = pRef->iState;
    g_XlUserLastTag = pRef->uTag;
    OnlineFree(pRef);
}

// FUNCTION: 0x002109F0 _XlUserStatus (NONMATCHING the state compare sits before the status lea / NUL store in the game, 2
// moved rows; tried: compare into a local first (worse, 25); best score 8)
char *XlUserStatus(XlUserRefT *pRef, int iState)
{
    char *pStatus = pRef->aStatus;

    *pStatus = '\0';
    if (iState == pRef->iState)
    {
        if ((iState == 3) || (iState == 4))
        {
            TagFieldSetNumber(pStatus, 128, "NUMUSR", pRef->iNetCfg);
            TagFieldSetNumber(pStatus, 128, "USRPTR", (int)pRef);
        }
        if (iState == 5)
        {
            TagFieldSetNumber(pStatus, 128, "VOCBAN", pRef->bVoice);
            TagFieldSetString(pStatus, 128, "GAMERTAG", pRef->aName);
        }
    }
    return pStatus;
}

// FUNCTION: 0x00210A80 _XlUserFn_210A80
int XlUserFn_210A80(XlUserRefT *pRef, int iState, const char *pRecord)
{
    char *pCfg;

    if (iState != pRef->iState)
    {
        return -1;
    }
    if (iState == 3)
    {
        pCfg = (char *)TagFieldGetNumber(TagFieldFind(pRecord, "NETCFG"), 0);
        if (pCfg != 0)
        {
            TagFieldGetString(TagFieldFind(pRecord, "SERVICEID"), pRef->aServer, 16, "dev");
            XlUserFn_210710(pRef, pCfg);
        }
        return 0;
    }
    if (iState == 4)
    {
        pCfg = (char *)TagFieldGetNumber(TagFieldFind(pRecord, "NETCFG"), 0);
        if (pCfg != 0)
        {
            int iResult;

            TagFieldGetString(TagFieldFind(pRecord, "PASSCODE"), pCfg + 0x44, 60, "");
            iResult = NetConnConnect(pCfg, pRef->aServer);
            if (iResult > 0)
            {
                pRef->iError = 2;
                pRef->iPending = 3;
                return 0;
            }
            else if (iResult == 0)
            {
                pRef->iError = 3;
                pRef->uTag = '-pin';
            }
            else
            {
                pRef->iError = 3;
                pRef->uTag = '-svc';
                pRef->iIndex = 0;
            }
        }
    }
    return 0;
}

// tags that map to a user table slot (.rdata 0x36F7E8, eight entries)
static const unsigned int _XlUser_aTags[8] =
{
    '-upd', '-bsy', '-act', '-msg', '-inv', '-pin', '-dup', 0
};

// FUNCTION: 0x00210BB0 _XlUserFn_210BB0 (NONMATCHING the tag-table loop: the game reloads uTag into EDX each iteration,
// ours compares against a hoisted register; tried: while-with-break; best score 7)
XlUserEntryT *XlUserFn_210BB0(XlUserRefT *pRef, int iState)
{
    XlUserEntryT *pEntry = 0;
    unsigned int uIndex;

    if (iState != pRef->iState)
    {
        return pEntry;
    }
    if ((iState == 1) || (iState == 2))
    {
        pEntry = pRef->pUsers + pRef->iIndex;
    }
    if ((iState == 3) || (iState == 4))
    {
        uIndex = 0;
        if (pRef->uTag != '-svc')
        {
            while ((uIndex < 8) && (pRef->uTag != _XlUser_aTags[uIndex++]))
            {
            }
        }
        pEntry = pRef->pUsers + uIndex;
    }
    pRef->iError = 0;
    pRef->bFlag = 0;
    return pEntry;
}

// FUNCTION: 0x00210C40 _XlUserFn_210C40
int XlUserFn_210C40(XlUserRefT *pRef, XlUserEntryT *pEntry)
{
    return (int)(pEntry - pRef->pUsers);
}

// FUNCTION: 0x00210C60 _XlUserGetError
int XlUserGetError(XlUserRefT *pRef, int iState)
{
    if (pRef->iState == iState)
    {
        return pRef->iError;
    }
    return 4;
}

// FUNCTION: 0x00210C80 _XlUserSetState
void XlUserSetState(XlUserRefT *pRef, int iState)
{
    if (iState < 6)
    {
        if (iState == 2)
        {
            pRef->iPending = 2;
        }
        pRef->iState = iState;
    }
}

// FUNCTION: 0x00210CB0 _XlUserGetState
int XlUserGetState(XlUserRefT *pRef)
{
    return pRef->iState;
}

// the Xbox launch record (LAUNCH_DATA, 0xC00 bytes) the dashboard gets: [0] the reason code, [1] a copy of it,
// [4] the caller's argument
typedef struct XlUserLaunchT
{
    unsigned int uCode;
    unsigned int uCode2;
    unsigned int aPad[2];
    unsigned int uArg;
    unsigned int aRest[0x2FB];
} XlUserLaunchT;

int __stdcall XLaunchNewImageA(const char *pPath, XlUserLaunchT *pData);   // 0x1CFF88 (XAPI)
int __stdcall XOnlineFn_31AAD1(int iFlags);                         // 0x31AAD1 (XONLINE: shuts the session down)
int __stdcall XOnlineFn_31ABF3(void *pInfo);                        // 0x31ABF3 (XONLINE: the signed-in user's info)
void *EaFn_243880(void *pDst, const void *pSrc, unsigned int uSize);   // 0x243880 (CRT memcpy)

// FUNCTION: 0x00210CC0 _XlUserLaunch
// leave the game for the dashboard (reason by the NetConn tag), pRef 0 = the last destroyed user's state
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
        if ((iState == 1) || (uTag == '-svc'))
        {
            launch.uCode = 6;
            XNetCleanup();
        }
        else if ((uTag == '-act') || (uTag == '-inv') || (uTag == '-msg'))
        {
            launch.uCode = 8;
        }
        else
        {
            launch.uCode = 7;
            XNetCleanup();
        }
        launch.uCode2 = launch.uCode;
        XLaunchNewImageA(0, &launch);
    }
    else
    {
        XOnlineFn_31AAD1(4);
    }
}

// FUNCTION: 0x00210D80 _XlUserGetName (NONMATCHING the game keeps a zero in ESI (xor esi,esi before the call; `mov eax,esi` for the result==1 return) so ours lacks push/pop esi and has `xor eax,eax`; tried: local iNone = 0, buffer 0x98/0x9C; best score 29)
// the signed-in user's gamertag into pOut (when there is room); 1 when it is there, else 0 / the error
int XlUserGetName(char *pOut, unsigned int uSize)
{
    unsigned char aInfo[0x9C];
    int iResult;
    int iNone = 0;

    iResult = XOnlineFn_31ABF3(aInfo);
    if (iResult == 0)
    {
        if ((pOut != 0) && (uSize >= 1))
        {
            EaFn_243880(pOut, aInfo + 0x39, aInfo[0x34]);
        }
        return 1;
    }
    if (iResult == 1)
    {
        iResult = iNone;
    }
    return iResult;
}

}
