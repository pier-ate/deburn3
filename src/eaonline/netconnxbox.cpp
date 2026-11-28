// EA online SDK: NetConn, the Xbox network connection module (.text 0x214CD0-0x215A30, config/tu_split_eaonline.csv;
// ea3e: 0x214CD0-0x214FC0 are its static helpers).
// Non-/GL C compiled as C++ with C linkage (tools/srcsets.py; see src/eaonline/tagfield.cpp).
#include "eaonline/netconnxbox.h"

// CRT (0x243BD0 is strstr); declared here instead of <string.h> so the harness can stand strstr in
#include <string.h>   // memset: an intrinsic under /O2

extern "C" {

typedef struct NetConnIdleT
{
    NetConnIdleProcT *pProc;
    void *pData;
} NetConnIdleT;

#define NETCONN_IDLE_MAX 16

// .bss 0x41CD58 (the module state pointer sits just before it, at 0x41CD54)
static struct NetConnGlobalsT
{
    NetConnIdleT aIdle[NETCONN_IDLE_MAX];   // 0x41CD58 the idle callbacks
    unsigned char aMac[32];                 // 0x41CDD8 the adapter's MAC address and its hex digits
    unsigned int uIdleTime;                 // 0x41CDF8 next time NetConnIdle may run while connected
} g_NetConn;

typedef struct NetConnMacT { unsigned char aByte[6]; } NetConnMacT;
typedef struct NetConnXuidT { unsigned int aWord[3]; } NetConnXuidT;

// the connection state (the pointer lives at .bss 0x41CD54, the object is heap allocated: 0x7AC bytes)
typedef struct NetConnRefT
{
    char aUnk0000[8];
    int iField08;               // +0x008 set to -1 by NetConnStartup
    int iField0C;               // +0x00C set to 1 by NetConnStartup
    char aUnk0010[0x700];
    int hSock;                 // +0x710 socket handle, 0 when closed
    int iServ;                  // +0x714 'serv' status
    int iHost;                  // +0x718 argument of the 'host' status query
    char aUnk071C[4];
    int hBuffer;                // +0x720
    void *pBuffer;              // +0x724 freed by NetConnClose
    char aUnk0728[0xA];
    NetConnMacT mac;            // +0x732 'macx'
    char aUnk0738[0x14];
    NetConnXuidT xuid;          // +0x74C 'xuid' (12 bytes)
    unsigned int aXkid[2];      // +0x758 (8 bytes)
    char aUnk0760[0x10];
    int iOpen;                  // +0x770 cleared by NetConnClose
    unsigned int uFlags;        // +0x774 'type' flags
    int iConn;                  // +0x778 'star' / 'conn' status
    char aUnk077C[4];
    int iBpsUp;                 // +0x780 'bpsu'
    int iBpsDown;               // +0x784 'bpsd'
    int iTtrm;                  // +0x788 'mrtt'
    int aStat[6];               // +0x78C zeroed by NetConnXblQuery; [2] (+0x794) = the host address in network order
    unsigned char bHost;        // +0x7A4 'secu'
    unsigned char bConn;        // +0x7A5
    unsigned char bOnline;      // +0x7A6 'onln'
    char aUnk07A7[5];
} NetConnRefT;

// .bss 0x41CD54
static NetConnRefT *g_pNetConn;

typedef struct NetConnXnetParamsT     // XNetStartupParams (12 bytes)
{
    unsigned char cfgSizeOfStruct;
    unsigned char cfgFlags;             // 1 = XNET_STARTUP_BYPASS_SECURITY
    unsigned char aRest[10];
} NetConnXnetParamsT;

typedef struct NetConnWsaDataT { unsigned char aData[400]; } NetConnWsaDataT;   // WSADATA

// FUNCTION: 0x00214CD0 _NetConnXnetStart (static: plain /O2 passes the flag in ECX and pRef on the stack, ea3e; the
// parameter order (pRef, flag) is what NetConnStartup's code shows: arguments are evaluated right to left, so strstr
// runs before pRef is pushed and all three calls' argument pops merge into one `add esp, 0x10`)
static int NetConnXnetStart(NetConnRefT *pRef, int bNoSecure)
{
    NetConnXnetParamsT xnsp;
    NetConnWsaDataT wsad;

    memset(&xnsp, 0, sizeof(xnsp));
    xnsp.cfgSizeOfStruct = sizeof(xnsp);
    if (bNoSecure == 1)
    {
        xnsp.cfgFlags = 1;
        pRef->bHost = 0;
    }
    if (XNetStartup(&xnsp) != 0)
    {
        return 0x80004005;      // E_FAIL
    }
    return (WSAStartup(0x202, &wsad) != 0) ? 0x80004005 : 0;
}

// the XDK / CRT / SDK callees of the helpers below (named by address until their modules are decompiled)
int __stdcall XOnlineFn_31AAC6(int hBuffer, int *pStatus);                 // 0x31AAC6
unsigned char *__stdcall XOnlineFn_31AABB(void);                          // 0x31AABB (the signed-in user record)
int __stdcall XOnlineFn_31AA80(int hSock);                                 // 0x31AA80
int __stdcall XOnlineFn_31AAB0(int hSock);                                 // 0x31AAB0
void NetConnControl(unsigned int uSelect, int iValue, void *pBuf, int iBufSize);   // 0x220F90 (another module)
unsigned long strtoul(const char *pText, char **ppEnd, int iBase);       // 0x246111
int _stricmp(const char *pA, const char *pB);                             // 0x244C51

// ea9a note: the five helpers 0x214D40-0x214EF0 are static and their only callers are NetConnIdleProcDirty 0x214FC0 and
// NetConnConnect 0x2153B0 (not decompiled yet), so the real TU harness reports them `symbol not found`. FlagTag, TitleId,
// XblQuery and XblStatus MATCH when a scratch caller (same call shapes) references them; XblTag differs as noted.
// FUNCTION: 0x00214D40 _NetConnFlagTag (NONMATCHING unverified: matches only through the scratch caller build/ea9a/ncprobe; its callers 0x214FC0 / 0x2153B0 are not decompiled, so the harness drops the unused static) (static: plain /O2 passes the flags in EAX and pRef on the stack, ea3e)
// the connection tag for the adapter's link flags ('+isp' also marks the connection as ISP)
static unsigned int NetConnFlagTag(unsigned int uFlags, NetConnRefT *pRef)
{
    if (uFlags == 0)
    {
        return '~ini';
    }
    if (uFlags & 1)
    {
        return '-ini';
    }
    if (uFlags & 0x8000)
    {
        return '-trb';
    }
    if (uFlags & 0x60)
    {
        pRef->bConn = 1;
        return '+isp';
    }
    if (uFlags & 2)
    {
        return '~eth';
    }
    if (uFlags & 0x40)
    {
        return '~dns';
    }
    if (uFlags & 4)
    {
        return '~sta';
    }
    if (uFlags & 8)
    {
        return '~dhp';
    }
    return (uFlags & 0x10) ? 0x7E707070 : 0x3F3F2D3F;      // '~ppp' / "??-?" (a trigraph as a character constant)
}

// FUNCTION: 0x00214DB0 _NetConnTitleId (NONMATCHING unverified: matches only through the scratch caller build/ea9a/ncprobe; callers not decompiled) (static: the text arrives in ESI)
// a title id: "dev" / "prod" for the EA ids, else hex
static unsigned int NetConnTitleId(const char *pText)
{
    if (pText == 0)
    {
        return 0;
    }
    if (_stricmp(pText, "dev") == 0)
    {
        return 0x45410000;
    }
    if (_stricmp(pText, "prod") == 0)
    {
        return 0x45410004;
    }
    return strtoul(pText, 0, 16);
}

// FUNCTION: 0x00214E00 _NetConnXblQuery (NONMATCHING unverified: matches only through the scratch caller build/ea9a/ncprobe; callers not decompiled) (static: pRef arrives in ESI)
static int NetConnXblQuery(NetConnRefT *pRef)
{
    if (XOnlineFn_31AAC6(pRef->hBuffer, &pRef->iServ) != 0)
    {
        return -1;
    }
    memset(pRef->aStat, 0, sizeof(pRef->aStat));
    pRef->aStat[0] = 0;
    pRef->aStat[1] = 0;
    pRef->aStat[2] = SocketNtohl(pRef->iHost);
    NetConnControl('xmap', 0, pRef->aStat, 0);
    NetConnControl('xdns', 0x7F000001, 0, 0);
    return 0;
}

// FUNCTION: 0x00214E80 _NetConnXblStatus (NONMATCHING unverified: matches only through the scratch caller build/ea9a/ncprobe; callers not decompiled) (static: pRef arrives in ESI)
// the Xbox Live sign-in state as a tag; the first time it is signed in the xuid is copied into pRef
static unsigned int NetConnXblStatus(NetConnRefT *pRef)
{
    unsigned char *pUser;
    int iStatus;

    pUser = XOnlineFn_31AABB();
    if (pUser == 0)
    {
        return '-act';
    }
    iStatus = *(int *)(pUser + 0x6C);
    if (iStatus == 0x1512F0)
    {
        if (pRef->aUnk07A7[0] == 1)
        {
            goto signedIn;
        }
        pRef->aUnk07A7[0] = 1;
        return '-msg';
    }
    if (iStatus == 0)
    {
signedIn:
        pRef->xuid = *(NetConnXuidT *)pUser;
        pRef->bOnline = 1;
        return '+xbl';
    }
    return (iStatus == 0x80151200) ? '-act' : '-xbl';
}

// FUNCTION: 0x00214EF0 _NetConnXblTag (NONMATCHING the game keeps the FIRST `return '-svc'` (plug check) and jumps back to it from the later ones, ours keeps the last (+4 bytes); everything else agrees; tried: nothing else; best score 18 in the scratch caller build/ea9a/ncprobe.nogl.cpp) (static: pRef arrives in EAX)
static unsigned int NetConnXblTag(NetConnRefT *pRef)
{
    unsigned int uTag;
    int iResult;

    if (pRef->hSock == 0)
    {
        return 0;
    }
    if ((NetConnPlugStatus() & 1) == 0)
    {
        return '-svc';
    }
    iResult = XOnlineFn_31AA80(pRef->hSock);
    if (iResult == 0)
    {
        return '~xbl';
    }
    if (iResult == 0x1510F0)
    {
        uTag = NetConnXblStatus(pRef);
        if (uTag != '+xbl')
        {
            return uTag;
        }
        if (pRef->bHost == 1)
        {
            if (NetConnXblQuery(pRef) < 0)
            {
                return '-svc';
            }
        }
        return '+xbl';
    }
    iResult = XOnlineFn_31AAB0(pRef->hSock);
    if (iResult == 0x80151001)
    {
        return '-svc';
    }
    if (iResult == 0x80151004)
    {
        return '-lst';
    }
    if (iResult == 0x80151006)
    {
        return '-inv';
    }
    if (iResult == 0x80151003)
    {
        return '-bsy';
    }
    if (iResult == 0x80151002)
    {
        return '-upd';
    }
    return (iResult == 0x80151005) ? '-dup' : '-xbl';
}

// FUNCTION: 0x002151D0 _NetConnStartup
int NetConnStartup(const char *pParams)
{
    NetConnRefT *pRef = g_pNetConn;

    if (pParams == 0)
    {
        pParams = "";
    }
    if (strstr(pParams, "-coop") != 0)
    {
        pParams = "-nosecure";
    }
    if (pRef != 0)
    {
        return -1;
    }
    pRef = (NetConnRefT *)DirtyMemAlloc(sizeof(NetConnRefT));
    if (pRef == 0)
    {
        return -2;
    }
    memset(pRef, 0, sizeof(NetConnRefT));
    SocketCreate(2);
    pRef->bHost = 1;
    if (NetConnXnetStart(pRef, strstr(pParams, "-nosecure") != 0) != 0)
    {
        return -3;
    }
    XNetStartupEx(0);
    pRef->iOpen = 1;
    pRef->iField08 = -1;
    pRef->iField0C = 1;
    NetConnIdleAdd(NetConnIdleProcDirty, pRef);
    g_pNetConn = pRef;
    return 0;
}

// FUNCTION: 0x00215530 _NetConnClose
int NetConnClose(void)
{
    NetConnRefT *pRef = g_pNetConn;

    if (pRef->hSock != 0)
    {
        XOnlineTaskClose(pRef->hSock);
        pRef->hSock = 0;
    }
    if (pRef->pBuffer != 0)
    {
        XNetDnsRelease(pRef->pBuffer);
        pRef->pBuffer = 0;
    }
    g_pNetConn->iOpen = 0;
    return 0;
}

// FUNCTION: 0x002155A0 _NetConnStatus
int NetConnStatus(unsigned int uSelect, void *pBuf, int iBufSize)
{
    NetConnRefT *pRef;
    unsigned int uSize = (unsigned int)iBufSize;

    if (uSelect == 'open')
    {
        return g_pNetConn != 0;
    }
    pRef = g_pNetConn;
    if (pRef == 0)
    {
        return -1;
    }
    if (uSelect == 'onln')
    {
        return pRef->bOnline == 1;
    }
    if ((uSelect == 'star') || (uSelect == 'conn'))
    {
        return pRef->iConn;
    }
    if (uSelect == 'addr')
    {
        return NetConnAddrStatus();
    }
    if (uSelect == 'host')
    {
        if ((pRef->bOnline == 0) || (pRef->bHost == 0))
        {
            return 0;
        }
        return SocketNtohl(pRef->iHost);
    }
    if (uSelect == 'xuid')
    {
        if ((pBuf == 0) || (uSize < 12))
        {
            return -1;
        }
        *(NetConnXuidT *)pBuf = pRef->xuid;
        return 0;
    }
    if (uSelect == 'xkid')
    {
        if ((pBuf == 0) || (uSize < 8))
        {
            return -1;
        }
        ((unsigned int *)pBuf)[0] = pRef->aXkid[0];
        ((unsigned int *)pBuf)[1] = pRef->aXkid[1];
        return 0;
    }
    if (uSelect == 'macx')
    {
        if ((pRef->bConn != 1) || (pBuf == 0) || (uSize < 6))
        {
            return 0;
        }
        *(NetConnMacT *)pBuf = pRef->mac;
        return 1;
    }
    if (uSelect == 'bbnd')
    {
        return 1;
    }
    if (uSelect == 'bpsd')
    {
        return pRef->iBpsDown;
    }
    if (uSelect == 'bpsu')
    {
        return pRef->iBpsUp;
    }
    if (uSelect == 'mrtt')
    {
        return pRef->iTtrm;
    }
    if (uSelect == 'secu')
    {
        return pRef->bHost;
    }
    if (uSelect == 'serv')
    {
        if ((pRef->bOnline == 0) || (pRef->bHost == 0))
        {
            return 0;
        }
        return pRef->iServ;
    }
    if (uSelect == 'type')
    {
        int iType = -1;

        if (pRef->bConn == 1)
        {
            iType = 0;
            if (pRef->uFlags & 2)
            {
                iType = 4;
            }
            if (pRef->uFlags & 0x10)
            {
                iType |= 0x10;
            }
        }
        return iType;
    }
    if (uSelect == 'plug')
    {
        return NetConnPlugStatus() & 1;
    }
    return -1;
}

// FUNCTION: 0x00215790 _NetConnShutdown
int NetConnShutdown(unsigned int uFlags)
{
    NetConnIdleDel(NetConnIdleProcDirty, g_pNetConn);
    NetConnIdleReset();
    if ((uFlags & 2) == 0)
    {
        NetConnClose();
        XNetCleanup();
        XNetSockCleanup();
        SocketDestroy();
    }
    OnlineFree(g_pNetConn);
    g_pNetConn = 0;
    return 0;
}

// FUNCTION: 0x00215910 _NetConnIdleAdd
int NetConnIdleAdd(NetConnIdleProcT *pProc, void *pData)
{
    int iIdle;

    for (iIdle = 0; iIdle < NETCONN_IDLE_MAX; ++iIdle)
    {
        if ((g_NetConn.aIdle[iIdle].pProc == pProc) && (g_NetConn.aIdle[iIdle].pData == pData))
        {
            return -1;
        }
        if (g_NetConn.aIdle[iIdle].pProc == 0)
        {
            g_NetConn.aIdle[iIdle].pData = pData;
            g_NetConn.aIdle[iIdle].pProc = pProc;
            return 0;
        }
    }
    return -2;
}

// FUNCTION: 0x00215960 _NetConnIdleDel
int NetConnIdleDel(NetConnIdleProcT *pProc, void *pData)
{
    int iIdle;

    for (iIdle = 0; iIdle < NETCONN_IDLE_MAX; ++iIdle)
    {
        if ((g_NetConn.aIdle[iIdle].pProc == pProc) && (g_NetConn.aIdle[iIdle].pData == pData))
        {
            g_NetConn.aIdle[iIdle].pProc = 0;
            g_NetConn.aIdle[iIdle].pData = 0;
            return 0;
        }
    }
    return -1;
}

// FUNCTION: 0x002159B0 _NetConnIdle
void NetConnIdle(void)
{
    int iIdle;

    if (NetConnStatus('open', 0, 0) != 0)
    {
        if (NetConnElapsed() < g_NetConn.uIdleTime)
        {
            return;
        }
        g_NetConn.uIdleTime = NetConnElapsed() + 5;
    }
    for (iIdle = 0; iIdle < NETCONN_IDLE_MAX; ++iIdle)
    {
        if (g_NetConn.aIdle[iIdle].pProc != 0)
        {
            g_NetConn.aIdle[iIdle].pProc(g_NetConn.aIdle[iIdle].pData, NetConnElapsed());
        }
    }
}

// FUNCTION: 0x00215A10 _NetConnIdleReset
void NetConnIdleReset(void)
{
    int iIdle;

    for (iIdle = 0; iIdle < NETCONN_IDLE_MAX; ++iIdle)
    {
        if (g_NetConn.aIdle[iIdle].pProc != 0)
        {
            g_NetConn.aIdle[iIdle].pProc = 0;
            g_NetConn.aIdle[iIdle].pData = 0;
        }
    }
}

}
