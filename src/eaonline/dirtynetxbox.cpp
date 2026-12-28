// EA online SDK: DirtyNetXbox finds the network address of another Xbox (the helpers for address texts are in
// dirtynet.cpp). C code, compiled without /GL (see tagfield.cpp).
#include "eaonline/dirtynetxbox.h"
#include <string.h>   // memset / memcmp: intrinsics under /O2

extern "C" {

// .rdata 0x36FFEC, no NUL. Nothing in the game reads it: a function that did was dropped by the linker. It is this
// object's, dirtynet.cpp's or netconnxbox.cpp's (behind tagfield.cpp's literals, in front of netconnxbox.cpp's).
extern const char g_acXnHexDigits[16];
const char g_acXnHexDigits[16] = { '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'a', 'b', 'c', 'd', 'e', 'f' };

unsigned int g_auXnSessionId[2];     // 0x41CD38 (the id of the session whose key was registered last, an XNKID)

int __stdcall XOnlineTaskClose(void *pTask);                              // XDK 0x31AA8B
void __stdcall XNetUnregisterKey(void *pAddr);                              // XDK 0x3392B4 (stdcall, one argument)
void OnlineFree(void *pMem);                                            // 0x1FEDC0 (CRT free)
void *DirtyMemAlloc(int iSize);                                         // 0x1B9070
int BuddyHexParse(__int64 *pValue, unsigned int uLength, const unsigned char *pText);   // 0x2206A0 (buddyclient.cpp)

typedef struct XnKidT { unsigned char ab[8]; } XnKidT;         // XNKID (8 bytes; must be bytes, as in the XDK)
typedef struct XnKeyT { unsigned int auWord[4]; } XnKeyT;      // XNKEY (16 bytes)
typedef struct XnAddrT { unsigned char aByte[0x24]; } XnAddrT; // XNADDR (36 bytes)
typedef struct OnlineXuidT { unsigned int auWord[3]; } OnlineXuidT;   // XUID: 8 bytes id, flags; passed by value

// the search for the address of another player's Xbox. It takes the session's key, which comes from the player who holds
// the session, and then the wanted player's XNADDR
typedef struct SocketLookupT
{
    char aUnk00[0x18];          // +0x00 up to xnKey: what Xbox Live answers about a user
    XnAddrT xnAddr;             // +0x18
    XnKidT xnKid;               // +0x3C
    XnKeyT xnKey;               // +0x44
    void *pTask;                // +0x54 the running task of XOnlineGetUserSession, 0 when none
    int iPending;               // +0x58 a lookup is running
    XnAddrT xnAddrOut;          // +0x5C our own address, when we hold the session
    OnlineXuidT holder;         // +0x80 the player who holds the session
    XnKidT xnKidOut;            // +0x8C the session's id
    XnKeyT xnKeyOut;            // +0x94 the session's key
    OnlineXuidT target;         // +0xA4 the wanted player
    OnlineXuidT self;           // +0xB0 the player at this console (NetConnStatus 'xuid')
    int iPort;                  // +0xBC
    unsigned char bResolved;    // +0xC0 the session's id and key are known
    char aUnkC1[3];
} SocketLookupT;                // 0xC4 bytes

int __stdcall XOnlineTaskContinue(int hTask);                           // XDK 0x31AA80
int __stdcall XOnlineGetUserSession(int iA, OnlineXuidT user, int iB, void *pTask, void *pLookup);   // XDK 0x31AB16
int __stdcall XOnlineGetSession(XnAddrT *pAddr, XnKidT *pKid, XnKeyT *pKey);   // XDK 0x31AB0B
int __stdcall XNetRegisterKey(XnKidT *pKid, XnKeyT *pKey);                // XDK 0x3392A9 (register the key)
int __stdcall XNetXnAddrToInAddr(XnAddrT *pAddr, XnKidT *pKid, unsigned int *pInAddr);   // XDK 0x3392BF
int NetConnStatus(unsigned int uSelect, void *pBuf, int iBufSize);      // 0x2155A0

// FUNCTION: 0x002147A0 _SocketLookupNew
// an object for lookups in the session held by the player pText ("$" and hex digits); nothing is asked yet. The key of the
// session before is given back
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
    if (memcmp(g_auXnSessionId, auZero, sizeof(auZero)) != 0)
    {
        XNetUnregisterKey(g_auXnSessionId);
        memset(g_auXnSessionId, 0, sizeof(g_auXnSessionId));
    }
    BuddyHexParse((__int64 *)&pLookup->holder, 8, (const unsigned char *)pText);
    return pLookup;
}

// FUNCTION: 0x00214820 _SocketLookupFree
void SocketLookupFree(SocketLookupT *pLookup)
{
    if (pLookup->pTask != 0)
    {
        XOnlineTaskClose(pLookup->pTask);
    }
    OnlineFree(pLookup);
}

// FUNCTION: 0x00214840 _SocketLookupStart
// starts the lookup of the player pEntry ("$" and hex digits); iPort only comes back from the poll. As long as the session's
// key isn't known, the player who holds the session is asked for first; when that is ourselves, we have it
void SocketLookupStart(SocketLookupT *pLookup, int iPort, const char *pEntry)
{
    const OnlineXuidT *pUser;
    OnlineXuidT *pStatus;

    if (pLookup->iPending != 0)
    {
        return;
    }
    BuddyHexParse((__int64 *)&pLookup->target, 8, (const unsigned char *)pEntry);
    pLookup->iPort = iPort;
    pStatus = &pLookup->self;
    NetConnStatus('xuid', pStatus, sizeof(pLookup->self));
    if (!pLookup->bResolved)
    {
        if ((pStatus->auWord[0] == pLookup->holder.auWord[0]) && (pStatus->auWord[1] == pLookup->holder.auWord[1]))
        {
            XOnlineGetSession(&pLookup->xnAddrOut, &pLookup->xnKidOut, &pLookup->xnKeyOut);
            pLookup->bResolved = 1;
        }
    }
    if (pLookup->bResolved)
    {
        pUser = &pLookup->target;
    }
    else
    {
        pUser = &pLookup->holder;
    }
    if (XOnlineGetUserSession(0, *pUser, 0, &pLookup->pTask, pLookup) == 0)
    {
        pLookup->iPending = 1;
    }
}

// FUNCTION: 0x00214910 _SocketLookupPoll
// 1 when the lookup ended (*pAddr = the address with its first byte highest, *pPort = the start's iPort; *pAddr 0 = the
// second question could not be sent), else 0. A task that fails reads as "not yet" (0x1500F0 = XONLINETASK_S_SUCCESS)
int SocketLookupPoll(SocketLookupT *pLookup, unsigned int *pAddr, int *pPort)
{
    unsigned int uInAddr;
    XnKidT *pKid;

    if (XOnlineTaskContinue((int)pLookup->pTask) != 0x1500F0)
    {
        return 0;
    }
    // that was the player who holds the session: register its key and ask for the wanted player
    if (!pLookup->bResolved)
    {
        pLookup->xnKidOut = pLookup->xnKid;
        pKid = &pLookup->xnKidOut;
        pLookup->xnKeyOut = pLookup->xnKey;
        XNetRegisterKey(pKid, &pLookup->xnKeyOut);
        *(XnKidT *)g_auXnSessionId = *pKid;
        if (XOnlineGetUserSession(0, pLookup->target, 0, &pLookup->pTask, pLookup) != 0)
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
    if (pPort != 0)
    {
        *pPort = pLookup->iPort;
    }
    pLookup->iPending = 0;
    return 1;
}

}
