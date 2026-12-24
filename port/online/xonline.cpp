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
#include <sys/select.h>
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
    // on5: an override only; empty = the profile's name (PortOnlineName)
    Setting("name", "B3_ONLINE_NAME", v, sizeof v);
    Trim(v);
    snprintf(c.name, sizeof c.name, "%s", v);
    Setting("port_offset", "B3_ONLINE_PORTOFS", v, sizeof v);
    c.portOffset = v[0] ? atoi(v) : 40000;
    if (c.portOffset < 0 || c.portOffset > 64000)
        c.portOffset = 40000;
    // on6: NAT traversal (port/online/nat.cpp)
    Setting("nat", "B3_ONLINE_NAT", v, sizeof v);
    Trim(v);
    c.nat = !NoCaseCmp(v, "off", 4) || !NoCaseCmp(v, "0", 2) ? 0 : !NoCaseCmp(v, "relay", 6) ? 2 : 1;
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
                    "UDP port offset %d, nat %s\n", c.host, c.serverIp >> 24, (c.serverIp >> 16) & 255,
            (c.serverIp >> 8) & 255, c.serverIp & 255, c.serverPort, c.localIp >> 24, (c.localIp >> 16) & 255,
            (c.localIp >> 8) & 255, c.localIp & 255, c.name[0] ? c.name : "(the profile's name)", c.portOffset,
            c.nat == 0 ? "off" : c.nat == 2 ? "relay" : "auto");
}

