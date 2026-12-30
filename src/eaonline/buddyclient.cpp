// EA online SDK: the client of the buddy server: signing in, the lists of friends and blocked users, presence, chat and
// invitations, and the bridge to the friends list of Xbox Live. C code, compiled without /GL (see tagfield.cpp).
// From BuddyUtf8Decode on it holds things that have nothing to do with buddies: text and number conversion, and the sockets and
// host name lookup of the whole library (Socket*, HostLookup*).
#include <string.h>
#include <stdio.h>
#include "eaonline/tagfield.h"
#include "eaonline/lobbylist.h"
#include "eaonline/buddyapi.h"
#include "eaonline/buddyclient.h"
#include "eaonline/netthread.h"         // EaLock/EaUnlock, EaCallbackAdd/Remove, EaNetStart/Stop/Sync
#include "eaonline/hashtable.h"         // EaTable*
#include "eaonline/buddyxbox.h"         // BuddyXboxNew/Delete/SetCb/Command/SetHook
#include "eaonline/protoaries.h"        // ProtoAries*
#include "eaonline/packetsecurity.h"    // EaLookupCreate

extern "C" {

// ---- callees outside this TU ----
void *DirtyMemAlloc(int iSize);                                     // 0x1B9070
void OnlineFree(void *pMem);                                      // 0x1FEDC0
int TagFieldGetHex(const char *pData, void *pOut, int iSize);       // 0x2141D0
void DirtyMemFree(void *pMem);                                      // 0x1B9050
int NetConnStatus(unsigned int uSelect, void *pBuf, int iBufSize);  // 0x2155A0
int BuddyClientSendRaw(BuddyClientT *pClient, int iTag, const char *pRec, BuddyReqReplyT pReply, void *pArg, int iSeconds);   // 0x21D780
// the Xbox friends hook (BuddyXboxHookT)
void BuddyClientXboxAccepted(struct BuddyXboxT *pX, const char *pName, int iFlag, unsigned int uState, unsigned int uTitle, void *pUser);   // 0x21E590
int HostLookupResolve(HostLookupT *pLookup);                             // 0x220FC0 (HostLookupT handler A)
int __stdcall CrtWaitForSingleObject(int hObject, unsigned int uMs);        // 0x1D1608 (XAPI)
int __stdcall XnetCreateEvent(void);                                            // 0x3398C9 (event create)
int __stdcall XNetDnsLookup(const char *pName, int iEvent, void **ppHandle);  // 0x3392D6 (name lookup start)
void SocketIdleCallback(void *pArg);                               // 0x220830 (idle callback: EaCallbackAdd)

// XDK network calls (stdcall, in the XNET section)
int __stdcall XnetSocket(int iFamily, int iType, int iProto);               // 0x339339
int __stdcall XnetIoctl(int iSock, unsigned int uCmd, int *pArg);           // 0x33935A
int __stdcall XnetSetOpt(int iSock, int iLevel, int iOpt, const void *pVal, int iLen);   // 0x339365
int __stdcall XnetShutdown(int iSock, int iHow);                            // 0x33934F
int __stdcall XnetClose(int iSock);                                         // 0x339344
int __stdcall XnetCleanup(void);                                            // 0x339834
unsigned int __stdcall XNetGetTitleXnAddr(void *pXnAddr);                   // 0x33932E (XNetGetTitleXnAddr: flags; XNADDR out)
int __stdcall XnetSend(int iSock, const void *pBuf, int iLen, int iFlags);  // 0x3393FD
int __stdcall XnetSendTo(int iSock, const void *pBuf, int iLen, int iFlags, const void *pTo, int iToLen);   // 0x339417
int __stdcall XnetRecv(int iSock, void *pBuf, int iLen, int iFlags);        // 0x3393D4
int __stdcall XnetRecvFrom(int iSock, void *pBuf, int iLen, int iFlags, void *pFrom, int *pFromLen);       // 0x3393EE
unsigned int NetTick(...);                                                // 0x243210 (the request timer passes the ProtoAries ref, the others nothing)
int __stdcall XnetGetLastError(void);                                      // 0x3398C4
int __stdcall XnetConnect(int iSock, const void *pAddr, int iLen);          // 0x339395
int __stdcall XnetAccept(int iSock, void *pAddr, unsigned int *pLen);               // 0x3393A0
int __stdcall XnetGetSockName(int iSock, void *pAddr, int *pLen);           // 0x339374
int __stdcall XnetGetPeerName(int iSock, void *pAddr, int *pLen);           // 0x33937F
int __stdcall XnetSelect(int iCount, void *pRead, void *pWrite, void *pExcept, const void *pTimeout);       // 0x3393AB
int __stdcall XNetDnsRelease(void *pHandle);                                  // 0x3392ED
int __stdcall XnetCloseEvent(int iTask);                                      // 0x3398D6

// ---- module data ----
// The order of these definitions must stay: it is their order in memory (0x3C5E28-0x3C5ECC).
// tags of the request slots, indexed by slot. The game's table has four entries: slots 4 and 6 read on into s_apShow and
// store a pointer as their tag. It is used only when the connection is lost: BuddyApiAddCb then takes it for an unknown
// request (event 10), as it does the zeros.
#if defined(_M_IX86) && _MSC_VER < 1400
static int s_aReqTags[4] = { 'addu', 'delu', 'send', 'user' };              // 0x3C5E28
#else
static int s_aReqTags[8] = { 'addu', 'delu', 'send', 'user', 0, 0, 0, 0 };
#endif
// presence names by mode
static const char *s_apShow[6] = { "DISC", "CHAT", "AWAY", "XA", "DND", "PASS" };    // 0x3C5E38
// the ANSW field of the answer to a friend request, by kind (BUDDYANSWER_ACCEPT to BUDDYANSWER_BLOCK); nothing sends
// the fifth and the sixth, and the rest is zero
static const char *s_apAnswer[10] = { "Y", "N", "", "B", "R", "z" };        // 0x3C5E50
// names of the connection states, for a log of the debug build: nothing in the game reads them (public, or the compiler
// would drop them)
extern const char *g_apBuddyStateName[9];
const char *g_apBuddyStateName[9] =                                         // 0x3C5E78
{
    "idle", "connecting", "name lookup fail", "server timeout", "misc connection fail", "online", "disconnected",
    "reconnect wait", ""
};
// The letters of the Xbox Live actions (BuddyXboxFriendAction for friends, BuddyXboxGameAction for game invites), by
// answer (BUDDYANSWER_..)
static int s_aReplyModes[5] = { 'E', 'J', 'V', 'B', 'R' };                  // 0x3C5E9C
int g_iBuddyActionAsk = 'I';                            // 0x3C5EB0 ask to be a friend / invite to the game
int g_iBuddyActionMute = 'M';                            // 0x3C5EB4 mute
int g_iBuddyActionJoin = 'N';                            // 0x3C5EB8 join the friend's game
static char s_aHexDigits[16] = { '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'a', 'b', 'c', 'd', 'e', 'f' };    // 0x3C5EBC, no NUL
// These must be static, and all must have an initialiser, which keeps them in this order in memory.

// one product's language-name table entry (key = product sku; terminated by iKey == 0). The table is .bss in the game
// (0x41CFD4, one entry before 0x41CFE0), so it is always empty and BuddyLangFind finds nothing.
typedef struct BuddyLangT
{
    int iKey;                       // +0x00
    unsigned short usLang;          // +0x04 two-letter code, first letter in the high byte
    const char *pName;              // +0x08
} BuddyLangT;

// 0x41CFC8 (12 bytes) and 0x41CFE0 (4 bytes) belong to this object too and nothing in the game reads them: public
// data nobody uses, names and types unknown (an unused static would not be in the image)
extern int g_aBuddyUnused0[3];
extern int g_iBuddyUnused1;
int g_aBuddyUnused0[3] = { 0 };                     // 0x41CFC8
static BuddyLangT s_aBuddyLangs[1] = { { 0 } };     // 0x41CFD4 only the terminator
int g_iBuddyUnused1 = 0;                            // 0x41CFE0
static SocketT *g_pBuddySocks = 0;               // 0x41CFE4
static SocketT *g_pBuddyFreeSocks = 0;           // 0x41CFE8
static int g_iBuddyXmap = 0;                        // 0x41CFEC the SocketXmapT rules (a pointer), 0 = none
static int g_iBuddyXdns = 0;                        // 0x41CFF0 the address every host name stands for, 0 = ask the DNS

// ---- the presence / roster handlers, the connect call and the update pump ----

void BuddyClientSendMuteList(struct BuddyXboxT *pX, const char *pText, void *pUser);    // 0x21DB40 (BuddyXboxNotifyT)

// The name of the first language of pLangs the product iKey lists, copied to pDst; returns its code, or 0.
// Two copies: the game calls it for the client's own languages and expands it for the single code of a record.
static __forceinline short BuddyLangFindInline(int iKey, const unsigned short *pLangs, int iCount, char *pDst, int iSize)
{
    int i;
    int j;

    for (i = 0; s_aBuddyLangs[i].iKey != 0; i++)
    {
        if (s_aBuddyLangs[i].iKey == iKey)
        {
            for (j = 0; j < iCount; j++)
            {
                if (pLangs[j] == s_aBuddyLangs[i].usLang)
                {
                    TagFieldCopyStr(pDst, iSize, s_aBuddyLangs[i].pName);
                    return s_aBuddyLangs[i].usLang;
                }
            }
        }
    }
    return 0;
}

// FUNCTION: 0x0021C930 _BuddyLangFind
// ONLY-MATCHING: must have its own body and not call the inline copy
static short BuddyLangFind(int iKey, const unsigned short *pLangs, int iCount, char *pDst, int iSize)
{
    int i;
    int j;

    for (i = 0; s_aBuddyLangs[i].iKey != 0; i++)
    {
        if (s_aBuddyLangs[i].iKey == iKey)
        {
            for (j = 0; j < iCount; j++)
            {
                if (pLangs[j] == s_aBuddyLangs[i].usLang)
                {
                    TagFieldCopyStr(pDst, iSize, s_aBuddyLangs[i].pName);
                    return s_aBuddyLangs[i].usLang;
                }
            }
        }
    }
    return 0;
}

// FUNCTION: 0x0021C9A0 _BuddyAttrBits
// The flags of a buddy record in the event's ATTR field: R = BUDDY_ASKED_US, S = BUDDY_ASKED, T = bit 24 (meaning unknown)
unsigned int BuddyAttrBits(BuddyClientT *pClient, BuddyEventT ev)
{
    unsigned int uFlags;

    uFlags = TagFieldGetFlags(TagFieldFind(ev.pRec, "ATTR"), 0);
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

// FUNCTION: 0x0021CA20 _BuddyClientRandomSeed (the seed of the random reconnect delay: four characters of the login text at +0xA8, read as hex, else the clock)
unsigned short BuddyClientRandomSeed(BuddyClientT *pClient)
{
    char aText[0x14];
    unsigned char aValue[0x11];

    memset(aValue, 0, 0x10);
    aValue[0x10] = 0;
    if (pClient->aLoginKey != 0 && pClient->aLoginKey[0] != 0 && pClient->aLoginKey[0xF] != 0)
    {
        sprintf(aText, "$%c%c%c%c", pClient->aLoginKey[0xC], pClient->aLoginKey[0xD], pClient->aLoginKey[0xE],
                pClient->aLoginKey[0xF]);
        TagFieldGetHex(aText, aValue, 0x11);
        return *(unsigned short *)aValue;
    }
    return (unsigned short)NetTick(pClient->pAries);
}

// ONLY-MATCHING: two copies of each of the next two helpers. BuddyClientUpdate mostly calls BuddyNameStrip /
// BuddyClientSetState (0x21FDAF; 0x21F714, 0x21F80F, 0x21F957, 0x21F9A5, 0x21FAEA), while the handlers (0x21D2F0,
// 0x21D550, 0x21E6E0) and BuddyClientConnect have the same code expanded: those use the *Inline ones.
static __inline void BuddyNameStripInline(char *pName)
{
    char *pCut;

    pCut = strchr(pName, '@');
    if (pCut != 0)
    {
        *pCut = 0;
    }
    pCut = strchr(pName, '/');
    if (pCut != 0)
    {
        *pCut = 0;
    }
    pCut = strchr(pName, '.');
    if (pCut != 0)
    {
        *pCut = 0;
    }
}

static __inline void BuddyClientSetStateInline(BuddyClientT *pClient, int iState)
{
    BuddyEventT ev;

    if (pClient->iState != iState)
    {
        pClient->iState = iState;
        if (pClient->pEvent != 0 && iState != BUDDYCLIENTSTATE_RECONNECT_WAIT)
        {
            ev.iType = 'conn';
            ev.iKind = iState;
            ev.iCode = 0;
            ev.pRec = 0;
            pClient->pEvent(pClient, &ev, pClient->pEventUser);
        }
    }
}

// FUNCTION: 0x0021CAB0 _BuddyNameStrip
// cuts a user name at '@', '/' and '.'
static void BuddyNameStrip(char *pName)
{
    char *pCut;

    pCut = strchr(pName, '@');
    if (pCut != 0)
    {
        *pCut = 0;
    }
    pCut = strchr(pName, '/');
    if (pCut != 0)
    {
        *pCut = 0;
    }
    pCut = strchr(pName, '.');
    if (pCut != 0)
    {
        *pCut = 0;
    }
}

// FUNCTION: 0x0021CAF0 _BuddyNameSplit
// Copies "tag/resource" into the two outputs; the copy of the resource starts at the cut, so it is always empty (as in the
// original). The parameter order must stay.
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

// the inlined copy of BuddyClientFind (0x21E1A0) the roster code uses
static __inline BuddyRecT *BuddyClientFindRec(BuddyClientT *pClient, const char *pName)
{
    void *pFound;
    BuddyRecT *pRec = 0;

    if (pClient->pTable != 0 && pName != 0)
    {
        pFound = EaTableFind(pClient->pTable, pName);
        if (pFound != 0)
        {
            pRec = (BuddyRecT *)LobbyListRecord(pClient->pList, (void **)pFound);
        }
    }
    return pRec;
}

// FUNCTION: 0x0021CB70 _BuddyClientRecvChat
// 'RECV': a chat message. The sender "user@domain/resource" is split into USER / DOMN / RSRC, the event becomes 'chat'
// with the message's TIME, and goes to the message callback.
static void BuddyClientRecvChat(BuddyClientT *pClient, BuddyEventT *pEv)
{
    char aUser[0x100];
    char aName[0x100];
    char aRec[0x800];
    char *pAt;
    char *pDomain;
    char *pRes;
    char *pDot;

    TagFieldCopyStr(aRec, 0x800, pEv->pRec);
    TagFieldGetString(TagFieldFind(aRec, "USER"), aUser, 0x100, "");
    TagFieldDelete(aRec, "USER");
    pAt = strchr(aUser, '@');
    if (pAt != 0)
    {
        *pAt = 0;
        strcpy(aName, aUser);
        pDot = strchr(aName, '.');
        if (pDot != 0)
        {
            *pDot = 0;
        }
        TagFieldSetString(aRec, 0x800, "USER", aName);
    }
    else
    {
        TagFieldSetString(aRec, 0x800, "USER", aUser);
    }
    if (pAt != 0)
    {
        pDomain = pAt + 1;
        pRes = strchr(pDomain, '/');
        if (pRes != 0)
        {
            *pRes = 0;
        }
        TagFieldSetString(aRec, 0x800, "DOMN", pDomain);
        if (pRes != 0)
        {
            TagFieldSetString(aRec, 0x800, "RSRC", pRes + 1);
        }
    }
    pEv->pRec = aRec;
    pEv->iTime = TagFieldGetNumber(TagFieldFind(aRec, "TIME"), 0);
    pEv->iType = 'chat';
    pClient->pMsgCb(pClient, pEv, pClient->pMsgUser);
}

// ---- presence / request / lookup functions ----

// FUNCTION: 0x0021CCF0 _BuddyClientParsePresence
// A presence record ('PGET') into a buddy record: SHOW = his state, TITL = the title he plays, PROD = the status text (only
// sent by this game: flag 0x2000) with EXTR, STAT = his presence number (EX) and the status text by language, ATTR J ->
// flag 0x1000 (can be joined). Returns 1 when CHNG is missing or 0 (not a change, but the state as it is).
int BuddyClientParsePresence(BuddyClientT *pClient, BuddyEventT *pEv, BuddyRecT *pRec)
{
    char aShow[0x40];
    char aStat[0x100];
    char aCode[3];
    unsigned short usCode;
    const char *pProd;
    int iFull;
    int iKey;
    int i;

    pRec->aStatus[0] = 0;
    pRec->cState = 0;
    pRec->aLangCode[0] = 0;
    pRec->aLang[0] = 0;
    TagFieldGetString(TagFieldFind(pEv->pRec, "SHOW"), aShow, 0x40, "");
    for (i = 0; i < 6; i++)
    {
        if (strcmp(s_apShow[i], aShow) == 0)
        {
            pRec->cState = (signed char)i;
            break;
        }
    }
    iFull = TagFieldGetNumber(TagFieldFind(pEv->pRec, "CHNG"), 0) == 0;
    TagFieldGetString(TagFieldFind(pEv->pRec, "TITL"), pRec->aPresence, 0x29, "Server Missing Title");
    pProd = TagFieldFind(pEv->pRec, "PROD");
    if (pProd != 0)
    {
        pRec->uFlags |= 0x2000;
        TagFieldGetString(TagFieldFind(pEv->pRec, "EXTR"), pRec->aExtra, 0x40, "");
    }
    else
    {
        pRec->uFlags &= ~0x2000;
        pRec->aExtra[0] = 0;
    }
    TagFieldGetString(TagFieldFind(pEv->pRec, "STAT"), aStat, 0x100, "");
    pRec->iPresence = TagFieldGetNumber(TagFieldFind(aStat, "EX"), 0);
    pRec->uFlags &= ~0x1000;
    pRec->uFlags |= (TagFieldGetFlags(TagFieldFind(pEv->pRec, "ATTR"), 0) & 0x400) << 2;
    TagFieldGetString(pProd, pRec->aStatus, 0x50, "");
    if (pRec->aStatus[0] != 0)
    {
        BuddyLangFind(pClient->iSku, (const unsigned short *)pClient->aLang, 1, pRec->aLang, 0x14);
        pRec->aLangCode[0] = (char)(pClient->aLang[0] >> 8);
        pRec->aLangCode[1] = (char)pClient->aLang[0];
        pRec->aLangCode[2] = 0;
        TagFieldGetString(pProd, pRec->aStatus, 0x50, "");
        return iFull;
    }
    iKey = TagFieldGetToken(TagFieldFind(aStat, "P"), 0);
    for (i = 0; i < pClient->iLangs; i++)
    {
        const char *pField;

        aCode[0] = (char)(pClient->aLang[i] >> 8);
        aCode[1] = (char)pClient->aLang[i];
        aCode[2] = 0;
        pField = TagFieldFind(aStat, aCode);
        if (pField != 0)
        {
            TagFieldGetString(pField, pRec->aStatus, 0x50, "");
            pRec->aLangCode[0] = aCode[0];
            pRec->aLangCode[1] = aCode[1];
            pRec->aLangCode[2] = 0;
            usCode = (unsigned short)((aCode[0] << 8) | (short)aCode[1]);
            BuddyLangFindInline(iKey, &usCode, 1, pRec->aLang, 0x14);
            break;
        }
    }
    if (pRec->aLangCode[0] == 0)
    {
        short sFound = BuddyLangFind(iKey, (const unsigned short *)pClient->aLang, pClient->iLangs, pRec->aLang, 0x14);

        pRec->aLangCode[0] = (char)(sFound >> 8);
        pRec->aLangCode[1] = (char)sFound;
        pRec->aLangCode[2] = 0;
        return iFull;
    }
    return iFull;
}

// FUNCTION: 0x0021D0E0 _BuddyClientSendPresence
// Tells the server the player's own presence ('PSET', the fields of BuddyClientParsePresence), then clears the deadline.
static void BuddyClientSendPresence(BuddyClientT *pClient)
{
    char aRec[0x200];
    unsigned char aDisk[8];

    TagFieldSetNumber(pClient->aPresDiff, 0x100, "EX", pClient->iPresence);
    if (pClient->iSku != 0)
    {
        TagFieldSetToken(pClient->aPresDiff, 0x100, "P", pClient->iSku);
    }
    TagFieldCopyStr(aRec, 0x200, pClient->aText454);
    if (pClient->aPresDiff[0] != 0)
    {
        TagFieldSetString(aRec, 0x200, "STAT", pClient->aPresDiff);
    }
    if (pClient->aPresSame[0] != 0)
    {
        TagFieldSetString(aRec, 0x200, "PROD", pClient->aPresSame);
    }
    if (pClient->aPresExtra[0] != 0)
    {
        TagFieldSetString(aRec, 0x200, "EXTR", pClient->aPresExtra);
    }
    NetConnStatus('xkid', aDisk, 8);
    TagFieldSetHex(aRec, 0x200, "SESS", aDisk, 8);
    if (pClient->bPresJoin != 0)
    {
        TagFieldSetString(aRec, 0x200, "ATTR", "J");
    }
    ProtoAriesSend(pClient->pAries, 'PSET', 0, aRec, -1);
    pClient->uPresDeadline = 0;
}

// FUNCTION: 0x0021D230 _BuddyClientSetState
// sets the state; a 'conn' event on a change
static void BuddyClientSetState(BuddyClientT *pClient, int iState)
{
    BuddyEventT ev;

    if (pClient->iState != iState)
    {
        pClient->iState = iState;
        if (pClient->pEvent != 0 && iState != BUDDYCLIENTSTATE_RECONNECT_WAIT)
        {
            ev.iType = 'conn';
            ev.iKind = iState;
            ev.iCode = 0;
            ev.pRec = 0;
            pClient->pEvent(pClient, &ev, pClient->pEventUser);
        }
    }
}

// FUNCTION: 0x0021D280 _BuddyClientReqSet
// Fills a request slot; returns the request id.
static int BuddyClientReqSet(int iSlot, int iSeconds, BuddyClientT *pClient, BuddyReqReplyT pReply, void *pArg)
{
    // the game indexes the client as an int array (BuddyClientReply): row = 5 ints per slot, slots at int 0x241
    int *piRow;
    int iTimeout = 0;

    if (iSeconds > 0)
    {
        iTimeout = NetTick(pClient->pAries) + iSeconds * 1000;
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

// FUNCTION: 0x0021D2F0 _BuddyClientRosterItem (a handler: (client, event by value))
// One 'ROST' roster record: USER (cut at '@' '/' '.') gets a record if it has none; ID 1 = list B, the friends (flag 4),
// ID 2 = list I, the muted users (flag 0x200), plus the ATTR bits. While a friend request is open the user is no friend
// yet. Returns the list ID.
static int BuddyClientRosterItem(BuddyClientT *pClient, BuddyEventT ev)
{
    char aUser[0x20];
    BuddyRecT *pRec;
    void *pNode;
    unsigned int uList;
    unsigned int uFlags;
    int iId;

    if (pClient->pTable == 0)
    {
        pClient->pTable = EaTableCreate(1000, 2000);
    }
    if (pClient->pList == 0)
    {
        pClient->pList = LobbyListCreate(100, 100, 0);
    }
    uList = 0;
    iId =TagFieldGetNumber(TagFieldFind(ev.pRec, "ID"), 0);
    if (iId == 1)
    {
        uList = 4;
    }
    else if (iId == 2)
    {
        uList = 0x200;
    }
    TagFieldGetString(TagFieldFind(ev.pRec, "USER"), aUser, 0x20, "");
    BuddyNameStripInline(aUser);
    if (strlen(aUser) == 0)
    {
        return iId;
    }
    if (pClient->iAllowDots == 0 && strchr(aUser, '.') != 0)
    {
        return iId;
    }
    pNode = EaTableFind(pClient->pTable, aUser);
    if (pNode == 0)
    {
        if (strlen(aUser) >= 0x21)
        {
            return iId;
        }
        pRec = (BuddyRecT *)pClient->pAlloc(0x108);
        memset(pRec, 0, 0x108);
        strcpy(pRec->aName, aUser);
        pNode = LobbyListAdd(pClient->pList, pRec);
        EaTableInsert(pClient->pTable, pRec->aName, pNode);
    }
    if (pNode != 0)
    {
        pRec = (BuddyRecT *)LobbyListRecord(pClient->pList, (void **)pNode);
        if (pRec != 0)
        {
            if (uList != 0)
            {
                pRec->uFlags = (pRec->uFlags | uList) & ~0x100000;
            }
            uFlags = BuddyAttrBits(pClient, ev);
            pRec->uFlags |= uFlags;
            if ((pRec->uFlags & 0x80000) > 0 || (pRec->uFlags & 0x40000) > 0)
            {
                pRec->uFlags &= ~4;
            }
        }
    }
    return iId;
}

// FUNCTION: 0x0021D550 _BuddyClientOnPresence (a handler: (client, event by value))
// 'PGET': a buddy's presence changed. The roster change callback gets 'pget' with the old SHOW index (-1 for a full
// update). If he is the one awaited after accepting our game invite (+0x8F0), he gets BUDDY_GAME_READY and a 'ginv' change.
void BuddyClientOnPresence(BuddyClientT *pClient, BuddyEventT ev)
{
    char aUser[0x20];
    BuddyRecT tOld;
    BuddyRecT *pRec;
    void *pNode;
    int iOld;

    TagFieldGetString(TagFieldFind(ev.pRec, "USER"), aUser, 0x20, "");
    BuddyNameStripInline(aUser);
    pNode = EaTableFind(pClient->pTable, aUser);
    if (pNode == 0)
    {
        return;
    }
    pRec = (BuddyRecT *)LobbyListRecord(pClient->pList, (void **)pNode);
    tOld = *pRec;
    if (BuddyClientParsePresence(pClient, &ev, pRec) == 1)
    {
        iOld = -1;
    }
    else
    {
        iOld = tOld.cState;
    }
    if (memcmp(&tOld, pRec, 0x108) != 0)
    {
        LobbyListDirty(pClient->pList, 1);
        if (pClient->pChange != 0)
        {
            pClient->pChange(pClient, pRec, 'pget', iOld, pClient->pChangeUser);
        }
    }
    if (pClient->aInvite[0] != 0 && strcmp(pClient->aInvite, aUser) == 0)
    {
        pRec->uFlags |= 0x8000;
        if (pClient->pChange != 0)
        {
            pClient->pChange(pClient, pRec, 'ginv', 0x8000, pClient->pChangeUser);
        }
        pClient->aInvite[0] = 0;
    }
}

// Hands a reply to the callback of the request in iSlot, if the ID field is that request's, and frees the slot.
// FUNCTION: 0x0021D700 _BuddyClientReply (a handler: record = 7th argument, request slot = 8th)
void BuddyClientReply(BuddyClientT *pClient, BuddyEventT ev, int iSlot)
{
    // the game indexes the client as an int array: row = 5 ints per slot, slot fields at ints 0x241..0x245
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

// FUNCTION: 0x0021D840 _BuddyClientSendReply (the answer to a friend request: a LRSC / RSRC / ID / USER / ANSW / PRES record sent as the given tag)
int BuddyClientSendReply(BuddyClientT *pClient, const char *pUser, int iTag, const char *pAnswer, int iPres, int iId)
{
    char aRec[0xFA];
    int iLen;

    aRec[0] = 0;
    TagFieldSetString(aRec, 0xFA, "LRSC", pClient->aResourceHead);
    if (iTag == 'GRSP')
    {
        TagFieldSetString(aRec, 0xFA, "RSRC", pClient->aResource);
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

// The client's own record of the user pRec names, made if there is none, with pRec's flags added; 0 without a roster.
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
            pDst = (BuddyRecT *)LobbyListRecord(pClient->pList, (void **)pFound);
        }
        pDst->uFlags |= pRec->uFlags;
    }
    return pDst;
}

// FUNCTION: 0x0021D9F0 _BuddyClientClearFlags (clears the bits of uMask and returns those that were set; drops the record when nothing keeps the user in the roster, 0x1C0204: friend, muted, asked, temporary)
unsigned int BuddyClientClearFlags(BuddyClientT *pClient, const char *pName, unsigned int uMask)
{
    void *pFound;
    BuddyRecT *pRec;
    unsigned int uCleared = 0;

    pFound = EaTableFind(pClient->pTable, pName);
    if (pFound != 0)
    {
        pRec = (BuddyRecT *)LobbyListRecord(pClient->pList, (void **)pFound);
        uCleared = pRec->uFlags & uMask;
        pRec->uFlags ^= uCleared;
        if ((pRec->uFlags & 0x1C0204) == 0)
        {
            EaTableRemove(pClient->pTable, pName);
            pClient->pFree(LobbyListRemove(pClient->pList, (void **)pFound));
        }
    }
    return uCleared;
}

// The game invite bits of an Xbox friend's state (uNew) into the record's BUDDY_GAME_* bits. uOld is not the old state but the
// bits that changed (BuddyXboxEventT::uFlags): the result is the bit that has just been set, BUDDY_GAME_OVER when the last
// one went away, else 0.
// FUNCTION: 0x0021DA70 _BuddyClientApplyFlags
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

// FUNCTION: 0x0021DB40 _BuddyClientSendMuteList (the BuddyXbox notify callback: sends the server the ids of the users muted on Xbox Live, pText = "id,id,..", as 'MLST')
void BuddyClientSendMuteList(struct BuddyXboxT *pX, const char *pText, void *pUser)
{
    BuddyClientT *pClient;
    int iLen;
    char aRec[0xFBE];

    iLen = strlen(pText);
    if (iLen != 0)
    {
        pClient = (BuddyClientT *)pUser;
        aRec[0] = 0;
        TagFieldSetString(aRec, sizeof(aRec), "RSRC", pClient->aResourceHead);
        TagFieldSetString(aRec, sizeof(aRec), "USER", pText);
        ProtoAriesSend(pClient->pAries, 'MLST', 0, aRec, -1);
    }
}

// FUNCTION: 0x0021DBD0 _BuddyClientUserFoundReply (a handler: 'USER', one user found by the search of BuddyClientFindUsers, goes into the first free name slot; 0, or -1 if it is no answer to it)
int BuddyClientUserFoundReply(BuddyClientT *pClient, BuddyEventT ev)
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
            if (pClient->aFound[i][0] == 0)
            {
                break;
            }
        }
        if (i < 20)
        {
            strncpy(pClient->aFound[i], aText, 0x11);
            TagFieldGetString(TagFieldFind(ev.pRec, "RSRC"), aText, 0x64, "");
            BuddyNameSplit(4, 0x10, aText, pClient->aFound[i] + 0x11, pClient->aFound[i] + 0x16);
        }
    }
    return iResult;
}

// FUNCTION: 0x0021DD10 _BuddyClientCreate (alloc, free, product, version) -> client (0xD6C zeroed); the last statement writes through a failed allocation, as in the game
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
        pClient->pFree = pFree;
        TagFieldCopyStr(pClient->aTitle530, 0x40, pProduct);
        TagFieldCopyStr(pClient->aVersion570, 0x40, pVersion);
        pClient->pAries = ProtoAriesCreate(0x8000);
        if (pClient->pAries != 0)
        {
            ProtoAriesSecure(pClient->pAries, 0);
        }
        uFlags = pClient->uFlags8C0 | 0x100;
        pClient->iSeq = 0x64;
        pClient->uFlags8C0 = uFlags;
    }
    pClient->pXbox = BuddyXboxNew(pClient->pAlloc, pClient->pFree);
    return pClient;
}

