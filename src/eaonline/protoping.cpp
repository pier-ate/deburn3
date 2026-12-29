// EA online SDK: the list of running pings, of another player's Xbox (by user id) or of EA's server. The XDK's QoS probes
// measure them; the functions here are polled until one has ended. No names are looked up. The ping cache (hashtable.cpp)
// uses it.
// C code, compiled without /GL (see tagfield.cpp).
#include "eaonline/protoping.h"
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
int __stdcall XNetQosLookup(int iA, void *pB, void *pC, void *pD, int iE, void *pF, void *pG, int iH, int iI, int iJ, int iK, ProtoPingQosT **ppResult);   // 0x339307
int __stdcall XOnlineGetUserSession(int iA, EaXuidT xuid, int iB, int *pTask, void *pResult);   // 0x31AB16
int __stdcall XOnlineTaskContinue(int hTask);                       // 0x31AA80
int __stdcall XOnlineTaskClose(int hTask);                          // 0x31AA8B

// FUNCTION: 0x00226500 _ProtoPingAdd
// adds a ping at the end of the list; pUserData (iUserDataLen bytes, < 0 = a text) is any data that the caller gets back with the
// result. The walk to the end must be a `for` with an empty body
static ProtoPingNodeT *ProtoPingAdd(const char *pUserData, int iUserDataLen, ProtoPingRefT *pList, int iType)
{
    ProtoPingNodeT *pNode = (ProtoPingNodeT *)DirtyMemAlloc(sizeof(ProtoPingNodeT));
    ProtoPingNodeT **ppLink;

    if (pNode == 0)
        return 0;
    memset(pNode, 0, sizeof(ProtoPingNodeT));
    pNode->iType = iType;
    pNode->iId = pList->iNextId;
    pList->iNextId++;
    if (iUserDataLen < 0)
        iUserDataLen = (int)strlen(pUserData) + 1;
    if (iUserDataLen > 0x100)
        iUserDataLen = 0x100;
    else if (iUserDataLen == 0)
        goto nocopy;
    memcpy(pNode->aUserData, pUserData, iUserDataLen);
nocopy:
    pNode->iUserDataLen = iUserDataLen;
    for (ppLink = &pList->pFirst; *ppLink != 0; ppLink = &(*ppLink)->pNext)
    {
    }
    *ppLink = pNode;
    return pNode;
}

// FUNCTION: 0x002265A0 _ProtoPingRemove
static void ProtoPingRemove(ProtoPingNodeT *pPrev, ProtoPingNodeT *pNode)
{
    // pPrev: the list head (cast: pFirst is the first member) or a node whose pNext is searched
    while (pPrev->pNext != 0)
    {
        if (pPrev->pNext == pNode)
        {
            if (pPrev->pNext->pQos)
                XNetQosRelease(pPrev->pNext->pQos);
            pPrev->pNext = pPrev->pNext->pNext;
            OnlineFree(pNode);
            return;
        }
        pPrev = pPrev->pNext;
    }
}

// FUNCTION: 0x002265E0 _ProtoPingStepUser
// one step of the ping of a user: first the user's session from Xbox Live, then a QoS probe of that Xbox. The player's own
// id gets 1 ms at once
static void ProtoPingStepUser(ProtoPingNodeT *pNode)
{
    if (pNode->iState == PINGSTATE_NEW)
    {
        EaXuidT xuid;

        NetConnStatus('xuid', &xuid, 12);
        // must be a local, not the condition itself
        int bSame = (pNode->xuid.uA == xuid.uA) && (pNode->xuid.uB == xuid.uB);

        if (!bSame)
        {
            pNode->iState = XOnlineGetUserSession(0, pNode->xuid, 0, &pNode->hTask, &pNode->aResult)
                                ? PINGSTATE_FAILED : PINGSTATE_SESSION;
        }
        else
        {
            pNode->iPing = 1;
            pNode->iState = PINGSTATE_DONE;
        }
    }
    if (pNode->iState == PINGSTATE_SESSION)
    {
        if (XOnlineTaskContinue(pNode->hTask) == 0x1500F0)      // XONLINETASK_S_SUCCESS
        {
            unsigned char *pOut60;
            unsigned char *pOut58;
            unsigned char *pOut34;

            pOut34 = pNode->aXnAddr;
            pOut58 = pNode->aXnKid;
            pOut60 = pNode->aXnKey;
            pNode->iState = XNetQosLookup(1, &pOut34, &pOut58, &pOut60, 0, 0, 0, 1, 0, 0, 0, &pNode->pQos)
                                ? PINGSTATE_FAILED : PINGSTATE_PROBE;
        }
        if (pNode->iState != PINGSTATE_SESSION)
        {
            XOnlineTaskClose(pNode->hTask);
            pNode->hTask = 0;
        }
    }
}

// starts the ping of EA's server: its address and its service id come from NetConn
// FUNCTION: 0x002266D0 _ProtoPingStepServer
static void ProtoPingStepServer(ProtoPingNodeT *pNode)
{
    if (pNode->iState == PINGSTATE_NEW)
    {
        unsigned int uServ;
        unsigned int uHost;

        uHost = SocketNtohl(NetConnStatus('host', 0, 0));
        uServ = NetConnStatus('serv', 0, 0);
        pNode->iState = XNetQosLookup(0, 0, 0, 0, 1, &uHost, &uServ, 1, 0, 0, 0, &pNode->pQos)
                            ? PINGSTATE_FAILED : PINGSTATE_PROBE;
    }
}

