// PC port: the Xbox networking imports the EA online SDK (src/eaonline/) and the game call, on host sockets
// (docs/research/pc-port-online.md "Client side (on1)").
//
// - The online settings (port/include/port/online.h): deburn3.ini [online] server / name / port_offset, with
//   $B3_LOBBY / $B3_ONLINE_NAME / $B3_ONLINE_PORTOFS overrides.
// - XNet (the XDK's network stack): XNetGetTitleXnAddr gives the real local address, secure-connection and key
//   calls succeed at once (there is no XNet security layer: peers are plain IPv4 addresses), name and QoS lookups
//   answer from the configured server.
// - XOnline (Xbox Live): one local account (the configured name) whose logon succeeds at once; the service info of
//   every service is the configured server, so the EA SDK's own 'xmap' rule (NetConnXblQuery 0x214E00) sends every
//   lobby connection there; friends / presence tasks complete with no results.
// - The XDK socket wrappers (Xnet*) are the host's BSD sockets (Winsock here; the calls and the WSA error codes are
//   the same on the Xbox). The game's own UDP socket (CXNetLink) goes through PortNet* for the port offset.
//
// Names: the EA SDK's decompilation names several XDK functions by address (XOnlineFn_31AAA1, XNetFn_3394FB): each is
// defined under every name src/ uses, with the XDK function it is (from its arguments and results) in the comment.
#include <port/online.h>
#include <port/settings.h>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
typedef int socklen_type;
#else
#include <arpa/inet.h>
#include <errno.h>
#include <netdb.h>
#include <sys/ioctl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
typedef socklen_t socklen_type;
#endif

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ------------------------------------------------------------------------------------------------ the settings

namespace {

PortOnlineConfig s_cfg;
bool s_cfgLoaded;

int NoCaseCmp(const char *a, const char *b, size_t n)
{
    for (size_t i = 0; i < n; i++) {
        int x = tolower((unsigned char)a[i]), y = tolower((unsigned char)b[i]);
        if (x != y || !x)
            return x - y;
    }
    return 0;
}

void Trim(char *s)
{
    size_t n = strlen(s);
    while (n && isspace((unsigned char)s[n - 1]))
        s[--n] = 0;
    size_t i = 0;
    while (s[i] && isspace((unsigned char)s[i]))
        i++;
    memmove(s, s + i, strlen(s + i) + 1);
}

// `key` of the ini's [online] section into out ("" when absent)
void IniOnline(const char *key, char *out, size_t size)
{
    out[0] = 0;
    const char *path = PortSettingsPath();
    if (!path)
        return;
    FILE *f = fopen(path, "r");
    if (!f)
        return;
    char line[512];
    bool in = false;
    while (fgets(line, sizeof line, f)) {
        Trim(line);
        if (line[0] == '[') {
            in = !NoCaseCmp(line, "[online]", 8);
            continue;
        }
        char *eq = strchr(line, '=');
        if (!in || !eq || line[0] == ';' || line[0] == '#')
            continue;
        *eq = 0;
        Trim(line);
        if (!NoCaseCmp(line, key, strlen(key) + 1)) {
            snprintf(out, size, "%s", eq + 1);
            Trim(out);
            break;
        }
    }
    fclose(f);
}

void Setting(const char *key, const char *env, char *out, size_t size)
{
    const char *e = getenv(env);
    if (e)
        snprintf(out, size, "%s", e);
    else
        IniOnline(key, out, size);
}

bool StartSockets()
{
#ifdef _WIN32
    static bool started;
    if (!started) {
        WSADATA wsa;
        started = WSAStartup(MAKEWORD(2, 2), &wsa) == 0;
    }
    return started;
#else
    return true;
#endif
}

// the local interface address that routes to ip (a UDP "connect" sends nothing)
uint32_t LocalAddressFor(uint32_t ip)
{
    uint32_t out = 0x7F000001;
    uintptr_t s = (uintptr_t)socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s == (uintptr_t)~(uintptr_t)0)
        return out;
    sockaddr_in to = {};
    to.sin_family = AF_INET;
    to.sin_port = htons(9);
    to.sin_addr.s_addr = htonl(ip);
    sockaddr_in me = {};
    socklen_type len = sizeof me;
    if (connect(s, (sockaddr *)&to, sizeof to) == 0 && getsockname(s, (sockaddr *)&me, &len) == 0 &&
        me.sin_addr.s_addr != 0)
        out = ntohl(me.sin_addr.s_addr);
#ifdef _WIN32
    closesocket(s);
#else
    close((int)s);
#endif
    return out;
}