// FUNCTION: 0x0021DDD0 _BuddyClientResource (the resource given to BuddyClientConnect, the game's "/XBL/BURNOUT-CONSOLE-2005")
char *BuddyClientResource(BuddyClientT *pClient)
{
    return pClient->aResource;
}

// FUNCTION: 0x0021DDE0 _BuddyClientSetDebug
void BuddyClientSetDebug(BuddyClientT *pClient, int iLevel, void *pCb)
{
    pClient->iDebugLevel = iLevel;
    pClient->pDebugCb = pCb;
}

// FUNCTION: 0x0021DE00 _BuddyClientSetProduct (title, sku, up to four two-letter language codes in one string, names may have dots, reconnect after a loss)
int BuddyClientSetProduct(BuddyClientT *pClient, const char *pTitle, int iSku, const char *pLanguages, int iAllowDots, int bReconnect)
{
    int i;

    TagFieldCopyStr(pClient->aProduct, 0x40, pTitle);
    pClient->iSku = iSku;
    for (i = 0; i < 4; i++)
    {
        if (pLanguages[i * 2] < 'a' || pLanguages[i * 2 + 1] < 'a')
        {
            break;
        }
        pClient->aLang[i] = 0;
        pClient->aLang[i] = (short)(pLanguages[i * 2] << 8);
        pClient->aLang[i] |= (short)pLanguages[i * 2 + 1];
    }
    pClient->iLangs = i;
    pClient->bReconnect = bReconnect;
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
            pClient->pFree(LobbyListRemove(pClient->pList, (void **)pNode));
            pNode = EaTablePop(pClient->pTable);
        }
        if (pClient->pRosterCb != 0)
        {
            ev.pRec = (const char *)pClient->pList;
            ev.iType = 'rost';
            ev.iKind = 0;
            ev.iCode = 0;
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

// FUNCTION: 0x0021DF60 _BuddyClientRosterOpen (opens the roster: creates the lists on first use, asks the server for its 'EPGT' setting and for the lists B (friends) and I (muted users); returns the list)
struct LobbyListT *BuddyClientRosterOpen(BuddyClientT *pClient, BuddyClientEventT pCallback, void *pUser)
{
    char aRec[0x100];

    if (pClient->pList == 0)
    {
        pClient->pRosterCb = pCallback;
        pClient->pRosterUser = pUser;
        BuddyClientInitLists(pClient);
        aRec[0] = 0;
        TagFieldSetString(aRec, 0x100, "LRSC", pClient->aResourceHead);
        TagFieldSetNumber(aRec, 0x100, "ID", 4);
        ProtoAriesSend(pClient->pAries, 'EPGT', 0, aRec, -1);
        pClient->iRosterDone = 0;
        aRec[0] = 0;
        TagFieldSetString(aRec, 0x100, "LRSC", pClient->aResourceHead);
        TagFieldSetString(aRec, 0x100, "LIST", "B");
        TagFieldSetString(aRec, 0x100, "PRES", "Y");
        TagFieldSetString(aRec, 0x100, "PEND", "Y");
        TagFieldSetNumber(aRec, 0x100, "ID", 1);
        ProtoAriesSend(pClient->pAries, 'RGET', 0, aRec, -1);
        aRec[0] = 0;
        TagFieldSetString(aRec, 0x100, "LRSC", pClient->aResourceHead);
        TagFieldSetString(aRec, 0x100, "LIST", "I");
        TagFieldSetString(aRec, 0x100, "PRES", "Y");
        TagFieldSetString(aRec, 0x100, "PEND", "Y");
        TagFieldSetNumber(aRec, 0x100, "ID", 2);
        ProtoAriesSend(pClient->pAries, 'RGET', 0, aRec, -1);
        LobbyListDirty(pClient->pList, 1);
    }
    return pClient->pList;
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
            pRec = (BuddyRecT *)LobbyListRecord(pClient->pList, (void **)pFound);
        }
    }
    return pRec;
}

