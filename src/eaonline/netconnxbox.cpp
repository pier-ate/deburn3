// EA online SDK: NetConn, the Xbox's connection to the network and to Xbox Live: starting, signing in and the state.
// Its idle callbacks are in netconnidle.cpp. C code, compiled without /GL (see tagfield.cpp).
#include "eaonline/netconnxbox.h"

#include <string.h>   // memset: an intrinsic under /O2; strstr is 0x243BD0

extern "C" {

typedef struct NetConnMacT { unsigned char aByte[6]; } NetConnMacT;
typedef struct NetConnXuidT { unsigned int aWord[3]; } NetConnXuidT;

// one saved account (an XONLINE_USER, 0x70 bytes): 16 of them sit at NetConnRefT +0x10
typedef struct NetConnUserT
{
    char aUnk00[0xC];           // +0x00 xuid
    char aName[0x10];           // +0x0C gamertag
    unsigned int uFlags;        // +0x1C bit 0 = the account asks for a pass code
    unsigned int uPin;          // +0x20 the pass code, four buttons
    char aUnk24[0x6C - 0x24];
    int iResult;                // +0x6C hr: how the sign-in of this account went
} NetConnUserT;

// one record NetConnQuery hands out
typedef struct NetConnQueryT
{
    int iUnk00;
    unsigned int uFlags;        // +0x04 NetConnUserT::uFlags
    char aName[0xF8];           // +0x08 gamertag
} NetConnQueryT;

typedef struct NetConnQosT    // the start of the XDK's XNQOS, the result of a QoS probe (ProtoPingQosT in protoping.h)
{
    char aUnk00[8];
    unsigned int uStatus;       // +0x08 bit 0 = finished, bit 3 = data received
    char aUnk0C[0xA];
    unsigned short uRttMed;       // +0x16 median round trip time in ms
    int iBpsUp;                 // +0x18 bits per second
    int iBpsDown;               // +0x1C
} NetConnQosT;

// the steps of the sign-in (NetConnRefT::iStep, NetConnIdleProcDirty)
enum
{
    NETCONNSTEP_NONE = 0,           // nothing under way
    NETCONNSTEP_NETWORK = 1,        // waits for the network
    NETCONNSTEP_SIGN_IN = 2,        // signs in to Xbox Live
    NETCONNSTEP_SERVER = 3,         // connects to EA's server (secure sockets only)
    NETCONNSTEP_SESSION = 4         // registers the session's key and answers QoS probes ('+onl')
};

// the connection state (the pointer lives at .bss 0x41CD54, the object is heap allocated: 0x7AC bytes)
typedef struct NetConnRefT
{
    char aUnk0000[8];
    int iMemUnits;               // +0x008 the memory units in the pads (XGetDevices), -1 = not asked yet
    int bReadUsers;               // +0x00C 1 = the saved accounts have to be read (at the start, after a memory unit came or went)
    NetConnUserT aUser[16];     // +0x010 the saved accounts
    int hLogonTask;             // +0x710 the XOnline task of the sign-in, 0 = none
    int iServ;                  // +0x714 'serv': EA's service id. From here on an XONLINE_SERVICE_INFO
    int iHost;                  // +0x718 'host': the address of EA's server, network order
    char aUnk071C[4];           // +0x71C its port
    int iServiceId;             // +0x720 the service id to sign in for (NetConnServiceId)
    NetConnQosT *pQos;       // +0x724 the running QoS probe of Xbox Live, 0 = none
    char aUnk0728[0xA];         // +0x728 this Xbox's address: an XNADDR of 0x24 bytes, mac among them
    NetConnMacT mac;            // +0x732 'macx'
    char aUnk0738[0x14];
    NetConnXuidT xuid;          // +0x74C 'xuid' (12 bytes)
    unsigned int aXkid[2];      // +0x758 'xkid': the session's id (XNKID)
    char aUnk0760[0x10];        // +0x760 the session's key (XNKEY)
    int iStep;                  // +0x770 step of the sign-in, NETCONNSTEP_..
    unsigned int uFlags;        // +0x774 how the network is set up (XNET_GET_XNADDR_*); 'type' is made of it
    int iConn;                  // +0x778 'star' / 'conn': the state as a tag, '~' = under way, '+' = reached, '-' = failed
    char aUnk077C[4];
    int iBpsUp;                 // +0x780 'bpsu'
    int iBpsDown;               // +0x784 'bpsd'
    int iRttMed;                  // +0x788 'mrtt'
    int aXmap[6];               // +0x78C the address rule for the sockets (SocketXmapT, buddyclient.cpp): any address becomes
                                //        [2], the address of EA's server in host order; [3] to [5] = 0 end the list
    unsigned char bSecure;        // +0x7A4 'secu': 1 = the Xbox's secure sockets are used
    unsigned char bConn;        // +0x7A5 1 = the network has a gateway or a DNS server
    unsigned char bOnline;      // +0x7A6 'onln': 1 = signed in to Xbox Live
    char bMsgReported;          // +0x7A7 1 = '-msg' (a message waits) has been reported once
    char bQosWanted;            // +0x7A8 1 = the QoS probe is still to be made
    char aUnk07A9[3];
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

// FUNCTION: 0x00214CD0 _NetConnXnetStart
// starts the network library. The parameter order must stay
static int NetConnXnetStart(NetConnRefT *pRef, int bNoSecure)
{
    NetConnXnetParamsT xnsp;
    NetConnWsaDataT wsad;

    memset(&xnsp, 0, sizeof(xnsp));
    xnsp.cfgSizeOfStruct = sizeof(xnsp);
    if (bNoSecure == 1)
    {
        xnsp.cfgFlags = 1;
        pRef->bSecure = 0;
    }
    if (XNetStartup(&xnsp) != 0)
    {
        return 0x80004005;      // E_FAIL
    }
    return (WSAStartup(0x202, &wsad) != 0) ? 0x80004005 : 0;
}

// what the helpers below call
int __stdcall XOnlineGetServiceInfo(int iServiceId, int *pInfo);                // 0x31AAC6
unsigned char *__stdcall XOnlineGetLogonUsers(void);                          // 0x31AABB (the signed-in user record)
int __stdcall XOnlineTaskContinue(int hTask);                                 // 0x31AA80
int __stdcall XOnlineLogonTaskGetResults(int hTask);                          // 0x31AAB0
void SocketControl(unsigned int uSelect, int iValue, void *pBuf, int iBufSize);   // 0x220F90 (another module)
long strtol(const char *pText, char **ppEnd, int iBase);                 // 0x246111
int _stricmp(const char *pA, const char *pB);                             // 0x244C51
unsigned int __stdcall XNetGetTitleXnAddr(void *pAddr);                   // 0x33932E
int __stdcall XNetConnect(int iHost);                                   // 0x3394FB
int __stdcall XNetGetConnectStatus(int iHost);                                   // 0x339506
int __stdcall XOnlineGetSession(void *pAddr, void *pKid, void *pKey);         // 0x31AB0B
int __stdcall XNetRegisterKey(void *pKid, void *pKey);                      // 0x3392A9
int __stdcall XNetQosListen(void *pKid, int iA, int iB, int iC, int iD);  // 0x3392F8
int __stdcall XNetQosServiceLookup(int iA, int iB, void *ppQos);                 // 0x339511 (starts a QoS probe of Xbox Live)
int __stdcall XOnlineLogon(void *pUsers, void *pServices, int iCount, int iEvent, int *phTask);   // 0x31AAA1
int __stdcall XOnlineGetUsers(void *pUsers, int *pCount);                // 0x31AA96
unsigned int __stdcall XGetDevices(const void *pType);                    // 0x363D8F
int __stdcall XGetDeviceChanges(const void *pType, unsigned int *pIns, unsigned int *pRem);   // 0x363DB1
int __stdcall XGetDeviceEnumerationStatus(void);                          // 0x3656D5
extern const char g_XDeviceTypeMu[];                                      // 0x362CE8 (XDEVICE_TYPE_MEMORY_UNIT)

// The five helpers from here to 0x214EF0 serve NetConnIdleProcDirty 0x214FC0 and NetConnConnect 0x2153B0.
// FUNCTION: 0x00214D40 _NetConnFlagTag
// the state tag for XNetGetTitleXnAddr's flags. '+isp' = there is a gateway or a DNS server: the network is ready (bConn).
// '~dns' is never reached, the test for '+isp' takes its flag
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

// FUNCTION: 0x00214DB0 _NetConnServiceId
// the id of the Xbox Live service to sign in for: EA's for "dev" and "prod", else pText is the id in hex
static unsigned int NetConnServiceId(const char *pText)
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
    return strtol(pText, 0, 16);
}

// gets the address of EA's server from Xbox Live and tells the socket layer to send everything there ('xmap') and to answer
// name lookups with 127.0.0.1 ('xdns')
// FUNCTION: 0x00214E00 _NetConnXblQuery
static int NetConnXblQuery(NetConnRefT *pRef)
{
    if (XOnlineGetServiceInfo(pRef->iServiceId, &pRef->iServ) != 0)
    {
        return -1;
    }
    memset(pRef->aXmap, 0, sizeof(pRef->aXmap));
    pRef->aXmap[0] = 0;
    pRef->aXmap[1] = 0;
    pRef->aXmap[2] = SocketNtohl(pRef->iHost);
    SocketControl('xmap', 0, pRef->aXmap, 0);
    SocketControl('xdns', 0x7F000001, 0, 0);
    return 0;
}

// FUNCTION: 0x00214E80 _NetConnXblStatus
// how the account's sign-in went, as a tag: '+xbl' = signed in (the user's xuid is kept), '-act' = no account or one that
// needs attention, '-msg' = signed in, but Xbox Live has a message for the user. '-msg' comes once, the next try passes
static unsigned int NetConnXblStatus(NetConnRefT *pRef)
{
    unsigned char *pUser;
    int iStatus;

    pUser = XOnlineGetLogonUsers();
    if (pUser == 0)
    {
        return '-act';
    }
    iStatus = ((const NetConnUserT *)pUser)->iResult;
    if (iStatus == 0x1512F0)        // XONLINE_S_LOGON_USER_HAS_MESSAGE
    {
        if (pRef->bMsgReported == 1)
        {
            goto signedIn;
        }
        pRef->bMsgReported = 1;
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

// FUNCTION: 0x00214EF0 _NetConnXblTag
// the state of the sign-in as a tag: '~xbl' = under way, '+xbl' = done, '-svc' no cable or service, '-lst' connection lost,
// '-inv' wrong account, '-bsy' busy, '-upd' the game needs an update, '-dup' signed in elsewhere, '-xbl' anything else.
// The last test must be an if, not `? :`
static unsigned int NetConnXblTag(NetConnRefT *pRef)
{
    unsigned int uTag;
    int iResult;

    if (pRef->hLogonTask == 0)
    {
        return 0;
    }
    if ((NetConnPlugStatus() & 1) == 0)
    {
        return '-svc';
    }
    iResult = XOnlineTaskContinue(pRef->hLogonTask);
    if (iResult == 0)
    {
        return '~xbl';
    }
    if (iResult == 0x1510F0)        // XONLINE_S_LOGON_CONNECTION_ESTABLISHED
    {
        uTag = NetConnXblStatus(pRef);
        if (uTag != '+xbl')
        {
            return uTag;
        }
        if (pRef->bSecure == 1)
        {
            if (NetConnXblQuery(pRef) < 0)
            {
                return '-svc';
            }
        }
        return '+xbl';
    }
    iResult = XOnlineLogonTaskGetResults(pRef->hLogonTask);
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
    if (iResult == 0x80151005)
    {
        return '-dup';
    }
    return '-xbl';
}

// FUNCTION: 0x00214FC0 _NetConnIdleProcDirty
// the idle callback: the steps of the sign-in (iStep). With nothing under way, while signed in, it watches the connection and
// measures its speed once. Two mistakes of the original: a failed XNetConnect ('-gat') goes on to NETCONNSTEP_SERVER all the
// same, and a connection lost in that step leaves the state at '+xbl', which reads as still under way
void NetConnIdleProcDirty(void *pData, unsigned int uTick)
{
    NetConnRefT *pRef = (NetConnRefT *)pData;
    NetConnQosT *pDns;
    int iResult;

    pRef->uFlags = XNetGetTitleXnAddr(pRef->aUnk0728);
    switch (pRef->iStep)
    {
    case NETCONNSTEP_NETWORK:
        pRef->iConn = NetConnFlagTag(pRef->uFlags, pRef);
        return;
    case NETCONNSTEP_SIGN_IN:
        if ((pRef->iConn & 0xFF000000) != 0x2D000000)
        {
            pRef->iConn = NetConnXblTag(pRef);
        }
        if (pRef->iConn != '+xbl')
        {
            break;
        }
        if (pRef->bSecure)
        {
            if (XNetConnect(pRef->iHost) != 0)
            {
                pRef->iConn = '-gat';
                pRef->iStep = NETCONNSTEP_NONE;
            }
            pRef->iStep = NETCONNSTEP_SERVER;
            return;
        }
        pRef->iStep = NETCONNSTEP_SESSION;
        return;
    case NETCONNSTEP_SERVER:
        iResult = XNetGetConnectStatus(pRef->iHost);    // 0 not started, 1 pending, 2 connected, 3 lost
        if (iResult == 2)
        {
            pRef->iStep = NETCONNSTEP_SESSION;
            return;
        }
        if (iResult == 0)
        {
            break;
        }
        if (iResult == 1)
        {
            break;
        }
        if (iResult == 3)
        {
            pRef->iStep = NETCONNSTEP_NONE;
            return;
        }
        break;
    case NETCONNSTEP_SESSION:
        if (XOnlineGetSession(pRef->aUnk0728, pRef->aXkid, pRef->aUnk0760) == 0)
        {
            if (XNetRegisterKey(pRef->aXkid, pRef->aUnk0760) == 0)
            {
                if (XNetQosListen(pRef->aXkid, 0, 0, 0, 1) == 0)
                {
                    pRef->iConn = '+onl';
                }
            }
        }
        pRef->iStep = NETCONNSTEP_NONE;
        // fall through
    case NETCONNSTEP_NONE:
        if (pRef->bOnline)
        {
            if (pRef->hLogonTask != 0)
            {
                if (XOnlineTaskContinue(pRef->hLogonTask) != 0x1510F0)
                {
                    pRef->iConn = (XOnlineLogonTaskGetResults(pRef->hLogonTask) == 0x80151005) ? '-dup' : '-lst';
                    pRef->bOnline = 0;
                    return;
                }
                pDns = pRef->pQos;
                if (pDns != 0)
                {
                    if (pDns->uStatus & 9)
                    {
                        pRef->iBpsDown = pDns->iBpsDown;
                        pRef->iBpsUp = pDns->iBpsUp;
                        pRef->iRttMed = pDns->uRttMed;
                    }
                    if (pDns->uStatus & 1)
                    {
                        XNetQosRelease(pDns);
                        pRef->pQos = 0;
                    }
                }
                else if (pRef->bQosWanted == 1)
                {
                    XNetQosServiceLookup(0, 0, &pRef->pQos);
                    pRef->bQosWanted = 0;
                }
            }
        }
        break;
    }
}

// FUNCTION: 0x002151D0 _NetConnStartup
// starts the network and Xbox Live; "-nosecure" or "-coop" in pParams = without the Xbox's secure sockets. -1 when it runs
// already, -2 without memory, -3 when the network library fails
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
    pRef->bSecure = 1;
    if (NetConnXnetStart(pRef, strstr(pParams, "-nosecure") != 0) != 0)
    {
        return -3;
    }
    XOnlineStartup(0);
    pRef->iStep = NETCONNSTEP_NETWORK;
    pRef->iMemUnits = -1;
    pRef->bReadUsers = 1;
    NetConnIdleAdd(NetConnIdleProcDirty, pRef);
    g_pNetConn = pRef;
    return 0;
}

// FUNCTION: 0x002152A0 _NetConnQuery
// lists the saved accounts into pBuf (iMax records of 0x100 bytes) and returns their number. -1 = nothing has changed since
// the last list, -2 = the memory units are still being looked at, -3 = failed. pAddr is not used
int NetConnQuery(const char *pAddr, void *pBuf, int iMax)
{
    NetConnRefT *pRef = g_pNetConn;
    NetConnQueryT *pOut = (NetConnQueryT *)pBuf;
    unsigned int uIns;
    unsigned int uRem;
    int iCount;
    int iUser;

    if (pRef->iMemUnits == -1)
    {
        pRef->iMemUnits = (int)XGetDevices(g_XDeviceTypeMu);
    }
    else if (XGetDeviceChanges(g_XDeviceTypeMu, &uIns, &uRem) != 0)
    {
        pRef->bReadUsers = 1;
    }
    if (pRef->bReadUsers == 1)
    {
        if (XGetDeviceEnumerationStatus() == 1)
        {
            return -2;
        }
        if (XOnlineGetUsers(pRef->aUser, &iCount) >= 0)
        {
            memset(pOut, 0, iMax * sizeof(NetConnQueryT));
            for (iUser = 0; (iUser < iCount) && (iUser < iMax); iUser++)
            {
                pOut[iUser].uFlags = pRef->aUser[iUser].uFlags;
                strcpy(pOut[iUser].aName, pRef->aUser[iUser].aName);
            }
            pRef->bReadUsers = 0;
        }
        else
        {
            iCount = -3;
        }
    }
    else
    {
        iCount = -1;
    }
    return iCount;
}

// FUNCTION: 0x002153B0 _NetConnConnect
// starts to sign in the saved account that the config names, for the service pParams (NetConnServiceId). 1 = started, 0 = wrong
// pass code, -1 = no network yet, -2 = bad service id, -3 = no such account, -4 = the XDK refused
int NetConnConnect(const void *pConfig, const char *pParams)
{
    const NetConnConfigT *pCfg = (const NetConnConfigT *)pConfig;
    NetConnRefT *pRef = g_pNetConn;
    NetConnUserT aUser[16];
    int iUser;

    pRef->iBpsDown = pRef->iBpsUp = pRef->iRttMed - 1;      // probably meant: all three = -1, not measured yet. iRttMed is 0 here at first
    pRef->iConn = 0;
    pRef->bQosWanted = 1;
    if (!pRef->bConn)
    {
        return -1;
    }
    pRef->iServiceId = NetConnServiceId(pParams);
    if (pRef->iServiceId == 0)
    {
        return -2;
    }
    memset(aUser, 0, sizeof(aUser));
    for (iUser = 0; iUser < 16; iUser++)
    {
        if (strcmp(pCfg->aName, pRef->aUser[iUser].aName) == 0)
        {
            aUser[0] = pRef->aUser[iUser];
            break;
        }
    }
    if (iUser == 16)
    {
        return -3;
    }
    if (aUser[0].uFlags & 1)
    {
        // a pin-protected account: the config's pin must agree
        if (memcmp(&aUser[0].uPin, &pCfg->uPin, sizeof(aUser[0].uPin)) != 0)
        {
            return 0;
        }
    }
    if (pRef->hLogonTask != 0)
    {
        XOnlineTaskClose(pRef->hLogonTask);
        pRef->hLogonTask = 0;
    }
    if (XOnlineLogon(aUser, &pRef->iServiceId, 1, 0, &pRef->hLogonTask) != 0)
    {
        return -4;
    }
    pRef->iStep = NETCONNSTEP_SIGN_IN;
    return 1;
}

// signs out of Xbox Live. bOnline and iConn keep their values
// FUNCTION: 0x00215530 _NetConnClose
int NetConnClose(void)
{
    NetConnRefT *pRef = g_pNetConn;

    if (pRef->hLogonTask != 0)
    {
        XOnlineTaskClose(pRef->hLogonTask);
        pRef->hLogonTask = 0;
    }
    if (pRef->pQos != 0)
    {
        XNetQosRelease(pRef->pQos);
        pRef->pQos = 0;
    }
    g_pNetConn->iStep = NETCONNSTEP_NONE;
    return 0;
}

// FUNCTION: 0x002155A0 _NetConnStatus
// the value that uSelect names ('onln' = online, 'conn' = the state as a tag, 'addr' = own address, ..); longer ones go to
// pBuf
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
        return BuddyLocalIp();
    }
    if (uSelect == 'host')
    {
        if ((pRef->bOnline == 0) || (pRef->bSecure == 0))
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
        return pRef->iRttMed;
    }
    if (uSelect == 'secu')
    {
        return pRef->bSecure;
    }
    if (uSelect == 'serv')
    {
        if ((pRef->bOnline == 0) || (pRef->bSecure == 0))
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

// ends NetConn; with bit 1 of uFlags the sign-in and the network stay up
// FUNCTION: 0x00215790 _NetConnShutdown
int NetConnShutdown(unsigned int uFlags)
{
    NetConnIdleDel(NetConnIdleProcDirty, g_pNetConn);
    NetConnIdleReset();
    if ((uFlags & 2) == 0)
    {
        NetConnClose();
        XOnlineCleanup();
        XNetCleanup();
        SocketDestroy();
    }
    OnlineFree(g_pNetConn);
    g_pNetConn = 0;
    return 0;
}

}
