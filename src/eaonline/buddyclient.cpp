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
#include "eaonline/eaonline_2262e0.h"   // EaLookupCreate

extern "C" {

// ---- callees outside this TU ----
void *DirtyMemAlloc(int iSize);                                     // 0x1B9070
void OnlineFree(void *pMem);                                      // 0x1FEDC0
int TagFieldGetHex(const char *pData, void *pOut, int iSize);       // 0x2141D0
void DirtyMemFree(void *pMem);                                      // 0x1B9050
int NetConnStatus(unsigned int uSelect, void *pBuf, int iBufSize);  // 0x2155A0
int BuddyClientSendRaw(BuddyClientT *pClient, int iTag, const char *pRec, BuddyReqReplyT pReply, void *pArg, int iSeconds);   // 0x21D780
// the Xbox friends hook (BuddyXboxHookT)
void BuddyClientFn21E590(struct BuddyXboxT *pX, const char *pName, int iFlag, unsigned int uState, unsigned int uTitle, void *pUser);   // 0x21E590
int BuddyLookupResolve(BuddyLookupT *pLookup);                             // 0x220FC0 (BuddyLookupT handler A)
int __stdcall CrtWaitForSingleObject(int hObject, unsigned int uMs);        // 0x1D1608 (XAPI)
int __stdcall XnetCreateEvent(void);                                            // 0x3398C9 (event create)
int __stdcall XNetDnsLookup(const char *pName, int iEvent, void **ppHandle);  // 0x3392D6 (name lookup start)
void BuddyClientFn220830(void *pArg);                               // 0x220830 (idle callback: EaCallbackAdd)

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
// (p4x) in the game's order (.data 0x3C5E28-0x3C5ECC): a native object keeps the source order.
// tags of the request slots, indexed by slot. The game's table has four entries: slots 4 and 6 read on into s_apShow and
// send a pointer as their tag, which BuddyApiAddCb takes for an unknown request (event 10), as it does the zeros.
#if defined(_M_IX86) && _MSC_VER < 1400
static int s_aReqTags[4] = { 'addu', 'delu', 'send', 'user' };              // 0x3C5E28
#else
static int s_aReqTags[8] = { 'addu', 'delu', 'send', 'user', 0, 0, 0, 0 };
#endif
// presence names by mode
static const char *s_apShow[6] = { "DISC", "CHAT", "AWAY", "XA", "DND", "PASS" };    // 0x3C5E38
// answer strings by reply kind; nothing sends the sixth, and the rest is zero
static const char *s_apAnswer[10] = { "Y", "N", "", "B", "R", "z" };        // 0x3C5E50
// names of the connection states, for a log of the debug build: nothing in the game reads them (public, or the compiler
// would drop them)
extern const char *g_apBuddyStateName[9];
const char *g_apBuddyStateName[9] =                                         // 0x3C5E78
{
    "idle", "connecting", "name lookup fail", "server timeout", "misc connection fail", "online", "disconnected",
    "reconnect wait", ""
};
// Xbox friends modes by reply kind
static int s_aReplyModes[5] = { 'E', 'J', 'V', 'B', 'R' };                  // 0x3C5E9C
int g_iBuddyMode0 = 'I';                            // 0x3C5EB0
int g_iBuddyModeM = 'M';                            // 0x3C5EB4 (invite-list add)
int g_iBuddyMode2 = 'N';                            // 0x3C5EB8
static char s_aHexDigits[16] = { '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'a', 'b', 'c', 'd', 'e', 'f' };    // 0x3C5EBC, no NUL
// file statics (ea21e, as XlUser's 0x41CD30): no pointer store can alias them, so VC may move their loads and
// stores across stores through pointers (BuddySockClose 0x2209B0 6 -> MATCH)
// (p4x) all with an initialiser: the zero data then stand in definition order, as in the game.

// one product's language-name table entry (key = product sku; terminated by iKey == 0). The table is .bss in the game
// (0x41CFD4, one entry before 0x41CFE0), so it is always empty and BuddyLangFind finds nothing.
typedef struct BuddyLangT
{
    int iKey;                       // +0x00
    unsigned short usLang;          // +0x04 two-letter code, first letter in the high byte
    const char *pName;              // +0x08
} BuddyLangT;

// (p4x) 0x41CFC8 (12 bytes) and 0x41CFE0 (4 bytes) belong to this object too and nothing in the game reads them: public
// data nobody uses, names and types unknown (an unused static would not be in the image)
extern int g_aBuddyUnused0[3];
extern int g_iBuddyUnused1;
int g_aBuddyUnused0[3] = { 0 };                     // 0x41CFC8
static BuddyLangT s_aBuddyLangs[1] = { { 0 } };     // 0x41CFD4 only the terminator
int g_iBuddyUnused1 = 0;                            // 0x41CFE0
static BuddySockT *g_pBuddySocks = 0;               // 0x41CFE4
static BuddySockT *g_pBuddyFreeSocks = 0;           // 0x41CFE8
static int g_iBuddyXmap = 0;                        // 0x41CFEC
static int g_iBuddyXdns = 0;                        // 0x41CFF0

// ---- ea14e: the presence / roster handlers, the connect call and the update pump ----

void BuddyClientFn21DB40(struct BuddyXboxT *pX, const char *pText, void *pUser);    // 0x21DB40 (BuddyXboxNotifyT)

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

// FUNCTION: 0x0021C930 _BuddyLangFind (static, register conv: EBX = language codes, EDI = their count; key, out and size on the stack)
// Its own body: as a wrapper around the inline copy it no longer matches (4).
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

// FUNCTION: 0x0021C9A0 _BuddyAttrBits (a handler: (client, event by value); ATTR flag bits 20 -> 24, 18-19)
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
    return (unsigned short)NetTick(pClient->pAries);
}

// Two copies of each of the next two helpers: the game calls BuddyNameStrip / BuddyClientSetState out of line from
// BuddyClientUpdate (0x21FDAF; 0x21F714, 0x21F80F, 0x21F957, 0x21F9A5, 0x21FAEA) but has the same code expanded in
// the handlers (0x21D2F0, 0x21D550, 0x21E6E0), BuddyClientConnect and the connect-timer branch of BuddyClientUpdate
// (ea14e: one __inline helper gives all-or-nothing, and an out-of-line call where the game expands it costs the
// caller's frame). The expanded copies are the *Inline ones.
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
        if (pClient->pEvent != 0 && iState != 7)
        {
            ev.iA = 'conn';
            ev.iB = iState;
            ev.iC = 0;
            ev.pRec = 0;
            pClient->pEvent(pClient, &ev, pClient->pEventUser);
        }
    }
}