// FUNCTION: 0x0021E1E0 _BuddyClientFindUsers (searches the server for users by name: slot 3, 'USCH' for at most 20 results, which BuddyClientNameAt gives; the old ones are cleared)
int BuddyClientFindUsers(BuddyClientT *pClient, const char *pName, BuddyReqReplyT pReply, void *pArg, int iSeconds)
{
    char aRec[0xFF];

    if (pName[0] == 0)
    {
        return -3;
    }
    memset(pClient->aFound, 0, sizeof(pClient->aFound));
    BuddyClientReqSet(3, iSeconds, pClient, pReply, pArg);
    aRec[0] = 0;
    TagFieldSetNumber(aRec, 0xFF, "ID", 3);
    TagFieldSetString(aRec, 0xFF, "RSRC", pClient->aResourceHead);
    TagFieldSetString(aRec, 0xFF, "USER", pName);
    TagFieldSetNumber(aRec, 0xFF, "MAXR", 0x14);
    pClient->iSearchLeft = 0x270F;
    ProtoAriesSend(pClient->pAries, 'USCH', 0, aRec, -1);
    return 0;
}

// Not in the game: nothing calls it, so the linker drops it. It is here for its literals. One or more functions of the
// original file between BuddyClientFindUsers and BuddyClientXboxFriends used these literals: "ENAB", the action text, "Bud ",
// "Game" and the event format stand at 0x370500-0x370542, in front of their first users' other literals. What they did
// is a guess; only the literals and their order are known.
void BuddyClientXboxText(BuddyClientT *pClient, const char *pRec, char *pText, int iGame)
{
    sprintf(pText, "%s|%c|%x|%x,", pRec, 'A', 0, 0);
    sprintf(pText, "BuddyApi: Doing %s Action", (iGame != 0) ? "Game" : "Bud ");
    pClient->iXboxOn = TagFieldGetNumber(TagFieldFind(pRec, "ENAB"), 0);
}

