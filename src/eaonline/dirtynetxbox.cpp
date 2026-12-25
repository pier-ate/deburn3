// EA online SDK: DirtyNetXbox, the XNet address lookup of a peer (.text 0x2147A0-0x214A30, config/tu_split_eaonline.csv
// ea3; the address text helpers behind it are dirtynet.cpp, p4x).
// Non-/GL C compiled as C++ with C linkage (tools/srcsets.py).
#include "eaonline/dirtynetxbox.h"
#include <string.h>   // memset / memcmp: intrinsics under /O2

extern "C" {

// (p4x) .rdata 0x36FFEC, no NUL. Nothing in the game reads it: a function that did was dropped by the linker. It is this
// object's, dirtynet.cpp's or netconnxbox.cpp's (behind tagfield.cpp's literals, in front of netconnxbox.cpp's).
extern const char g_acXnHexDigits[16];
const char g_acXnHexDigits[16] = { '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'a', 'b', 'c', 'd', 'e', 'f' };

unsigned int g_auXnLast[2];     // 0x41CD38 (the XNet address the last lookup object registered)

int __stdcall XOnlineTaskClose(void *pXnDns);                             // XDK 0x31AA8B
void __stdcall XNetUnregisterKey(void *pAddr);                              // XDK 0x3392B4 (stdcall, one argument)
void OnlineFree(void *pMem);                                            // 0x1FEDC0 (CRT free)
void *DirtyMemAlloc(int iSize);                                         // 0x1B9070
int BuddyHexParse(__int64 *pValue, unsigned int uLength, const unsigned char *pText);   // 0x2206A0 (buddyclient.cpp)

typedef struct XnKidT { unsigned char ab[8]; } XnKidT;         // XNKID (8 bytes; the XDK's BYTE ab[8]: ea22e)
typedef struct XnKeyT { unsigned int auWord[4]; } XnKeyT;      // XNKEY (16 bytes)
typedef struct XnAddrT { unsigned char aByte[0x24]; } XnAddrT; // XNADDR (36 bytes)
typedef struct OnlineUserT { unsigned int auWord[3]; } OnlineUserT;   // 12 bytes, passed by value

typedef struct SocketLookupT
{
    char aUnk00[0x18];
    XnAddrT xnAddr;             // +0x18
    XnKidT xnKid;               // +0x3C
    XnKeyT xnKey;               // +0x44
    void *pXnDns;               // +0x54 XNetDnsLookup result, 0 when none
    int iPending;               // +0x58 a lookup is running
    XnAddrT xnAddrOut;          // +0x5C
    OnlineUserT user;           // +0x80 filled by BuddyHexParse (8 bytes)
    XnKidT xnKidOut;            // +0x8C
    XnKeyT xnKeyOut;            // +0x94
    OnlineUserT userText;       // +0xA4 parsed from the entry text
    OnlineUserT userStatus;     // +0xB0 NetConnStatus('xuid')
    int iDoneArg;               // +0xBC
    unsigned char bResolved;    // +0xC0
    char aUnkC1[3];
} SocketLookupT;                // 0xC4 bytes

int __stdcall XOnlineTaskContinue(int hTask);                           // XDK 0x31AA80
int __stdcall XOnlineGetUserSession(int iA, OnlineUserT user, int iB, void *pTask, void *pLookup);   // XDK 0x31AB16
int __stdcall XOnlineGetSession(XnAddrT *pAddr, XnKidT *pKid, XnKeyT *pKey);   // XDK 0x31AB0B
int __stdcall XNetRegisterKey(XnKidT *pKid, XnKeyT *pKey);                // XDK 0x3392A9 (register the key)
int __stdcall XNetXnAddrToInAddr(XnAddrT *pAddr, XnKidT *pKid, unsigned int *pInAddr);   // XDK 0x3392BF
int NetConnStatus(unsigned int uSelect, void *pBuf, int iBufSize);      // 0x2155A0

// FUNCTION: 0x002147A0 _SocketLookupNew (k1s 25 -> MATCH, behaviour bug: the slot pushed last is the function's parameter, the peer's
// entry text, not auZero[1]; ours parsed address 0. auZero cleared with memset)
SocketLookupT *SocketLookupNew(const char *pText)
{
    SocketLookupT *pLookup;
    unsigned int auZero[2];

    pLookup = (SocketLookupT *)DirtyMemAlloc(sizeof(SocketLookupT));
    if (pLookup == 0)
    {
        return 0;
    }
    memset(pLookup, 0, sizeof(SocketLookupT));
    memset(auZero, 0, sizeof(auZero));
    if (memcmp(g_auXnLast, auZero, sizeof(auZero)) != 0)
    {
        XNetUnregisterKey(g_auXnLast);
        memset(g_auXnLast, 0, sizeof(g_auXnLast));
    }
    BuddyHexParse((__int64 *)&pLookup->user, 8, (const unsigned char *)pText);
    return pLookup;
}

// FUNCTION: 0x00214820 _SocketLookupFree
void SocketLookupFree(SocketLookupT *pLookup)
{
    if (pLookup->pXnDns != 0)
    {
        XOnlineTaskClose(pLookup->pXnDns);
    }
    OnlineFree(pLookup);
}

// FUNCTION: 0x00214840 _SocketLookupStart
// starts the session lookup of the user named by pEntry (8 hex digits), iDoneArg is returned by the poll
void SocketLookupStart(SocketLookupT *pLookup, int iDoneArg, const char *pEntry)
{
    const OnlineUserT *pUser;
    OnlineUserT *pStatus;

    if (pLookup->iPending != 0)
    {
        return;
    }
    BuddyHexParse((__int64 *)&pLookup->userText, 8, (const unsigned char *)pEntry);
    pLookup->iDoneArg = iDoneArg;
    pStatus = &pLookup->userStatus;
    NetConnStatus('xuid', pStatus, sizeof(pLookup->userStatus));
    if (!pLookup->bResolved)
    {
        if ((pStatus->auWord[0] == pLookup->user.auWord[0]) && (pStatus->auWord[1] == pLookup->user.auWord[1]))
        {
            XOnlineGetSession(&pLookup->xnAddrOut, &pLookup->xnKidOut, &pLookup->xnKeyOut);
            pLookup->bResolved = 1;
        }
    }
    if (pLookup->bResolved)
    {
        pUser = &pLookup->userText;
    }
    else
    {
        pUser = &pLookup->user;
    }
    if (XOnlineGetUserSession(0, *pUser, 0, &pLookup->pXnDns, pLookup) == 0)
    {
        pLookup->iPending = 1;
    }
}

// FUNCTION: 0x00214910 _SocketLookupPoll
// (ea22e: the XNKID is the XDK's byte-array struct; its 8-byte struct copy gives the game's direct first store and
// `[edi+4]` second store, a two-int struct or word copies do not)
// 1 when the lookup ended (*pAddr = resolved address in network order, *pDoneArg = the start's iDoneArg), else 0
int SocketLookupPoll(SocketLookupT *pLookup, unsigned int *pAddr, int *pDoneArg)
{
    unsigned int uInAddr;
    XnKidT *pKid;

    if (XOnlineTaskContinue((int)pLookup->pXnDns) != 0x1500F0)
    {
        return 0;
    }
    if (!pLookup->bResolved)
    {
        pLookup->xnKidOut = pLookup->xnKid;
        pKid = &pLookup->xnKidOut;
        pLookup->xnKeyOut = pLookup->xnKey;
        XNetRegisterKey(pKid, &pLookup->xnKeyOut);
        *(XnKidT *)g_auXnLast = *pKid;
        if (XOnlineGetUserSession(0, pLookup->userText, 0, &pLookup->pXnDns, pLookup) != 0)
        {
            *pAddr = 0;
            pLookup->iPending = 0;
            return 1;
        }
        pLookup->bResolved = 1;
        return 0;
    }
    XNetXnAddrToInAddr(&pLookup->xnAddr, &pLookup->xnKidOut, &uInAddr);
    *pAddr = SocketHtonl(uInAddr);
    if (pDoneArg != 0)
    {
        *pDoneArg = pLookup->iDoneArg;
    }
    pLookup->iPending = 0;
    return 1;
}

}
