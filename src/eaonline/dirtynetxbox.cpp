// EA online SDK: DirtyNetXbox, socket address helpers (.text 0x2147A0-0x214CD0, config/tu_split_eaonline.csv ea3).
// Non-/GL C compiled as C++ with C linkage (tools/srcsets.py).
#include "eaonline/dirtynetxbox.h"
#include <string.h>   // memset / memcmp: intrinsics under /O2

extern "C" {

// sockaddr_in shaped (the address bytes sit at +4)
typedef struct SockAddrT
{
    unsigned short uFamily;     // +0x00
    unsigned short uPort;       // +0x02
    unsigned char aAddr[4];     // +0x04
    char aZero[8];              // +0x08
} SockAddrT;

char *SocketAddrToText(SockAddrT *pAddr, char *pText, int iLen);        // 0x214AB0 ("a.b.c.d")
int SocketTextToAddr(SockAddrT *pAddr, const char *pText);              // 0x214A30

char g_acInAddrText[20]; // 0x41CD40
unsigned int g_auXnLast[2];     // 0x41CD38 (the XNet address the last lookup object registered)

int __stdcall XOnlineTaskClose(void *pXnDns);                             // XDK 0x31AA8B
void __stdcall XNetFn_3392B4(void *pAddr);                              // XDK 0x3392B4 (stdcall, one argument)
void OnlineFree(void *pMem);                                            // 0x1FEDC0 (CRT free)
void *DirtyMemAlloc(int iSize);                                         // 0x1B9070
void SocketFn_2206A0(void *pDst, int iSize, int iValue);                // 0x2206A0 (another module)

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
    OnlineUserT user;           // +0x80 filled by SocketFn_2206A0 (8 bytes)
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
int __stdcall XNetFn_31AB0B(XnAddrT *pAddr, XnKidT *pKid, XnKeyT *pKey);   // XDK 0x31AB0B
int __stdcall XNetFn_3392A9(XnKidT *pKid, XnKeyT *pKey);                // XDK 0x3392A9 (register the key)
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
        XNetFn_3392B4(g_auXnLast);
        memset(g_auXnLast, 0, sizeof(g_auXnLast));
    }
    SocketFn_2206A0(&pLookup->user, 8, (int)pText);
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
    SocketFn_2206A0(&pLookup->userText, 8, (int)pEntry);
    pLookup->iDoneArg = iDoneArg;
    pStatus = &pLookup->userStatus;
    NetConnStatus('xuid', pStatus, sizeof(pLookup->userStatus));
    if (!pLookup->bResolved)
    {
        if ((pStatus->auWord[0] == pLookup->user.auWord[0]) && (pStatus->auWord[1] == pLookup->user.auWord[1]))
        {
            XNetFn_31AB0B(&pLookup->xnAddrOut, &pLookup->xnKidOut, &pLookup->xnKeyOut);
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
        XNetFn_3392A9(pKid, &pLookup->xnKeyOut);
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

// The decimal digits at pText into *pByte; returns the first character after them. Through the byte's address the
// index in SocketTextToAddr stays an index, as in the game.
static __forceinline const char *SocketParseByte(unsigned char *pByte, const char *pText)
{
    *pByte = 0;
    while ((*pText >= '0') && (*pText <= '9'))
    {
        *pByte = (unsigned char)((*pByte * 10) + (*pText & 15));
        pText++;
    }
    return pText;
}

// FUNCTION: 0x00214A30 _SocketTextToAddr (k1s 73 -> MATCH: the digit loop as an inlined helper that takes the byte's
// address. Earlier notes: the game indexes `[esi+ebp+4]` with i in ESI and pAddr in EBP and keeps the zero in dl; ours strength-reduces to a running pointer; tried: for and do-while loops; best score 73)
// "a.b.c.d" into the four address bytes; 0, or -1 (address cleared) when the text is not four numbers
int SocketTextToAddr(SockAddrT *pAddr, const char *pText)
{
    int i;

    i = 0;
    do
    {
        pText = SocketParseByte(&pAddr->aAddr[i], pText);
        if (*pText != ((i >= 3) ? 0 : '.'))
        {
            pAddr->aAddr[1] = 0;
            pAddr->aAddr[0] = 0;
            pAddr->aAddr[3] = 0;
            pAddr->aAddr[2] = 0;
            return -1;
        }
        i++;
        pText++;
    } while (i < 4);
    return 0;
}

// the decimal digits of one address byte, no leading zeros
#define SOCKET_BYTE_TEXT(pOut, uByte)       \
    if ((uByte) > 99)                       \
    {                                       \
        *(pOut)++ = (char)(((uByte) / 100) + '0'); \
        (uByte) %= 100;                     \
        *(pOut)++ = (char)(((uByte) / 10) + '0'); \
        (uByte) %= 10;                      \
    }                                     \
    if ((uByte) > 9)                        \
    {                                       \
        *(pOut)++ = (char)(((uByte) / 10) + '0'); \
        (uByte) %= 10;                      \
    }                                       \
    *(pOut)++ = (char)((uByte) + '0');

// FUNCTION: 0x00214AB0 _SocketAddrToText (k1s 136 -> MATCH: a byte over 99 writes its tens digit in the same arm; ours
// left a zero tens digit out ("10.105.0.1" as "10.15.0.1"). Earlier notes, wrong: the game divides with `mov ecx,100; cdq; idiv ecx` and reuses the remainder in edx (a divisor that is not folded to a multiply), ours uses the multiply-by-reciprocal; tried: `#pragma optimize("s")` (198, worse); suspect: variable divisors / a /Os-style helper; best score 136)
// "a.b.c.d" into pText (needs 16 characters); returns pText
char *SocketAddrToText(SockAddrT *pAddr, char *pText, int iLen)
{
    char *pOut = pText;
    int iByte;

    if (iLen <= 0)
    {
        return 0;
    }
    if (iLen < 16)
    {
        *pText = '\0';
        return 0;
    }
    iByte = pAddr->aAddr[0];
    SOCKET_BYTE_TEXT(pOut, iByte)
    *pOut++ = '.';
    iByte = pAddr->aAddr[1];
    SOCKET_BYTE_TEXT(pOut, iByte)
    *pOut++ = '.';
    iByte = pAddr->aAddr[2];
    SOCKET_BYTE_TEXT(pOut, iByte)
    *pOut++ = '.';
    iByte = pAddr->aAddr[3];
    SOCKET_BYTE_TEXT(pOut, iByte)
    *pOut = '\0';
    return pText;
}

// FUNCTION: 0x00214BF0 _SocketHtonl
// the mirror of SocketNtohl: the word stored into a byte array and read back byte by byte (ea16e: every shift /
// mask expression of the value itself scored 25-31; the array gives the game's `mov ch, al` and the reload)
unsigned int SocketHtonl(unsigned int uAddr)
{
    unsigned char aByte[4];

    *(unsigned int *)aByte = uAddr;
    return (((((aByte[0] << 8) | aByte[1]) << 8) | aByte[2]) << 8) | aByte[3];
}

// FUNCTION: 0x00214C20 _SocketNtohl
unsigned int SocketNtohl(unsigned int uAddr)
{
    unsigned char aByte[4];

    aByte[3] = (unsigned char)uAddr;
    uAddr >>= 8;
    aByte[2] = (unsigned char)uAddr;
    uAddr >>= 8;
    aByte[1] = (unsigned char)uAddr;
    uAddr >>= 8;
    aByte[0] = (unsigned char)uAddr;
    return *(unsigned int *)aByte;
}

// FUNCTION: 0x00214C50 _SocketInAddrGetText
const char *SocketInAddrGetText(unsigned int uAddr)
{
    SockAddrT sa;

    sa.aAddr[3] = (unsigned char)uAddr;
    uAddr >>= 8;
    sa.aAddr[2] = (unsigned char)uAddr;
    uAddr >>= 8;
    sa.aAddr[1] = (unsigned char)uAddr;
    uAddr >>= 8;
    sa.aAddr[0] = (unsigned char)uAddr;
    SocketAddrToText(&sa, g_acInAddrText, sizeof(g_acInAddrText));
    return g_acInAddrText;
}

// FUNCTION: 0x00214C90 _SocketInTextGetAddr
unsigned int SocketInTextGetAddr(const char *pText)
{
    SockAddrT sa;

    SocketTextToAddr(&sa, pText);
    return ((unsigned int)sa.aAddr[0] << 24) | ((unsigned int)sa.aAddr[1] << 16) | ((unsigned int)sa.aAddr[2] << 8) | sa.aAddr[3];
}

}
