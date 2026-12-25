// EA online SDK: NetConn's idle callbacks and the machine id (.text 0x2157E0-0x215A30, config/tu_split_eaonline.csv).
// Non-/GL C compiled as C++ with C linkage (tools/srcsets.py). (p4x) An object of its own: a function that calls one
// further down in its file is written behind it, and NetConnStartup 0x2151D0 and NetConnShutdown 0x215790
// (netconnxbox.cpp), which call NetConnIdleAdd and NetConnIdleReset, stand in front of these.
#include "eaonline/netconnxbox.h"

extern "C" {

typedef struct NetConnIdleT
{
    NetConnIdleProcT *pProc;
    void *pData;
} NetConnIdleT;

#define NETCONN_IDLE_MAX 16

// .bss 0x41CD58
static struct NetConnGlobalsT
{
    NetConnIdleT aIdle[NETCONN_IDLE_MAX];   // 0x41CD58 the idle callbacks
    unsigned char aMac[16];                 // 0x41CDD8 the adapter's MAC address ('macx')
    char aMachineId[16];                    // 0x41CDE8 LobbyGetMachineId's text: '$' and the 12 hex digits
    unsigned int uIdleTime;                 // 0x41CDF8 next time NetConnIdle may run while connected
} g_NetConn;

// FUNCTION: 0x002157E0 _LobbyGetMachineId
// "$" and the adapter's MAC address in 12 hex digits, built on first use
const char *LobbyGetMachineId(void)
{
    // (p4x) 0x370010, 16 characters and no NUL: the "PING" behind them is lobbyapi.cpp's first string
    static const char aDigit[16] =
    {
        '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'a', 'b', 'c', 'd', 'e', 'f'
    };

    if (g_NetConn.aMachineId[0] == 0)
    {
        if (NetConnStatus('macx', g_NetConn.aMac, 16) > 0)
        {
            int i;

            g_NetConn.aMachineId[0] = '$';
            for (i = 0; i < 6; i++)
            {
                g_NetConn.aMachineId[(i * 2) + 1] = aDigit[g_NetConn.aMac[i] >> 4];
                g_NetConn.aMachineId[(i * 2) + 2] = aDigit[g_NetConn.aMac[i] & 15];
            }
            g_NetConn.aMachineId[13] = 0;
        }
    }
    return g_NetConn.aMachineId;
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
        if (NetTick() < g_NetConn.uIdleTime)
        {
            return;
        }
        g_NetConn.uIdleTime = NetTick() + 5;
    }
    for (iIdle = 0; iIdle < NETCONN_IDLE_MAX; ++iIdle)
    {
        if (g_NetConn.aIdle[iIdle].pProc != 0)
        {
            g_NetConn.aIdle[iIdle].pProc(g_NetConn.aIdle[iIdle].pData, NetTick());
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