void LoadConfig()
{
    s_cfgLoaded = true;
    PortOnlineConfig &c = s_cfg;
    memset(&c, 0, sizeof c);
    char v[160];
    Setting("name", "B3_ONLINE_NAME", v, sizeof v);
    snprintf(c.name, sizeof c.name, "%s", v[0] ? v : "Player");
    Setting("port_offset", "B3_ONLINE_PORTOFS", v, sizeof v);
    c.portOffset = v[0] ? atoi(v) : 40000;
    if (c.portOffset < 0 || c.portOffset > 64000)
        c.portOffset = 40000;
    Setting("server", "B3_LOBBY", v, sizeof v);
    c.serverPort = 0x5532;
    char *colon = strrchr(v, ':');
    if (colon) {
        *colon = 0;
        c.serverPort = atoi(colon + 1);
    }
    snprintf(c.host, sizeof c.host, "%s", v);
    if (!c.host[0]) {
        fprintf(stderr, "deburn3: online: no lobby server ([online] server / $B3_LOBBY): XBOX LIVE stays offline\n");
        return;
    }
    if (!StartSockets()) {
        fprintf(stderr, "deburn3: online: sockets did not start\n");
        return;
    }
    // the configured host: a dotted address, else the host's own resolver (the user's server, never EA's names)
    addrinfo hints = {}, *res = 0;
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    if (getaddrinfo(c.host, 0, &hints, &res) != 0 || !res) {
        fprintf(stderr, "deburn3: online: cannot resolve the lobby server '%s'\n", c.host);
        return;
    }
    c.serverIp = ntohl(((sockaddr_in *)res->ai_addr)->sin_addr.s_addr);
    freeaddrinfo(res);
    c.localIp = LocalAddressFor(c.serverIp);
    c.enabled = true;
    fprintf(stderr, "deburn3: online: lobby server %s = %u.%u.%u.%u:%d, local address %u.%u.%u.%u, user '%s', "
                    "UDP port offset %d\n", c.host, c.serverIp >> 24, (c.serverIp >> 16) & 255,
            (c.serverIp >> 8) & 255, c.serverIp & 255, c.serverPort, c.localIp >> 24, (c.localIp >> 16) & 255,
            (c.localIp >> 8) & 255, c.localIp & 255, c.name, c.portOffset);
}

bool Trace() { static int t = -1; if (t < 0) t = getenv("B3_ONLINE_TRACE") ? atoi(getenv("B3_ONLINE_TRACE")) : 0; return t > 0; }

} // namespace

const PortOnlineConfig &PortOnlineGet()
{
    if (!s_cfgLoaded)
        LoadConfig();
    return s_cfg;
}

// ------------------------------------------------------------------------------------------------ XNet