// FUNCTION: 0x0021E2D0 _BuddyClientNameAt (user iIndex of the last search, 0 past the end)
const char *BuddyClientNameAt(BuddyClientT *pClient, int iIndex)
{
    const char *pName = 0;

    if (iIndex < 20)
    {
        const char *pEntry = pClient->aFound[iIndex];

        if (*pEntry != 0)
        {
            pName = pEntry;
        }
    }
    return pName;
}

// FUNCTION: 0x0021E300 _BuddyClientPresInit (clears the status texts and the number of the own presence)
void BuddyClientPresInit(BuddyClientT *pClient)
{
    pClient->aPresSame[0] = 0;
    pClient->aPresDiff[0] = 0;
    pClient->iPresence = 0;
}

// FUNCTION: 0x0021E320 _BuddyClientPresSame (sets the status text of the own presence, PROD, once a product is set)
void BuddyClientPresSame(BuddyClientT *pClient, const char *pText)
{
    if (pClient->aProduct[0] != 0)
    {
        TagFieldCopyStr(pClient->aPresSame, 0x100, pText);
    }
}

// FUNCTION: 0x0021E350 _BuddyClientPresDiff (sets the status text of the own presence for the two-letter language pLanguage)
void BuddyClientPresDiff(BuddyClientT *pClient, const char *pText, const char *pLanguage)
{
    if (pLanguage[0] != 0 && pLanguage[1] != 0 && pLanguage[2] == 0 && pText[0] != 0)
    {
        TagFieldSetString(pClient->aPresDiff, 0x100, pLanguage, pText);
    }
}

// FUNCTION: 0x0021E390 _BuddyClientSetPresence
void BuddyClientSetPresence(BuddyClientT *pClient, int iPresence)
{
    pClient->iPresence = iPresence;
}

// Sets the own presence, iPres = an index of s_apShow. A new one is sent at once, otherwise after iDelay ms. While it is PASS
// (the game: in a race) the friends list of Xbox Live is not polled.
// FUNCTION: 0x0021E3A0 _BuddyClientSendIdle
int BuddyClientSendIdle(BuddyClientT *pClient, const char *pRes, int iPres, int iDelay)
{
    unsigned int uNow = NetTick(pClient->pAries);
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
    if (pClient->uPresDeadline == 0)
    {
        pClient->uPresDeadline = uNow + iDelay;
    }
    if (pClient->iSentShow != iPres)
    {
        if ((pClient->iSentShow == 5 || pClient->iSentShow == 6) && iPres == 1)
        {
            BuddyXboxStartTail(pClient->pXbox);
        }
        else if (iPres == 5 || iPres == 6)
        {
            BuddyXboxReset(pClient->pXbox);
        }
        pClient->iSentShow = iPres;
        pClient->uPresDeadline = uNow;
    }
    if (uNow >= pClient->uPresDeadline)
    {
        BuddyClientSendPresence(pClient);
    }
    return 0;
}

// FUNCTION: 0x0021E490 _BuddyClientSend
int BuddyClientSend(BuddyClientT *pClient, const char *pRec, BuddyReqReplyT pReply, void *pArg, int iSeconds)
{
    return BuddyClientSendRaw(pClient, 'SEND', pRec, pReply, pArg, iSeconds);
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

// FUNCTION: 0x0021E550 _BuddyClientSetMsgCallback
void BuddyClientSetMsgCallback(BuddyClientT *pClient, BuddyClientEventT pCb, void *pUser)
{
    pClient->pMsgCb = pCb;
    pClient->pMsgUser = pUser;
}

// FUNCTION: 0x0021E570 _BuddyClientSetChangeCallback
void BuddyClientSetChangeCallback(BuddyClientT *pClient, BuddyClientChangeT pCb, void *pUser)
{
    pClient->pChange = pCb;
    pClient->pChangeUser = pUser;
}

// FUNCTION: 0x0021E590 _BuddyClientXboxAccepted (the hook of the Xbox friends list: a friend who accepted our game invite
// has come online in this title; his presence is awaited from now on, BuddyClientOnPresence)
void BuddyClientXboxAccepted(struct BuddyXboxT *pX, const char *pName, int iFlag, unsigned int uState, unsigned int uTitle, void *pUser)
{
    BuddyClientT *pClient;
    void *pNode;

    if (iFlag != 0)
    {
        pClient = (BuddyClientT *)pUser;
        if (pClient->pTable != 0 && pName != 0)
        {
            pNode = EaTableFind(pClient->pTable, pName);
            if (pNode != 0 && LobbyListRecord(pClient->pList, (void **)pNode) != 0)
            {
                strcpy(pClient->aInvite, pName);
            }
        }
    }
}

// FUNCTION: 0x0021E5F0 _BuddyClientDisconnect (host lookup closed, 'DISC' sent, 'conn' events for "disconnected" (only if it was online) and "idle", records dropped, Xbox stopped)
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
    if (pClient->iState == BUDDYCLIENTSTATE_ONLINE)
    {
        pClient->iState = BUDDYCLIENTSTATE_DISCONNECTED;
        if (pClient->pEvent != 0)
        {
            ev.iType = 'conn';
            ev.iKind = BUDDYCLIENTSTATE_DISCONNECTED;
            ev.iCode = 0;
            ev.pRec = 0;
            pClient->pEvent(pClient, &ev, pClient->pEventUser);
        }
    }
    if (pClient->iState != BUDDYCLIENTSTATE_IDLE)
    {
        pClient->iState = BUDDYCLIENTSTATE_IDLE;
        if (pClient->pEvent != 0)
        {
            ev.iType = 'conn';
            ev.iKind = BUDDYCLIENTSTATE_IDLE;
            ev.iCode = 0;
            ev.pRec = 0;
            pClient->pEvent(pClient, &ev, pClient->pEventUser);
        }
    }
    BuddyClientClear(pClient);
    if (pClient->pXbox != 0)
    {
        BuddyXboxStop(pClient->pXbox);
    }
    if (pClient->bReconnect == 0)
    {
        pClient->pEvent = 0;
    }
    return 0;
}

// FUNCTION: 0x0021E6E0 _BuddyClientOnRoster
// 'RNOT': a roster change. CHNG "D": he is no friend any more, and no friend request is open. Otherwise the ATTR bits are
// merged in, and for "X" / "A" a user whose friend request (ours, 0x80000, or his, 0x40000) is no longer open has become a
// friend (4). 0, or -2 on failure.
// The one return at the end and the tests `(x & m) > 0` must stay.
int BuddyClientOnRoster(BuddyClientT *pClient, BuddyEventT ev)
{
    BuddyRecT tRec;
    char aText[0x100];
    BuddyRecT *pOld;
    void *pNode;
    unsigned int uAttr;
    int iResult = 0;
    char cChange;

    memset(&tRec, 0, 0x108);
    TagFieldGetString(TagFieldFind(ev.pRec, "USER"), aText, 0xFF, "");
    BuddyNameStripInline(aText);
    strcpy(tRec.aName, aText);
    TagFieldGetString(TagFieldFind(ev.pRec, "CHNG"), aText, 0xFF, "Z");
    cChange = aText[0];
    if (cChange == 'D')
    {
        BuddyClientClearFlags(pClient, tRec.aName, 0xC0004);
    }
    else
    {
        uAttr = TagFieldGetFlags(TagFieldFind(ev.pRec, "ATTR"), 0);
        tRec.uFlags |= ((uAttr & 0x100000) << 4) | (uAttr & 0xC0000);
        if (cChange == 'X' || cChange == 'A')
        {
            if (pClient->pTable != 0)
            {
                pNode = EaTableFind(pClient->pTable, tRec.aName);
                if (pNode != 0)
                {
                    pOld = (BuddyRecT *)LobbyListRecord(pClient->pList, (void **)pNode);
                    if (pOld != 0)
                    {
                        if (((pOld->uFlags & 0x80000) > 0 && !(tRec.uFlags & 0x80000)) ||
                            ((pOld->uFlags & 0x40000) > 0 && !(tRec.uFlags & 0x40000)))
                        {
                            tRec.uFlags |= 4;
                            pOld->uFlags &= ~0xC0000;
                        }
                    }
                }
            }
        }
        if (BuddyClientAddRec(pClient, &tRec) == 0)
        {
            iResult = -2;
        }
    }
    return iResult;
}