// FUNCTION: 0x0021CAB0 _BuddyNameStrip (static, register conv: ESI = name): cuts a user name at '@', '/' and '.'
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
            pRec = (BuddyRecT *)LobbyListFn_21C180(pClient->pList, (void **)pFound);
        }
    }
    return pRec;
}

// FUNCTION: 0x0021CB70 _BuddyClientRecvChat (k1s 78 -> MATCH: the domain part has its own `if (pAt != 0)` after the USER if / else. Earlier notes: convention matches (EBX = event, client on the stack); the game saves EDI only inside the '@' branch (pDomain) and merges the two USER SetString tails with the no-'@' block placed last, ours saves EDI at entry; first draft, TIME went to iD (+0xC); best score 78) (static, register conv: EBX = event; client on the stack)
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
    pEv->iD = TagFieldGetNumber(TagFieldFind(aRec, "TIME"), 0);
    pEv->iA = 'chat';
    pClient->pMsgCb(pClient, pEv, pClient->pMsgUser);
}

// ---- ea12a: presence / request / lookup functions ----

// FUNCTION: 0x0021CCF0 _BuddyClientParsePresence (k1s 227 -> MATCH: the code letters by shift instead of byte pointers
// into aLang (227 -> 56), BuddyLangFind returning short with its register parameters second and third, a return in the
// last arm. Earlier notes: control flow and calls agree; register homes differ: the game keeps pEv in EBX, pProd in EBP, iFull in EDI and &pRec->aStatus in a stack slot, ours pEv in EBP / the status pointer in EBX; the middle BuddyLangFind call (count 1, local code) is expanded inline in the game and called in ours; tried a pStatus local and direct pRec->aStatus (153 -> 227 once the function stopped being static: as a static it took a register convention); best score 153 as static, 227 cdecl as the game)
// A presence record ('PGET' / roster) into a buddy record: SHOW index, CHNG, TITL, PROD (+ EXTR), STAT (EX, the
// language fields), ATTR bit 10 -> flag 0x1000. Returns 1 when the record has no CHNG field (a full update).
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
    pRec->iMsg = TagFieldGetNumber(TagFieldFind(aStat, "EX"), 0);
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
    if (pClient->iUnk4D4 != 0)
    {
        TagFieldSetString(aRec, 0x200, "ATTR", "J");
    }
    ProtoAriesSend(pClient->pAries, 'PSET', 0, aRec, -1);
    pClient->uUnk4DC = 0;
}