namespace {

// XNADDR (36 bytes): ina, inaOnline, wPortOnline, abEnet[6], abOnline[20]
struct XnAddr {
    uint32_t ina;            // network order
    uint32_t inaOnline;
    uint16_t wPortOnline;
    uint8_t abEnet[6];
    uint8_t abOnline[20];
};
static_assert(sizeof(XnAddr) == 0x24, "XNADDR");

// XNQOS with one XNQOSINFO (what XNetQosLookup / XNetQosServiceLookup hand out): bFlags at +8, the median round
// trip at +0x16, the bit rates at +0x18 / +0x1C (NetConnDnsT, EaDnsResultT)
struct XnQos {
    uint32_t cxnqos, cxnqosPending;
    uint8_t bFlags, bReserved;
    uint16_t cProbesXmit, cProbesRecv, cbData;
    uint8_t *pbData;
    uint16_t wRttMin, wRttMed;
    uint32_t dwUpBitsPerSec, dwDnBitsPerSec;
};
static_assert(sizeof(XnQos) == 0x20, "XNQOS");

// XNDNS: iStatus, cina, aina[8]
struct XnDns {
    int iStatus;
    uint32_t cina;
    uint32_t aina[8];
};

// XNADDR flags (XNetGetTitleXnAddr's result)
enum { XNADDR_NONE = 1, XNADDR_ETHERNET = 2, XNADDR_STATIC = 4, XNADDR_GATEWAY = 0x20, XNADDR_DNS = 0x40 };

// the local user's XUID: tag 0xDB30, the UDP port offset, the local IPv4 (host order). A peer's address can be
// read back from its XUID (XOnlineLookup below), so no directory service is needed.
uint64_t LocalXuid()
{
    const PortOnlineConfig &c = PortOnlineGet();
    return (0xDB30ull << 48) | ((uint64_t)(c.portOffset & 0xFFFF) << 32) | c.localIp;
}

void FillXnAddr(void *out, uint32_t ipHost)
{
    XnAddr a = {};
    a.ina = htonl(ipHost);
    a.inaOnline = a.ina;
    // a stable made-up Ethernet address from the IPv4 (LobbyGetMachineId 0x2157E0 sends it as MID)
    a.abEnet[0] = 0x02;
    a.abEnet[1] = 0xDB;
    a.abEnet[2] = (uint8_t)(ipHost >> 24);
    a.abEnet[3] = (uint8_t)(ipHost >> 16);
    a.abEnet[4] = (uint8_t)(ipHost >> 8);
    a.abEnet[5] = (uint8_t)ipHost;
    memcpy(out, &a, sizeof a);
}

uint32_t TitleXnAddr(void *pxna)
{
    const PortOnlineConfig &c = PortOnlineGet();
    if (!c.enabled) {
        if (pxna)
            memset(pxna, 0, sizeof(XnAddr));
        return XNADDR_NONE;          // NetConnFlagTag 0x214D40: '-ini' (no network)
    }
    if (pxna)
        FillXnAddr(pxna, c.localIp);
    return XNADDR_ETHERNET | XNADDR_STATIC | XNADDR_GATEWAY | XNADDR_DNS;   // '+isp'
}

XnQos *NewQos()
{
    XnQos *q = (XnQos *)calloc(1, sizeof(XnQos));
    q->cxnqos = 1;
    q->bFlags = 1 | 2 | 8;            // complete, target contacted, data received
    q->cProbesXmit = q->cProbesRecv = 1;
    q->wRttMin = q->wRttMed = 20;
    q->dwUpBitsPerSec = q->dwDnBitsPerSec = 10000000;
    return q;
}

} // namespace

