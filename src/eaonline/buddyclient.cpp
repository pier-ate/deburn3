// EA online SDK: the buddy protocol client (.text 0x21C930-0x221320, config/tu_split_eaonline.csv ea14).
// Non-/GL C compiled as C++ with C linkage (tools/srcsets.py; see src/eaonline/tagfield.cpp).
#include <string.h>
#include <stdio.h>
#include "eaonline/tagfield.h"
#include "eaonline/lobbylist.h"
#include "eaonline/buddyapi.h"
#include "eaonline/buddyclient.h"

extern "C" {

// ---- callees outside this TU ----
void *DirtyMemAlloc(int iSize);                                     // 0x1B9070
void EaFree1FEDC0(void *pMem);                                      // 0x1FEDC0
void EaLock(int iWhich);                                            // 0x21C5C0
void EaUnlock(int iWhich);                                          // 0x21C650
void EaNetSync(void);                                               // 0x21C710
void EaNetHookRemove(void (*pFn)(void), void *pList);               // 0x21C680
void EaNetClose(int iArg);                                          // 0x21C870
void *EaTableCreate(int iA, int iB);                                // 0x2222B0
void *EaTableFind(void *pTable, const void *pKey);                  // 0x222080
void EaTableInsert(void *pTable, const void *pKey, void *pNode);    // 0x222010
void EaTableRemove(void *pTable, const void *pKey);                 // 0x2220D0
int BuddyClientSendRaw(BuddyClientT *pClient, int iTag, int iA, int iB, int iC, int iD);   // 0x21D780
void BuddyXboxSetCb(void *pXbox, void *pRec, int iMode);           // 0x225BD0
void BuddyXboxCommand(void *pXbox, int iMode, int iArg);           // 0x225D20
void BuddyXboxSetHook(void *pXbox, void (*pFn)(void), void *pArg); // 0x225FB0
void BuddyClientFn21E590(void);                                     // 0x21E590
int BuddyClientFn21EFA0(BuddyClientT *pClient, BuddyRecT *pRec, int iA, int iB, int iC);   // 0x21EFA0
void BuddyClientFn220830(void);                                     // 0x220830

// XDK network calls (stdcall, in the XNET section)
int __stdcall XnetSocket(int iFamily, int iType, int iProto);               // 0x339339
int __stdcall XnetIoctl(int iSock, unsigned int uCmd, int *pArg);           // 0x33935A
int __stdcall XnetSetOpt(int iSock, int iLevel, int iOpt, const void *pVal, int iLen);   // 0x339365
int __stdcall XnetShutdown(int iSock, int iHow);                            // 0x33934F
int __stdcall XnetClose(int iSock);                                         // 0x339344
int __stdcall XnetCleanup(void);                                            // 0x339834
int __stdcall XnetFn3392ED(void *pHandle);                                  // 0x3392ED
int __stdcall XnetFn3398D6(int iTask);                                      // 0x3398D6
void EaNetHookB(void (*pFn)(void), void *pList);                            // 0x21C6B0
void EaNetFn21C900(void);                                                   // 0x21C900

// ---- module data ----
static char s_aHexDigits[] = "0123456789abcdef";    // 0x3C5EBC
int g_iBuddyMode0 = 0x49;                           // 0x3C5EB0
int g_iBuddyMode2 = 0x4E;                           // 0x3C5EB8
BuddySockT *g_pBuddySocks;                          // 0x41CFE4
BuddySockT *g_pBuddyFreeSocks;                      // 0x41CFE8
int g_iBuddyXmap;                                   // 0x41CFEC
int g_iBuddyXdns;                                   // 0x41CFF0

// FUNCTION: 0x0021C9A0 _BuddyAttrBits (a handler: the record is the 7th argument; ATTR flag bits 20 -> 24, 18-19)
unsigned int BuddyAttrBits(BuddyClientT *pClient, int iA, int iB, int iC, int iD, int iE, const char *pRec)
{
    unsigned int uFlags;

    uFlags = TagFieldGetFlags(TagFieldFind(pRec, "ATTR"), 0);
    return ((uFlags & 0x100000) << 4) | (uFlags & 0xC0000);
}

// FUNCTION: 0x0021C9D0 _BuddyClientInitLists
void BuddyClientInitLists(BuddyClientT *pClient)
{
    if (pClient->pTable == 0)
    {
        pClient->pTable = EaTableCreate(1000, 2000);
    }
    if (pClient->pList == 0)
    {
        pClient->pList = LobbyListCreate(100, 100, 0);
    }
}

// FUNCTION: 0x0021D700 _BuddyClientReply (a handler: record = 7th argument, request slot = 8th)
void BuddyClientReply(BuddyClientT *pClient, BuddyEventT ev, int iSlot)
{
    // the game indexes the client as an int array: row = 5 ints per slot, slot fields at +0x902..+0x245 ints
    int *piRow = (int *)pClient + iSlot * 5;

    if (piRow[0x245] != 0)
    {
        if (TagFieldGetNumber(TagFieldFind(ev.pRec, "ID"), 0) == piRow[0x242])
        {
            ((BuddyReqReplyT)piRow[0x245])(pClient, &ev, (void *)((int *)pClient)[iSlot * 5 + 0x244]);
            piRow[0x245] = 0;
            piRow[0x243] = 0;
        }
    }
}

// FUNCTION: 0x0021D960 _BuddyClientAddRec
BuddyRecT *BuddyClientAddRec(BuddyClientT *pClient, const BuddyRecT *pRec)
{
    void *pFound;
    BuddyRecT *pDst = 0;

    if (pClient->pList != 0)
    {
        pFound = EaTableFind(pClient->pTable, pRec);
        if (pFound == 0)
        {
            pDst = (BuddyRecT *)pClient->pAlloc(0x108);
            memcpy(pDst, pRec, 0x108);
            EaTableInsert(pClient->pTable, pDst, LobbyListAdd(pClient->pList, pDst));
        }
        else
        {
            pDst = (BuddyRecT *)LobbyListFn_21C180(pClient->pList, (void **)pFound);
        }
        pDst->uFlags |= pRec->uFlags;
    }
    return pDst;
}

// FUNCTION: 0x0021D9F0 _BuddyClientClearFlags (clears the bits of iMask; drops the record when none of 0x1C0204 is left)
unsigned int BuddyClientClearFlags(BuddyClientT *pClient, const char *pName, unsigned int uMask)
{
    void *pFound;
    BuddyRecT *pRec;
    unsigned int uCleared = 0;

    pFound = EaTableFind(pClient->pTable, pName);
    if (pFound != 0)
    {
        pRec = (BuddyRecT *)LobbyListFn_21C180(pClient->pList, (void **)pFound);
        uCleared = pRec->uFlags & uMask;
        pRec->uFlags ^= uCleared;
        if ((pRec->uFlags & 0x1C0204) == 0)
        {
            EaTableRemove(pClient->pTable, pName);
            pClient->pRemoved(LobbyListRemove(pClient->pList, (void **)pFound));
        }
    }
    return uCleared;
}

// FUNCTION: 0x0021DDD0 _BuddyClientGetBuf
char *BuddyClientGetBuf(BuddyClientT *pClient)
{
    return pClient->aBuf128;
}

// FUNCTION: 0x0021DDE0 _BuddyClientSetDebug
void BuddyClientSetDebug(BuddyClientT *pClient, int iLevel, void *pCb)
{
    pClient->iDebugLevel = iLevel;
    pClient->pDebugCb = pCb;
}

// FUNCTION: 0x0021DE00 _BuddyClientSetProduct (title, sku, locale "enus" -> two-letter codes, two flags)
int BuddyClientSetProduct(BuddyClientT *pClient, const char *pTitle, int iSku, const char *pLocale, int iAllowDots, int iUnk)
{
    int i;

    TagFieldCopyStr(pClient->aProduct, 0x40, pTitle);
    pClient->iSku = iSku;
    for (i = 0; i < 4; i++)
    {
        if (pLocale[i * 2] < 'a' || pLocale[i * 2 + 1] < 'a')
        {
            break;
        }
        pClient->aLang[i] = 0;
        pClient->aLang[i] = (short)(pLocale[i * 2] << 8);
        pClient->aLang[i] |= (short)pLocale[i * 2 + 1];
    }
    pClient->iLangs = i;
    pClient->iUnk1A8 = iUnk;
    pClient->iAllowDots = iAllowDots;
    return 0;
}

// FUNCTION: 0x0021E140 _BuddyClientCheckName (0, or -3 for an empty name or one with '/', '@' (or '.' unless allowed))
int BuddyClientCheckName(const BuddyClientT *pClient, const char *pName)
{
    if (pName == 0 || pName[0] == 0 || strchr(pName, '/') != 0 || strchr(pName, '@') != 0 ||
        (pClient->iAllowDots == 0 && strchr(pName, '.') != 0))
    {
        return -3;
    }
    return 0;
}

// FUNCTION: 0x0021E1A0 _BuddyClientFind
BuddyRecT *BuddyClientFind(BuddyClientT *pClient, const char *pName)
{
    void *pFound;
    BuddyRecT *pRec = 0;

    if (pClient->pTable != 0 && pName != 0)
    {
        pFound = EaTableFind(pClient->pTable, pName);
        if (pFound != 0)
        {
            pRec = (BuddyRecT *)LobbyListFn_21C180(pClient->pList, (void **)pFound);
        }
    }
    return pRec;
}

// FUNCTION: 0x0021E2D0 _BuddyClientNameAt
const char *BuddyClientNameAt(BuddyClientT *pClient, int iIndex)
{
    const char *pName = 0;

    if (iIndex < 20)
    {
        const char *pEntry = pClient->aNames[iIndex];

        if (*pEntry != 0)
        {
            pName = pEntry;
        }
    }
    return pName;
}

// FUNCTION: 0x0021E300 _BuddyClientResetLogin
void BuddyClientResetLogin(BuddyClientT *pClient)
{
    pClient->aName[0] = 0;
    pClient->aLocale[0] = 0;
    pClient->iPresence = 0;
}

// FUNCTION: 0x0021E320 _BuddyClientSetUnk (copies the name once a product is set)
void BuddyClientSetUnk(BuddyClientT *pClient, const char *pName)
{
    if (pClient->aProduct[0] != 0)
    {
        TagFieldCopyStr(pClient->aName, 0x100, pName);
    }
}

// FUNCTION: 0x0021E350 _BuddyClientLogin (pass = name/password, locale = two letters)
void BuddyClientLogin(BuddyClientT *pClient, const char *pPass, const char *pLocale)
{
    if (pLocale[0] != 0 && pLocale[1] != 0 && pLocale[2] == 0 && pPass[0] != 0)
    {
        TagFieldSetString(pClient->aLocale, 0x100, pLocale, pPass);
    }
}

// FUNCTION: 0x0021E390 _BuddyClientSetPresence
void BuddyClientSetPresence(BuddyClientT *pClient, int iPresence)
{
    pClient->iPresence = iPresence;
}

// FUNCTION: 0x0021E490 _BuddyClientSend
int BuddyClientSend(BuddyClientT *pClient, int iA, int iB, int iC, int iD)
{
    return BuddyClientSendRaw(pClient, 'SEND', iA, iB, iC, iD);
}

// FUNCTION: 0x0021E550 _BuddyClientSet8D0
void BuddyClientSet8D0(BuddyClientT *pClient, int iA, int iB)
{
    pClient->iUnk8D0 = iA;
    pClient->iUnk8CC = iB;
}

// FUNCTION: 0x0021E570 _BuddyClientSet8E8
void BuddyClientSet8E8(BuddyClientT *pClient, int iA, int iB)
{
    pClient->iUnk8E8 = iA;
    pClient->iUnk8EC = iB;
}

// FUNCTION: 0x0021F210 _BuddyClientFn21F210
int BuddyClientFn21F210(BuddyClientT *pClient, BuddyRecT *pRec, int iA, int iB, int iC)
{
    char aText[0x50];

    if (pClient->iXboxOn != 0)
    {
        sprintf(aText, "BuddyApi: Doing %s Action", "Bud ");
        BuddyXboxSetCb(pClient->pXbox, pRec, g_iBuddyMode0);
    }
    pRec->uFlags |= 0x80000;
    return BuddyClientFn21EFA0(pClient, pRec, iA, iB, iC);
}

// FUNCTION: 0x0021F320 _BuddyClientFn21F320
int BuddyClientFn21F320(BuddyClientT *pClient, int iArg)
{
    char aText[0x50];

    sprintf(aText, "BuddyApi: Doing %s Action", "Game");
    if (g_iBuddyMode2 == 'I')
    {
        BuddyXboxSetHook(pClient->pXbox, BuddyClientFn21E590, pClient);
    }
    if (g_iBuddyMode2 == 'V')
    {
        BuddyXboxSetHook(pClient->pXbox, 0, 0);
    }
    BuddyXboxCommand(pClient->pXbox, iArg, g_iBuddyMode2);
    return 0;
}

// FUNCTION: 0x0021F290 _BuddyClientFn21F290
int BuddyClientFn21F290(BuddyClientT *pClient, BuddyRecT *pRec)
{
    char aText[0x50];

    sprintf(aText, "BuddyApi: Doing %s Action", "Game");
    if (g_iBuddyMode0 == 'I')
    {
        BuddyXboxSetHook(pClient->pXbox, BuddyClientFn21E590, pClient);
    }
    if (g_iBuddyMode0 == 'V')
    {
        BuddyXboxSetHook(pClient->pXbox, 0, 0);
    }
    BuddyXboxCommand(pClient->pXbox, (int)pRec, g_iBuddyMode0);
    pRec->uFlags |= 0x20000;
    return 0;
}

// FUNCTION: 0x002206A0 _BuddyHexParse ("$" + hex digits into a 64-bit value)
int BuddyHexParse(__int64 *pValue, unsigned int uLength, const unsigned char *pText)
{
    unsigned char c;
    __int64 llValue;

    if (uLength < 8)
    {
        return 0;
    }
    llValue = 0;
    for (pText++, c = *pText; c != 0; c = *++pText)
    {
        int iBase;

        llValue <<= 4;
        iBase = (c >= '0' && c < ':') ? '0' : 'a' - 10;
        c -= iBase;
        llValue |= c;
    }
    *pValue = llValue;
    return 1;
}

// FUNCTION: 0x00220700 _BuddyHexFormat (64-bit value -> "$" + 16 hex digits)
int BuddyHexFormat(char *pDst, const unsigned __int64 *pValue)
{
    unsigned __int64 ullValue;
    int i;

    if (pValue == 0 || ((unsigned int)pValue & 3) != 0)
    {
        return 0;
    }
    ullValue = *pValue;
    memset(pDst, 0, 20);
    for (i = 16; i >= 1; i--)
    {
        pDst[i] = s_aHexDigits[ullValue & 0xF];
        ullValue >>= 4;
    }
    pDst[0] = '$';
    return 1;
}

// FUNCTION: 0x002208D0 _BuddyClientNetStop
void BuddyClientNetStop(int iArg)
{
    EaNetClose(iArg);
    EaNetHookRemove(BuddyClientFn220830, &g_pBuddySocks);
    g_iBuddyXmap = 0;
}

// FUNCTION: 0x00220900 _BuddySockCreate (socket + non-blocking + broadcast for UDP; linked into the list)
BuddySockT *BuddySockCreate(int iFamily, int iType, int iProto)
{
    int iOne = 1;
    int iSocket;
    BuddySockT *pSock;

    iSocket = XnetSocket(iFamily, iType, iProto);
    if (iSocket == -1)
    {
        return 0;
    }
    pSock = (BuddySockT *)DirtyMemAlloc(sizeof(BuddySockT));
    memset(pSock, 0, sizeof(BuddySockT));
    pSock->iSocket = iSocket;
    XnetIoctl(iSocket, 0x8004667E, &iOne);
    if (iType == 2)
    {
        XnetSetOpt(iSocket, 0xFFFF, 0x20, &iOne, 4);
    }
    pSock->iFamily = iFamily;
    pSock->iType = iType;
    pSock->iProto = iProto;
    EaLock(0);
    pSock->pNext = g_pBuddySocks;
    g_pBuddySocks = pSock;
    EaUnlock(0);
    return pSock;
}

// FUNCTION: 0x002209B0 _BuddySockClose (NONMATCHING score 6: the game stores pNextFree after `push 0` of EaUnlock(0), ours before it; tried a named pointer for the member store, a for(;;) unlink; best score 6) (unlinks the node, shuts the socket down, recycles the node on the free chain)
int BuddySockClose(BuddySockT *pSock)
{
    BuddySockT **ppLink;

    EaLock(0);
    ppLink = &g_pBuddySocks;
    while (*ppLink != 0)
    {
        if (*ppLink == pSock)
        {
            *ppLink = pSock->pNext;
            break;
        }
        ppLink = &(*ppLink)->pNext;
    }
    EaUnlock(0);
    EaNetSync();
    XnetShutdown(pSock->iSocket, 2);
    XnetClose(pSock->iSocket);
    pSock->iSocket = -1;
    pSock->cConnected = 0;
    EaLock(0);
    pSock->pNextFree = g_pBuddyFreeSocks;
    g_pBuddyFreeSocks = pSock;
    EaUnlock(0);
    return 0;
}

// FUNCTION: 0x00221020 _BuddyLookupFree (destructor of a name-lookup object: its XDK handles, then the block; stored at +0x0C by 0x221050)
void BuddyLookupFree(BuddyLookupT *pLookup)
{
    if (pLookup->pHandle != 0)
    {
        XnetFn3392ED(pLookup->pHandle);
    }
    XnetFn3398D6(pLookup->iTask);
    EaFree1FEDC0(pLookup);
}

// FUNCTION: 0x00221250 _BuddyNetShutdown (hook removal, every open socket closed, XDK cleanup tail call)
int BuddyNetShutdown(void)
{
    EaNetHookB(BuddyClientFn220830, &g_pBuddySocks);
    EaNetSync();
    while (g_pBuddySocks != 0)
    {
        BuddySockClose(g_pBuddySocks);
    }
    EaNetFn21C900();
    return XnetCleanup();
}

// FUNCTION: 0x00220F90 _BuddyXboxControl ('xmap' / 'xdns' settings)
int BuddyXboxControl(int iTag, int iA, int iB)
{
    if (iTag == 'xmap')
    {
        g_iBuddyXmap = iB;
        return -1;
    }
    if (iTag == 'xdns')
    {
        g_iBuddyXdns = iA;
    }
    return -1;
}

}
