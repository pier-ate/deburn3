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
    char aUnk078C[0x18];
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
    DirtyNetInit(2);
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
        XNetCloseSocket(pRef->hSock);
        pRef->hSock = 0;
    }
    if (pRef->pBuffer != 0)
    {
        XNetFreeBuffer(pRef->pBuffer);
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
        return NetConnHostStatus(pRef->iHost);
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
        DirtyNetShutdown();
    }
    DirtyMemFree(g_pNetConn);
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