extern "C" {

// 0x33932E XNetGetTitleXnAddr (two names in src/)
unsigned int __stdcall XNetGetTitleXnAddr(void *pxna) { return TitleXnAddr(pxna); }
unsigned int __stdcall XnetGetTitleXnAddr(void *pxna) { return TitleXnAddr(pxna); }
// 0x339722 XNetStartup, 0x31AF83 XNetStartupEx (XOnline's start-up)
int __stdcall XNetStartup(void *) { return StartSockets() ? 0 : 0x80004005; }
int __stdcall XNetStartupEx(int) { return 0; }
// 0x31B080 XNetCleanup / 0x339827 the socket layer's cleanup: the host's sockets stay up for the next sign-in
void XNetCleanup(void) {}
void XNetSockCleanup(void) {}
// 0x339834 (SocketDestroy's tail call)
int __stdcall XnetCleanup(void) { return 0; }
// 0x3392A9 XNetRegisterKey, 0x3392B4 / XNetUnregisterKey, 0x3392F8 XNetQosListen
int __stdcall XNetFn_3392A9(void *, void *) { return 0; }
void __stdcall XNetFn_3392B4(void *) {}
int __stdcall XNetUnregisterKey(const void *) { return 0; }
int __stdcall XNetFn_3392F8(void *, int, int, int, int) { return 0; }
// 0x3394FB XNetConnect (start a secure connection to a host) and 0x339506 XNetGetConnectStatus: 2 = connected
int __stdcall XNetFn_3394FB(int) { return 0; }
int __stdcall XNetFn_339506(int) { return 2; }
// 0x3392BF XNetXnAddrToInAddr: the XNADDR's own IPv4 (no secure-address translation on the PC)
int __stdcall XNetXnAddrToInAddr(void *pxna, void *, unsigned int *pina)
{
    if (pina)
        *pina = pxna ? ((XnAddr *)pxna)->ina : 0;
    return 0;
}
// 0x31AB0B: the logon session's XNADDR / XNKID / XNKEY (ours: the local address, a key id from the XUID)
int __stdcall XNetFn_31AB0B(void *pxna, void *pkid, void *pkey)
{
    const PortOnlineConfig &c = PortOnlineGet();
    if (pxna)
        FillXnAddr(pxna, c.localIp);
    uint64_t x = LocalXuid();
    if (pkid)
        memcpy(pkid, &x, 8);
    if (pkey)
        memset(pkey, 0x5A, 16);
    return c.enabled ? 0 : 0x80004005;
}
// 0x339511 XNetQosServiceLookup(flags, event, &qos): the link to the service, measured as a constant 20 ms
int __stdcall XNetFn_339511(int, int, void *ppqos)
{
    if (ppqos)
        *(XnQos **)ppqos = NewQos();
    return 0;
}
// 0x339307 XNetQosLookup (12 arguments, the result object last): the EA SDK's server ping (EaDns*, 0x2266D0)
int __stdcall XnetLookup(int, void *, void *, void *, int, void *, void *, int, int, int, int, void **ppqos)
{
    if (ppqos)
        *ppqos = NewQos();
    return 0;
}
// 0x339323 XNetDnsRelease / XNetQosRelease (one release for both result kinds; they are ours, from calloc)
void __stdcall XNetDnsRelease(void *p) { free(p); }
// 0x3398C9 WSACreateEvent / 0x3398D6 WSACloseEvent: the lookups below finish at once, so no event is signalled
int __stdcall XnetFn3398C9(void) { return 1; }
int __stdcall XnetFn3398D6(int) { return 1; }
// 0x3392D6 XNetDnsLookup(name, event, &xndns): every name resolves to the configured server (on the Xbox these
// were EA's host names; the port never looks them up), or fails with WSAHOST_NOT_FOUND when there is none
int __stdcall XnetFn3392D6(const char *name, int, void **pp)
{
    const PortOnlineConfig &c = PortOnlineGet();
    XnDns *d = (XnDns *)calloc(1, sizeof(XnDns));
    if (c.enabled) {
        d->cina = 1;
        d->aina[0] = htonl(c.serverIp);
    } else {
        d->iStatus = 11001;
    }
    fprintf(stderr, "deburn3: online: name lookup '%s' -> %s\n", name ? name : "", c.enabled ? c.host : "(none)");
    if (pp)
        *pp = d;
    return 0;
}
// 0x3392ED XNetDnsRelease of that lookup
int __stdcall XnetFn3392ED(void *p) { free(p); return 0; }

// ------------------------------------------------------------------------------------------------ XOnline

}

namespace {

// a task handle: the result XOnlineTaskContinue reports for it
struct Task { bool used; int result; };
Task s_tasks[64];
enum { XONLINETASK_S_SUCCESS = 0x1500F0, XONLINE_S_LOGON_CONNECTION_ESTABLISHED = 0x1510F0 };

int NewTask(int result)
{
    for (int i = 1; i < 64; i++)
        if (!s_tasks[i].used) {
            s_tasks[i].used = true;
            s_tasks[i].result = result;
            return i;
        }
    return 0;
}
int TaskResult(int h) { return h > 0 && h < 64 && s_tasks[h].used ? s_tasks[h].result : (int)0x80004005; }

// XONLINE_USER (0x70 bytes): XUID +0x00 (12), gamertag +0x0C, options +0x1C, passcode +0x20, the logon result +0x6C
struct XOnlineUser {
    uint64_t qwUserID;
    uint32_t dwUserFlags;
    char szGamertag[16];
    uint32_t dwUserOptions;
    uint8_t passcode[4];
    uint8_t pad[0x6C - 0x24];
    int hr;
};
static_assert(sizeof(XOnlineUser) == 0x70, "XONLINE_USER");

XOnlineUser s_logon[4];
bool s_loggedOn;

void FillUser(XOnlineUser *u)
{
    memset(u, 0, sizeof *u);
    u->qwUserID = LocalXuid();
    snprintf(u->szGamertag, sizeof u->szGamertag, "%s", PortOnlineGet().name);
}

} // namespace