// on5: a profile name character (UTF-16) in the gamertag character set: ASCII letters and digits as they are, a
// space, accented Latin-1 letters folded to their base letter (the profile's name entry offers the European
// letters for the French / German / ... menus); anything else is dropped (0)
char GamertagChar(unsigned ch)
{
    if ((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') || ch == ' ')
        return (char)ch;
    // U+00C0..U+00FF
    static const char fold[] = "AAAAAAACEEEEIIII" "DNOOOOO\0OUUUUYTs" "aaaaaaaceeeeiiii" "dnooooo\0ouuuuyty";
    if (ch >= 0xC0 && ch <= 0xFF)
        return fold[ch - 0xC0];
    return 0;
}

char s_lobbyName[16];

} // namespace

const char *PortOnlineName()
{
    const PortOnlineConfig &c = PortOnlineGet();
    if (c.name[0])
        return c.name;
    static char s_name[16];
    // g_playerNames[0] (0x4CFAD4, UTF16[18] per player: profile_002.cpp), the started profile's name, up to 8
    // characters in the game (a gamertag may have 15)
    const uint16_t *src = (const uint16_t *)(uintptr_t)0x4CFAD4;
    size_t n = 0;
    for (int i = 0; i < 17 && src[i] && n < 15; i++) {
        char ch = GamertagChar(src[i]);
        if (!ch || (ch == ' ' && (n == 0 || s_name[n - 1] == ' ')))
            continue;
        s_name[n++] = ch;
    }
    while (n && s_name[n - 1] == ' ')
        n--;
    s_name[n] = 0;
    if (!n)
        snprintf(s_name, sizeof s_name, "BURNOUT");
    return s_name;
}

const char *PortOnlineLobbyName() { return s_lobbyName; }

void PortOnlineSetLobbyName(const char *name)
{
    snprintf(s_lobbyName, sizeof s_lobbyName, "%s", name ? name : "");
}

namespace {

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
    // on5: the profile's name (or the [online] name override), read when the XBOX LIVE flow lists the accounts
    snprintf(u->szGamertag, sizeof u->szGamertag, "%s", PortOnlineName());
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
    PortOnlineSetLobbyName("");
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

// 0x339374 getsockname, 0x33937F getpeername, 0x3393AB select: BuddySockControl 0x220DF0 (src/eaonline/buddyclient.cpp)
int __stdcall XnetGetSockName(int s, void *addr, int *len)
{
    socklen_type l = (socklen_type)*len;
    int r = getsockname((uintptr_t)s, (sockaddr *)addr, &l);
    *len = (int)l;
    return r;
}
int __stdcall XnetGetPeerName(int s, void *addr, int *len)
{
    socklen_type l = (socklen_type)*len;
    int r = getpeername((uintptr_t)s, (sockaddr *)addr, &l);
    *len = (int)l;
    return r;
}
// the sets are Winsock's (a count, then the sockets), the time-out two 32-bit words
int __stdcall XnetSelect(int n, void *rd, void *wr, void *ex, const void *timeout)
{
#ifdef _WIN32
    return select(n, (fd_set *)rd, (fd_set *)wr, (fd_set *)ex, (const timeval *)timeout);
#else
    int *in[3] = {(int *)rd, (int *)wr, (int *)ex};
    fd_set host[3];
    int top = -1;
    for (int i = 0; i < 3; i++) {
        FD_ZERO(&host[i]);
        for (int k = 0; in[i] && k < in[i][0]; k++) {
            FD_SET(in[i][1 + k], &host[i]);
            top = in[i][1 + k] > top ? in[i][1 + k] : top;
        }
    }
    timeval tv = {0, 0};
    if (timeout) {
        tv.tv_sec = ((const int *)timeout)[0];
        tv.tv_usec = ((const int *)timeout)[1];
    }
    int r = select(top + 1, in[0] ? &host[0] : 0, in[1] ? &host[1] : 0, in[2] ? &host[2] : 0, timeout ? &tv : 0);
    for (int i = 0; i < 3; i++) {
        if (!in[i])
            continue;
        int kept = 0;
        for (int k = 0; r > 0 && k < in[i][0]; k++)
            if (FD_ISSET(in[i][1 + k], &host[i]))
                in[i][1 + kept++] = in[i][1 + k];
        in[i][0] = kept;
    }
    return r;
#endif
}
// 0x1D1608 WaitForSingleObject, on the event of a name lookup (XnetFn3398C9 above, always 1): the lookups finish at
// once. A lookup that needed no name service (a dotted quad) has no event and no result: the wait fails, as on the Xbox
int __stdcall CrtWaitForSingleObject(int event, unsigned int) { return event ? 0 : -1; }

// ---- the game's UDP socket (CXNetLink 0x1B5D90..): the port offset on the ports ----
static unsigned short OffsetPort(unsigned short netPort, int sign)
{
    int p = ntohs(netPort);
    if (p == 0)
        return netPort;
    p += sign * PortOnlineGet().portOffset;
    return htons((unsigned short)(p & 0xFFFF));
}

// ---- peer ports (on3, on5): every other player's wire address and port, as the lobby server hands them out
// (port/include/port/online.h). The game keys its players by IPv4 alone (CNetSession::Func_1B7EF0 compares the
// sender's address), so since on5 the server gives every player a virtual address of its own (127.219.x.y from its
// user ident) in every record the game reads, with the real address and port beside it (DBADDRn / DBUDPn): the map
// sends a datagram for <virtual>:1000 to <real>:<port> and reports a datagram from <real>:<port> as coming from
// <virtual>:1000. Any number of instances on one address (one PC, or one NAT) work. A server without virtual
// addresses (on3's: no DBADDRn) gives real = virtual: one instance per address (pc-port-online.md "Peer UDP ports").
namespace {
struct PeerPort { uint32_t ip; uint32_t realIp; int port; char name[16]; };
PeerPort s_peers[16];
int s_numPeers;

PeerPort *FindPeer(uint32_t ip)
{
    for (int i = 0; i < s_numPeers; i++)
        if (s_peers[i].ip == ip)
            return &s_peers[i];
    return 0;
}

PeerPort *FindPeerByWire(uint32_t realIp, int port)
{
    for (int i = 0; i < s_numPeers; i++)
        if (s_peers[i].realIp == realIp && s_peers[i].port == port)
            return &s_peers[i];
    return 0;
}
} // namespace

int PortNetLocalPort(void) { return PORT_GAME_UDP_PORT + PortOnlineGet().portOffset; }

static uintptr_t s_raceSock = (uintptr_t)~(uintptr_t)0;   // the game's race socket (PortNetBind)

// on6: CXNetLink::RecvFrom 0x1B6310 polls its socket with select() before recvfrom: a datagram that came over a
// peer's ICE connection (port/online/nat.cpp) makes the race socket readable too
int PortNetSelect(int n, void *readfds, void *writefds, void *exceptfds, const void *timeout)
{
    fd_set *rd = (fd_set *)readfds;
    if (rd && PortNatPending() && FD_ISSET(s_raceSock, rd) && !writefds && !exceptfds) {
        FD_ZERO(rd);
        FD_SET(s_raceSock, rd);
        return 1;
    }
    return select(n, rd, (fd_set *)writefds, (fd_set *)exceptfds, (timeval *)timeout);
}

// $B3_ONLINE_NETLOG=1: changes of the session's reliable out queue and of each player's type 9 message, logged as
// they are seen around the socket calls (on3's diagnostics)
extern "C" void PortOnlineFrame(void);
static void NetWatch();
// The lost player list (pc-port-online.md "The lost player list (on3, cause found by on4)"). SendPlayerList 0x102610
// posts a player's type 9 message (his link table, +0xC80) only when the table differs from the copy it last posted
// (+0x540). Whenever a player's OPPARAM (his car pick, 'gset' USERPARAMS) or the player count changes in the game
// record, CLobbyClient::PlayersChanged 0x1B98A0 fires the session's callback A (Func_FD710 -> Func_FD6B0 0xFD6B0):
// CNetSession::ResetMessages resets every player's message headers, and the players are listed again, the same
// records reused by Func_1B7D80 0x1B7D80 with their link state (3) and posted copy intact. A list posted before such
// a reset and not yet sent is lost, and the table no longer changes, so it is never posted again. That is the
// original's own behaviour (all of the chain matches); on Xbox Live a joiner's links (XNet lookup, key exchange) came
// up after its car pick, so its first post came after the reset. On the PC the links are up within frames of
// 'gjoi', and the joiner's car pick (its lobby page's first frame) resets the list it has just posted: the host
// never sees the joiner's links and its START never appears (UpdateNATData 0xA05B0 / AllPeersReady 0x102730).
// The minimal fix: a remote player whose message is back in its reset state (type -1, not pending) while its posted
// copy names players gets the posted copy cleared (-2), so the game's own SendPlayerList posts it again on its next
// call; once per reset (a cleared copy names no one, as in the race, where SendPlayerList is not called).
static void ReArmLostPlayerLists()
{
    if (!PortOnlineGet().enabled)
        return;
    char *ns = (char *)(uintptr_t)0x572980;          // g_netSession
    int np = *(const int *)(ns + 0x28);
    for (int i = 0; i < np && i < 8; i++) {
        char *p = ((char **)(ns + 8))[i];
        if (!p || *(const int *)(p + 0x4F0) != 3)
            continue;
        unsigned char flags = (unsigned char)p[0xC80];
        signed char type = (signed char)p[0xC83];
        int *sent = (int *)(p + 0x540);              // SPlayerTable sentIds[8], sentStates[8]
        bool posted = false;
        for (int k = 0; k < 8; k++)
            posted |= sent[k] >= 0;                  // -1 = an unused slot, -2 = already re-armed
        if (type == -1 && !(flags & 1) && posted) {
            for (int k = 0; k < 8; k++)
                sent[k] = -2;
            fprintf(stderr, "deburn3: online: player %d: the link list was reset before it was sent: posting it again\n",
                    *(const int *)(p + 8));
        }
    }
}

// once a frame from port/platform/testscript.cpp (PortTestScriptFrame, every Swap): the lost-list repair and the
// diagnostics' watch
#ifdef _WIN32
// on4 diagnostics: $B3_ONLINE_WATCHPOINT=1 puts a hardware write watch (DR0, main thread) on the type byte of the
// first remote player's pending type 9 message and logs every write (EIP + the code addresses on the stack, up to
// 80 hits); resolve them against build/port/<exe>.map. This is how on4 found the lost list's reset (FD6B0).
static void *s_wpAddr;
static int s_wpHits;
static LONG CALLBACK WatchVeh(EXCEPTION_POINTERS *ep)
{
    DWORD code = ep->ExceptionRecord->ExceptionCode;
    CONTEXT *c = ep->ContextRecord;
    if (code == 0xE0DB3001 || code == 0xE0DB3002) {
        c->ContextFlags |= CONTEXT_DEBUG_REGISTERS;
        c->Dr7 &= ~0x000F0003u;
        if (code == 0xE0DB3001) {
            c->Dr0 = (DWORD)(uintptr_t)s_wpAddr;
            c->Dr7 |= 0x00010001u;
        }
        return EXCEPTION_CONTINUE_EXECUTION;
    }
    if (code == EXCEPTION_SINGLE_STEP && (c->Dr6 & 1)) {
        c->Dr6 = 0;
        if (s_wpHits++ < 80) {
            static uintptr_t lo, hi;
            if (!lo) {
                char *b = (char *)GetModuleHandleA(0);
                IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(b + ((IMAGE_DOS_HEADER *)b)->e_lfanew);
                lo = (uintptr_t)b;
                hi = lo + nt->OptionalHeader.SizeOfImage;
            }
            char line[700];
            int n = snprintf(line, sizeof line, "deburn3: online: wp frame %u write %02X eip %08lX stack:",
                             *(const unsigned *)(uintptr_t)0x4A1EB4, *(unsigned char *)s_wpAddr, c->Eip);
            const DWORD *sp = (const DWORD *)(uintptr_t)c->Esp;
            for (int k = 0; k < 400 && n < (int)sizeof line - 12; k++)
                if (sp[k] >= lo && sp[k] < hi)
                    n += snprintf(line + n, sizeof line - n, " %08lX", sp[k]);
            fprintf(stderr, "%s\n", line);
        }
        return EXCEPTION_CONTINUE_EXECUTION;
    }
    return EXCEPTION_CONTINUE_SEARCH;
}
static void WatchpointDiag()
{
    static int on = -1;
    if (on < 0) {
        on = getenv("B3_ONLINE_WATCHPOINT") ? atoi(getenv("B3_ONLINE_WATCHPOINT")) : 0;
        if (on > 0)
            AddVectoredExceptionHandler(1, WatchVeh);
    }
    if (on <= 0 || s_wpAddr)
        return;
    char *ns = (char *)(uintptr_t)0x572980;
    int np = *(const int *)(ns + 0x28);
    for (int i = 0; i < np && i < 8; i++) {
        char *p = ((char **)(ns + 8))[i];
        if (p && (p[0xC80] & 1) && p[0xC83] == 9) {
            s_wpAddr = p + 0xC83;
            fprintf(stderr, "deburn3: online: wp armed on player[%d] +0xC83 (%p)\n", i, s_wpAddr);
            RaiseException(0xE0DB3001, 0, 0, 0);
            return;
        }
    }
}
#else
static void WatchpointDiag() {}
#endif

void PortOnlineFrame(void)
{
    WatchpointDiag();
    ReArmLostPlayerLists();
    NetWatch();
}
static void NetWatch()
{
    static int on = -1;
    if (on < 0)
        on = getenv("B3_ONLINE_NETLOG") ? atoi(getenv("B3_ONLINE_NETLOG")) : 0;
    if (on <= 0)
        return;
    const char *ns = (const char *)(uintptr_t)0x572980;
    static unsigned last[32][4];
    for (int i = 0; i < 32; i++) {
        const char *e = ns + 0xA0 + i * 0x14;
        const unsigned char *m = *(const unsigned char *const *)(e + 0xC);
        unsigned now[4] = {(unsigned)*(const int *)e, (unsigned)*(const int *)(e + 8), (unsigned)(unsigned char)e[0x10],
                           m ? (unsigned)(m[0] & 3) | (unsigned)m[3] << 8 : 0xFFFFu};
        if (memcmp(now, last[i], sizeof now)) {
            fprintf(stderr, "deburn3: online: watch out[%d] key %d last %d done %u msg flags %u type %02X\n", i,
                    (int)now[0], (int)now[1], now[2], now[3] & 3, now[3] >> 8);
            memcpy(last[i], now, sizeof now);
        }
    }
    // CNetSession::Func_FE410's marks (src/net/net_014.cpp: +0x30DE4 = -1.0f, +0x30DE8 = -1, +0x30DEC = 0) and the
    // menu flow's state, to tell its resets of the players' messages from others
    static unsigned lastFe[5];
    unsigned fe[5] = {*(const unsigned *)(ns + 0x30DE4), *(const unsigned *)(ns + 0x30DE8),
                      *(const unsigned *)(uintptr_t)0x567174, *(const unsigned *)ns, *(const unsigned *)(ns + 0x30A84)};
    if (memcmp(fe, lastFe, sizeof fe)) {
        fprintf(stderr, "deburn3: online: watch frame %u session +30DE4 %08X +30DE8 %08X flow %08X state0 %X phase %X\n",
                *(const unsigned *)(uintptr_t)0x4A1EB4, fe[0], fe[1], fe[2], fe[3], fe[4]);
        memcpy(lastFe, fe, sizeof fe);
    }
    static unsigned lastp[8][3];
    int np = *(const int *)(ns + 0x28);
    for (int i = 0; i < np && i < 8; i++) {
        const char *p = ((const char *const *)(ns + 8))[i];
        unsigned now[3] = {p ? (unsigned)(unsigned char)p[0xC80] | (unsigned)(unsigned char)p[0xC83] << 8 : 0xFFFFu,
                           p ? (unsigned)(*(const int *)(p + 0x540) + *(const int *)(p + 0x544) * 16) : 0,
                           p ? (unsigned)*(const int *)(p + 0x4F0) : 0};
        if (memcmp(now, lastp[i], sizeof now)) {
            fprintf(stderr, "deburn3: online: watch frame %u player[%d] id %d msg9 flags/type %04X sent %d link %d",
                    *(const unsigned *)(uintptr_t)0x4A1EB4, i, p ? *(const int *)(p + 8) : -1, now[0], (int)now[1],
                    (int)now[2]);
            if (p)
                fprintf(stderr, " (msg9 dest %02X rel %02X type %02X seq %d ack %d stamp %u; owner %p; player %p; "
                        "numPlayers %d, conns %d, free %d)",
                        (unsigned char)p[0xC81], (unsigned char)p[0xC82], (unsigned char)p[0xC83],
                        *(const int *)(p + 0xC84), *(const int *)(p + 0xC88), *(const unsigned short *)(p + 0xC8C),
                        *(void *const *)(p + 0xC), (const void *)p, np, *(const int *)(ns + 0x70),
                        *(const int *)(ns + 0x4C));
            fprintf(stderr, "\n");
            memcpy(lastp[i], now, sizeof now);
            if (p) {
                // the send slots (m_inSlots +0x2C, 0x18 bytes: type, size, message; m_numMsgSlots +0x4AC)
                char line[600];
                int n = snprintf(line, sizeof line, "deburn3: online: watch player[%d] slots:", i);
                int ns2 = *(const int *)(p + 0x4AC);
                for (int k = 0; k < ns2 && k < 24 && n < (int)sizeof line - 32; k++) {
                    const int *sl = (const int *)(p + 0x2C + k * 0x18);
                    const unsigned char *m = (const unsigned char *)(uintptr_t)sl[2];
                    n += snprintf(line + n, sizeof line - n, " %X:%X@+%X/%02X", sl[0], sl[1],
                                  m ? (unsigned)(m - (const unsigned char *)p) : 0, m ? m[0] : 0);
                }
                fprintf(stderr, "%s\n", line);
            }
        }
    }
}

// $B3_ONLINE_NETLOG=1: a histogram of the race messages' types (CNetMsgHeader +3, include/net/netmsg.h) both ways,
// every 50 datagrams (on3's diagnostics)
static void NetLog(int dir, const char *buf, int len)
{
    static int on = -1;
    if (on < 0)
        on = getenv("B3_ONLINE_NETLOG") ? atoi(getenv("B3_ONLINE_NETLOG")) : 0;
    if (on <= 0 || len < 4)
        return;
    static unsigned counts[2][256], total[2];
    counts[dir][(unsigned char)buf[3]]++;
    if (len >= 16 && (on > 1 || (unsigned char)buf[3] == 9 || (unsigned char)buf[3] == 6))
        fprintf(stderr, "deburn3: online: udp %s type %02X len %d flags %02X dest %02X rel %02X seq %d ack %d stamp %u\n",
                dir ? "in" : "out", (unsigned char)buf[3], len, (unsigned char)buf[0], (unsigned char)buf[1],
                (unsigned char)buf[2], *(const int *)(buf + 4), *(const int *)(buf + 8),
                *(const unsigned short *)(buf + 12));
    if (++total[dir] % 50)
        return;
    char line[1024];
    int n = snprintf(line, sizeof line, "deburn3: online: udp %s %u, by type:", dir ? "received" : "sent", total[dir]);
    for (int t = 0; t < 256 && n < (int)sizeof line - 16; t++)
        if (counts[dir][t])
            n += snprintf(line + n, sizeof line - n, " %02X:%u", t, counts[dir][t]);
    fprintf(stderr, "%s\n", line);
    if (!dir)
        return;
    // the game session's players (g_netSession 0x572980: m_players +8, m_numPlayers +0x28, local id +0x78, host id
    // +0x80; a CNetPlayer's id +8, link state +0x4F0, and the (id, state) table its last type 9 message reported
    // at +0x580 / +0x5A0: include/net/netsession_min.h)
    const char *ns = (const char *)(uintptr_t)0x572980;
    int np = *(const int *)(ns + 0x28);
    n = snprintf(line, sizeof line, "deburn3: online: session local %d host %d players %d:", *(const int *)(ns + 0x78),
                 *(const int *)(ns + 0x80), np);
    for (int i = 0; i < np && i < 8 && n < (int)sizeof line - 96; i++) {
        const char *p = ((const char *const *)(ns + 8))[i];
        if (!p) {
            n += snprintf(line + n, sizeof line - n, " [local]");
            continue;
        }
        // + the type 9 out message's flags (+0xC80) and the list SendPlayerList last built / sent (+0x500 ids,
        // +0x520 states, +0x540 / +0x560 the sent copy), first two entries
        const int *t = (const int *)(p + 0x500);
        n += snprintf(line + n, sizeof line - n, " [id %d link %d msg9 %02X list %d:%d %d:%d sent %d:%d %d:%d table",
                      *(const int *)(p + 8), *(const int *)(p + 0x4F0), (unsigned char)p[0xC80], t[0], t[8], t[1],
                      t[9], t[16], t[24], t[17], t[25]);
        for (int k = 0; k < 8; k++)
            if (((const int *)(p + 0x580))[k] != -1)
                n += snprintf(line + n, sizeof line - n, " %d:%d", ((const int *)(p + 0x580))[k],
                              ((const int *)(p + 0x5A0))[k]);
        n += snprintf(line + n, sizeof line - n, "]");
    }
    fprintf(stderr, "%s\n", line);
    // the reliable out queue (32 entries of 0x14 bytes at +0xA0: key, size, last send stamp, message, done;
    // CNetSession::Func_1B80C0 takes an entry only when done and the message's flag bit 0 is clear)
    int nfree = 0, ndone1 = 0;
    n = snprintf(line, sizeof line, "deburn3: online: session out queue (clock %u):", *(const unsigned short *)(ns + 0x88));
    for (int i = 0; i < 32; i++) {
        const char *e = ns + 0xA0 + i * 0x14;
        const unsigned char *m = *(const unsigned char *const *)(e + 0xC);
        bool done = e[0x10] != 0;
        if (done && m && !(m[0] & 1))
            nfree++;
        else if (done)
            ndone1++;
        else if (n < (int)sizeof line - 48)
            n += snprintf(line + n, sizeof line - n, " [%d key %d type %02X last %d]", i, *(const int *)e,
                          m ? m[3] : 0xFF, *(const int *)(e + 8));
    }
    fprintf(stderr, "%s free %d done-but-flagged %d\n", line, nfree, ndone1);
}

void PortNetSetPeer(uint32_t ip, uint32_t realIp, int port, const char *name)
{
    PeerPort *p = FindPeer(ip);
    if (port <= 0 || port > 0xFFFF) {
        if (p) {
            PortNatForget(p->ip);
            *p = s_peers[--s_numPeers];
        }
        return;
    }
    // on6: every remote player gets an ICE agent (port/online/nat.cpp; nothing when nat = off)
    PortNatPeer(ip, name);
    if (!realIp)
        realIp = ip;
    if (p && p->port == port && p->realIp == realIp && !strncmp(p->name, name ? name : "", sizeof p->name - 1))
        return;
    if (!p) {
        // a slot whose wire address another virtual address had (a player who left and came back under a new
        // ident) is taken over
        p = FindPeerByWire(realIp, port);
        if (p && p->ip != ip)
            PortNatForget(p->ip);
        if (!p) {
            if (s_numPeers == 16)
                return;
            p = &s_peers[s_numPeers++];
        }
    }
    p->ip = ip;
    p->realIp = realIp;
    p->port = port;
    snprintf(p->name, sizeof p->name, "%s", name ? name : "");
    if (realIp == ip)
        fprintf(stderr, "deburn3: online: peer '%s' at %u.%u.%u.%u: its race port %d is UDP %d\n", p->name, ip >> 24,
                (ip >> 16) & 255, (ip >> 8) & 255, ip & 255, PORT_GAME_UDP_PORT, port);
    else
        fprintf(stderr, "deburn3: online: peer '%s' at %u.%u.%u.%u: its race port %d is UDP %u.%u.%u.%u:%d\n",
                p->name, ip >> 24, (ip >> 16) & 255, (ip >> 8) & 255, ip & 255, PORT_GAME_UDP_PORT, realIp >> 24,
                (realIp >> 16) & 255, (realIp >> 8) & 255, realIp & 255, port);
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
    s_raceSock = s;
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
    NetWatch();
    PeerPort *p = ntohs(a.sin_port) == PORT_GAME_UDP_PORT ? FindPeer(ntohl(a.sin_addr.s_addr)) : 0;
    // on6: over the peer's ICE connection once it is up (port/online/nat.cpp); nat = relay drops the datagram
    // until then (the game's own reliability sends it again)
    if (p) {
        int via = PortNatSend(p->ip, buf, len);
        if (via != 0) {
            NetLog(0, buf, len);
            return len;
        }
    }
    a.sin_port = p ? htons((unsigned short)p->port) : OffsetPort(a.sin_port, 1);
    if (p)
        a.sin_addr.s_addr = htonl(p->realIp);
    int r = sendto(s, buf, len, flags, (sockaddr *)&a, sizeof a);
    NetLog(0, buf, len);
    static unsigned s_failed;
    if (r < 0 && ++s_failed <= 20)
        fprintf(stderr, "deburn3: online: udp send of %d bytes to %u.%u.%u.%u:%d FAILED (error %d)\n", len,
                ntohl(a.sin_addr.s_addr) >> 24, (ntohl(a.sin_addr.s_addr) >> 16) & 255,
                (ntohl(a.sin_addr.s_addr) >> 8) & 255, ntohl(a.sin_addr.s_addr) & 255, ntohs(a.sin_port),
                XnetGetLastError());
    static unsigned s_sent;
    if (r > 0 && (++s_sent == 1 || s_sent == 10 || s_sent == 100 || s_sent % 1000 == 0))
        fprintf(stderr, "deburn3: online: udp sent %u datagrams (last to %u.%u.%u.%u:%d)\n", s_sent,
                ntohl(a.sin_addr.s_addr) >> 24, (ntohl(a.sin_addr.s_addr) >> 16) & 255,
                (ntohl(a.sin_addr.s_addr) >> 8) & 255, ntohl(a.sin_addr.s_addr) & 255, ntohs(a.sin_port));
    if (Trace())
        fprintf(stderr, "deburn3: online: udp send %d bytes to port %d%s\n", len, ntohs(a.sin_port), r < 0 ? " FAILED" : "");
    return r;
}
int PortNetRecvFrom(uintptr_t s, char *buf, int len, int flags, void *from, int *fromlen)
{
    socklen_type l = fromlen ? (socklen_type)*fromlen : 0;
    NetWatch();
    // on6: a datagram that came over a peer's ICE connection first (port/online/nat.cpp)
    uint32_t vip;
    int nr = PortNatRecv(buf, len, &vip);
    if (nr >= 0) {
        if (from && fromlen && *fromlen >= (int)sizeof(sockaddr_in)) {
            sockaddr_in *f = (sockaddr_in *)from;
            memset(f, 0, sizeof *f);
            f->sin_family = AF_INET;
            f->sin_port = htons(PORT_GAME_UDP_PORT);
            f->sin_addr.s_addr = htonl(vip);
            *fromlen = sizeof(sockaddr_in);
        }
        if (nr > 0)
            NetLog(1, buf, nr);
        return nr;
    }
    int r = recvfrom(s, buf, len, flags, (sockaddr *)from, fromlen ? &l : 0);
    if (fromlen)
        *fromlen = (int)l;
    if (r >= 0 && from) {
        sockaddr_in *f = (sockaddr_in *)from;
        if (r > 0)
            NetLog(1, buf, r);
        static unsigned s_recv;
        if (r > 0 && (++s_recv == 1 || s_recv == 10 || s_recv == 100 || s_recv % 1000 == 0))
            fprintf(stderr, "deburn3: online: udp received %u datagrams (last from port %d)\n", s_recv,
                    ntohs(f->sin_port));
        PeerPort *p = FindPeerByWire(ntohl(f->sin_addr.s_addr), ntohs(f->sin_port));
        if (p) {
            f->sin_port = htons(PORT_GAME_UDP_PORT);
            f->sin_addr.s_addr = htonl(p->ip);
        } else
            f->sin_port = OffsetPort(f->sin_port, -1);
    }
    return r;
}

}
