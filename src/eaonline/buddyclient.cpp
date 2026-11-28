// EA online SDK: the buddy protocol client (.text 0x21C930-0x221320, config/tu_split_eaonline.csv ea14).
// Non-/GL C compiled as C++ with C linkage (tools/srcsets.py; see src/eaonline/tagfield.cpp).
#include <string.h>
#include <stdio.h>
#include "eaonline/tagfield.h"
#include "eaonline/lobbylist.h"
#include "eaonline/buddyapi.h"
#include "eaonline/buddyclient.h"
#include "eaonline/eaonline_21c5c0.h"   // EaLock/EaUnlock, EaCallbackAdd/Remove, EaNetStart/Stop/Sync
#include "eaonline/eaonline_221e80.h"   // EaTable*
#include "eaonline/buddyxbox.h"         // BuddyXboxNew/Delete/SetCb/Command/SetHook
#include "eaonline/protoaries.h"        // ProtoAries*

extern "C" {

// ---- callees outside this TU ----
void *DirtyMemAlloc(int iSize);                                     // 0x1B9070
void OnlineFree(void *pMem);                                      // 0x1FEDC0
int TagFieldGetHex(const char *pData, void *pOut, int iSize);       // 0x2141D0
void DirtyMemFree(void *pMem);                                      // 0x1B9050
int NetConnStatus(unsigned int uSelect, void *pBuf, int iBufSize);  // 0x2155A0
int BuddyClientDisconnect(BuddyClientT *pClient);                   // 0x21E5F0
int BuddyClientSendRaw(BuddyClientT *pClient, int iTag, const char *pRec, BuddyReqReplyT pReply, void *pArg, int iSeconds);   // 0x21D780
// the Xbox friends hook (BuddyXboxHookT)
void BuddyClientFn21E590(struct BuddyXboxT *pX, const char *pName, int iFlag, unsigned int uState, unsigned int uTitle, void *pUser);   // 0x21E590
int BuddyClientConnect(BuddyClientT *pClient, const char *pHost, int iPort, int iDelay, const char *pUser, const char *pPath,
                       BuddyClientEventT pEvent, void *pEventUser);          // 0x21EBD0
void BuddyLookupResolve(void *pLookup);                                    // 0x220FC0 (BuddyLookupT handler A)
int __stdcall XnetFn3398C9(void);                                            // 0x3398C9 (event create)
int __stdcall XnetFn3392D6(const char *pName, int iEvent, void **ppHandle);  // 0x3392D6 (name lookup start)
int BuddyClientFn21EFA0(BuddyClientT *pClient, BuddyRecT *pRec, int iA, int iB, int iC);   // 0x21EFA0
void BuddyClientFn220830(void *pArg);                               // 0x220830 (idle callback: EaCallbackAdd)

// XDK network calls (stdcall, in the XNET section)
int __stdcall XnetSocket(int iFamily, int iType, int iProto);               // 0x339339
int __stdcall XnetIoctl(int iSock, unsigned int uCmd, int *pArg);           // 0x33935A
int __stdcall XnetSetOpt(int iSock, int iLevel, int iOpt, const void *pVal, int iLen);   // 0x339365
int __stdcall XnetShutdown(int iSock, int iHow);                            // 0x33934F
int __stdcall XnetClose(int iSock);                                         // 0x339344
int __stdcall XnetCleanup(void);                                            // 0x339834
unsigned int __stdcall XnetGetTitleXnAddr(void *pXnAddr);                   // 0x33932E (XNetGetTitleXnAddr: flags; XNADDR out)
int __stdcall XnetSend(int iSock, const void *pBuf, int iLen, int iFlags);  // 0x3393FD
int __stdcall XnetSendTo(int iSock, const void *pBuf, int iLen, int iFlags, const void *pTo, int iToLen);   // 0x339417
int __stdcall XnetRecv(int iSock, void *pBuf, int iLen, int iFlags);        // 0x3393D4
int __stdcall XnetRecvFrom(int iSock, void *pBuf, int iLen, int iFlags, void *pFrom, int *pFromLen);       // 0x3393EE
unsigned int NetConnElapsed(...);                                                // 0x243210 (the request timer passes the ProtoAries ref, the others nothing)
int __stdcall XnetGetLastError(void);                                      // 0x3398C4
int __stdcall XnetConnect(int iSock, const void *pAddr, int iLen);          // 0x339395
int __stdcall XnetAccept(int iSock, void *pAddr, unsigned int *pLen);               // 0x3393A0
int __stdcall XnetFn3392ED(void *pHandle);                                  // 0x3392ED
int __stdcall XnetFn3398D6(int iTask);                                      // 0x3398D6

// ---- module data ----
// tags of the request slots (indexed by slot; the entries after the fourth are string pointers)
static int s_aReqTags[] = { 'addu', 'delu', 'send', 'user', 0, 0, 0, 0 };   // 0x3C5E28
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

// FUNCTION: 0x0021CA20 _BuddyClientDeviceId (16-bit id: the hex value of "$" + four characters of the stored 16-byte token at +0xA8, else a tick)
unsigned short BuddyClientDeviceId(BuddyClientT *pClient)
{
    char aText[0x14];
    unsigned char aValue[0x11];

    memset(aValue, 0, 0x10);
    aValue[0x10] = 0;
    if (pClient->aDevice != 0 && pClient->aDevice[0] != 0 && pClient->aDevice[0xF] != 0)
    {
        sprintf(aText, "$%c%c%c%c", pClient->aDevice[0xC], pClient->aDevice[0xD], pClient->aDevice[0xE],
                pClient->aDevice[0xF]);
        TagFieldGetHex(aText, aValue, 0x11);
        return *(unsigned short *)aValue;
    }
    return (unsigned short)NetConnElapsed(pClient->pAries);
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

// FUNCTION: 0x0021D280 _BuddyClientReqSet (static, register convention: EAX seconds, ECX slot, ESI client, pReply and pArg on the stack)
// Fills a request slot; returns the request id.
static int BuddyClientReqSet(int iSlot, int iSeconds, BuddyClientT *pClient, BuddyReqReplyT pReply, void *pArg)
{
    // the game indexes the client as an int array (BuddyClientReply): row = 5 ints per slot, slots at int 0x241
    int *piRow;
    int iTimeout = 0;

    if (iSeconds > 0)
    {
        iTimeout = NetConnElapsed(pClient->pAries) + iSeconds * 1000;
    }
    piRow = (int *)pClient + iSlot * 5;
    piRow[0x241] = s_aReqTags[iSlot];
    pClient->iSeq++;
    piRow[0x242] = pClient->iSeq;
    ((int *)pClient)[iSlot * 5 + 0x244] = (int)pArg;
    piRow[0x245] = (int)pReply;
    piRow[0x243] = iTimeout;
    return piRow[0x242];
}

// FUNCTION: 0x0021D780 _BuddyClientSendRaw (tag 'SEND' / 'BRDC': a request with a BODY of at most 255 and no SUBJ)
int BuddyClientSendRaw(BuddyClientT *pClient, int iTag, const char *pRec, BuddyReqReplyT pReply, void *pArg, int iSeconds)
{
    if (TagFieldGetString(TagFieldFind(pRec, "BODY"), 0, 0, "") > 0xFF)
    {
        return -3;
    }
    if (TagFieldGetString(TagFieldFind(pRec, "SUBJ"), 0, 0, "") > 0)
    {
        return -3;
    }
    if (iTag == 'SEND')
    {
        BuddyClientReqSet(2, iSeconds, pClient, pReply, pArg);
    }
    else if (iTag == 'BRDC')
    {
        BuddyClientReqSet(4, iSeconds, pClient, pReply, pArg);
    }
    ProtoAriesSend(pClient->pAries, iTag, 0, pRec, -1);
    return 0;
}

// FUNCTION: 0x0021D960 _BuddyClientAddRec
BuddyRecT *BuddyClientAddRec(BuddyClientT *pClient, const BuddyRecT *pRec)
{
    void *pFound;
    BuddyRecT *pDst = 0;

    if (pClient->pList != 0)
    {
        pFound = EaTableFind(pClient->pTable, pRec->aName);
        if (pFound == 0)
        {
            pDst = (BuddyRecT *)pClient->pAlloc(0x108);
            memcpy(pDst, pRec, 0x108);
            EaTableInsert(pClient->pTable, pDst->aName, LobbyListAdd(pClient->pList, pDst));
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

// FUNCTION: 0x0021DE90 _BuddyClientClear (drops every record, tells the roster callback ('rost'), frees the table and the list)
void BuddyClientClear(BuddyClientT *pClient)
{
    BuddyEventT ev;
    void *pNode;

    if (pClient->pList != 0)
    {
        pNode = EaTablePop(pClient->pTable);
        while (pNode != 0)
        {
            pClient->pRemoved(LobbyListRemove(pClient->pList, (void **)pNode));
            pNode = EaTablePop(pClient->pTable);
        }
        if (pClient->pRosterCb != 0)
        {
            ev.pRec = (const char *)pClient->pList;
            ev.iA = 'rost';
            ev.iB = 0;
            ev.iC = 0;
            pClient->pRosterCb(pClient, &ev, pClient->pRosterUser);
        }
        EaTableDestroy(pClient->pTable);
        pClient->pTable = 0;
        LobbyListDestroy(pClient->pList);
        pClient->pList = 0;
        pClient->pRosterUser = 0;
        pClient->pRosterCb = 0;
    }
}

// FUNCTION: 0x0021EB80 _BuddyClientDestroy
void BuddyClientDestroy(BuddyClientT *pClient)
{
    if (pClient->pPeer != 0)
    {
        pClient->pPeer->pClose(pClient->pPeer);
        pClient->pPeer = 0;
    }
    BuddyClientClear(pClient);
    BuddyClientDisconnect(pClient);
    BuddyXboxDelete(pClient->pXbox);
    BuddyClientClear(pClient);
    ProtoAriesDestroy(pClient->pAries);
    pClient->pRemoved(pClient);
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
    return BuddyClientSendRaw(pClient, 'SEND', (const char *)iA, (BuddyReqReplyT)iB, (void *)iC, iD);
}

// FUNCTION: 0x0021E4C0 _BuddyClientBroadcast (BRDC request: BODY of at most 255 characters, no SUBJ)
int BuddyClientBroadcast(BuddyClientT *pClient, const char *pRec, BuddyReqReplyT pReply, void *pArg, int iSeconds)
{
    if (TagFieldGetString(TagFieldFind(pRec, "BODY"), 0, 0, "") > 0xFF)
    {
        return -3;
    }
    if (TagFieldGetString(TagFieldFind(pRec, "SUBJ"), 0, 0, "") > 0)
    {
        return -3;
    }
    BuddyClientReqSet(4, iSeconds, pClient, pReply, pArg);
    ProtoAriesSend(pClient->pAries, 'BRDC', 0, pRec, -1);
    return 0;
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
        BuddyXboxSetCb(pClient->pXbox, pRec->aName, g_iBuddyMode0);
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
    BuddyXboxCommand(pClient->pXbox, (const char *)iArg, g_iBuddyMode2);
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
    BuddyXboxCommand(pClient->pXbox, pRec->aName, g_iBuddyMode0);
    pRec->uFlags |= 0x20000;
    return 0;
}

// one range of the UTF-8 -> ANSI conversion table (terminated by uHi == 0): map[code - uLo] is the ANSI byte
typedef struct BuddyCharRangeT
{
    unsigned int uLo;
    unsigned int uHi;
    const unsigned char *pMap;
} BuddyCharRangeT;

// UTF-8 sequence at pText (ECX) -> one UCS-2 unit in *pOut (ESI); returns the sequence length (1-3, or the lead-bit count)
// FUNCTION: 0x00220550 _BuddyUtf8Decode (NONMATCHING 20: convention matches (ecx text, esi out); the 2-byte arm's `mov eax, 2` sits before the ands and the zero-extend of c uses dx in the game, ax in ours; tried locals usLo/usHi, iLen set first, c copy for the lead-bit loop (fixed the convention); best score 20)
static int BuddyUtf8Decode(unsigned short *pOut, const unsigned char *pText)
{
    unsigned char c = pText[0];
    unsigned char uBits;
    int iLen;

    if ((c & 0x80) == 0)
    {
        *pOut = c;
        return 1;
    }
    if ((c & 0xE0) == 0xC0)
    {
        unsigned short usLo = pText[1];
        unsigned short usHi = c;

        iLen = 2;
        *pOut = (usLo & ~0xC0) | ((usHi & ~0xE0) << 6);
        return iLen;
    }
    if ((c & 0xF0) == 0xE0)
    {
        *pOut = (unsigned short)(((((unsigned short)c << 12) | pText[2]) & ~0xC0) | (((unsigned short)pText[1] & ~0xC0) << 6));
        return 3;
    }
    uBits = c;
    iLen = 1;
    do
    {
        if ((uBits & 0x80) == 0)
        {
            break;
        }
        uBits <<= 1;
        iLen++;
    } while (iLen <= 6);
    return iLen;
}

// FUNCTION: 0x002205E0 _BuddyUtf8ToAnsi (NONMATCHING 103: frame and calling shape match; the game keeps usCode in si and pStart in a stack slot with iOut/iIn in ebp/edi, ours spills iOut and keeps pStart in edx; tried pStart-free `iOut += pPut - (pDst + iOut)` (worse, 137), iDstLen-- as the limit (fixed the frame); best score 103) (dst, dstLen, UTF-8 text, default byte, range table) -> bytes written incl. the NUL)
int BuddyUtf8ToAnsi(char *pDst, int iDstLen, const char *pSrc, char cDefault, const BuddyCharRangeT *pTable)
{
    int iOut = 0;
    int iIn = 0;

    iDstLen--;
    while (pSrc[iIn] != 0)
    {
        unsigned short usCode;
        char *pStart;
        char *pPut;
        const BuddyCharRangeT *pRange;

        if (iOut >= iDstLen)
        {
            break;
        }
        iIn += BuddyUtf8Decode(&usCode, (const unsigned char *)pSrc + iIn);
        pStart = pDst + iOut;
        pPut = pStart;
        for (pRange = pTable; pRange->uHi != 0; pRange++)
        {
            if (usCode >= pRange->uLo && usCode <= pRange->uHi)
            {
                unsigned char c = pRange->pMap[(unsigned short)(usCode - pRange->uLo)];

                if (c == 0xFF && cDefault != 0)
                {
                    *pPut++ = cDefault;
                }
                else
                {
                    *pPut++ = c;
                }
                goto done;
            }
        }
        if (cDefault != 0)
        {
            *pPut++ = cDefault;
        }
done:
        iOut += pPut - pStart;
    }
    pDst[iOut] = 0;
    return iOut + 1;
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

// one rule of the 'xmap' address rewrite table (terminated by uReplace == 0): (addr & uMask) == uMatch -> uReplace
typedef struct BuddyXmapT
{
    unsigned int uMatch;
    unsigned int uMask;
    unsigned int uReplace;
} BuddyXmapT;

// 16-byte IPv4 socket address, the address bytes big-endian at +4
typedef struct BuddySockAddrT
{
    unsigned int uHead;
    unsigned char aIp[4];
    unsigned int uTail0;
    unsigned int uTail1;
} BuddySockAddrT;

// FUNCTION: 0x00220760 _BuddyXmapAddr (NONMATCHING 36: convention matches (eax, esi); the game pushes only edi before the early-out and ebx after it, ours pushes both up front, and the pop order differs; tried for(;;)+break (57), do-while (36), a separate pMap/pRule pair (same); best score 36) (static, register conv: eax = address, esi = scratch copy; returns the address to use)
static const BuddySockAddrT *BuddyXmapAddr(const BuddySockAddrT *pAddr, BuddySockAddrT *pCopy)
{
    const BuddyXmapT *pMap = (const BuddyXmapT *)g_iBuddyXmap;
    const BuddyXmapT *pRule = pMap;

    if (pMap != 0)
    {
        unsigned int uIp = (((((unsigned int)pAddr->aIp[0] << 8) | pAddr->aIp[1]) << 8 | pAddr->aIp[2]) << 8) | pAddr->aIp[3];

        if (pMap->uReplace != 0)
        {
            do
            {
                if (pRule->uMatch == (pRule->uMask & uIp))
                {
                    unsigned int uNew;

                    *pCopy = *pAddr;
                    uNew = pRule->uReplace;
                    pCopy->aIp[3] = (unsigned char)uNew;
                    uNew >>= 8;
                    pCopy->aIp[2] = (unsigned char)uNew;
                    uNew >>= 8;
                    pCopy->aIp[1] = (unsigned char)uNew;
                    uNew >>= 8;
                    pCopy->aIp[0] = (unsigned char)uNew;
                    return pCopy;
                }
                pRule++;
            } while (pRule->uReplace != 0);
        }
    }
    return pAddr;
}

// FUNCTION: 0x002207E0 _BuddyXnetResult (static, register conv: eax = XNet result; < 0 -> the last error mapped to 0 / -2 / -5 / -6 / -7)
static int BuddyXnetResult(int iResult)
{
    int iError;

    if (iResult >= 0)
    {
        return iResult;
    }
    iError = XnetGetLastError();
    if (iError == 0x2733 || iError == 0x2746)
    {
        return 0;
    }
    if (iError == 0x2743 || iError == 0x2751)
    {
        return -5;
    }
    if (iError == 0x2749)
    {
        return -2;
    }
    return (iError == 0x274D) ? -6 : -7;
}

// FUNCTION: 0x002208D0 _SocketCreate
void SocketCreate(int iArg)
{
    EaNetStart(iArg);
    EaCallbackAdd(BuddyClientFn220830, &g_pBuddySocks);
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

// the XNet result mapping as written inline in BuddySockConnect (the game expands it there, not a call to 0x2207E0)
__forceinline static int BuddyXnetResultInl(int iResult)
{
    int iError;

    if (iResult >= 0)
    {
        return iResult;
    }
    iError = XnetGetLastError();
    if (iError == 0x2733 || iError == 0x2746)
    {
        return 0;
    }
    if (iError == 0x2743 || iError == 0x2751)
    {
        return -5;
    }
    if (iError == 0x2749)
    {
        return -2;
    }
    return (iError == 0x274D) ? -6 : -7;
}

// FUNCTION: 0x00220A40 _BuddySockConnect (sock, address, length; the xmap rule may rewrite the address)
int BuddySockConnect(BuddySockT *pSock, const BuddySockAddrT *pAddr, int iLen)
{
    BuddySockAddrT addrCopy;

    pSock->cConnected = 0;
    return BuddyXnetResultInl(XnetConnect(pSock->iSocket, BuddyXmapAddr(pAddr, &addrCopy), iLen));
}

// FUNCTION: 0x00220AD0 _BuddySockAccept (accepted socket wrapped in a new node, linked into the list; 0 on failure)
BuddySockT *BuddySockAccept(BuddySockT *pSock, void *pAddr, unsigned int *pLen)
{
    int iOne = 1;
    BuddySockT *pNew = 0;
    int iSocket = pSock->iSocket;
    int iNew;

    if (iSocket == -1)
    {
        return 0;
    }
    if (pAddr != 0 && *pLen < 0x10)
    {
        return 0;
    }
    if (pSock->iFamily == 2)
    {
        iNew = XnetAccept(iSocket, pAddr, pLen);
        if (iNew != -1)
        {
            XnetIoctl(iNew, 0x8004667E, &iOne);
            pNew = (BuddySockT *)DirtyMemAlloc(sizeof(BuddySockT));
            memset(pNew, 0, sizeof(BuddySockT));
            pNew->iSocket = iNew;
            pNew->iFamily = pSock->iFamily;
            pNew->iType = pSock->iType;
            pNew->iProto = pSock->iProto;
            pNew->cConnected = 1;
            EaLock(0);
            pNew->pNext = g_pBuddySocks;
            g_pBuddySocks = pNew;
            EaUnlock(0);
        }
    }
    return pNew;
}

// FUNCTION: 0x00220B90 _BuddySockSend (NONMATCHING 101: the game keeps pSock in ecx/esi and the type in eax across the first test, ours moves pSock to ebx; the >0x63E return is inline in the game; tried a local iType (worse, 122); best score 101) (sock, data, length, unused, optional destination + its length; protocol 254 UDP gets a 2-byte zero header)
int BuddySockSend(BuddySockT *pSock, const void *pBuf, unsigned int uLen, int iUnused, const BuddySockAddrT *pTo, int iToLen)
{
    BuddySockAddrT addrCopy;
    unsigned char aTmp[0x640];
    const void *pData;
    unsigned int uSize;
    int iSent;

    if (pSock->iType == 2 && pSock->iProto == 0xFE)
    {
        uSize = uLen;
        if (uSize > 0x63E)
        {
            return uSize;
        }
        aTmp[0] = 0;
        aTmp[1] = 0;
        memcpy(aTmp + 2, pBuf, uSize);
        pData = aTmp;
        uSize += 2;
    }
    else
    {
        uSize = uLen;
        pData = pBuf;
    }
    if (pSock->iType == 3)
    {
        return 0;
    }
    if (pTo == 0)
    {
        iSent = XnetSend(pSock->iSocket, pData, uSize, 0);
    }
    else
    {
        iSent = XnetSendTo(pSock->iSocket, pData, uSize, 0, BuddyXmapAddr(pTo, &addrCopy), iToLen);
    }
    if (pSock->iType == 2 && pSock->iProto == 0xFE && iSent > 2)
    {
        iSent -= 2;
    }
    return BuddyXnetResult(iSent);
}

// the 4 bytes after the source address in a received datagram's address block: the arrival time, big-endian
static void BuddyStampTime(unsigned char *pFrom)
{
    unsigned int uNow = NetConnElapsed();

    pFrom[11] = (unsigned char)uNow;
    uNow >>= 8;
    pFrom[10] = (unsigned char)uNow;
    uNow >>= 8;
    pFrom[9] = (unsigned char)uNow;
    uNow >>= 8;
    pFrom[8] = (unsigned char)uNow;
}

// FUNCTION: 0x00220C70 _BuddySockRecv (NONMATCHING 138: first draft from the disassembly (UDP 254 header strip, 0x20 flag); not iterated; best score 138) (sock, buffer, size, flags (0x20: report "would block" as 0), optional source address + length)
int BuddySockRecv(BuddySockT *pSock, void *pBuf, int iSize, unsigned int uFlags, unsigned char *pFrom, int *pFromLen)
{
    unsigned char aTmp[0x640];
    int iGot;
    int iResult;

    if (pSock->iType == 2 && pSock->iProto == 0xFE)
    {
        if (pFrom == 0)
        {
            iGot = XnetRecv(pSock->iSocket, aTmp, 0x640, 0);
        }
        else
        {
            iGot = XnetRecvFrom(pSock->iSocket, aTmp, 0x640, 0, pFrom, pFromLen);
            if (iGot > 0)
            {
                BuddyStampTime(pFrom);
            }
        }
        if (iGot > 2)
        {
            iGot -= 2;
            if (iGot > iSize)
            {
                iGot = iSize;
            }
            memcpy(pBuf, aTmp + 2, iGot);
        }
        if (iGot == 0)
        {
            iResult = -1;
        }
        else
        {
            iResult = BuddyXnetResult(iGot);
        }
    }
    else
    {
        if (pFrom == 0)
        {
            iGot = XnetRecv(pSock->iSocket, pBuf, iSize, 0);
        }
        else
        {
            iGot = XnetRecvFrom(pSock->iSocket, pBuf, iSize, 0, pFrom, pFromLen);
            if (iGot > 0)
            {
                BuddyStampTime(pFrom);
            }
        }
        if (iGot == 0)
        {
            iResult = -1;
        }
        else
        {
            iResult = BuddyXnetResult(iGot);
        }
    }
    if (uFlags & 0x20)
    {
        if (iResult == -1)
        {
            return 0;
        }
        if (iResult == 0)
        {
            iResult = -1;
        }
    }
    return iResult;
}

// FUNCTION: 0x00221020 _BuddyLookupFree (destructor of a name-lookup object: its XDK handles, then the block; stored at +0x0C by 0x221050)
void BuddyLookupFree(BuddyLookupT *pLookup)
{
    if (pLookup->pHandle != 0)
    {
        XnetFn3392ED(pLookup->pHandle);
    }
    XnetFn3398D6(pLookup->iTask);
    OnlineFree(pLookup);
}

// FUNCTION: 0x00221250 _SocketDestroy (hook removal, every open socket closed, XDK cleanup tail call)
int SocketDestroy(void)
{
    EaCallbackRemove(BuddyClientFn220830, &g_pBuddySocks);
    EaNetSync();
    while (g_pBuddySocks != 0)
    {
        BuddySockClose(g_pBuddySocks);
    }
    EaNetStop();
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

// IPv4 socket address as the XDK lays it out (family, port, address bytes, zero fill)
typedef struct BuddyInetAddrT
{
    short sFamily;
    unsigned char aPort[2];
    unsigned char aIp[4];
    unsigned char aZero[8];
} BuddyInetAddrT;

// FUNCTION: 0x00221190 _BuddyAddrLocalize (copies an AF_INET address and replaces its IP with the console's own, XNetGetTitleXnAddr; -1 length mismatch, -2 no address yet, -3 not AF_INET)
int BuddyAddrLocalize(BuddyInetAddrT *pOut, unsigned int uOutLen, const BuddyInetAddrT *pIn, unsigned int uInLen)
{
    unsigned char aXnAddr[0x24];    // XNADDR; the first four bytes are the IP
    unsigned int uIp;

    if (uOutLen != uInLen)
    {
        return -1;
    }
    if (pIn->sFamily == 2)
    {
        memcpy(pOut, pIn, uOutLen);
        pOut->aIp[3] = 0;
        pOut->aIp[2] = 0;
        pOut->aIp[1] = 0;
        pOut->aIp[0] = 0;
        if (XnetGetTitleXnAddr(aXnAddr) & 0x60)
        {
            uIp = (((((unsigned int)aXnAddr[0] << 8) | aXnAddr[1]) << 8 | aXnAddr[2]) << 8) | aXnAddr[3];
            pOut->aIp[3] = (unsigned char)uIp;
            uIp >>= 8;
            pOut->aIp[2] = (unsigned char)uIp;
            uIp >>= 8;
            pOut->aIp[1] = (unsigned char)uIp;
            uIp >>= 8;
            pOut->aIp[0] = (unsigned char)uIp;
            return 0;
        }
        return -2;
    }
    memset(pOut, 0, uOutLen);
    return -3;
}

// FUNCTION: 0x00221290 _BuddyLocalIp (NONMATCHING the game zeroes with xor/dword stores, sets port[0] explicitly and reads the result IP as one dword (cl/ch) then bytes 2,3; ours byte loads; tried: memset, aggregate initialisers (worse, 29 -> larger), explicit aPort[0]=0 (29); suspect: a byte-order macro over a dword; best score 22) (the console's own IPv4 address, host order, found by localizing 192.168.1.1:79)
unsigned int BuddyLocalIp(void)
{
    BuddyInetAddrT addrIn;
    BuddyInetAddrT addrOut;

    memset(&addrIn, 0, sizeof(addrIn));
    memset(&addrOut, 0, sizeof(addrOut));
    addrIn.sFamily = 2;
    addrIn.aPort[1] = 79;
    addrIn.aIp[0] = 192;
    addrIn.aIp[1] = 168;
    addrIn.aIp[2] = 1;
    addrIn.aIp[3] = 1;
    BuddyAddrLocalize(&addrOut, 16, &addrIn, 16);
    return (((((unsigned int)addrOut.aIp[0] << 8) | addrOut.aIp[1]) << 8 | addrOut.aIp[2]) << 8) | addrOut.aIp[3];
}

// ---- ea12a: presence / request / lookup functions ----
// presence names by mode (0x3C5E38)
static const char *s_apShow[6] = { "DISC", "CHAT", "AWAY", "XA", "DND", "PASS" };
// answer strings by reply kind (0x3C5E50)
static const char *s_apAnswer[5] = { "Y", "N", "", "B", "R" };
// Xbox friends modes by reply kind (0x3C5E9C)
static int s_aReplyModes[5] = { 'E', 'J', 'V', 'B', 'R' };

// FUNCTION: 0x0021DD10 _BuddyClientCreate (alloc, free, product, version) -> client (0xD6C zeroed); no check of the allocation, as in the game
BuddyClientT *BuddyClientCreate(void *(*pAlloc)(int), void (*pFree)(void *), const char *pProduct, const char *pVersion)
{
    BuddyClientT *pClient;
    unsigned int uFlags;

    if (pAlloc == 0 || pFree == 0)
    {
        pAlloc = DirtyMemAlloc;
        pFree = DirtyMemFree;
    }
    pClient = (BuddyClientT *)pAlloc(0xD6C);
    if (pClient != 0)
    {
        memset(pClient, 0, 0xD6C);
        pClient->pAlloc = pAlloc;
        pClient->pRemoved = pFree;
        TagFieldCopyStr(pClient->aTitle530, 0x40, pProduct);
        TagFieldCopyStr(pClient->aVersion570, 0x40, pVersion);
        pClient->pAries = ProtoAriesCreate(0x8000);
        if (pClient->pAries != 0)
        {
            ProtoAriesControl(pClient->pAries, 0);
        }
        uFlags = pClient->uFlags8C0 | 0x100;
        pClient->iSeq = 0x64;
        pClient->uFlags8C0 = uFlags;
    }
    pClient->pXbox = BuddyXboxNew(pClient->pAlloc, pClient->pRemoved);
    return pClient;
}

// FUNCTION: 0x0021DA70 _BuddyClientApplyFlags (new/old presence flags -> the record's flag bits; returns the event bit that stays set in both)
int BuddyClientApplyFlags(BuddyClientT *pClient, BuddyRecT *pRec, unsigned int uNew, unsigned int uOld)
{
    int iEvent = 0;

    if (pRec != 0)
    {
        pRec->uFlags &= 0xFFBDFBF7;
        if (uNew & 0x8000000)
        {
            pRec->uFlags |= 0x400000;
            if (uOld & 0x8000000)
            {
                iEvent = 0x400000;
            }
        }
        if (uNew & 0x4000000)
        {
            pRec->uFlags |= 0x20000;
        }
        if (uNew & 0x20000000)
        {
            pRec->uFlags = (pRec->uFlags & 0xFFFDFFFF) | 0x400;
            if (uOld & 0x20000000)
            {
                iEvent = 0x400;
            }
        }
        if (uNew & 0x10000000)
        {
            pRec->uFlags |= 8;
            if (uOld & 0x10000000)
            {
                iEvent = 8;
            }
        }
        if ((uNew & 0x3C000000) == 0 && (uOld & 0x3C000000) > 0)
        {
            iEvent = 0x800;
        }
    }
    return iEvent;
}

// FUNCTION: 0x0021E5F0 _BuddyClientDisconnect (peer closed, 'DISC' sent, 'conn' events for state 6 and 0, records dropped, Xbox stopped)
int BuddyClientDisconnect(BuddyClientT *pClient)
{
    BuddyEventT ev;

    if (pClient->pPeer != 0)
    {
        pClient->pPeer->pClose(pClient->pPeer);
        pClient->pPeer = 0;
    }
    ProtoAriesSend(pClient->pAries, 'DISC', 0, "", -1);
    ProtoAriesDisconnect(pClient->pAries);
    if (pClient->iState == 5)
    {
        pClient->iState = 6;
        if (pClient->pEvent != 0)
        {
            ev.iA = 'conn';
            ev.iB = 6;
            ev.iC = 0;
            ev.pRec = 0;
            pClient->pEvent(pClient, &ev, pClient->pEventUser);
        }
    }
    if (pClient->iState != 0)
    {
        pClient->iState = 0;
        if (pClient->pEvent != 0)
        {
            ev.iA = 'conn';
            ev.iB = 0;
            ev.iC = 0;
            ev.pRec = 0;
            pClient->pEvent(pClient, &ev, pClient->pEventUser);
        }
    }
    BuddyClientClear(pClient);
    if (pClient->pXbox != 0)
    {
        BuddyXboxStop(pClient->pXbox);
    }
    if (pClient->iUnk1A8 == 0)
    {
        pClient->pEvent = 0;
    }
    return 0;
}

// FUNCTION: 0x0021E1E0 _BuddyClientAdd (add-user request: slot 3, 'USCH' with RSRC / USER / MAXR; the name table is cleared)
int BuddyClientAdd(BuddyClientT *pClient, const char *pName, BuddyReqReplyT pReply, void *pArg, int iSeconds)
{
    char aRec[0xFF];

    if (pName[0] == 0)
    {
        return -3;
    }
    memset(pClient->aNames, 0, sizeof(pClient->aNames));
    BuddyClientReqSet(3, iSeconds, pClient, pReply, pArg);
    aRec[0] = 0;
    TagFieldSetNumber(aRec, 0xFF, "ID", 3);
    TagFieldSetString(aRec, 0xFF, "RSRC", pClient->aUnk6B0);
    TagFieldSetString(aRec, 0xFF, "USER", pName);
    TagFieldSetNumber(aRec, 0xFF, "MAXR", 0x14);
    pClient->iUnk9C0 = 0x270F;
    ProtoAriesSend(pClient->pAries, 'USCH', 0, aRec, -1);
    return 0;
}

// FUNCTION: 0x0021D840 _BuddyClientSendReply (static-like: LRSC / RSRC / ID / USER / ANSW / PRES record sent as the given tag)
int BuddyClientSendReply(BuddyClientT *pClient, const char *pUser, int iTag, const char *pAnswer, int iPres, int iId)
{
    char aRec[0xFA];
    int iLen;

    aRec[0] = 0;
    TagFieldSetString(aRec, 0xFA, "LRSC", pClient->aUnk6B0);
    if (iTag == 'GRSP')
    {
        TagFieldSetString(aRec, 0xFA, "RSRC", pClient->aBuf128);
    }
    TagFieldSetNumber(aRec, 0xFA, "ID", iId);
    TagFieldSetString(aRec, 0xFA, "USER", pUser);
    iLen = (int)strlen(pAnswer);
    if (iLen != 0)
    {
        TagFieldSetString(aRec, 0xFA, "ANSW", pAnswer);
    }
    if (iPres == 1)
    {
        TagFieldSetString(aRec, 0xFA, "PRES", "Y");
    }
    ProtoAriesSend(pClient->pAries, iTag, 0, aRec, -1);
    return 0;
}

// FUNCTION: 0x002202C0 _BuddyClientRequest (reply kind 0..3 -> request slot, tag, Xbox mode; then the record's flag bits)
int BuddyClientRequest(BuddyClientT *pClient, BuddyRecT *pRec, int iKind, BuddyReqReplyT pReply, void *pArg, int iSeconds)
{
    char aText[0x50];
    int iPres = 0;
    int iTag = 'RRSP';
    const char *pAnswer = s_apAnswer[iKind];
    int iId;
    int iResult;

    if (iKind == 2)
    {
        iId = BuddyClientReqSet(1, iSeconds, pClient, pReply, pArg);
    }
    else
    {
        iId = BuddyClientReqSet(6, iSeconds, pClient, pReply, pArg);
    }
    switch (iKind)
    {
    case 0:
        iPres = 1;
        break;
    case 1:
        break;
    case 2:
        iTag = 'RDEM';
        break;
    case 3:
        break;
    default:
        return -3;
    }
    if (pClient->iXboxOn != 0)
    {
        sprintf(aText, "BuddyApi: Doing %s Action", "Bud ");
        BuddyXboxSetCb(pClient->pXbox, pRec->aName, s_aReplyModes[iKind]);
    }
    iResult = BuddyClientSendReply(pClient, pRec->aName, iTag, pAnswer, iPres, iId);
    if (iResult == 0)
    {
        switch (iKind)
        {
        case 1:
            BuddyClientClearFlags(pClient, pRec->aName, 0x40000);
            break;
        case 0:
            if ((pRec->uFlags & 0x40000) > 0)
            {
                pRec->uFlags = (pRec->uFlags & 0xFFF3FFFF) | 4;
            }
            break;
        case 3:
            if ((pRec->uFlags & 0x40000) > 0)
            {
                pRec->uFlags = (pRec->uFlags & 0xFFFBFFFF) | 0x200;
            }
            break;
        case 2:
            BuddyClientClearFlags(pClient, pRec->aName, 0x80000);
            break;
        }
    }
    return iResult;
}

// FUNCTION: 0x00220460 _BuddyClientInviteReply (NONMATCHING 64: the game preloads eax = -3 before the range test and returns it from the null-record exit, ours emits the mov in each exit; tried int iResult = -3 returned from case 2; suspect: -3 kept in a register across the switch, e.g. a variable assigned on two paths; best score 64) (answer 0..4; a blocked/unknown answer is -3; the Xbox command follows the answer's mode)
int BuddyClientInviteReply(BuddyClientT *pClient, BuddyRecT *pRec, int iAnswer)
{
    char aText[0x50];
    unsigned int uFlags;
    int iResult = -3;

    switch (iAnswer)
    {
    case 0:
        uFlags = pRec->uFlags | 8;
        break;
    case 2:
        if (pRec == 0)
        {
            return iResult;
        }
        uFlags = pRec->uFlags & 0xFBBD73F7;
        break;
    case 1:
    case 4:
        uFlags = pRec->uFlags & 0xFBBD73F7;
        break;
    default:
        return -3;
    }
    pRec->uFlags = uFlags;
    sprintf(aText, "BuddyApi: Doing %s Action", "Game");
    if (s_aReplyModes[iAnswer] == 'I')
    {
        BuddyXboxSetHook(pClient->pXbox, BuddyClientFn21E590, pClient);
    }
    if (s_aReplyModes[iAnswer] == 'V')
    {
        BuddyXboxSetHook(pClient->pXbox, 0, 0);
    }
    BuddyXboxCommand(pClient->pXbox, pRec->aName, s_aReplyModes[iAnswer]);
    return 0;
}

// FUNCTION: 0x0021EEE0 _BuddyClientReconnect (next connection attempt: a pseudo-random delay of 15..99 seconds; connects at once with a flag, else arms the timer)
int BuddyClientReconnect(BuddyClientT *pClient, int iNow)
{
    int iDelay;

    if (pClient->iUnk1A8 == 0)
    {
        return 0;
    }
    iDelay = (int)((unsigned int)(pClient->iUnk1AC & 0xFFFF) % 0x55) + 0xF;
    pClient->iUnk1AC = pClient->iUnk1AC * 0x19660D + 0x3C6EF35F;
    if (iNow != 0)
    {
        return BuddyClientConnect(pClient, pClient->aHost24, pClient->iUnk18, pClient->iUnkA4 / 2 + iDelay, pClient->aDevice,
                                  pClient->aBuf128, pClient->pEvent, pClient->pEventUser);
    }
    pClient->iUnk14 = NetConnElapsed(pClient->pAries) + iDelay * 1000;
    if (pClient->iState != 7)
    {
        pClient->iState = 7;
    }
    return 0;
}

// FUNCTION: 0x0021CAF0 _BuddyNameSplit (static: the two lengths FIRST in the parameter list (stack), the three pointers last take the registers (ea13b); register conv: eax = text, ebx = tag out, edi = resource out; "tag/resource" copied into the two outputs; the resource copy starts at the cut, so it is empty)
static void BuddyNameSplit(int iTagLen, int iResLen, const char *pSrc, char *pTag, char *pRes)
{
    char aBuf[0x100];
    char *pSlash;

    strncpy(aBuf, pSrc, 0xFE);
    pSlash = strchr(aBuf, '/');
    if (pSlash == 0)
    {
        strncpy(pTag, aBuf, iTagLen);
        pRes[0] = 0;
    }
    else
    {
        *pSlash = 0;
        strncpy(pTag, aBuf, iTagLen);
        strncpy(pRes, pSlash, iResLen);
    }
}

// FUNCTION: 0x0021DBD0 _BuddyClientAddReply (a handler: reply with ID 3 to BuddyClientAdd; stores the user into the first free name slot)
int BuddyClientAddReply(BuddyClientT *pClient, BuddyEventT ev)
{
    char aText[0x64];
    char *pCut;
    int iResult = -1;
    int i;

    if (TagFieldGetNumber(TagFieldFind(ev.pRec, "ID"), 0) == 3)
    {
        iResult = 0;
        TagFieldGetString(TagFieldFind(ev.pRec, "USER"), aText, 0x64, "");
        pCut = strchr(aText, '@');
        if (pCut != 0)
        {
            *pCut = 0;
        }
        pCut = strchr(aText, '/');
        if (pCut != 0)
        {
            *pCut = 0;
        }
        pCut = strchr(aText, '.');
        if (pCut != 0)
        {
            *pCut = 0;
        }
        for (i = 0; i <= 20; i++)
        {
            if (pClient->aNames[i][0] == 0)
            {
                break;
            }
        }
        if (i < 20)
        {
            strncpy(pClient->aNames[i], aText, 0x11);
            TagFieldGetString(TagFieldFind(ev.pRec, "RSRC"), aText, 0x64, "");
            BuddyNameSplit(4, 0x10, aText, pClient->aNames[i] + 0x11, pClient->aNames[i] + 0x16);
        }
    }
    return iResult;
}

// FUNCTION: 0x0021DF60 _BuddyClientRosterOpen (opens the roster: creates the lists on first use, then asks the server for the three lists, B (blocked), I and Y; returns the list)
struct LobbyListT *BuddyClientRosterOpen(BuddyClientT *pClient, BuddyClientEventT pCallback, void *pUser)
{
    char aRec[0x100];

    if (pClient->pList == 0)
    {
        pClient->pRosterCb = pCallback;
        pClient->pRosterUser = pUser;
        BuddyClientInitLists(pClient);
        aRec[0] = 0;
        TagFieldSetString(aRec, 0x100, "LRSC", pClient->aUnk6B0);
        TagFieldSetNumber(aRec, 0x100, "ID", 4);
        ProtoAriesSend(pClient->pAries, 'EPGT', 0, aRec, -1);
        *(int *)(pClient->aUnkCF7 + 1) = 0;     // +0xCF8
        aRec[0] = 0;
        TagFieldSetString(aRec, 0x100, "LRSC", pClient->aUnk6B0);
        TagFieldSetString(aRec, 0x100, "LIST", "B");
        TagFieldSetString(aRec, 0x100, "PRES", "Y");
        TagFieldSetString(aRec, 0x100, "PEND", "Y");
        TagFieldSetNumber(aRec, 0x100, "ID", 1);
        ProtoAriesSend(pClient->pAries, 'RGET', 0, aRec, -1);
        aRec[0] = 0;
        TagFieldSetString(aRec, 0x100, "LRSC", pClient->aUnk6B0);
        TagFieldSetString(aRec, 0x100, "LIST", "I");
        TagFieldSetString(aRec, 0x100, "PRES", "Y");
        TagFieldSetString(aRec, 0x100, "PEND", "Y");
        TagFieldSetNumber(aRec, 0x100, "ID", 2);
        ProtoAriesSend(pClient->pAries, 'RGET', 0, aRec, -1);
        LobbyListSetMode(pClient->pList, 1);
    }
    return pClient->pList;
}

// FUNCTION: 0x0021D0E0 _BuddyClientSendPresence
// Static helper (the client in ESI): builds the presence record and sends it as 'PSET', then clears the deadline.
static void BuddyClientSendPresence(BuddyClientT *pClient)
{
    char aRec[0x200];
    unsigned char aDisk[8];

    TagFieldSetNumber(pClient->aLocale, 0x100, "EX", pClient->iPresence);
    if (pClient->iSku != 0)
    {
        TagFieldSetToken(pClient->aLocale, 0x100, "P", pClient->iSku);
    }
    TagFieldCopyStr(aRec, 0x200, pClient->aText454);
    if (pClient->aLocale[0] != 0)
    {
        TagFieldSetString(aRec, 0x200, "STAT", pClient->aLocale);
    }
    if (pClient->aName[0] != 0)
    {
        TagFieldSetString(aRec, 0x200, "PROD", pClient->aName);
    }
    if (pClient->aUnk3D4[0] != 0)
    {
        TagFieldSetString(aRec, 0x200, "EXTR", pClient->aUnk3D4);
    }
    NetConnStatus('xkid', aDisk, 8);
    TagFieldSetHex(aRec, 0x200, "SESS", aDisk, 8);
    if (*(int *)pClient->aUnk4D4 != 0)
    {
        TagFieldSetString(aRec, 0x200, "ATTR", "J");
    }
    ProtoAriesSend(pClient->pAries, 'PSET', 0, aRec, -1);
    pClient->uUnk4DC = 0;
}

// FUNCTION: 0x0021E3A0 _BuddyClientSendIdle (presence update: RSRC / SHOW text, deadline, Xbox start/reset on the mode change; the deadline handler 0x21D0E0 takes the client in ESI in the game)
int BuddyClientSendIdle(BuddyClientT *pClient, const char *pRes, int iPres, int iDelay)
{
    unsigned int uNow = NetConnElapsed(pClient->pAries);
    const char *pShow;

    if (iPres >= 0 && iPres < 6)
    {
        pShow = s_apShow[iPres];
    }
    else
    {
        pShow = s_apShow[0];
    }
    pClient->aText454[0] = 0;
    TagFieldSetString(pClient->aText454, 0x80, "RSRC", pRes);
    TagFieldSetString(pClient->aText454, 0x80, "SHOW", pShow);
    if (pClient->uUnk4DC == 0)
    {
        pClient->uUnk4DC = uNow + iDelay;
    }
    if (pClient->iMode4E0 != iPres)
    {
        if ((pClient->iMode4E0 == 5 || pClient->iMode4E0 == 6) && iPres == 1)
        {
            BuddyXboxStartTail(pClient->pXbox);
        }
        else if (iPres == 5 || iPres == 6)
        {
            BuddyXboxReset(pClient->pXbox);
        }
        pClient->iMode4E0 = iPres;
        pClient->uUnk4DC = uNow;
    }
    if (uNow >= pClient->uUnk4DC)
    {
        BuddyClientSendPresence(pClient);
    }
    return 0;
}

// FUNCTION: 0x00221050 _BuddyLookupCreate (NONMATCHING 13: the failure exit of the dotted-quad parse stores status -2 / address 0 after the pops in the game, ours before them; tried a break + store after the loop (18); suspect: a tail shared with another return; best score 13) (name or dotted quad, timeout ms -> lookup object; 0 for a negative timeout or a failed start)
BuddyLookupT *BuddyLookupCreate(const char *pName, int iTimeout)
{
    BuddyLookupT *pLookup;
    const char *pEnd;
    const char *pCur;
    int iPart;
    int iValue;
    int iExpect;

    if (iTimeout < 0)
    {
        return 0;
    }
    pLookup = (BuddyLookupT *)DirtyMemAlloc(0x5C);
    memset(pLookup, 0, 0x5C);
    pLookup->pHandlerA = (void *)BuddyLookupResolve;
    pLookup->pFree = (void *)BuddyLookupFree;
    for (pEnd = pName; *pEnd != 0; pEnd++)
    {
        if (*pEnd != '.' && (*pEnd < '0' || *pEnd > '9'))
        {
            break;
        }
    }
    if (*pEnd == 0)
    {
        pCur = pName;
        for (iPart = 0; iPart < 4; iPart++)
        {
            iValue = 0;
            while (*pCur >= '0' && *pCur <= '9')
            {
                iValue = iValue * 10 + (*pCur & 0xF);
                pCur++;
            }
            iExpect = (iPart >= 3) ? 0 : '.';
            if (*pCur != iExpect || iValue > 0xFF)
            {
                pLookup->iStatus = -2;
                pLookup->uAddress = 0;
                return pLookup;
            }
            pLookup->uAddress = (pLookup->uAddress << 8) | iValue;
            pCur++;
            pLookup->iStatus = 1;
        }
        return pLookup;
    }
    if (g_iBuddyXdns != 0)
    {
        pLookup->uAddress = g_iBuddyXdns;
        pLookup->iStatus = 1;
        return pLookup;
    }
    memcpy(pLookup->aName, pName, 0x40);
    pLookup->aName[0x3F] = 0;
    pLookup->iTask = XnetFn3398C9();
    pLookup->pHandle = 0;
    if (XnetFn3392D6(pLookup->aName, pLookup->iTask, &pLookup->pHandle) == 0)
    {
        return pLookup;
    }
    if (pLookup->pHandle != 0)
    {
        XnetFn3392ED(pLookup->pHandle);
    }
    XnetFn3398D6(pLookup->iTask);
    OnlineFree(pLookup);
    return 0;
}

}