// FUNCTION: 0x0021D230 _BuddyClientSetState (static, register conv: EAX = client, EDX = state): a 'conn' event on a change
static void BuddyClientSetState(BuddyClientT *pClient, int iState)
{
    BuddyEventT ev;

    if (pClient->iState != iState)
    {
        pClient->iState = iState;
        if (pClient->pEvent != 0 && iState != 7)
        {
            ev.iA = 'conn';
            ev.iB = iState;
            ev.iC = 0;
            ev.pRec = 0;
            pClient->pEvent(pClient, &ev, pClient->pEventUser);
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
// One 'ROST' roster record: USER (cut at '@' '/' '.') gets a record if it has none; ID 1 = buddy list (flag 4),
// ID 2 = invite list (flag 0x200), plus the ATTR bits. Returns the list ID.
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
        pRec = (BuddyRecT *)LobbyListFn_21C180(pClient->pList, (void **)pNode);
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
// update); a pending game invite to this user (+0x8F0) turns into flag 0x8000 and a 'ginv' change.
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
    pRec = (BuddyRecT *)LobbyListFn_21C180(pClient->pList, (void **)pNode);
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
        LobbyListSetMode(pClient->pList, 1);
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

// FUNCTION: 0x0021DB40 _BuddyClientFn21DB40 (the BuddyXbox notify callback: sends the text as an 'MLST' record with the resource and USER fields)
void BuddyClientFn21DB40(struct BuddyXboxT *pX, const char *pText, void *pUser)
{
    BuddyClientT *pClient;
    int iLen;
    char aRec[0xFBE];

    iLen = strlen(pText);
    if (iLen != 0)
    {
        pClient = (BuddyClientT *)pUser;
        aRec[0] = 0;
        TagFieldSetString(aRec, sizeof(aRec), "RSRC", pClient->aUnk6B0);
        TagFieldSetString(aRec, sizeof(aRec), "USER", pText);
        ProtoAriesSend(pClient->pAries, 'MLST', 0, aRec, -1);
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
        pClient->iRosterDone = 0;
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

// (p4x) Not in the game's image: nothing calls it and the linker dropped it (/OPT:REF). One or more functions of the
// original file between BuddyClientAdd and BuddyClientXboxFriends used these literals: "ENAB", the action text, "Bud ",
// "Game" and the event format stand at 0x370500-0x370542, in front of their first users' other literals. What they did
// is a guess; only the literals and their order are known.
void BuddyClientXboxText(BuddyClientT *pClient, const char *pRec, char *pText, int iGame)
{
    sprintf(pText, "%s|%c|%x|%x,", pRec, 'A', 0, 0);
    sprintf(pText, "BuddyApi: Doing %s Action", (iGame != 0) ? "Game" : "Bud ");
    pClient->iXboxOn = TagFieldGetNumber(TagFieldFind(pRec, "ENAB"), 0);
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

// FUNCTION: 0x0021E3A0 _BuddyClientSendIdle (presence update: RSRC / SHOW text, deadline, Xbox start/reset on the mode change; the deadline handler 0x21D0E0 takes the client in ESI in the game)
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

// FUNCTION: 0x0021E550 _BuddyClientSet8D0
void BuddyClientSet8D0(BuddyClientT *pClient, BuddyClientEventT pCb, void *pUser)
{
    pClient->pMsgCb = pCb;
    pClient->pMsgUser = pUser;
}

// FUNCTION: 0x0021E570 _BuddyClientSet8E8
void BuddyClientSet8E8(BuddyClientT *pClient, BuddyClientChangeT pCb, void *pUser)
{
    pClient->pChange = pCb;
    pClient->pChangeUser = pUser;
}

// FUNCTION: 0x0021E590 _BuddyClientFn21E590 (the hook of the Xbox friends list: a known user with iFlag set becomes
// the pending game invite)
void BuddyClientFn21E590(struct BuddyXboxT *pX, const char *pName, int iFlag, unsigned int uState, unsigned int uTitle, void *pUser)
{
    BuddyClientT *pClient;
    void *pNode;

    if (iFlag != 0)
    {
        pClient = (BuddyClientT *)pUser;
        if (pClient->pTable != 0 && pName != 0)
        {
            pNode = EaTableFind(pClient->pTable, pName);
            if (pNode != 0 && LobbyListFn_21C180(pClient->pList, (void **)pNode) != 0)
            {
                strcpy(pClient->aInvite, pName);
            }
        }
    }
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

// FUNCTION: 0x0021E6E0 _BuddyClientOnRoster (a handler: (client, event by value))
// ea24e: one `return iResult;` at the end with `iResult = -2;` assigned on the failure path (the 'D' change an if/else
// arm, not an early return): iResult then has two values, so VC keeps the 0 in ESI from the top (`mov eax,esi`) instead
// of folding it; the old-flag tests are `(x & m) > 0` (jbe) (56 -> MATCH).
// 'RNOT': a roster change. CHNG "D" drops the user's list flags; otherwise the ATTR bits are merged in, and for "X" /
// "A" a user that left the blocked (0x80000) or invited (0x40000) state is marked pending (4). 0, or -2 on failure.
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
                    pOld = (BuddyRecT *)LobbyListFn_21C180(pClient->pList, (void **)pNode);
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

// FUNCTION: 0x0021E8C0 _BuddyClientXboxFriends (j1s 180 -> MATCH: pEvents[i].x written out at every use, no pointer local:
// VC then makes the game's single running pointer) (the BuddyXboxSetup callback: (xbox, count, send, changes, client))
// Xbox Live friend changes: each one ("name|type|state|title,") is appended to a list that goes to the server as
// 'LCKT' (TCKL) with the resource; an 'A' change with state bit 30 is added to the roster as a 'ROST' record, and
// the friend's state bits are applied to its record ('ginv' change when an event bit stays set).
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
            sprintf(aItem, "%s|%c|%x|%x,", pEvents[i].szName, pEvents[i].iType, pEvents[i].iUnk14, pEvents[i].uFlags);
            strcpy(aList + iLen, aItem);
            iLen += strlen(aItem);
        }
        else
        {
            aList[0] = 0;
        }
        if (pEvents[i].iType == 'A' && (pEvents[i].iUnk14 & 0x40000000))
        {
            aRec[0] = 0;
            TagFieldSetNumber(aRec, 0x64, "ID", 1);
            TagFieldSetString(aRec, 0x64, "USER", pEvents[i].szName);
            TagFieldSetString(aRec, 0x64, "ATTR", "S");
            ev.iA = 'ROST';
            ev.iB = 'ROST';
            ev.iC = 0;
            ev.pRec = aRec;
            BuddyClientRosterItem(pClient, ev);
        }
        pRec = BuddyClientFindRec(pClient, pEvents[i].szName);
        if (pRec == 0 && (pEvents[i].iUnk14 & 0x3C000000))
        {
            memset(&tRec, 0, 0x108);
            strncpy(tRec.aName, pEvents[i].szName, 0x21);
            BuddyClientAddRec(pClient, &tRec);
            pRec = BuddyClientFindRec(pClient, pEvents[i].szName);
        }
        iBits = BuddyClientApplyFlags(pClient, pRec, pEvents[i].iUnk14, pEvents[i].uFlags);
        if (iBits != 0 && pClient->pChange != 0 && pRec != 0)
        {
            pClient->pChange(pClient, pRec, 'ginv', iBits, pClient->pChangeUser);
        }
    }
    if (iSend != 0)
    {
        TagFieldSetString(aMsg, 0x834, "RSRC", pClient->aUnk6B0);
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
    pClient->pRemoved(pClient);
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
    pClient->iUnk18 = iPort;
    pClient->iUnkA4 = iTimeout;     // the reconnect delay grows from this (BuddyClientReconnect)
    strncpy(pClient->aHost24, pHost, 0x80);
    strncpy(pClient->aDevice, pUser, 0x80);
    strncpy(pClient->aBuf128, pResource, 0x80);
    if (pClient->iUnk1AC == 0)
    {
        pClient->iUnk1AC = BuddyClientDeviceId(pClient);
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
    TagFieldCopyStr(pClient->aUnk6B0, 0x10, pResource);
    if (pClient->aUnk6B0[0] == '/')
    {
        strcpy(pClient->aUnk6B0, pClient->aUnk6B0 + 1);
    }
    pCut = strchr(pClient->aUnk6B0, '/');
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
    BuddyClientSetStateInline(pClient, 1);
    if (iTimeout > 0)
    {
        pClient->iUnk14 = NetTick(pClient->pAries) + iTimeout * 1000;
    }
    else
    {
        pClient->iUnk14 = 0;
    }
    pClient->iMode4E0 = -1;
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
    pClient->iUnk14 = NetTick(pClient->pAries) + iDelay * 1000;
    if (pClient->iState != 7)
    {
        pClient->iState = 7;
    }
    return 0;
}

// FUNCTION: 0x0021EFA0 _BuddyClientUpdateRec
// (client, record, reply, its argument, timeout): adds a roster user: request slot 0 ('addu'), 'RADD' to the B (buddy,
// flag 4) and I (invite, 0x200) lists, 'RADM' for a block (0x80000), 'PADD' for 0x800000; the Xbox side is told first.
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
            BuddyXboxSetCb(pClient->pXbox, pRec->aName, g_iBuddyModeM);
        }
    }
    else if (pRec->uFlags & 4)
    {
        if (pClient->iXboxOn != 0)
        {
            sprintf(aText, "BuddyApi: Doing %s Action", "Bud ");
            BuddyXboxSetCb(pClient->pXbox, pRec->aName, g_iBuddyMode0);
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
    TagFieldSetString(aRec, 0x100, "LRSC", pClient->aUnk6B0);
    TagFieldSetString(aRec, 0x100, "USER", pRec->aName);
    if ((pRec->uFlags & 0x80204) > 0)
    {
        TagFieldSetNumber(aRec, 0x100, "ID", iId);
        pNew->uFlags |= 0x10000;
        pNew->iUnkFC = iId;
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

// FUNCTION: 0x0021F210 _BuddyClientBlockRec (Xbox friends hook: marks the record blocked, then updates it)
int BuddyClientBlockRec(BuddyClientT *pClient, BuddyRecT *pRec, BuddyReqReplyT pReply, void *pArg, int iSeconds)
{
    char aText[0x50];

    if (pClient->iXboxOn != 0)
    {
        sprintf(aText, "BuddyApi: Doing %s Action", "Bud ");
        BuddyXboxSetCb(pClient->pXbox, pRec->aName, g_iBuddyMode0);
    }
    pRec->uFlags |= 0x80000;
    return BuddyClientUpdateRec(pClient, pRec, pReply, pArg, iSeconds);
}

// FUNCTION: 0x0021F290 _BuddyClientAction (Xbox friends hook: the mode-0 command, then flag 0x20000)
int BuddyClientAction(BuddyClientT *pClient, BuddyRecT *pRec, BuddyReqReplyT pReply, void *pArg, int iSeconds, int iArg)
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

// FUNCTION: 0x0021F320 _BuddyClientRosterSend (Xbox friends hook: the mode-2 command for the record's name)
int BuddyClientRosterSend(BuddyClientT *pClient, BuddyRecT *pRec, BuddyReqReplyT pReply, void *pArg, int iSeconds)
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
    BuddyXboxCommand(pClient->pXbox, pRec->aName, g_iBuddyMode2);
    return 0;
}

// FUNCTION: 0x0021F3A0 _BuddyClientDropRec (j1s 97 -> MATCH: iResult is 0 only when a flag was cleared)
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
            TagFieldSetString(aRec, 0x100, "LRSC", pClient->aUnk6B0);
            TagFieldSetString(aRec, 0x100, "LIST", "B");
            TagFieldSetString(aRec, 0x100, "PRES", "Y");
            TagFieldSetString(aRec, 0x100, "USER", pRec->aName);
            ProtoAriesSend(pClient->pAries, 'RDEM', 0, aRec, -1);
            if (pClient->iXboxOn != 0)
            {
                sprintf(aText, "BuddyApi: Doing %s Action", "Bud ");
                BuddyXboxSetCb(pClient->pXbox, pRec->aName, s_aReplyModes[4]);
            }
            TagFieldSetNumber(aRec, 0x100, "ID", -1);
            ProtoAriesSend(pClient->pAries, 'RDEL', 0, aRec, -1);
        }
        if (uCleared & 0x200)
        {
            aRec[0] = 0;
            TagFieldSetNumber(aRec, 0x100, "ID", iId);
            TagFieldSetString(aRec, 0x100, "LRSC", pClient->aUnk6B0);
            TagFieldSetString(aRec, 0x100, "LIST", "I");
            TagFieldSetString(aRec, 0x100, "USER", pRec->aName);
            ProtoAriesSend(pClient->pAries, 'RDEL', 0, aRec, -1);
        }
        if (uCleared & 0x800000)
        {
            aRec[0] = 0;
            TagFieldSetString(aRec, 0x100, "LRSC", pClient->aUnk6B0);
            TagFieldSetString(aRec, 0x100, "USER", pRec->aName);
            ProtoAriesSend(pClient->pAries, 'PDEL', 0, aRec, -1);
        }
        iResult = 0;
    }
    }
    return iResult;
}

// FUNCTION: 0x0021F630 _BuddyClientUpdate (k1s 398 -> MATCH: the 'USCH' error arm comes first and drops the search
// callback even when there is none to call (`pReply = 0` stands outside its if); that alone gave 8. Earlier notes: ~398 of 959 instructions: frame, calls and block order agree; the game loads the packet kind (ev.iB) into EAX once and reuses it across the if chain until a call, ours compares memory (`cmp [esp+0x14], imm`), and the game hoists the constant 1 into EBP where ours hoists -1 (ESI) and 'auth'; tried the out-of-line helper copies (1040 -> 544), the host ternary (-> 410); best score ~398)
// The buddy client's pump (BuddyApiFlush): the host lookup -> ProtoAriesConnect + 'AUTH'; connection / reconnect
// timers; presence refresh; the request time-outs; then every queued ProtoAries packet, by kind (ltcg-matching.md
// "ea14e"; game-architecture.md "EA online SDK"). Returns the client clock.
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
    if (pClient->pEvent != 0 && pClient->pPeer != 0)
    {
        iPoll = pClient->pPeer->pPoll(pClient->pPeer);
        if (iPoll != 0)
        {
            if (iPoll > 0)
            {
                pHost = (pClient->aHost24[0] == '*') ? pClient->aHost24 + 1 : pClient->aHost24;
                ProtoAriesConnect(pClient->pAries, pHost, pClient->pPeer->uAddress, pClient->iUnk18);
                if (pHost != pClient->aHost24)
                {
                    ProtoAriesControl(pClient->pAries, 1);
                }
                ProtoAriesSend(pClient->pAries, 'AUTH', 0, pClient->aLogin, -1);
            }
            if (iPoll < 0)
            {
                BuddyClientSetState(pClient, 2);
                if (pClient->iUnk1A8 == 0)
                {
                    pClient->pEvent = 0;
                }
            }
            pClient->pPeer->pClose(pClient->pPeer);
            pClient->pPeer = 0;
        }
    }
    if (pClient->iUnk14 != 0 && uNow > (unsigned int)pClient->iUnk14)
    {
        if (pClient->iState == 7)
        {
            BuddyClientReconnect(pClient, 1);
        }
        else
        {
            BuddyClientSetStateInline(pClient, 3);
            if (pClient->iUnk1A8 == 0)
            {
                pClient->pEvent = 0;
            }
        }
    }
    if (pClient->iState == 5)
    {
        if (pClient->uUnk4DC != 0 && uNow >= pClient->uUnk4DC)
        {
            BuddyClientSendPresence(pClient);
        }
        if (pClient->iState == 5)
        {
            BuddyXboxUpdate(pClient->pXbox);
            if (pClient->iState == 5 && pClient->aSlots[0].pReply != 0 && pClient->aSlots[0].iTimeout != 0 &&
                uNow > (unsigned int)pClient->aSlots[0].iTimeout)
            {
                int *pTimeout = &pClient->aSlots[0].iTimeout;

                *pTimeout = 0;      // matching: through a pointer the store stays in front of the call's push
                ProtoAriesDisconnect(pClient->pAries);
                BuddyClientSetState(pClient, 3);
            }
        }
    }
    if (pClient->iState == 6 || pClient->iState == 3)
    {
        for (i = 0; i < 9; i++)
        {
            if (pClient->aSlots[i].pReply != 0)
            {
                ev.iA = pClient->aSlots[i].iTag;
                ev.iC = -4;
                pClient->aSlots[i].pReply(pClient, &ev, pClient->aSlots[i].pArg);
                pClient->aSlots[i].pReply = 0;
            }
        }
        if (pClient->iState == 3)
        {
            BuddyClientReconnect(pClient, 1);
        }
    }
    while (ProtoAriesPeek(pClient->pAries, (unsigned int *)&ev.iB, (unsigned int *)&ev.iC, &pData) >= 0)
    {
        ev.pRec = pData;
        if (ev.iB == 'RECV')
        {
            if (pClient->pMsgCb == 0)
            {
                goto next;
            }
            BuddyClientRecvChat(pClient, &ev);
        }
        if (ev.iB == 'SEND')
        {
            if (pClient->aSlots[2].pReply == 0)
            {
                goto next;
            }
            ev.iA = 'send';
            pClient->aSlots[2].pReply(pClient, &ev, pClient->aSlots[2].pArg);
            pClient->aSlots[2].pReply = 0;
        }
        if (ev.iB == 'BRDC')
        {
            if (pClient->aSlots[4].pReply == 0)
            {
                goto next;
            }
            ev.iA = 'brdc';
            pClient->aSlots[4].pReply(pClient, &ev, pClient->aSlots[4].pArg);
            pClient->aSlots[4].pReply = 0;
        }
        if (ev.iB == -1 && ev.iC == -1)
        {
            BuddyClientSetState(pClient, 5);
        }
        if (ev.iB == 'PING')
        {
            ProtoAriesSend(pClient->pAries, 'PING', ev.iC, ev.pRec, -1);
        }
        if (ev.iB == -1)
        {
            if (ev.iC != (int)0xFEFEFEFE)
            {
                goto next;
            }
            iOld = pClient->iState;
            BuddyClientSetState(pClient, 6);
            if (iOld == 5)
            {
                BuddyClientReconnect(pClient, 0);
            }
        }
        if (ev.iB == 'AUTH')
        {
            pClient->iUnk14 = 0;
            if (ev.iC != 0)
            {
                ev.iA = 'auth';
                pClient->pEvent(pClient, &ev, pClient->pEventUser);
                if (ev.iC == 'netw' || ev.iC == 'bsod')
                {
                    BuddyClientDisconnect(pClient);
                    BuddyClientReconnect(pClient, 0);
                }
            }
            else
            {
                pClient->iTitleId = TagFieldGetNumber(TagFieldFind(ev.pRec, "TIID"), -1);
                BuddyXboxSetNotify(pClient->pXbox, BuddyClientFn21DB40, pClient);
                BuddyXboxSetup(pClient->pXbox, 0, (void *)BuddyClientXboxFriends, pClient);
                BuddyXboxGetName(pClient->pXbox, pClient->iTitleId, "", 0x64, pClient->aXboxName);
                ev.iA = 'auth';
                pClient->pEvent(pClient, &ev, pClient->pEventUser);
            }
        }
        if (ev.iB == 'ADMN')
        {
            TagFieldGetString(TagFieldFind(ev.pRec, "TYPE"), aType, 0x1F, "");
            if (_stricmp(aType, "DUPL") == 0)
            {
                BuddyClientSetState(pClient, 6);
            }
            if (pClient->pMsgCb != 0)
            {
                ev.iA = 'admn';
                pClient->pMsgCb(pClient, &ev, pClient->pMsgUser);
            }
        }
        if (ev.iB == 'RGET')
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
        if (ev.iB == 'ROST')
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
        if (ev.iB == 'RNOT')
        {
            if (pClient->pList == 0)
            {
                goto next;
            }
            if (BuddyClientOnRoster(pClient, ev) == 0)
            {
                LobbyListSetMode(pClient->pList, 1);
            }
        }
        if (ev.iB == 'PGET')
        {
            if (pClient->pList == 0)
            {
                goto next;
            }
            BuddyClientOnPresence(pClient, ev);
        }
        if ((ev.iB == 'RADD' || ev.iB == 'RADM') && pClient->pList != 0)
        {
            i = 0;
            ev.iA = 'addu';
            iId = TagFieldGetNumber(TagFieldFind(ev.pRec, "ID"), i);
            pClient->aSlots[0].iTimeout = i;
            for (pRec = (BuddyRecT *)LobbyListGet(pClient->pList, i); pRec != 0;
                 pRec = (BuddyRecT *)LobbyListGet(pClient->pList, ++i))
            {
                if ((pRec->uFlags & 0x10000) && pRec->iUnkFC == iId)
                {
                    break;
                }
            }
            if (pRec != 0)
            {
                if (ev.iC != 0)
                {
                    if (ev.iC == 'blck')
                    {
                        ev.iC = 0;
                    }
                    else
                    {
                        ev.iC = (ev.iC == 'full') ? -5 : -2;
                    }
                    if (pClient->aSlots[0].pReply != 0)
                    {
                        ev.pRec = (const char *)pRec;
                        pClient->aSlots[0].pReply(pClient, &ev, pClient->aSlots[0].pArg);
                    }
                    LobbyListRemove(pClient->pList, (void **)EaTableRemove(pClient->pTable, pRec->aName));
                    pClient->pRemoved(pRec);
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
                        ev.iC = 0;
                        ev.pRec = (const char *)pRec;
                        pClient->aSlots[0].pReply(pClient, &ev, pClient->aSlots[0].pArg);
                    }
                    pRec->iUnkFC = 0;
                    pRec->uFlags ^= 0x10000;
                }
            }
            LobbyListSetMode(pClient->pList, 1);
        }
        if (ev.iB == 'PADD')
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
        if (ev.iB == 'PDEL')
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
        if (ev.iB == 'RDEL' || ev.iB == 'RDEM')
        {
            ev.iA = 'delu';
            BuddyClientReply(pClient, ev, 1);
        }
        if (ev.iB == 'RRSP')
        {
            ev.iA = 'invt';
            BuddyClientReply(pClient, ev, 6);
        }
        if (ev.iB == 'GRSP' || ev.iB == 'GRVK')
        {
            ev.iA = 'ginv';
            BuddyClientReply(pClient, ev, 7);
        }
        if (ev.iB == 'GINV')
        {
            ev.iA = 'ginv';
            BuddyClientReply(pClient, ev, 8);
        }
        if (ev.iB == 'GNOT')
        {
            if (pClient->pList == 0)
            {
                goto next;
            }
            LobbyListSetMode(pClient->pList, 1);
        }
        if (ev.iB == 'EPST')
        {
            ev.iA = 'epst';
            BuddyClientReply(pClient, ev, 5);
        }
        if (ev.iB == 'EPGT')
        {
            if (TagFieldGetNumber(TagFieldFind(ev.pRec, "ID"), 0) == 4 && ev.iC == 0)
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
        if (ev.iB == 'USCH')
        {
            if (TagFieldGetNumber(TagFieldFind(ev.pRec, "ID"), 0) == 3)
            {
                if (ev.iC != 0)
                {
                    if (ev.iC == 'susr')
                    {
                        pClient->iUnk9C0 = 0;
                    }
                    else
                    {
                        ev.iA = 'user';
                        if (pClient->aSlots[3].pReply != 0)
                        {
                            pClient->aSlots[3].pReply(pClient, &ev, pClient->aSlots[3].pArg);
                        }
                        pClient->aSlots[3].pReply = 0;
                    }
                }
                else
                {
                    pClient->iUnk9C0 = TagFieldGetNumber(TagFieldFind(ev.pRec, "SIZE"), 0);
                }
            }
        }
        if (ev.iB == 'USER')
        {
            if (BuddyClientAddReply(pClient, ev) == 0)
            {
                pClient->iUnk9C0--;
            }
        }
next:
        if (pClient->iUnk9C0 == 0 && pClient->aSlots[3].pReply != 0)
        {
            ev.iA = 'user';
            ev.iB = 0;
            ev.iC = 0;
            ev.pRec = 0;
            pClient->aSlots[3].pReply(pClient, &ev, pClient->aSlots[3].pArg);
            pClient->aSlots[3].pReply = 0;
        }
        ProtoAriesRecv(pClient->pAries, 0, 0, 0, 0);
    }
    if (pClient->iRosterDone != 0 && iRosterDone == 0 && pClient->pList != 0)
    {
        LobbyListSetMode(pClient->pList, 1);
    }
    if (pClient->pRosterCb != 0 && LobbyListUpdate(pClient->pList) > 0)
    {
        ev.iA = 'rost';
        ev.iB = 0;
        ev.iC = 0;
        ev.pRec = (const char *)pClient->pList;
        pClient->pRosterCb(pClient, &ev, pClient->pRosterUser);
    }
    return uNow;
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

// FUNCTION: 0x00220460 _BuddyClientInviteReply (l2s 16 -> 0: one `return iResult` at the end, reached by the null record with iResult still -3, and the client re-read through volatile behind sprintf; j1s 64 -> 16: the cases in the game's body order 1/4, 0, 2) (answer 0..4; a blocked/unknown answer is -3; the Xbox command follows the answer's mode)
int BuddyClientInviteReply(BuddyClientT *pClient, BuddyRecT *pRec, int iAnswer, BuddyReqReplyT pReply, void *pArg,
                           int iSeconds, int iUnused)
{
    char aText[0x50];
    unsigned int uFlags;
    int iResult = -3;
    BuddyClientT *pRef;

    switch (iAnswer)
    {
    case 1:
    case 4:
        uFlags = pRec->uFlags & 0xFBBD73F7;
        break;
    case 0:
        uFlags = pRec->uFlags | 8;
        break;
    case 2:
        if (pRec == 0)
        {
            goto done;
        }
        uFlags = pRec->uFlags & 0xFBBD73F7;
        break;
    default:
        return -3;
    }
    pRec->uFlags = uFlags;
    sprintf(aText, "BuddyApi: Doing %s Action", "Game");
    pRef = *(BuddyClientT *volatile *)&pClient;     // matching: keeps the client's register behind iAnswer's
    if (s_aReplyModes[iAnswer] == 'I')
    {
        BuddyXboxSetHook(pRef->pXbox, BuddyClientFn21E590, pRef);
    }
    if (s_aReplyModes[iAnswer] == 'V')
    {
        BuddyXboxSetHook(pRef->pXbox, 0, 0);
    }
    BuddyXboxCommand(pRef->pXbox, pRec->aName, s_aReplyModes[iAnswer]);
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

// UTF-8 sequence at pText (ECX) -> one UCS-2 unit in *pOut (ESI); returns the sequence length (1-3, or the lead-bit count)
// FUNCTION: 0x00220550 _BuddyUtf8Decode (k1s 20 -> MATCH: the 2-byte arm reads the lead byte from pText again.
// Earlier notes: convention matches (ecx text, esi out); the 2-byte arm's `mov eax, 2` sits before the ands and the zero-extend of c uses dx in the game, ax in ours; tried locals usLo/usHi, iLen set first, c copy for the lead-bit loop (fixed the convention); best score 20)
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

// FUNCTION: 0x002205E0 _BuddyUtf8ToAnsi (j1s 103 -> MATCH: the table walk is an inlined helper)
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

// FUNCTION: 0x00220760 _BuddyXmapAddr (static, register conv: eax = address, esi = scratch copy; returns the address
// to use). ea18e: pMap and pRule each read the global (the game keeps pMap in EDI and copies it to ECX), and the
// null test is an early return, so EBX is pushed after it (36 -> 21 -> MATCH)
static const BuddySockAddrT *BuddyXmapAddr(const BuddySockAddrT *pAddr, BuddySockAddrT *pCopy)
{
    const BuddyXmapT *pMap = (const BuddyXmapT *)g_iBuddyXmap;
    const BuddyXmapT *pRule = (const BuddyXmapT *)g_iBuddyXmap;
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

// an XNet result: < 0 -> the last error mapped to 0 / -2 / -5 / -6 / -7. (matching: expanded in BuddySockControl,
// called out of line by the others)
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

// FUNCTION: 0x002207E0 _BuddyXnetResult (static, register conv: eax = XNet result)
static int BuddyXnetResult(int iResult)
{
    return BuddyXnetMapResult(iResult);
}

// FUNCTION: 0x00220830 _BuddyClientFn220830 (the idle callback of the socket layer, argument = the head of the
// socket list: every socket's own callback when its period has passed; then the closed sockets are freed)
void BuddyClientFn220830(void *pArg)
{
    BuddySockT *pSock;
    BuddySockT *pFree;
    unsigned int uNow;

    uNow = NetTick();
    EaLock(0);
    for (pSock = *(BuddySockT **)pArg; pSock != 0; pSock = pSock->pNext)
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

// FUNCTION: 0x002209B0 _BuddySockClose (ea21e: 6 -> MATCH once the socket lists are file statics) (unlinks the node, shuts the socket down, recycles the node on the free chain)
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

// FUNCTION: 0x00220B90 _BuddySockSend (j1s 101 -> MATCH: the parameters pBuf / uLen themselves are changed, no locals)
// (sock, data, length, unused, optional destination + its length; protocol 254 UDP gets a 2-byte zero header)
int BuddySockSend(BuddySockT *pSock, const void *pBuf, unsigned int uLen, int iUnused, const BuddySockAddrT *pTo, int iToLen)
{
    BuddySockAddrT addrCopy;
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
        iSent = XnetSendTo(pSock->iSocket, pBuf, uLen, 0, BuddyXmapAddr(pTo, &addrCopy), iToLen);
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
static __forceinline int BuddySockRecvUdp(BuddySockT *pSock, void *pBuf, int iSize, unsigned char *pFrom, int *pFromLen)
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

// flag 0x20 exchanges the results 0 (would block) and -1 (nothing received)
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

// FUNCTION: 0x00220C70 _BuddySockRecv (k4s 24 -> MATCH: each arm has its own copy of the 0x20 tail, which VC merges
// after it has placed the pops)
// (sock, buffer, size, flags (0x20: report "would block" as 0), optional source address + length)
int BuddySockRecv(BuddySockT *pSock, void *pBuf, int iSize, unsigned int uFlags, unsigned char *pFrom, int *pFromLen)
{
    int iGot;

    if (pSock->iType == 2 && pSock->iProto == 0xFE)
    {
        return BuddyRecvNoBlock(BuddySockRecvUdp(pSock, pBuf, iSize, pFrom, pFromLen), uFlags);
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
typedef struct BuddySockaddrT
{
    short sa_family;
    char sa_data[14];
} BuddySockaddrT;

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

// FUNCTION: 0x00220DF0 _BuddySockControl
// (sock, selector, buffer, its length): 'bind' the local address, 'conn' / 'peer' the remote one, 'stat' the state
// of the connection (1 connected, 0 not); -7 without a socket, -1 for another selector
int BuddySockControl(BuddySockT *pSock, int iSelect, void *pBuf, int iLen)
{
    BuddyFdSetT except;
    BuddyFdSetT write;
    BuddyTimevalT timeout;
    BuddySockaddrT peer;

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

// FUNCTION: 0x00220F90 _BuddyXboxControl ('xmap' / 'xdns' settings)
int BuddyXboxControl(int iTag, int iA, int iB, int iC)     // the callers pass four arguments; the last one is not read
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

// FUNCTION: 0x00220FC0 _BuddyLookupResolve (the poll handler of a name lookup: 1 resolved, 0 busy, -1 failed)
int BuddyLookupResolve(BuddyLookupT *pLookup)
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

// FUNCTION: 0x00221020 _BuddyLookupFree (destructor of a name-lookup object: its XDK handles, then the block; stored at +0x0C by 0x221050)
void BuddyLookupFree(BuddyLookupT *pLookup)
{
    if (pLookup->pHandle != 0)
    {
        XNetDnsRelease(pLookup->pHandle);
    }
    XnetCloseEvent(pLookup->iTask);
    OnlineFree(pLookup);
}

// FUNCTION: 0x00221050 _BuddyLookupCreate (name or dotted quad, timeout ms -> lookup object; 0 for a negative timeout or a failed start)
// ea24e: the failed-start cleanup is the then-arm of `!= 0` with the final `return pLookup;` last: that return shares
// the parse's success tail, so the parse failure keeps its own tail with the stores after the pops (13 -> MATCH).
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

// accessor macros of DirtySock's generic `struct sockaddr` (BuddySockaddrT above)
// (ea21e: BuddyLocalIp 0x221290 matches only through these: the port's high byte stored explicitly after the memset,
// the address bytes written last to first, and the bytes read back as `(unsigned char)sa_data[n]`)
#define BUDDY_SOCKADDR_SET_PORT(pAddr, uPort) \
    ((pAddr)->sa_data[0] = (unsigned char)((uPort) >> 8), (pAddr)->sa_data[1] = (unsigned char)(uPort))
#define BUDDY_SOCKADDR_SET_ADDR(pAddr, uAddr) \
    ((pAddr)->sa_data[5] = (unsigned char)(uAddr), (pAddr)->sa_data[4] = (unsigned char)((uAddr) >> 8), \
     (pAddr)->sa_data[3] = (unsigned char)((uAddr) >> 16), (pAddr)->sa_data[2] = (unsigned char)((uAddr) >> 24))
#define BUDDY_SOCKADDR_GET_ADDR(pAddr) \
    ((((((unsigned int)(unsigned char)(pAddr)->sa_data[2] << 8) | (unsigned char)(pAddr)->sa_data[3]) << 8 \
      | (unsigned char)(pAddr)->sa_data[4]) << 8) | (unsigned char)(pAddr)->sa_data[5])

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
    EaCallbackRemove(BuddyClientFn220830, &g_pBuddySocks);
    EaNetSync();
    while (g_pBuddySocks != 0)
    {
        BuddySockClose(g_pBuddySocks);
    }
    EaNetStop();
    return XnetCleanup();
}

// FUNCTION: 0x00221290 _BuddyLocalIp (the console's own IPv4 address, host order, found by localizing 192.168.1.1:79; ea21e: written with DirtySock's sockaddr macros, 22 -> MATCH)
unsigned int BuddyLocalIp(void)
{
    BuddySockaddrT addrIn;
    BuddySockaddrT addrOut;

    memset(&addrIn, 0, sizeof(addrIn));
    addrIn.sa_family = 2;
    BUDDY_SOCKADDR_SET_PORT(&addrIn, 79);
    BUDDY_SOCKADDR_SET_ADDR(&addrIn, 0xC0A80101);
    memset(&addrOut, 0, sizeof(addrOut));
    BuddyAddrLocalize((BuddyInetAddrT *)&addrOut, 16, (const BuddyInetAddrT *)&addrIn, 16);
    return BUDDY_SOCKADDR_GET_ADDR(&addrOut);
}

}