// FUNCTION: 0x00226740 _ProtoPingPoll
// lets the pings go on up to the first one that is done or has failed and returns that one, else 0. Without Xbox Live every
// ping fails. The result is the median round trip in ms: 1 for less than 1, 0 for no answer (the XDK's 0xFFFF)
static ProtoPingNodeT *ProtoPingPoll(ProtoPingRefT *pList)
{
    ProtoPingNodeT *pNode;

    for (pNode = pList->pFirst; pNode != 0; pNode = pNode->pNext)
    {
        if (NetConnStatus('onln', 0, 0) != 1)
            pNode->iState = PINGSTATE_FAILED;
        if (pNode->iState < PINGSTATE_PROBE)
        {
            if (pNode->iType == PINGTYPE_USER)
                ProtoPingStepUser(pNode);
            if (pNode->iType == PINGTYPE_SERVER)
                ProtoPingStepServer(pNode);
        }
        if (pNode->iState == PINGSTATE_PROBE)
        {
            if (pNode->pQos->uFlags & 1)
            {
                pNode->iPing = pNode->pQos->uRttMed;
                if (pNode->iPing == 0)
                    pNode->iPing = 1;
                else if (pNode->iPing == 0xFFFF)
                    pNode->iPing = 0;
                pNode->iState = PINGSTATE_DONE;
            }
        }
        if (pNode->iState == PINGSTATE_DONE || pNode->iState == PINGSTATE_FAILED)
            return pNode;
    }
    return 0;
}

// FUNCTION: 0x002267E0 _ProtoPingCreate
ProtoPingRefT *ProtoPingCreate(void)
{
    ProtoPingRefT *pList = (ProtoPingRefT *)DirtyMemAlloc(sizeof(ProtoPingRefT));

    if (pList == 0)
        return 0;
    memset(pList, 0, sizeof(ProtoPingRefT));
    pList->iNextId = 1;
    return pList;
}

// FUNCTION: 0x00226800 _ProtoPingDestroy
void ProtoPingDestroy(ProtoPingRefT *pList)
{
    ProtoPingNodeT *pNode;

    for (pNode = pList->pFirst; pNode != 0; pNode = pList->pFirst)
    {
        ProtoPingNodeT *pPrev = (ProtoPingNodeT *)pList;

        // ProtoPingRemove, expanded in place
        while (pPrev->pNext != 0)
        {
            if (pPrev->pNext == pNode)
            {
                if (pPrev->pNext->pQos)
                    XNetQosRelease(pPrev->pNext->pQos);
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
// FUNCTION: 0x00226860 _ProtoPingRequest
int ProtoPingRequest(ProtoPingRefT *pList, const unsigned char *pHex, const char *pUserData, int iUserDataLen)
{
    ProtoPingNodeT *pNode = ProtoPingAdd(pUserData, iUserDataLen, pList, PINGTYPE_USER);

    if (pNode == 0)
        return 0;
    BuddyHexParse((__int64 *)&pNode->xuid, 12, pHex);
    return pNode->iId;
}

// starts a ping of EA's server; the caller's address (iUnused) is not used, see ProtoPingStepServer
// FUNCTION: 0x002268A0 _ProtoPingRequestServer
int ProtoPingRequestServer(ProtoPingRefT *pList, int iUnused, const char *pUserData, int iUserDataLen)
{
    ProtoPingNodeT *pNode = ProtoPingAdd(pUserData, iUserDataLen, pList, PINGTYPE_SERVER);

    if (pNode == 0)
        return 0;
    return pNode->iId;
}

// takes a finished ping out of the list: its data into pBuf, the rest into pInfo. Returns the ping in ms, 0 when none has
// finished. A failed one is taken out too and also gives 0, so the caller doesn't hear of it
// FUNCTION: 0x002268C0 _ProtoPingResponse
int ProtoPingResponse(ProtoPingRefT *pList, void *pBuf, int *pLen, ProtoPingResponseT *pInfo)
{
    ProtoPingNodeT *pNode = ProtoPingPoll(pList);
    int iFlag;

    if (pNode == 0)
        return 0;
    if (pInfo)
    {
        memset(pInfo, 0, sizeof(ProtoPingResponseT));
        pInfo->iPing = pNode->iPing;
        pInfo->iId = pNode->iId;
        pInfo->bServer = pNode->iType == PINGTYPE_SERVER;
        BuddyHexFormat(pInfo->aText, (const unsigned __int64 *)&pNode->xuid);
    }
    if (pLen)
    {
        if (*pLen > pNode->iUserDataLen)
            *pLen = pNode->iUserDataLen;
        if (*pLen != 0)
            memcpy(pBuf, pNode->aUserData, *pLen);
    }
    iFlag = pNode->iPing;
    ProtoPingRemove((ProtoPingNodeT *)pList, pNode);
    return iFlag;
}

}
