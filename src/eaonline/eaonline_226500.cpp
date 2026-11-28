// EA online SDK: the asynchronous host lookup list (.text 0x226500-0x226970, config/tu_split_eaonline.csv ea22):
// a linked list of pending lookups (an Xbox user id or a host name), polled until the XDK has an answer.
// Callers: 0x222390..0x222450 (list create / add / get result / destroy). Non-/GL C compiled as C++ with C linkage
// (tools/srcsets.py; see src/eaonline/tagfield.cpp); the helpers with register parameters are `static` (ea3e).
#include "eaonline/eaonline_226500.h"
#include <string.h>   // strlen / memcpy: intrinsics under /O2

extern "C" {

void *DirtyMemAlloc(int iSize);                                     // 0x1B9070 (game allocator)
void OnlineFree(void *pMem);                                      // 0x1FEDC0 (game free)
unsigned int SocketNtohl(unsigned int uValue);                          // 0x214C20 (byte swap)
int NetConnStatus(unsigned int uSelect, void *pBuf, int iBufSize);  // 0x2155A0
int BuddyHexParse(__int64 *pValue, unsigned int uLength, const unsigned char *pText);   // 0x2206A0
int BuddyHexFormat(char *pDst, const unsigned __int64 *pValue);                        // 0x220700

// XDK (xnet / xonline) calls, called from here with these shapes (callee pops)
int __stdcall XNetDnsRelease(void *pXn);                            // 0x339323
int __stdcall XnetLookup(int iA, void *pB, void *pC, void *pD, int iE, void *pF, void *pG, int iH, int iI, int iJ, int iK, EaDnsResultT **ppResult);   // 0x339307
int __stdcall XOnlineLookup(int iA, EaXuidT xuid, int iB, int *pTask, void *pResult);   // 0x31AB16
int __stdcall XOnlineTaskContinue(int hTask);                       // 0x31AA80
int __stdcall XOnlineTaskClose(int hTask);                          // 0x31AA8B

// FUNCTION: 0x00226500 _EaDnsAdd (NONMATCHING 6 regalloc: the game keeps the tail in EAX and the cursor in ECX, ours the reverse; tried: tail walk as do/while on pNext/pCur, three locals in both declaration orders, list head cast as a node, (iLen, pName) and (pName, iLen) parameter orders; best score 6)
static EaDnsNodeT *EaDnsAdd(const char *pName, int iNameLen, EaDnsListT *pList, int iType)
{
    EaDnsNodeT *pNode = (EaDnsNodeT *)DirtyMemAlloc(sizeof(EaDnsNodeT));
    EaDnsNodeT *pNext;
    EaDnsNodeT *pCur;
    EaDnsNodeT *pTail;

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
    pTail = (EaDnsNodeT *)pList;    // the list head is the first node's pNext slot
    pNext = pList->pFirst;
    if (pNext != 0)
    {
        pCur = pNext;
        do
        {
            pTail = pCur;
            pCur = pTail->pNext;
        } while (pCur != 0);
    }
    pTail->pNext = pNode;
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
                XNetDnsRelease(pPrev->pNext->pXn);
            pPrev->pNext = pPrev->pNext->pNext;
            OnlineFree(pNode);
            return;
        }
        pPrev = pPrev->pNext;
    }
}

// FUNCTION: 0x002265E0 _EaDnsStepUser (NONMATCHING 28: block order of the "same user" arm: the game lays the lookup arm first and the local arm (flag 1, state 3) after it, ours the reverse; tried && / || with if-else swapped, three pointer locals assigned in the game's order; best score 28)
static void EaDnsStepUser(EaDnsNodeT *pNode)
{
    if (pNode->iState == 0)
    {
        EaXuidT xuid;

        NetConnStatus('xuid', &xuid, 12);
        if (pNode->xuid.uA != xuid.uA || pNode->xuid.uB != xuid.uB)
        {
            pNode->iState = XOnlineLookup(0, pNode->xuid, 0, &pNode->hTask, &pNode->aResult) ? 4 : 1;
        }
        else
        {
            pNode->iFlag = 1;
            pNode->iState = 3;
        }
    }
    if (pNode->iState == 1)
    {
        if (XOnlineTaskContinue(pNode->hTask) == 0x1500F0)
        {
            unsigned char *pOut60;
            unsigned char *pOut58;
            unsigned char *pOut34;

            pOut34 = pNode->aOut34;
            pOut58 = pNode->aOut58;
            pOut60 = pNode->aOut60;
            pNode->iState = XnetLookup(1, &pOut34, &pOut58, &pOut60, 0, 0, 0, 1, 0, 0, 0, &pNode->pXn) ? 4 : 2;
        }
        if (pNode->iState != 1)
        {
            XOnlineTaskClose(pNode->hTask);
            pNode->hTask = 0;
        }
    }
}

// FUNCTION: 0x002266D0 _EaDnsStepHost
static void EaDnsStepHost(EaDnsNodeT *pNode)
{
    if (pNode->iState == 0)
    {
        unsigned int uServ;
        unsigned int uHost;

        uHost = SocketNtohl(NetConnStatus('host', 0, 0));
        uServ = NetConnStatus('serv', 0, 0);
        pNode->iState = XnetLookup(0, 0, 0, 0, 1, &uHost, &uServ, 1, 0, 0, 0, &pNode->pXn) ? 4 : 2;
    }
}

// FUNCTION: 0x00226740 _EaDnsPoll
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

// FUNCTION: 0x002267E0 _EaDnsCreate (NONMATCHING 15: the game zeroes both words through a copy of the pointer (xor ecx,ecx / mov edx,eax / mov [edx],ecx / mov [edx+4],ecx) then stores 1 through the original; ours folds the zeros into immediates; tried an alias pointer of list type and of node type; best score 15)
EaDnsListT *EaDnsCreate(void)
{
    EaDnsListT *pList = (EaDnsListT *)DirtyMemAlloc(sizeof(EaDnsListT));

    EaDnsNodeT *pHead = (EaDnsNodeT *)pList;

    if (pList == 0)
        return 0;
    pHead->pNext = 0;
    pHead->iFlag = 0;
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
                    XNetDnsRelease(pPrev->pNext->pXn);
                pPrev->pNext = pPrev->pNext->pNext;
                OnlineFree(pNode);
                break;
            }
            pPrev = pPrev->pNext;
        }
    }
    OnlineFree(pList);
}

// FUNCTION: 0x00226860 _EaDnsAddUser
int EaDnsAddUser(EaDnsListT *pList, const unsigned char *pHex, const char *pName, int iNameLen)
{
    EaDnsNodeT *pNode = EaDnsAdd(pName, iNameLen, pList, 0);

    if (pNode == 0)
        return 0;
    BuddyHexParse((__int64 *)&pNode->xuid, 12, pHex);
    return pNode->iId;
}

// FUNCTION: 0x002268A0 _EaDnsAddHost
int EaDnsAddHost(EaDnsListT *pList, int iUnused, const char *pName, int iNameLen)
{
    EaDnsNodeT *pNode = EaDnsAdd(pName, iNameLen, pList, 1);

    if (pNode == 0)
        return 0;
    return pNode->iId;
}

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