// FUNCTION: 0x0021E8C0 _BuddyClientXboxFriends
// The callback given to BuddyXboxSetup: changes in the friends list of Xbox Live. Each one ("name|type|state|changed bits,")
// is appended to a list that goes to the server as 'TCKL' (empty when they are too many); a new friend ('A') whom we have
// asked (state bit 30, SENTREQUEST) is put into the roster like a 'ROST' record, and the game invite bits of the state are
// applied to the friend's record ('ginv' change when one has just been set). pEvents[i] must be written out at every use,
// without a pointer.
void BuddyClientXboxFriends(struct BuddyXboxT *pX, int iCount, int iSend, BuddyXboxEventT *pEvents, BuddyClientT *pClient)
{
    char aRec[0x64];
    BuddyEventT ev;
    char aItem[0x68];
    BuddyRecT tRec;
    char aList[0x7D0];
    char aMsg[0x834];
    BuddyRecT *pRec;
    int iBits;
    int iLen = 0;
    int i;

    aMsg[0] = 0;
    aList[0] = 0;
    for (i = 0; i < iCount; i++)
    {
        if (iCount <= 25 && iLen <= 0x76C)
        {
            sprintf(aItem, "%s|%c|%x|%x,", pEvents[i].szName, pEvents[i].iType, pEvents[i].iState, pEvents[i].uFlags);
            strcpy(aList + iLen, aItem);
            iLen += strlen(aItem);
        }
        else
        {
            aList[0] = 0;
        }
        if (pEvents[i].iType == 'A' && (pEvents[i].iState & 0x40000000))
        {
            aRec[0] = 0;
            TagFieldSetNumber(aRec, 0x64, "ID", 1);
            TagFieldSetString(aRec, 0x64, "USER", pEvents[i].szName);
            TagFieldSetString(aRec, 0x64, "ATTR", "S");
            ev.iType = 'ROST';
            ev.iKind = 'ROST';
            ev.iCode = 0;
            ev.pRec = aRec;
            BuddyClientRosterItem(pClient, ev);
        }
        pRec = BuddyClientFindRec(pClient, pEvents[i].szName);
        if (pRec == 0 && (pEvents[i].iState & 0x3C000000))
        {
            memset(&tRec, 0, 0x108);
            strncpy(tRec.aName, pEvents[i].szName, 0x21);
            BuddyClientAddRec(pClient, &tRec);
            pRec = BuddyClientFindRec(pClient, pEvents[i].szName);
        }
        iBits = BuddyClientApplyFlags(pClient, pRec, pEvents[i].iState, pEvents[i].uFlags);
        if (iBits != 0 && pClient->pChange != 0 && pRec != 0)
        {
            pClient->pChange(pClient, pRec, 'ginv', iBits, pClient->pChangeUser);
        }
    }
    if (iSend != 0)
    {
        TagFieldSetString(aMsg, 0x834, "RSRC", pClient->aResourceHead);
        TagFieldSetString(aMsg, 0x834, "USER", aList);
        ProtoAriesSend(pClient->pAries, 'TCKL', 0, aMsg, -1);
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
    pClient->pFree(pClient);
}

// FUNCTION: 0x0021EBD0 _BuddyClientConnect
// (client, host ('*' prefix = secure), port, timeout seconds, user ("name:password", or a login key: "name:$key", or
// a key alone), resource, event callback, its user): builds the 'AUTH' login record, starts the host lookup and
// enters state 1; BuddyClientUpdate connects once the lookup resolves.
int BuddyClientConnect(BuddyClientT *pClient, const char *pHost, int iPort, int iTimeout, const char *pUser,
                       const char *pResource, BuddyClientEventT pEvent, void *pEventUser)
{
    BuddyEventT ev;
    char aName[0x100];
    char aFull[0x100];
    char *pLogin;
    char *pPass;
    char *pCut;
    const char *pName;

    BuddyClientDisconnect(pClient);
    pClient->pEventUser = pEventUser;
    pClient->pEvent = pEvent;
    pClient->iPort = iPort;
    pClient->iConnectTimeout = iTimeout;     // BuddyClientReconnect allows half of it plus 15 to 99 seconds
    strncpy(pClient->aHost, pHost, 0x80);
    strncpy(pClient->aLoginKey, pUser, 0x80);
    strncpy(pClient->aResource, pResource, 0x80);
    if (pClient->iRandom == 0)
    {
        pClient->iRandom = BuddyClientRandomSeed(pClient);
    }
    pLogin = pClient->aLogin;
    *pLogin = 0;
    TagFieldSetString(pLogin, 0x100, "PROD", pClient->aTitle530);
    TagFieldSetString(pLogin, 0x100, "VERS", pClient->aVersion570);
    TagFieldSetString(pLogin, 0x100, "PRES", pClient->aProduct);
    if (strchr(pUser, ':') == 0)
    {
        TagFieldSetString(pLogin, 0x100, "USER", pResource);
        TagFieldSetString(pLogin, 0x100, "LKEY", pUser);
    }
    else
    {
        strncpy(aName, pUser, 0xFF);
        aName[0xFF] = 0;
        pPass = strchr(aName, ':');
        if (pPass != 0)
        {
            *pPass++ = 0;
            TagFieldCopyStr(aFull, 0x100, aName);
            if (strlen(aFull) + strlen(pResource) < 0x100)
            {
                strcat(aFull, pResource);
            }
            TagFieldSetString(pLogin, 0x100, "USER", aFull);
            if (*pPass == '$')
            {
                TagFieldSetString(pLogin, 0x100, "LKEY", pPass + 1);
            }
            else
            {
                TagFieldSetString(pLogin, 0x100, "PASS", pPass);
            }
        }
    }
    TagFieldCopyStr(pClient->aResourceHead, 0x10, pResource);
    if (pClient->aResourceHead[0] == '/')
    {
        strcpy(pClient->aResourceHead, pClient->aResourceHead + 1);
    }
    pCut = strchr(pClient->aResourceHead, '/');
    if (pCut != 0)
    {
        *pCut = 0;
    }
    pName = pHost;
    if (*pName == '*')
    {
        pName++;
    }
    pClient->pPeer = (BuddyPeerT *)EaLookupCreate(pName, iTimeout * 1000);
    BuddyClientSetStateInline(pClient, BUDDYCLIENTSTATE_CONNECTING);
    if (iTimeout > 0)
    {
        pClient->iDeadline = NetTick(pClient->pAries) + iTimeout * 1000;
    }
    else
    {
        pClient->iDeadline = 0;
    }
    pClient->iSentShow = -1;
    return 0;
}

// The next connection attempt after a loss, if the client may reconnect by itself (bReconnect). iNow = 0: waits a random 15 to
// 99 seconds (state 7); 1: connects at once, and the random time only lengthens the time-out.
// FUNCTION: 0x0021EEE0 _BuddyClientReconnect
int BuddyClientReconnect(BuddyClientT *pClient, int iNow)
{
    int iDelay;

    if (pClient->bReconnect == 0)
    {
        return 0;
    }
    iDelay = (int)((unsigned int)(pClient->iRandom & 0xFFFF) % 0x55) + 0xF;
    pClient->iRandom = pClient->iRandom * 0x19660D + 0x3C6EF35F;
    if (iNow != 0)
    {
        return BuddyClientConnect(pClient, pClient->aHost, pClient->iPort, pClient->iConnectTimeout / 2 + iDelay, pClient->aLoginKey,
                                  pClient->aResource, pClient->pEvent, pClient->pEventUser);
    }
    pClient->iDeadline = NetTick(pClient->pAries) + iDelay * 1000;
    if (pClient->iState != BUDDYCLIENTSTATE_RECONNECT_WAIT)
    {
        pClient->iState = BUDDYCLIENTSTATE_RECONNECT_WAIT;
    }
    return 0;
}

// FUNCTION: 0x0021EFA0 _BuddyClientUpdateRec
// (client, record, reply, its argument, timeout): adds a roster user: request slot 0 ('addu'), 'RADD' to the lists B
// (friends, flag 4) and I (muted, 0x200), 'RADM' for a friend request (0x80000), 'PADD' for 0x800000. The Xbox side would be
// told first, but nothing sets iXboxOn.
int BuddyClientUpdateRec(BuddyClientT *pClient, BuddyRecT *pRec, BuddyReqReplyT pReply, void *pArg, int iSeconds)
{
    char aRec[0x100];
    char aText[0x50];
    BuddyRecT *pNew;
    int iId;

    if (pRec->uFlags & 0x200)
    {
        if (pClient->iXboxOn != 0)
        {
            sprintf(aText, "BuddyApi: Doing %s Action", "Bud ");
            BuddyXboxFriendAction(pClient->pXbox, pRec->aName, g_iBuddyActionMute);
        }
    }
    else if (pRec->uFlags & 4)
    {
        if (pClient->iXboxOn != 0)
        {
            sprintf(aText, "BuddyApi: Doing %s Action", "Bud ");
            BuddyXboxFriendAction(pClient->pXbox, pRec->aName, g_iBuddyActionAsk);
        }
    }
    if (pRec->uFlags == 0 || BuddyClientCheckName(pClient, pRec->aName) != 0)
    {
        goto fail;
    }
    iId = BuddyClientReqSet(0, iSeconds, pClient, pReply, pArg);
    pNew = BuddyClientAddRec(pClient, pRec);
    if (pNew == 0)
    {
        return 0;
    }
    aRec[0] = 0;
    TagFieldSetString(aRec, 0x100, "LRSC", pClient->aResourceHead);
    TagFieldSetString(aRec, 0x100, "USER", pRec->aName);
    if ((pRec->uFlags & 0x80204) > 0)
    {
        TagFieldSetNumber(aRec, 0x100, "ID", iId);
        pNew->uFlags |= 0x10000;
        pNew->iRequestId = iId;
    }
    if (pRec->uFlags & 4)
    {
        TagFieldSetString(aRec, 0x100, "LIST", "B");
        TagFieldSetString(aRec, 0x100, "PRES", "Y");
        ProtoAriesSend(pClient->pAries, 'RADD', 0, aRec, -1);
    }
    if (pRec->uFlags & 0x200)
    {
        TagFieldSetString(aRec, 0x100, "LIST", "I");
        ProtoAriesSend(pClient->pAries, 'RADD', 0, aRec, -1);
    }
    if (pRec->uFlags & 0x80000)
    {
        TagFieldSetString(aRec, 0x100, "PRES", "Y");
        ProtoAriesSend(pClient->pAries, 'RADM', 0, aRec, -1);
    }
    if (pRec->uFlags & 0x800000)
    {
        ProtoAriesSend(pClient->pAries, 'PADD', 0, aRec, -1);
    }
    return 0;
fail:
    return -3;
}

// FUNCTION: 0x0021F210 _BuddyClientBuddyInvite (asks the user to be a friend: BUDDY_ASKED, then the update sends 'RADM')
int BuddyClientBuddyInvite(BuddyClientT *pClient, BuddyRecT *pRec, BuddyReqReplyT pReply, void *pArg, int iSeconds)
{
    char aText[0x50];

    if (pClient->iXboxOn != 0)
    {
        sprintf(aText, "BuddyApi: Doing %s Action", "Bud ");
        BuddyXboxFriendAction(pClient->pXbox, pRec->aName, g_iBuddyActionAsk);
    }
    pRec->uFlags |= 0x80000;
    return BuddyClientUpdateRec(pClient, pRec, pReply, pArg, iSeconds);
}

// FUNCTION: 0x0021F290 _BuddyClientGameInvite (invites the friend to the game through Xbox Live, then BUDDY_GAME_SENT; no reply comes)
int BuddyClientGameInvite(BuddyClientT *pClient, BuddyRecT *pRec, BuddyReqReplyT pReply, void *pArg, int iSeconds, int iArg)
{
    char aText[0x50];

    sprintf(aText, "BuddyApi: Doing %s Action", "Game");
    if (g_iBuddyActionAsk == 'I')
    {
        BuddyXboxSetHook(pClient->pXbox, BuddyClientXboxAccepted, pClient);
    }
    if (g_iBuddyActionAsk == 'V')
    {
        BuddyXboxSetHook(pClient->pXbox, 0, 0);
    }
    BuddyXboxGameAction(pClient->pXbox, pRec->aName, g_iBuddyActionAsk);
    pRec->uFlags |= 0x20000;
    return 0;
}

// FUNCTION: 0x0021F320 _BuddyClientJoinGame (joins the friend's game through Xbox Live, action 'N')
int BuddyClientJoinGame(BuddyClientT *pClient, BuddyRecT *pRec, BuddyReqReplyT pReply, void *pArg, int iSeconds)
{
    char aText[0x50];

    sprintf(aText, "BuddyApi: Doing %s Action", "Game");
    if (g_iBuddyActionJoin == 'I')
    {
        BuddyXboxSetHook(pClient->pXbox, BuddyClientXboxAccepted, pClient);
    }
    if (g_iBuddyActionJoin == 'V')
    {
        BuddyXboxSetHook(pClient->pXbox, 0, 0);
    }
    BuddyXboxGameAction(pClient->pXbox, pRec->aName, g_iBuddyActionJoin);
    return 0;
}

// FUNCTION: 0x0021F3A0 _BuddyClientDropRec
// (client, record, reply, its argument, timeout): removes a user from the lists its flags name: request slot 1
// ('delu'); B -> 'RDEM' then 'RDEL' (ID -1), I -> 'RDEL', 0x800000 -> 'PDEL'. -2 without a record or a roster, or if
// the record had none of the flags.
int BuddyClientDropRec(BuddyClientT *pClient, BuddyRecT *pRec, BuddyReqReplyT pReply, void *pArg, int iSeconds)
{
    char aRec[0x100];
    char aText[0x50];
    unsigned int uCleared;
    int iResult = -2;
    int iId;

    if (pRec != 0 && pClient->pList != 0)
    {
    if (BuddyClientCheckName(pClient, pRec->aName) != 0)
    {
        return -3;
    }
    iId = BuddyClientReqSet(1, iSeconds, pClient, pReply, pArg);
    uCleared = BuddyClientClearFlags(pClient, pRec->aName, pRec->uFlags);
    if (uCleared != 0)
    {
        if (uCleared & 4)
        {
            aRec[0] = 0;
            TagFieldSetNumber(aRec, 0x100, "ID", iId);
            TagFieldSetString(aRec, 0x100, "LRSC", pClient->aResourceHead);
            TagFieldSetString(aRec, 0x100, "LIST", "B");
            TagFieldSetString(aRec, 0x100, "PRES", "Y");
            TagFieldSetString(aRec, 0x100, "USER", pRec->aName);
            ProtoAriesSend(pClient->pAries, 'RDEM', 0, aRec, -1);
            if (pClient->iXboxOn != 0)
            {
                sprintf(aText, "BuddyApi: Doing %s Action", "Bud ");
                BuddyXboxFriendAction(pClient->pXbox, pRec->aName, s_aReplyModes[BUDDYANSWER_REMOVE]);
            }
            TagFieldSetNumber(aRec, 0x100, "ID", -1);
            ProtoAriesSend(pClient->pAries, 'RDEL', 0, aRec, -1);
        }
        if (uCleared & 0x200)
        {
            aRec[0] = 0;
            TagFieldSetNumber(aRec, 0x100, "ID", iId);
            TagFieldSetString(aRec, 0x100, "LRSC", pClient->aResourceHead);
            TagFieldSetString(aRec, 0x100, "LIST", "I");
            TagFieldSetString(aRec, 0x100, "USER", pRec->aName);
            ProtoAriesSend(pClient->pAries, 'RDEL', 0, aRec, -1);
        }
        if (uCleared & 0x800000)
        {
            aRec[0] = 0;
            TagFieldSetString(aRec, 0x100, "LRSC", pClient->aResourceHead);
            TagFieldSetString(aRec, 0x100, "USER", pRec->aName);
            ProtoAriesSend(pClient->pAries, 'PDEL', 0, aRec, -1);
        }
        iResult = 0;
    }
    }
    return iResult;
}

// FUNCTION: 0x0021F630 _BuddyClientUpdate
// The buddy client's pump (BuddyApiFlush): the host lookup -> ProtoAriesConnect + 'AUTH'; connection / reconnect
// timers; presence refresh; the time-out of an 'addu' request (no other slot's is tested), which counts as a lost
// connection; then every queued ProtoAries packet, by kind (docs/research/game-architecture.md "EA online SDK"). Returns the
// client clock.
unsigned int BuddyClientUpdate(BuddyClientT *pClient)
{
    BuddyEventT ev;
    char aType[0x20];
    char aEnab[0x64];
    char *pData;
    const char *pHost;
    BuddyRecT *pRec;
    void *pNode;
    unsigned int uNow;
    int iRosterDone;
    int iPoll;
    int iOld;
    int iId;
    int i;

    iRosterDone = pClient->iRosterDone;
    uNow = NetTick(pClient->pAries);
    ProtoAriesUpdate(pClient->pAries);
    memset(&ev, 0, sizeof(ev));
    // the host lookup: connect and log in once it has the address
    if (pClient->pEvent != 0 && pClient->pPeer != 0)
    {
        iPoll = pClient->pPeer->pPoll(pClient->pPeer);
        if (iPoll != 0)
        {
            if (iPoll > 0)
            {
                pHost = (pClient->aHost[0] == '*') ? pClient->aHost + 1 : pClient->aHost;
                ProtoAriesConnect(pClient->pAries, pHost, pClient->pPeer->uAddress, pClient->iPort);
                if (pHost != pClient->aHost)
                {
                    ProtoAriesSecure(pClient->pAries, 1);
                }
                ProtoAriesSend(pClient->pAries, 'AUTH', 0, pClient->aLogin, -1);
            }
            if (iPoll < 0)
            {
                BuddyClientSetState(pClient, BUDDYCLIENTSTATE_LOOKUP_FAILED);
                if (pClient->bReconnect == 0)
                {
                    pClient->pEvent = 0;
                }
            }
            pClient->pPeer->pClose(pClient->pPeer);
            pClient->pPeer = 0;
        }
    }
    // the wait before a reconnection is over, or the attempt has taken too long
    if (pClient->iDeadline != 0 && uNow > (unsigned int)pClient->iDeadline)
    {
        if (pClient->iState == BUDDYCLIENTSTATE_RECONNECT_WAIT)
        {
            BuddyClientReconnect(pClient, 1);
        }
        else
        {
            BuddyClientSetStateInline(pClient, BUDDYCLIENTSTATE_TIMEOUT);
            if (pClient->bReconnect == 0)
            {
                pClient->pEvent = 0;
            }
        }
    }
    if (pClient->iState == BUDDYCLIENTSTATE_ONLINE)
    {
        if (pClient->uPresDeadline != 0 && uNow >= pClient->uPresDeadline)
        {
            BuddyClientSendPresence(pClient);
        }
        if (pClient->iState == BUDDYCLIENTSTATE_ONLINE)
        {
            BuddyXboxUpdate(pClient->pXbox);
            if (pClient->iState == BUDDYCLIENTSTATE_ONLINE && pClient->aSlots[0].pReply != 0 && pClient->aSlots[0].iTimeout != 0 &&
                uNow > (unsigned int)pClient->aSlots[0].iTimeout)
            {
                int *pTimeout = &pClient->aSlots[0].iTimeout;

                *pTimeout = 0;      // matching: through a pointer the store stays in front of the call's push
                ProtoAriesDisconnect(pClient->pAries);
                BuddyClientSetState(pClient, BUDDYCLIENTSTATE_TIMEOUT);
            }
        }
    }
    // the connection is gone: every request that still waits fails with -4
    if (pClient->iState == BUDDYCLIENTSTATE_DISCONNECTED || pClient->iState == BUDDYCLIENTSTATE_TIMEOUT)
    {
        for (i = 0; i < 9; i++)
        {
            if (pClient->aSlots[i].pReply != 0)
            {
                ev.iType = pClient->aSlots[i].iTag;
                ev.iCode = -4;
                pClient->aSlots[i].pReply(pClient, &ev, pClient->aSlots[i].pArg);
                pClient->aSlots[i].pReply = 0;
            }
        }
        if (pClient->iState == BUDDYCLIENTSTATE_TIMEOUT)
        {
            BuddyClientReconnect(pClient, 1);
        }
    }
    // the packets: iKind is the kind, iCode the error (0 = fine); kind -1 comes from ProtoAries itself
    while (ProtoAriesPeek(pClient->pAries, (unsigned int *)&ev.iKind, (unsigned int *)&ev.iCode, &pData) >= 0)
    {
        ev.pRec = pData;
        if (ev.iKind == 'RECV')
        {
            if (pClient->pMsgCb == 0)
            {
                goto next;
            }
            BuddyClientRecvChat(pClient, &ev);
        }
        if (ev.iKind == 'SEND')
        {
            if (pClient->aSlots[2].pReply == 0)
            {
                goto next;
            }
            ev.iType = 'send';
            pClient->aSlots[2].pReply(pClient, &ev, pClient->aSlots[2].pArg);
            pClient->aSlots[2].pReply = 0;
        }
        if (ev.iKind == 'BRDC')
        {
            if (pClient->aSlots[4].pReply == 0)
            {
                goto next;
            }
            ev.iType = 'brdc';
            pClient->aSlots[4].pReply(pClient, &ev, pClient->aSlots[4].pArg);
            pClient->aSlots[4].pReply = 0;
        }
        if (ev.iKind == -1 && ev.iCode == -1)
        {
            BuddyClientSetState(pClient, BUDDYCLIENTSTATE_ONLINE);
        }
        if (ev.iKind == 'PING')
        {
            ProtoAriesSend(pClient->pAries, 'PING', ev.iCode, ev.pRec, -1);
        }
        if (ev.iKind == -1)
        {
            if (ev.iCode != (int)0xFEFEFEFE)
            {
                goto next;
            }
            iOld = pClient->iState;
            BuddyClientSetState(pClient, BUDDYCLIENTSTATE_DISCONNECTED);
            if (iOld == BUDDYCLIENTSTATE_ONLINE)
            {
                BuddyClientReconnect(pClient, 0);
            }
        }
        if (ev.iKind == 'AUTH')
        {
            pClient->iDeadline = 0;
            if (ev.iCode != 0)
            {
                ev.iType = 'auth';
                pClient->pEvent(pClient, &ev, pClient->pEventUser);
                if (ev.iCode == 'netw' || ev.iCode == 'bsod')
                {
                    BuddyClientDisconnect(pClient);
                    BuddyClientReconnect(pClient, 0);
                }
            }
            else
            {
                pClient->iTitleId = TagFieldGetNumber(TagFieldFind(ev.pRec, "TIID"), -1);
                BuddyXboxSetNotify(pClient->pXbox, BuddyClientSendMuteList, pClient);
                BuddyXboxSetup(pClient->pXbox, 0, (void *)BuddyClientXboxFriends, pClient);
                BuddyXboxGetName(pClient->pXbox, pClient->iTitleId, "", 0x64, pClient->aXboxName);
                ev.iType = 'auth';
                pClient->pEvent(pClient, &ev, pClient->pEventUser);
            }
        }
        if (ev.iKind == 'ADMN')
        {
            TagFieldGetString(TagFieldFind(ev.pRec, "TYPE"), aType, 0x1F, "");
            if (_stricmp(aType, "DUPL") == 0)
            {
                BuddyClientSetState(pClient, BUDDYCLIENTSTATE_DISCONNECTED);
            }
            if (pClient->pMsgCb != 0)
            {
                ev.iType = 'admn';
                pClient->pMsgCb(pClient, &ev, pClient->pMsgUser);
            }
        }
        if (ev.iKind == 'RGET')
        {
            if (TagFieldGetNumber(TagFieldFind(ev.pRec, "ID"), 0) == 2)
            {
                pClient->iRosterLeft = TagFieldGetNumber(TagFieldFind(ev.pRec, "SIZE"), 0);
                if (pClient->iRosterLeft == 0)
                {
                    pClient->iRosterDone = 1;
                }
            }
        }
        if (ev.iKind == 'ROST')
        {
            if (pClient->pList == 0)
            {
                goto next;
            }
            if (BuddyClientRosterItem(pClient, ev) == 2)
            {
                if (--pClient->iRosterLeft == 0)
                {
                    pClient->iRosterDone = 1;
                }
            }
        }
        if (ev.iKind == 'RNOT')
        {
            if (pClient->pList == 0)
            {
                goto next;
            }
            if (BuddyClientOnRoster(pClient, ev) == 0)
            {
                LobbyListDirty(pClient->pList, 1);
            }
        }
        if (ev.iKind == 'PGET')
        {
            if (pClient->pList == 0)
            {
                goto next;
            }
            BuddyClientOnPresence(pClient, ev);
        }
        if ((ev.iKind == 'RADD' || ev.iKind == 'RADM') && pClient->pList != 0)
        {
            i = 0;
            ev.iType = 'addu';
            iId = TagFieldGetNumber(TagFieldFind(ev.pRec, "ID"), i);
            pClient->aSlots[0].iTimeout = i;
            for (pRec = (BuddyRecT *)LobbyListGet(pClient->pList, i); pRec != 0;
                 pRec = (BuddyRecT *)LobbyListGet(pClient->pList, ++i))
            {
                if ((pRec->uFlags & 0x10000) && pRec->iRequestId == iId)
                {
                    break;
                }
            }
            if (pRec != 0)
            {
                if (ev.iCode != 0)
                {
                    if (ev.iCode == 'blck')
                    {
                        ev.iCode = 0;
                    }
                    else
                    {
                        ev.iCode = (ev.iCode == 'full') ? -5 : -2;
                    }
                    if (pClient->aSlots[0].pReply != 0)
                    {
                        ev.pRec = (const char *)pRec;
                        pClient->aSlots[0].pReply(pClient, &ev, pClient->aSlots[0].pArg);
                    }
                    LobbyListRemove(pClient->pList, (void **)EaTableRemove(pClient->pTable, pRec->aName));
                    pClient->pFree(pRec);
                }
                else
                {
                    TagFieldGetString(TagFieldFind(ev.pRec, "FUSR"), aType, 0x20, "");
                    BuddyNameStrip(aType);
                    if (aType[0] != 0 && strlen(aType) < 0x21)
                    {
                        pNode = EaTableRemove(pClient->pTable, pRec->aName);
                        TagFieldCopyStr(pRec->aName, 0x21, aType);
                        EaTableInsert(pClient->pTable, pRec->aName, pNode);
                    }
                    if (pClient->aSlots[0].pReply != 0)
                    {
                        ev.iCode = 0;
                        ev.pRec = (const char *)pRec;
                        pClient->aSlots[0].pReply(pClient, &ev, pClient->aSlots[0].pArg);
                    }
                    pRec->iRequestId = 0;
                    pRec->uFlags ^= 0x10000;
                }
            }
            LobbyListDirty(pClient->pList, 1);
        }
        if (ev.iKind == 'PADD')
        {
            if (pClient->aSlots[0].pReply == 0)
            {
                goto next;
            }
            if (ev.pRec == 0 || *ev.pRec == 0)
            {
                pClient->aSlots[0].iTimeout = 0;
            }
            goto next;
        }
        if (ev.iKind == 'PDEL')
        {
            if (pClient->aSlots[1].pReply == 0)
            {
                goto next;
            }
            if (ev.pRec == 0 || *ev.pRec == 0)
            {
                pClient->aSlots[1].iTimeout = 0;
            }
            goto next;
        }
        if (ev.iKind == 'RDEL' || ev.iKind == 'RDEM')
        {
            ev.iType = 'delu';
            BuddyClientReply(pClient, ev, 1);
        }
        if (ev.iKind == 'RRSP')
        {
            ev.iType = 'invt';
            BuddyClientReply(pClient, ev, 6);
        }
        if (ev.iKind == 'GRSP' || ev.iKind == 'GRVK')
        {
            ev.iType = 'ginv';
            BuddyClientReply(pClient, ev, 7);
        }
        if (ev.iKind == 'GINV')
        {
            ev.iType = 'ginv';
            BuddyClientReply(pClient, ev, 8);
        }
        if (ev.iKind == 'GNOT')
        {
            if (pClient->pList == 0)
            {
                goto next;
            }
            LobbyListDirty(pClient->pList, 1);
        }
        if (ev.iKind == 'EPST')
        {
            ev.iType = 'epst';
            BuddyClientReply(pClient, ev, 5);
        }
        if (ev.iKind == 'EPGT')
        {
            if (TagFieldGetNumber(TagFieldFind(ev.pRec, "ID"), 0) == 4 && ev.iCode == 0)
            {
                pClient->uFlags8C0 &= ~0x100;
                TagFieldGetString(TagFieldFind(ev.pRec, "ADDR"), pClient->aAddr6C0, 0xFF, "");
                TagFieldGetString(TagFieldFind(ev.pRec, "ENAB"), aEnab, 0x64, "");
                if (_stricmp(aEnab, "T") == 0)
                {
                    pClient->uFlags8C0 |= 1;
                }
            }
        }
        if (ev.iKind == 'USCH')
        {
            if (TagFieldGetNumber(TagFieldFind(ev.pRec, "ID"), 0) == 3)
            {
                if (ev.iCode != 0)
                {
                    if (ev.iCode == 'susr')
                    {
                        pClient->iSearchLeft = 0;
                    }
                    else
                    {
                        ev.iType = 'user';
                        if (pClient->aSlots[3].pReply != 0)
                        {
                            pClient->aSlots[3].pReply(pClient, &ev, pClient->aSlots[3].pArg);
                        }
                        pClient->aSlots[3].pReply = 0;
                    }
                }
                else
                {
                    pClient->iSearchLeft = TagFieldGetNumber(TagFieldFind(ev.pRec, "SIZE"), 0);
                }
            }
        }
        if (ev.iKind == 'USER')
        {
            if (BuddyClientUserFoundReply(pClient, ev) == 0)
            {
                pClient->iSearchLeft--;
            }
        }
next:
        if (pClient->iSearchLeft == 0 && pClient->aSlots[3].pReply != 0)
        {
            ev.iType = 'user';
            ev.iKind = 0;
            ev.iCode = 0;
            ev.pRec = 0;
            pClient->aSlots[3].pReply(pClient, &ev, pClient->aSlots[3].pArg);
            pClient->aSlots[3].pReply = 0;
        }
        ProtoAriesRecv(pClient->pAries, 0, 0, 0, 0);
    }
    if (pClient->iRosterDone != 0 && iRosterDone == 0 && pClient->pList != 0)
    {
        LobbyListDirty(pClient->pList, 1);
    }
    if (pClient->pRosterCb != 0 && LobbyListUpdate(pClient->pList) > 0)
    {
        ev.iType = 'rost';
        ev.iKind = 0;
        ev.iCode = 0;
        ev.pRec = (const char *)pClient->pList;
        pClient->pRosterCb(pClient, &ev, pClient->pRosterUser);
    }
    return uNow;
}

// Friend requests: answers the one from this user (iKind is a BUDDYANSWER_..) or takes ours to him back ('RDEM'),
// then sets the record's flags as if the server had agreed. -3 for another kind.
// FUNCTION: 0x002202C0 _BuddyClientRespondBuddy
int BuddyClientRespondBuddy(BuddyClientT *pClient, BuddyRecT *pRec, int iKind, BuddyReqReplyT pReply, void *pArg, int iSeconds)
{
    char aText[0x50];
    int iPres = 0;
    int iTag = 'RRSP';
    const char *pAnswer = s_apAnswer[iKind];
    int iId;
    int iResult;

    if (iKind == BUDDYANSWER_TAKE_BACK)
    {
        iId = BuddyClientReqSet(1, iSeconds, pClient, pReply, pArg);
    }
    else
    {
        iId = BuddyClientReqSet(6, iSeconds, pClient, pReply, pArg);
    }
    switch (iKind)
    {
    case BUDDYANSWER_ACCEPT:
        iPres = 1;
        break;
    case BUDDYANSWER_REJECT:
        break;
    case BUDDYANSWER_TAKE_BACK:
        iTag = 'RDEM';
        break;
    case BUDDYANSWER_BLOCK:
        break;
    default:
        return -3;
    }
    if (pClient->iXboxOn != 0)
    {
        sprintf(aText, "BuddyApi: Doing %s Action", "Bud ");
        BuddyXboxFriendAction(pClient->pXbox, pRec->aName, s_aReplyModes[iKind]);
    }
    iResult = BuddyClientSendReply(pClient, pRec->aName, iTag, pAnswer, iPres, iId);
    if (iResult == 0)
    {
        switch (iKind)
        {
        case BUDDYANSWER_REJECT:
            BuddyClientClearFlags(pClient, pRec->aName, BUDDY_ASKED_US);
            break;
        case BUDDYANSWER_ACCEPT:
            if ((pRec->uFlags & BUDDY_ASKED_US) > 0)
            {
                pRec->uFlags = (pRec->uFlags & ~(BUDDY_ASKED_US | BUDDY_ASKED)) | BUDDY_FRIEND;
            }
            break;
        case BUDDYANSWER_BLOCK:
            if ((pRec->uFlags & BUDDY_ASKED_US) > 0)
            {
                pRec->uFlags = (pRec->uFlags & ~BUDDY_ASKED_US) | BUDDY_MUTED;
            }
            break;
        case BUDDYANSWER_TAKE_BACK:
            BuddyClientClearFlags(pClient, pRec->aName, BUDDY_ASKED);
            break;
        }
    }
    return iResult;
}

// FUNCTION: 0x00220460 _BuddyClientRespondGame
// Game invites through Xbox Live: iAnswer is a BUDDYANSWER_.., but not BLOCK; -3 for another answer, or for TAKE_BACK
// without a record. The order of the cases and the volatile read of the client must stay.
int BuddyClientRespondGame(BuddyClientT *pClient, BuddyRecT *pRec, int iAnswer, BuddyReqReplyT pReply, void *pArg,
                           int iSeconds, int iUnused)
{
    char aText[0x50];
    unsigned int uFlags;
    int iResult = -3;
    BuddyClientT *pRef;

    switch (iAnswer)
    {
    case BUDDYANSWER_REJECT:
    case BUDDYANSWER_REMOVE:
        uFlags = pRec->uFlags & ~BUDDY_GAME_BITS;
        break;
    case BUDDYANSWER_ACCEPT:
        uFlags = pRec->uFlags | BUDDY_GAME_ACCEPTED;
        break;
    case BUDDYANSWER_TAKE_BACK:
        if (pRec == 0)
        {
            goto done;
        }
        uFlags = pRec->uFlags & ~BUDDY_GAME_BITS;
        break;
    default:
        return -3;
    }
    pRec->uFlags = uFlags;
    sprintf(aText, "BuddyApi: Doing %s Action", "Game");
    pRef = *(BuddyClientT *volatile *)&pClient;     // matching: keeps the client's register behind iAnswer's
    if (s_aReplyModes[iAnswer] == 'I')
    {
        BuddyXboxSetHook(pRef->pXbox, BuddyClientXboxAccepted, pRef);
    }
    if (s_aReplyModes[iAnswer] == 'V')
    {
        BuddyXboxSetHook(pRef->pXbox, 0, 0);
    }
    BuddyXboxGameAction(pRef->pXbox, pRec->aName, s_aReplyModes[iAnswer]);
    iResult = 0;
done:
    return iResult;
}

// one range of the UTF-8 -> ANSI conversion table (terminated by uHi == 0): map[code - uLo] is the ANSI byte
typedef struct BuddyCharRangeT
{
    unsigned int uLo;
    unsigned int uHi;
    const unsigned char *pMap;
} BuddyCharRangeT;

// UTF-8 sequence at pText -> one UCS-2 unit in *pOut; returns the sequence length, 1-3. For a longer sequence *pOut is not
// written, and the result is one more than the lead byte's count of one bits.
// The 2-byte arm must read the first byte from pText again.
// FUNCTION: 0x00220550 _BuddyUtf8Decode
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
        // matching: the lead byte through pText again, not c, keeps it in the game's DX
        *pOut = (unsigned short)(((unsigned short)pText[1] & ~0xC0) | (((unsigned short)pText[0] & ~0xE0) << 6));
        return 2;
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

// one UTF-16 code through the range table into pDst; a code without a byte becomes cDefault (nothing if that is 0) -> bytes
// written. Matching: a forced inline whose own parameters are the cursors gives 0x2205E0 the game's registers.
static __forceinline int BuddyPutChar(char *pDst, unsigned short usCode, char cDefault, const BuddyCharRangeT *pTable)
{
    char *pStart = pDst;

    for (; pTable->uHi != 0; pTable++)
    {
        if (usCode >= pTable->uLo && usCode <= pTable->uHi)
        {
            unsigned char c = pTable->pMap[(unsigned short)(usCode - pTable->uLo)];

            if (c == 0xFF && cDefault != 0)
            {
                *pDst++ = cDefault;
            }
            else
            {
                *pDst++ = c;
            }
            goto done;
        }
    }
    if (cDefault != 0)
    {
        *pDst++ = cDefault;
    }
done:
    return pDst - pStart;
}

// FUNCTION: 0x002205E0 _BuddyUtf8ToAnsi
// (dst, dstLen, UTF-8 text, default byte, range table) -> bytes written incl. the NUL
int BuddyUtf8ToAnsi(char *pDst, int iDstLen, const char *pSrc, char cDefault, const BuddyCharRangeT *pTable)
{
    int iOut;
    int iIn;

    iDstLen--;
    iOut = 0;
    iIn = 0;
    while (pSrc[iIn] != 0)
    {
        unsigned short usCode;

        if (iOut >= iDstLen)
        {
            break;
        }
        iIn += BuddyUtf8Decode(&usCode, (const unsigned char *)pSrc + iIn);
        iOut += BuddyPutChar(pDst + iOut, usCode, cDefault, pTable);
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
typedef struct SocketXmapT
{
    unsigned int uMatch;
    unsigned int uMask;
    unsigned int uReplace;
} SocketXmapT;

// 16-byte IPv4 socket address, the address bytes big-endian at +4
typedef struct SocketAddrT
{
    unsigned int uHead;
    unsigned char aIp[4];
    unsigned int uTail0;
    unsigned int uTail1;
} SocketAddrT;

// FUNCTION: 0x00220760 _SocketXmapAddr
// Returns the address to use for pAddr: itself, or pCopy with what the table of mappings says. pMap and pRule must each
// read the global.
static const SocketAddrT *SocketXmapAddr(const SocketAddrT *pAddr, SocketAddrT *pCopy)
{
    const SocketXmapT *pMap = (const SocketXmapT *)g_iBuddyXmap;
    const SocketXmapT *pRule = (const SocketXmapT *)g_iBuddyXmap;
    unsigned int uIp;

    if (pMap == 0)
    {
        return pAddr;
    }
    uIp = (((((unsigned int)pAddr->aIp[0] << 8) | pAddr->aIp[1]) << 8 | pAddr->aIp[2]) << 8) | pAddr->aIp[3];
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
    return pAddr;
}

// an XNet result: < 0 -> the last error: 0 would block (0x2733) or reset by the other side (0x2746), -5 unreachable, -2 not
// connected, -6 refused, -7 any other. (matching: expanded in SocketInfo, called out of line by the others)
static __forceinline int BuddyXnetMapResult(int iResult)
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
    if (iError == 0x274D)
    {
        return -6;
    }
    return -7;
}

// FUNCTION: 0x002207E0 _BuddyXnetResult
static int BuddyXnetResult(int iResult)
{
    return BuddyXnetMapResult(iResult);
}

// FUNCTION: 0x00220830 _SocketIdleCallback (the idle callback of the socket layer, argument = the head of the
// socket list: every socket's own callback when its period has passed; then the closed sockets are freed)
void SocketIdleCallback(void *pArg)
{
    SocketT *pSock;
    SocketT *pFree;
    unsigned int uNow;

    uNow = NetTick();
    EaLock(0);
    for (pSock = *(SocketT **)pArg; pSock != 0; pSock = pSock->pNext)
    {
        if (pSock->uPeriod != 0 && pSock->pIdle != 0 && pSock->iLastRun != -1 && uNow - pSock->iLastRun > pSock->uPeriod)
        {
            pSock->iLastRun = -1;
            pSock->pIdle(pSock, 0, pSock->iIdleArg);
            uNow = NetTick();
            pSock->iLastRun = uNow;
        }
    }
    while ((pFree = g_pBuddyFreeSocks) != 0)
    {
        g_pBuddyFreeSocks = pFree->pNextFree;
        OnlineFree(pFree);
    }
    EaUnlock(0);
}

// FUNCTION: 0x002208D0 _SocketCreate
void SocketCreate(int iArg)
{
    EaNetStart(iArg);
    EaCallbackAdd(SocketIdleCallback, &g_pBuddySocks);
    g_iBuddyXmap = 0;
}

// FUNCTION: 0x00220900 _SocketOpen (socket + non-blocking + broadcast for UDP; linked into the list)
SocketT *SocketOpen(int iFamily, int iType, int iProto)
{
    int iOne = 1;
    int iSocket;
    SocketT *pSock;

    iSocket = XnetSocket(iFamily, iType, iProto);
    if (iSocket == -1)
    {
        return 0;
    }
    pSock = (SocketT *)DirtyMemAlloc(sizeof(SocketT));
    memset(pSock, 0, sizeof(SocketT));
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

// FUNCTION: 0x002209B0 _SocketClose
// unlinks the node, shuts the socket down and puts the node on the chain of free ones
int SocketClose(SocketT *pSock)
{
    SocketT **ppLink;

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

// the XNet result mapping as written inline in SocketConnect (the game expands it there, not a call to 0x2207E0)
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

// FUNCTION: 0x00220A40 _SocketConnect (sock, address, length; the xmap rule may rewrite the address)
int SocketConnect(SocketT *pSock, const SocketAddrT *pAddr, int iLen)
{
    SocketAddrT addrCopy;

    pSock->cConnected = 0;
    return BuddyXnetResultInl(XnetConnect(pSock->iSocket, SocketXmapAddr(pAddr, &addrCopy), iLen));
}

// FUNCTION: 0x00220AD0 _SocketAccept (accepted socket wrapped in a new node, linked into the list; 0 on failure)
SocketT *SocketAccept(SocketT *pSock, void *pAddr, unsigned int *pLen)
{
    int iOne = 1;
    SocketT *pNew = 0;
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
            pNew = (SocketT *)DirtyMemAlloc(sizeof(SocketT));
            memset(pNew, 0, sizeof(SocketT));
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

// FUNCTION: 0x00220B90 _SocketSend
// (sock, data, length, unused, optional destination + its length; protocol 254 UDP gets a 2-byte zero header)
int SocketSend(SocketT *pSock, const void *pBuf, unsigned int uLen, int iUnused, const SocketAddrT *pTo, int iToLen)
{
    SocketAddrT addrCopy;
    unsigned char aTmp[0x640];
    int iSent;

    if (pSock->iType == 2 && pSock->iProto == 0xFE)
    {
        if (uLen > 0x63E)
        {
            return uLen;
        }
        aTmp[0] = 0;
        aTmp[1] = 0;
        memcpy(aTmp + 2, pBuf, uLen);
        pBuf = aTmp;
        uLen += 2;
    }
    if (pSock->iType == 3)
    {
        return 0;
    }
    if (pTo == 0)
    {
        iSent = XnetSend(pSock->iSocket, pBuf, uLen, 0);
    }
    else
    {
        iSent = XnetSendTo(pSock->iSocket, pBuf, uLen, 0, SocketXmapAddr(pTo, &addrCopy), iToLen);
    }
    if (pSock->iType == 2 && pSock->iProto == 0xFE && iSent > 2)
    {
        iSent -= 2;
    }
    return BuddyXnetResult(iSent);
}

// the 4 bytes after the source address in a received datagram's address block: the arrival time, big-endian
static __forceinline void BuddyStampTime(unsigned char *pFrom)
{
    unsigned int uNow = NetTick();

    pFrom[11] = (unsigned char)uNow;
    uNow >>= 8;
    pFrom[10] = (unsigned char)uNow;
    uNow >>= 8;
    pFrom[9] = (unsigned char)uNow;
    uNow >>= 8;
    pFrom[8] = (unsigned char)uNow;
}

// a protocol 254 datagram: the 2-byte header is taken off
static __forceinline int SocketRecvUdp(SocketT *pSock, void *pBuf, int iSize, unsigned char *pFrom, int *pFromLen)
{
    unsigned char aTmp[0x640];
    int iGot;
    int iResult;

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
    return iResult;
}

// flag 0x20 exchanges the results 0 (would block) and -1 (the other side has closed the connection)
static __forceinline int BuddyRecvNoBlock(int iResult, unsigned int uFlags)
{
    if (uFlags & 0x20)
    {
        if (iResult == -1)
        {
            iResult = 0;
        }
        else if (iResult == 0)
        {
            iResult = -1;
        }
    }
    return iResult;
}

// FUNCTION: 0x00220C70 _SocketRecv
// (sock, buffer, size, flags (0x20: "would block" is -1 and a closed connection 0, not the other way round), optional source
// address + length). Each arm must have its own copy of the test for flag 0x20.
int SocketRecv(SocketT *pSock, void *pBuf, int iSize, unsigned int uFlags, unsigned char *pFrom, int *pFromLen)
{
    int iGot;

    if (pSock->iType == 2 && pSock->iProto == 0xFE)
    {
        return BuddyRecvNoBlock(SocketRecvUdp(pSock, pBuf, iSize, pFrom, pFromLen), uFlags);
    }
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
    return BuddyRecvNoBlock((iGot == 0) ? -1 : BuddyXnetResult(iGot), uFlags);
}

// a socket address as DirtySock's generic `struct sockaddr`: family + 14 signed data bytes
typedef struct SockaddrT
{
    short sa_family;
    char sa_data[14];
} SockaddrT;

// Winsock's fd_set, with at most the one socket in it
typedef struct BuddyFdSetT
{
    unsigned int uCount;
    int aSocket[64];
} BuddyFdSetT;

typedef struct BuddyTimevalT
{
    int iSec;
    int iUsec;
} BuddyTimevalT;

// FUNCTION: 0x00220DF0 _SocketInfo
// (sock, selector, buffer, its length): 'bind' the local address, 'conn' / 'peer' the remote one, 'stat' the state
// of the connection (1 connected, 0 not yet or failed); -7 without a socket, -1 for another selector
int SocketInfo(SocketT *pSock, int iSelect, void *pBuf, int iLen)
{
    BuddyFdSetT except;
    BuddyFdSetT write;
    BuddyTimevalT timeout;
    SockaddrT peer;

    if (pBuf != 0)
    {
        memset(pBuf, 0, iLen);
    }
    if (pSock->iSocket == -1)
    {
        return -7;
    }
    if (iSelect == 'conn')
    {
        XnetGetPeerName(pSock->iSocket, pBuf, &iLen);
        return 0;
    }
    if (iSelect == 'bind')
    {
        XnetGetSockName(pSock->iSocket, pBuf, &iLen);
        return 0;
    }
    if (iSelect == 'peer')
    {
        XnetGetPeerName(pSock->iSocket, pBuf, &iLen);
        return 0;
    }
    if (iSelect == 'stat')
    {
        // a connect that has not finished yet: ready for writing means connected, an exception means it failed
        if (pSock->cConnected == 0)
        {
            write.uCount = 1;
            write.aSocket[0] = pSock->iSocket;
            except.uCount = 1;
            except.aSocket[0] = pSock->iSocket;
            timeout.iUsec = 0;
            timeout.iSec = 0;
            if (XnetSelect(1, 0, &write, &except, &timeout) != 0)
            {
                if (except.uCount > 0)
                {
                    pSock->cConnected = -1;
                }
                if (write.uCount > 0)
                {
                    pSock->cConnected = 1;
                }
            }
        }
        // an open connection: does it still have a peer
        if (pSock->cConnected > 0)
        {
            iLen = sizeof(peer);
            if (BuddyXnetMapResult(XnetGetPeerName(pSock->iSocket, &peer, &iLen)) == -2)
            {
                pSock->cConnected = -1;
            }
        }
        return pSock->cConnected > 0;
    }
    return -1;
}

// FUNCTION: 0x00220F90 _SocketControl (socket settings: 'xmap' the address rules iB, 'xdns' the address iA for every name; always -1)
int SocketControl(int iTag, int iA, int iB, int iC)     // the callers pass four arguments; the last one is not read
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

// the result block of the XDK's name lookup (XNDNS)
typedef struct BuddyDnsT
{
    int iStatus;                    // +0x00 0 done, 0x2734 still busy
    unsigned int uCount;            // +0x04 addresses found
    unsigned char aAddr[8][4];      // +0x08
} BuddyDnsT;

// FUNCTION: 0x00220FC0 _HostLookupResolve (the poll handler of a name lookup: 1 resolved, 0 busy, -1 failed)
int HostLookupResolve(HostLookupT *pLookup)
{
    BuddyDnsT *pDns = (BuddyDnsT *)pLookup->pHandle;

    if (CrtWaitForSingleObject(pLookup->iTask, 0) == 0)
    {
        if (pDns->iStatus == 0)
        {
            pLookup->iStatus = 1;
            if (pDns->uCount > 0)
            {
                pLookup->uAddress = (((((unsigned int)pDns->aAddr[0][0] << 8) | pDns->aAddr[0][1]) << 8
                                      | pDns->aAddr[0][2]) << 8) | pDns->aAddr[0][3];
            }
        }
        else if (pDns->iStatus != 0x2734)
        {
            pLookup->iStatus = -1;
        }
    }
    return pLookup->iStatus;
}

// FUNCTION: 0x00221020 _HostLookupFree (destructor of a name-lookup object: its XDK handles, then the block; stored at +0x0C by 0x221050)
void HostLookupFree(HostLookupT *pLookup)
{
    if (pLookup->pHandle != 0)
    {
        XNetDnsRelease(pLookup->pHandle);
    }
    XnetCloseEvent(pLookup->iTask);
    OnlineFree(pLookup);
}

// FUNCTION: 0x00221050 _HostLookupCreate
// name or dotted quad -> lookup object; 0 for a negative timeout or a failed start (that is all the timeout does)
HostLookupT *HostLookupCreate(const char *pName, int iTimeout)
{
    HostLookupT *pLookup;
    const char *pEnd;
    const char *pCur;
    int iPart;
    int iValue;
    int iExpect;

    if (iTimeout < 0)
    {
        return 0;
    }
    pLookup = (HostLookupT *)DirtyMemAlloc(0x5C);
    memset(pLookup, 0, 0x5C);
    pLookup->pHandlerA = (void *)HostLookupResolve;
    pLookup->pFree = (void *)HostLookupFree;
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
    pLookup->iTask = XnetCreateEvent();
    pLookup->pHandle = 0;
    if (XNetDnsLookup(pLookup->aName, pLookup->iTask, &pLookup->pHandle) != 0)
    {
        if (pLookup->pHandle != 0)
        {
            XNetDnsRelease(pLookup->pHandle);
        }
        XnetCloseEvent(pLookup->iTask);
        OnlineFree(pLookup);
        return 0;
    }
    return pLookup;
}

// IPv4 socket address as the XDK lays it out (family, port, address bytes, zero fill)
typedef struct BuddyInetAddrT
{
    short sFamily;
    unsigned char aPort[2];
    unsigned char aIp[4];
    unsigned char aZero[8];
} BuddyInetAddrT;

// accessor macros of DirtySock's generic `struct sockaddr` (SockaddrT above)
// (BuddyLocalIp 0x221290 must use them)
#define BUDDY_SOCKADDR_SET_PORT(pAddr, uPort) \
    ((pAddr)->sa_data[0] = (unsigned char)((uPort) >> 8), (pAddr)->sa_data[1] = (unsigned char)(uPort))
#define BUDDY_SOCKADDR_SET_ADDR(pAddr, uAddr) \
    ((pAddr)->sa_data[5] = (unsigned char)(uAddr), (pAddr)->sa_data[4] = (unsigned char)((uAddr) >> 8), \
     (pAddr)->sa_data[3] = (unsigned char)((uAddr) >> 16), (pAddr)->sa_data[2] = (unsigned char)((uAddr) >> 24))
#define BUDDY_SOCKADDR_GET_ADDR(pAddr) \
    ((((((unsigned int)(unsigned char)(pAddr)->sa_data[2] << 8) | (unsigned char)(pAddr)->sa_data[3]) << 8 \
      | (unsigned char)(pAddr)->sa_data[4]) << 8) | (unsigned char)(pAddr)->sa_data[5])

// FUNCTION: 0x00221190 _BuddyAddrLocalize (copies an AF_INET address and replaces its IP with the console's own, XNetGetTitleXnAddr; -1 length mismatch, -2 neither a gateway nor a DNS server is known, -3 not AF_INET)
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
        if (XNetGetTitleXnAddr(aXnAddr) & 0x60)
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

// FUNCTION: 0x00221250 _SocketDestroy (hook removal, every open socket closed, XDK cleanup tail call)
int SocketDestroy(void)
{
    EaCallbackRemove(SocketIdleCallback, &g_pBuddySocks);
    EaNetSync();
    while (g_pBuddySocks != 0)
    {
        SocketClose(g_pBuddySocks);
    }
    EaNetStop();
    return XnetCleanup();
}

// FUNCTION: 0x00221290 _BuddyLocalIp
// the console's own IPv4 address, host order, 0 = none. The 192.168.1.1:79 is only a stand-in for a destination.
unsigned int BuddyLocalIp(void)
{
    SockaddrT addrIn;
    SockaddrT addrOut;

    memset(&addrIn, 0, sizeof(addrIn));
    addrIn.sa_family = 2;
    BUDDY_SOCKADDR_SET_PORT(&addrIn, 79);
    BUDDY_SOCKADDR_SET_ADDR(&addrIn, 0xC0A80101);
    memset(&addrOut, 0, sizeof(addrOut));
    BuddyAddrLocalize((BuddyInetAddrT *)&addrOut, 16, (const BuddyInetAddrT *)&addrIn, 16);
    return BUDDY_SOCKADDR_GET_ADDR(&addrOut);
}

}
