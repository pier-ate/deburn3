// EA online SDK: the list of running pings, of another player's Xbox (by user id) or of EA's server. The XDK's QoS probes
// measure them; the functions here are polled until one has ended. No names are looked up. The ping cache (hashtable.cpp)
// uses it.
// C code, compiled without /GL (see tagfield.cpp).
#include "eaonline/hostlookup.h"
#include <string.h>   // strlen / memcpy: intrinsics under /O2

extern "C" {

void *DirtyMemAlloc(int iSize);                                     // 0x1B9070 (game allocator)
void OnlineFree(void *pMem);                                      // 0x1FEDC0 (game free)
unsigned int SocketNtohl(unsigned int uValue);                          // 0x214C20 (byte swap)
int NetConnStatus(unsigned int uSelect, void *pBuf, int iBufSize);  // 0x2155A0
int BuddyHexParse(__int64 *pValue, unsigned int uLength, const unsigned char *pText);   // 0x2206A0
int BuddyHexFormat(char *pDst, const unsigned __int64 *pValue);                        // 0x220700

// XDK (xnet / xonline) calls, called from here with these shapes (callee pops)
int __stdcall XNetQosRelease(void *pXn);                            // 0x339323
int __stdcall XNetQosLookup(int iA, void *pB, void *pC, void *pD, int iE, void *pF, void *pG, int iH, int iI, int iJ, int iK, EaDnsResultT **ppResult);   // 0x339307
int __stdcall XOnlineGetUserSession(int iA, EaXuidT xuid, int iB, int *pTask, void *pResult);   // 0x31AB16
int __stdcall XOnlineTaskContinue(int hTask);                       // 0x31AA80
int __stdcall XOnlineTaskClose(int hTask);                          // 0x31AA8B

// FUNCTION: 0x00226500 _EaDnsAdd
// adds a ping at the end of the list; pName (iNameLen bytes, < 0 = a text) is any data that the caller gets back with the
// result. The walk to the end must be a `for` with an empty body
static EaDnsNodeT *EaDnsAdd(const char *pName, int iNameLen, EaDnsListT *pList, int iType)
{
    EaDnsNodeT *pNode = (EaDnsNodeT *)DirtyMemAlloc(sizeof(EaDnsNodeT));
    EaDnsNodeT **ppLink;

    if (pNode == 0)
        return 0;
    memset(pNode, 0, sizeof(EaDnsNodeT));
    pNode->iType = iType;
    pNode->iId = pList->iNextId;
    pList->iNextId++;
    if (iNameLen < 0)
        iNameLen = (int)strlen(pName) + 1;
    if (iNameLen > 0x100)
        iNameLen = 0x100;
    else if (iNameLen == 0)
        goto nocopy;
    memcpy(pNode->aName, pName, iNameLen);
nocopy:
    pNode->iNameLen = iNameLen;
    for (ppLink = &pList->pFirst; *ppLink != 0; ppLink = &(*ppLink)->pNext)
    {
    }
    *ppLink = pNode;
    return pNode;
}

// FUNCTION: 0x002265A0 _EaDnsRemove
static void EaDnsRemove(EaDnsNodeT *pPrev, EaDnsNodeT *pNode)
{
    // pPrev: the list head (cast: pFirst is the first member) or a node whose pNext is searched
    while (pPrev->pNext != 0)
    {
        if (pPrev->pNext == pNode)
        {
            if (pPrev->pNext->pXn)
                XNetQosRelease(pPrev->pNext->pXn);
            pPrev->pNext = pPrev->pNext->pNext;
            OnlineFree(pNode);
            return;
        }
        pPrev = pPrev->pNext;
    }
}

// FUNCTION: 0x002265E0 _EaDnsStepUser
// one step of the ping of a user: first the user's session from Xbox Live, then a QoS probe of that Xbox. The player's own
// id gets 1 ms at once. States: 0 new, 1 waits for the session, 2 waits for the probe, 3 done, 4 failed
static void EaDnsStepUser(EaDnsNodeT *pNode)
{
    if (pNode->iState == 0)
    {
        EaXuidT xuid;

        NetConnStatus('xuid', &xuid, 12);
        // must be a local, not the condition itself
        int bSame = (pNode->xuid.uA == xuid.uA) && (pNode->xuid.uB == xuid.uB);

        if (!bSame)
        {
            pNode->iState = XOnlineGetUserSession(0, pNode->xuid, 0, &pNode->hTask, &pNode->aResult) ? 4 : 1;
        }
        else
        {
            pNode->iFlag = 1;
            pNode->iState = 3;
        }
    }
    if (pNode->iState == 1)
    {
        if (XOnlineTaskContinue(pNode->hTask) == 0x1500F0)      // XONLINETASK_S_SUCCESS
        {
            unsigned char *pOut60;
            unsigned char *pOut58;
            unsigned char *pOut34;

            pOut34 = pNode->aOut34;
            pOut58 = pNode->aOut58;
            pOut60 = pNode->aOut60;
            pNode->iState = XNetQosLookup(1, &pOut34, &pOut58, &pOut60, 0, 0, 0, 1, 0, 0, 0, &pNode->pXn) ? 4 : 2;
        }
        if (pNode->iState != 1)
        {
            XOnlineTaskClose(pNode->hTask);
            pNode->hTask = 0;
        }
    }
}

// starts the ping of EA's server: its address and its service id come from NetConn
// FUNCTION: 0x002266D0 _EaDnsStepHost
static void EaDnsStepHost(EaDnsNodeT *pNode)
{
    if (pNode->iState == 0)
    {
        unsigned int uServ;
        unsigned int uHost;

        uHost = SocketNtohl(NetConnStatus('host', 0, 0));
        uServ = NetConnStatus('serv', 0, 0);
        pNode->iState = XNetQosLookup(0, 0, 0, 0, 1, &uHost, &uServ, 1, 0, 0, 0, &pNode->pXn) ? 4 : 2;
    }
}

// FUNCTION: 0x00226740 _EaDnsPoll
// lets the pings go on up to the first one that is done or has failed and returns that one, else 0. Without Xbox Live every
// ping fails. The result is the median round trip in ms: 1 for less than 1, 0 for no answer (the XDK's 0xFFFF)
static EaDnsNodeT *EaDnsPoll(EaDnsListT *pList)
{
    EaDnsNodeT *pNode;

    for (pNode = pList->pFirst; pNode != 0; pNode = pNode->pNext)
    {
        if (NetConnStatus('onln', 0, 0) != 1)
            pNode->iState = 4;
        if (pNode->iState < 2)
        {
            if (pNode->iType == 0)
                EaDnsStepUser(pNode);
            if (pNode->iType == 1)
                EaDnsStepHost(pNode);
        }
        if (pNode->iState == 2)
        {
            if (pNode->pXn->uFlags & 1)
            {
                pNode->iFlag = pNode->pXn->uPort;
                if (pNode->iFlag == 0)
                    pNode->iFlag = 1;
                else if (pNode->iFlag == 0xFFFF)
                    pNode->iFlag = 0;
                pNode->iState = 3;
            }
        }
        if (pNode->iState == 3 || pNode->iState == 4)
            return pNode;
    }
    return 0;
}

// FUNCTION: 0x002267E0 _EaDnsCreate
EaDnsListT *EaDnsCreate(void)
{
    EaDnsListT *pList = (EaDnsListT *)DirtyMemAlloc(sizeof(EaDnsListT));

    if (pList == 0)
        return 0;
    memset(pList, 0, sizeof(EaDnsListT));
    pList->iNextId = 1;
    return pList;
}

// FUNCTION: 0x00226800 _EaDnsDestroy
void EaDnsDestroy(EaDnsListT *pList)
{
    EaDnsNodeT *pNode;

    for (pNode = pList->pFirst; pNode != 0; pNode = pList->pFirst)
    {
        EaDnsNodeT *pPrev = (EaDnsNodeT *)pList;

        // EaDnsRemove, expanded in place
        while (pPrev->pNext != 0)
        {
            if (pPrev->pNext == pNode)
            {
                if (pPrev->pNext->pXn)
                    XNetQosRelease(pPrev->pNext->pXn);
                pPrev->pNext = pPrev->pNext->pNext;
                OnlineFree(pNode);
                break;
            }
            pPrev = pPrev->pNext;
        }
    }
    OnlineFree(pList);
}

// starts a ping of the user pHex ("$" and 16 hex digits). Returns the ping's id, 0 without memory
// FUNCTION: 0x00226860 _EaDnsAddUser
int EaDnsAddUser(EaDnsListT *pList, const unsigned char *pHex, const char *pName, int iNameLen)
{
    EaDnsNodeT *pNode = EaDnsAdd(pName, iNameLen, pList, 0);

    if (pNode == 0)
        return 0;
    BuddyHexParse((__int64 *)&pNode->xuid, 12, pHex);
    return pNode->iId;
}

// starts a ping of EA's server; the caller's address (iUnused) is not used, see EaDnsStepHost
// FUNCTION: 0x002268A0 _EaDnsAddHost
int EaDnsAddHost(EaDnsListT *pList, int iUnused, const char *pName, int iNameLen)
{
    EaDnsNodeT *pNode = EaDnsAdd(pName, iNameLen, pList, 1);

    if (pNode == 0)
        return 0;
    return pNode->iId;
}

// takes a finished ping out of the list: its data into pBuf, the rest into pInfo. Returns the ping in ms, 0 when none has
// finished. A failed one is taken out too and also gives 0, so the caller doesn't hear of it
// FUNCTION: 0x002268C0 _EaDnsGetResult
int EaDnsGetResult(EaDnsListT *pList, void *pBuf, int *pLen, EaDnsInfoT *pInfo)
{
    EaDnsNodeT *pNode = EaDnsPoll(pList);
    int iFlag;

    if (pNode == 0)
        return 0;
    if (pInfo)
    {
        memset(pInfo, 0, sizeof(EaDnsInfoT));
        pInfo->iFlag = pNode->iFlag;
        pInfo->iId = pNode->iId;
        pInfo->bHost = pNode->iType == 1;
        BuddyHexFormat(pInfo->aText, (const unsigned __int64 *)&pNode->xuid);
    }
    if (pLen)
    {
        if (*pLen > pNode->iNameLen)
            *pLen = pNode->iNameLen;
        if (*pLen != 0)
            memcpy(pBuf, pNode->aName, *pLen);
    }
    iFlag = pNode->iFlag;
    EaDnsRemove((EaDnsNodeT *)pList, pNode);
    return iFlag;
}

}