extern "C" {

// 0x31AA80 XOnlineTaskContinue (two names), 0x31AA8B XOnlineTaskClose, 0x31AAB0 XOnlineLogonTaskGetResults
int __stdcall XOnlineTaskContinue(int h) { return TaskResult(h); }
int __stdcall XOnlineFn_31AA80(int h) { return TaskResult(h); }
int __stdcall XOnlineTaskClose(int h)
{
    if (h > 0 && h < 64)
        s_tasks[h].used = false;
    return 0;
}
int __stdcall XOnlineFn_31AAB0(int h) { return TaskResult(h); }
// 0x31AA96 XOnlineGetUsers(users[], &count): the one local account (none without a server)
int __stdcall XOnlineFn_31AA96(void *users, int *count)
{
    int n = PortOnlineGet().enabled ? 1 : 0;
    if (n && users)
        FillUser((XOnlineUser *)users);
    if (count)
        *count = n;
    return 0;
}
// 0x31AAA1 XOnlineLogon(users, services, count, event, &task): succeeds at once
int __stdcall XOnlineFn_31AAA1(void *users, void *, int, int, int *task)
{
    if (!PortOnlineGet().enabled)
        return 0x80004005;
    memset(s_logon, 0, sizeof s_logon);
    if (users)
        memcpy(&s_logon[0], users, sizeof(XOnlineUser));
    else
        FillUser(&s_logon[0]);
    s_logon[0].qwUserID = LocalXuid();
    s_logon[0].hr = 0;
    s_loggedOn = true;
    fprintf(stderr, "deburn3: online: signed in as '%s'\n", s_logon[0].szGamertag);
    if (task)
        *task = NewTask(XONLINE_S_LOGON_CONNECTION_ESTABLISHED);
    return 0;
}
// 0x31AABB XOnlineGetLogonUsers
void *__stdcall XOnlineFn_31AABB(void) { return s_loggedOn ? s_logon : 0; }
// 0x31AAC6 XOnlineGetServiceInfo(service, &info): {id, IPv4 (network order), port} = the configured server. The EA
// SDK points its 'xmap' rule at this address, so every lobby connection goes to the server
int __stdcall XOnlineFn_31AAC6(int service, int *info)
{
    const PortOnlineConfig &c = PortOnlineGet();
    if (!c.enabled)
        return 0x80004005;
    info[0] = service;
    info[1] = (int)htonl(c.serverIp);
    info[2] = c.serverPort & 0xFFFF;
    return 0;
}
// 0x31AAD1 XOnlineLogoff-like (the exit prompt's log-off arm; XlUserLaunch on '-upd')
int __stdcall XOnlineFn_31AAD1(int)
{
    s_loggedOn = false;
    return 0;
}
// 0x31ABF3: the signed-in user's info (0x9C bytes: the gamertag's length at +0x34, its text at +0x35); 1 = none
int __stdcall XOnlineFn_31ABF3(void *info)
{
    if (!s_loggedOn)
        return 1;
    unsigned char *p = (unsigned char *)info;
    memset(p, 0, 0x9C);
    size_t n = strlen(s_logon[0].szGamertag);
    p[0x34] = (unsigned char)(n + 1);
    memcpy(p + 0x35, s_logon[0].szGamertag, n);
    return 0;
}
// 0x31AB16 (two names): another user's session by XUID (12 bytes by value) into a result block whose XNADDR is at
// +0x18, XNKID +0x3C, XNKEY +0x44 (SocketLookupT, EaDnsNodeT+0x1C). The port's XUIDs carry the IPv4 (LocalXuid).
static int LookupUser(uint32_t lo, uint32_t hi, int *task, void *result)
{
    if (result) {
        unsigned char *r = (unsigned char *)result;
        FillXnAddr(r + 0x18, lo);
        uint32_t kid[2] = {lo, hi};
        memcpy(r + 0x3C, kid, 8);
        memset(r + 0x44, 0x5A, 16);
    }
    if (task)
        *task = NewTask(XONLINETASK_S_SUCCESS);
    return 0;
}
struct Xuid12 { uint32_t lo, hi, flags; };
int __stdcall XOnlineGetUserSession(int, Xuid12 user, int, void *task, void *result)
{
    return LookupUser(user.lo, user.hi, (int *)task, result);
}
int __stdcall XOnlineLookup(int, Xuid12 user, int, int *task, void *result)
{
    return LookupUser(user.lo, user.hi, task, result);
}
// friends and presence (src/eaonline/buddyxbox.cpp): startup / enumeration tasks that complete with nothing
int __stdcall XOnlineFn31AADC(unsigned int) { return 0; }                                   // title compatible?
int __stdcall XOnlineFn31AB43(int, int *task) { *task = NewTask(XONLINETASK_S_SUCCESS); return 0; }   // startup
int __stdcall XOnlineFn31AB4E(int, int, int *task) { *task = NewTask(XONLINETASK_S_SUCCESS); return 0; }
int __stdcall XOnlineFn31AB59(int) { return 0; }
int __stdcall XOnlineFriendsGetLatest(int, int, void *) { return 0; }
int __stdcall XOnlineFn31AB6F(int, int, int, unsigned short *buf) { if (buf) buf[0] = 0; return 0x80004005; }
int __stdcall XOnlineFriendsRemove(int, void *) { return 0; }
int __stdcall XOnlineFn31AB85(int, const char *, int, int *task) { *task = NewTask(XONLINETASK_S_SUCCESS); return 0; }
int __stdcall XOnlineFriendsGameInvite(int, uint64_t, int, void *) { return 0; }
int __stdcall XOnlineFriendsGameInviteRevoke(int, uint64_t, int, void *) { return 0; }
int __stdcall XOnlineFn31ABD2(int, void *, int) { return 0; }
int __stdcall XOnlineFn31ABDD(int, void *, int) { return 0; }
int __stdcall XOnlineFn31ABE8(int, void *) { return 0; }
int __stdcall XOnlineFn31ABFE(int, int, int, int *task, void *, int *count)
{
    *task = NewTask(XONLINETASK_S_SUCCESS);
    if (count)
        *count = 0;
    return 0;
}
int __stdcall XOnlineFriendsRequest(int, Xuid12) { return 0; }
int __stdcall XOnlineNotificationSetState(int, int, uint64_t, int, const char *) { return 0; }
// 0x3656D5 XGetDeviceEnumerationStatus (XGetDevices / XGetDeviceChanges: port/platform/xinput.cpp, no memory units)
int __stdcall XGetDeviceEnumerationStatus(void) { return 0; }   // XDEVICE_ENUMERATION_IDLE

// ------------------------------------------------------------------------------------------------ sockets

// 0x339339.. the XDK's socket calls on the host's: the EA SDK's TCP connections (lobby, buddy) and its UDP pings
int __stdcall XnetSocket(int af, int type, int proto)
{
    StartSockets();
    uintptr_t s = (uintptr_t)socket(af, type, proto == 0xFE ? IPPROTO_UDP : proto);
    return (int)s;
}
int __stdcall XnetIoctl(int s, unsigned int cmd, int *arg)
{
#ifdef _WIN32
    return ioctlsocket((SOCKET)s, (long)cmd, (u_long *)arg);
#else
    return ioctl(s, cmd, arg);
#endif
}
int __stdcall XnetSetOpt(int s, int level, int opt, const void *val, int len)
{
    return setsockopt((uintptr_t)s, level, opt, (const char *)val, len);
}
int __stdcall XnetShutdown(int s, int how) { return shutdown((uintptr_t)s, how); }
int __stdcall XnetClose(int s)
{
#ifdef _WIN32
    return closesocket((SOCKET)s);
#else
    return close(s);
#endif
}
int __stdcall XnetGetLastError(void)
{
#ifdef _WIN32
    return WSAGetLastError();
#else
    return errno;
#endif
}
// connect: the server's redirector port is the configured one (the game asks for 0x5532, +1 when secure)
int __stdcall XnetConnect(int s, const void *addr, int len)
{
    sockaddr_in a;
    memcpy(&a, addr, sizeof a < (size_t)len ? sizeof a : (size_t)len);
    const PortOnlineConfig &c = PortOnlineGet();
    uint32_t ip = ntohl(a.sin_addr.s_addr);
    int port = ntohs(a.sin_port);
    if (c.enabled && ip == c.serverIp && (port == 0x5532 || port == 0x5533))
        a.sin_port = htons((unsigned short)(c.serverPort + (port - 0x5532)));
    fprintf(stderr, "deburn3: online: connect %u.%u.%u.%u:%d%s\n", ip >> 24, (ip >> 16) & 255, (ip >> 8) & 255,
            ip & 255, ntohs(a.sin_port), port != ntohs(a.sin_port) ? " (the game's redirector port 21810)" : "");
    return connect((uintptr_t)s, (sockaddr *)&a, sizeof a);
}
int __stdcall XnetAccept(int s, void *addr, unsigned int *len)
{
    socklen_type l = len ? (socklen_type)*len : 0;
    uintptr_t r = (uintptr_t)accept((uintptr_t)s, (sockaddr *)addr, len ? &l : 0);
    if (len)
        *len = (unsigned int)l;
    return (int)r;
}
int __stdcall XnetSend(int s, const void *buf, int len, int flags)
{
    int r = send((uintptr_t)s, (const char *)buf, len, flags);
    if (Trace() && r > 0)
        fprintf(stderr, "deburn3: online: send %d bytes on socket %d\n", r, s);
    return r;
}
int __stdcall XnetSendTo(int s, const void *buf, int len, int flags, const void *to, int tolen)
{
    return sendto((uintptr_t)s, (const char *)buf, len, flags, (const sockaddr *)to, tolen);
}
int __stdcall XnetRecv(int s, void *buf, int len, int flags)
{
    return recv((uintptr_t)s, (char *)buf, len, flags);
}
int __stdcall XnetRecvFrom(int s, void *buf, int len, int flags, void *from, int *fromlen)
{
    socklen_type l = fromlen ? (socklen_type)*fromlen : 0;
    int r = recvfrom((uintptr_t)s, (char *)buf, len, flags, (sockaddr *)from, fromlen ? &l : 0);
    if (fromlen)
        *fromlen = (int)l;
    return r;
}

// ---- the game's UDP socket (CXNetLink 0x1B5D90..): the port offset on the ports ----
static unsigned short OffsetPort(unsigned short netPort, int sign)
{
    int p = ntohs(netPort);
    if (p == 0)
        return netPort;
    p += sign * PortOnlineGet().portOffset;
    return htons((unsigned short)(p & 0xFFFF));
}

int PortNetBind(uintptr_t s, const void *addr, int len)
{
    sockaddr_in a;
    memcpy(&a, addr, sizeof a < (size_t)len ? sizeof a : (size_t)len);
    a.sin_port = OffsetPort(a.sin_port, 1);
    // CXNetLink::Connect 0x1B5EE0 opens the socket at boot whenever NetConn reports any state (also '-ini', no
    // network); without a server it gets a port of the system's choice, so parallel offline runs never collide
    if (!PortOnlineGet().enabled)
        a.sin_port = 0;
    int r = bind(s, (sockaddr *)&a, sizeof a);
    if (!PortOnlineGet().enabled)
        fprintf(stderr, "deburn3: online: game UDP socket on a free port (no server)%s\n", r < 0 ? ": bind FAILED" : "");
    else
        fprintf(stderr, "deburn3: online: game UDP socket on port %d (the game's %d + offset %d)%s\n",
                ntohs(a.sin_port), ntohs(a.sin_port) - PortOnlineGet().portOffset, PortOnlineGet().portOffset,
                r < 0 ? ": bind FAILED" : "");
    return r;
}
int PortNetSendTo(uintptr_t s, const char *buf, int len, int flags, const void *to, int tolen)
{
    sockaddr_in a;
    memcpy(&a, to, sizeof a < (size_t)tolen ? sizeof a : (size_t)tolen);
    a.sin_port = OffsetPort(a.sin_port, 1);
    return sendto(s, buf, len, flags, (sockaddr *)&a, sizeof a);
}
int PortNetRecvFrom(uintptr_t s, char *buf, int len, int flags, void *from, int *fromlen)
{
    socklen_type l = fromlen ? (socklen_type)*fromlen : 0;
    int r = recvfrom(s, buf, len, flags, (sockaddr *)from, fromlen ? &l : 0);
    if (fromlen)
        *fromlen = (int)l;
    if (r >= 0 && from)
        ((sockaddr_in *)from)->sin_port = OffsetPort(((sockaddr_in *)from)->sin_port, -1);
    return r;
}

}
