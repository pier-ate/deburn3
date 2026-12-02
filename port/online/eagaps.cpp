// PC port: what the decompiled EA online SDK (src/eaonline/) and the game's online code call that is not decompiled
// (docs/research/pc-port-online.md "Client side (on1)"): a few SDK functions written from the disassembly (port
// code, not matched), the CRT / kernel imports they use, and the names src/ gives functions that are decompiled
// under another name (linker aliases at the end of the file).
#include <port/online.h>

#include "eaonline/buddyclient.h"
#include "eaonline/dirtynetxbox.h"
#include "eaonline/eaonline_21c5c0.h"
#include "eaonline/lobbytracker.h"

#include <winsock2.h>
#include <windows.h>

#include <stdio.h>
#include <string.h>
#include <time.h>

extern "C" unsigned int g_auXnLast[2];  // 0x0041CD38 (dirtynetxbox.cpp: the key the last lookup registered)
// the SDK's default user table (XlUserCreate's argument in CXNetLink::Connect 0x1B5EE0): .rdata, entries of 16 bytes
extern "C" const char XlUserDefaultConfig[];  // 0x0036EEE8
// the online library's free hook (include/cg1/lobbyclient.h; slot 1 of the table at 0x7593D4)
extern void (*g_onlineFree)(void *mem);

extern "C" {

// ---- the clock: 0x243210 (jmp 0x1D2238, the kernel tick KeTickCount) under four names (aliases below) ----
unsigned int PortEaTick(void) { return GetTickCount(); }

// 0x20F9AE NetConnPlugStatus: the Ethernet link state (XNET_ETHERNET_LINK_ACTIVE | 100 Mbps | full duplex), no
// link without a server (CLobbyClient::PollPlugState 0x1B9A10 then logs out)
int NetConnPlugStatus(void) { return PortOnlineGet().enabled ? 1 | 2 | 8 : 0; }

// 0x1FEDC0 OnlineFree: jmp [g_onlineFree 0x7593D8]
void OnlineFree(void *p)
{
    if (p)
        g_onlineFree(p);
}

// ---- CRT / XAPI / kernel (non-LTCG code the SDK calls) ----
unsigned int CrtGetCurrentThreadId(void) { return GetCurrentThreadId(); }                 // 0x1D191E
void __stdcall CrtSleep(unsigned int ms) { Sleep(ms); }                                      // 0x1D161A
void *__stdcall CrtCreateThread(void *, unsigned int stack, void (*proc)(void), void *arg, unsigned int flags,
                                unsigned int *id)                                          // 0x1D18B0
{
    return CreateThread(0, stack, (LPTHREAD_START_ROUTINE)(void *)proc, arg, flags, (DWORD *)id);
}
int __stdcall CrtSetThreadPriority(void *h, int pri) { return SetThreadPriority(h, pri); }   // 0x1D1660
int __stdcall CrtCloseHandle(void *h) { return CloseHandle(h); }                             // 0x1D19FD
long CrtTime(long *t)                                                                         // 0x245D18 time()
{
    long v = (long)time(0);
    if (t)
        *t = v;
    return v;
}
char *EaFn_243880(char *dst, const char *src, unsigned int n) { return strncpy(dst, src, n); }   // 0x243880 strncpy
unsigned short __stdcall XdkNtohs(unsigned short v) { return ntohs(v); }                  // 0x33A271
unsigned int __stdcall XdkNtohl(unsigned int v) { return ntohl(v); }                      // 0x33A280

// xboxkrnl imports, called through __imp_ pointers: the Xbox RTL_CRITICAL_SECTION (28 bytes, EaCritSecT) holds a
// Windows CRITICAL_SECTION (24); KeWaitForSingleObject waits on the D3D device's fence event in CNetSession's
// tear-down 0xFC9F0 (the port's device has no such event: return at once)
static void __stdcall PortRtlEnter(void *cs) { EnterCriticalSection((CRITICAL_SECTION *)cs); }
static void __stdcall PortRtlLeave(void *cs) { LeaveCriticalSection((CRITICAL_SECTION *)cs); }
static void __stdcall PortRtlInit(void *cs) { InitializeCriticalSection((CRITICAL_SECTION *)cs); }
static long __stdcall PortKeWait(void *, int, int, unsigned char, void *) { return 0; }
void *PortImpRtlEnter = (void *)PortRtlEnter;
void *PortImpRtlLeave = (void *)PortRtlLeave;
void *PortImpRtlInit = (void *)PortRtlInit;
void *PortImpKeWait = (void *)PortKeWait;
static_assert(sizeof(EaCritSecT) >= sizeof(CRITICAL_SECTION), "critical section");

// ---- the SDK's socket layer (buddyclient.cpp 0x2207E0..), the functions not decompiled yet ----

// 0x1B35F0 (the game's ICF-folded getter of +0x18: the list's count) under two names
int BuddyListCount(void *p) { return *(int *)((char *)p + 0x18); }
int DirtyGetCount(void *p) { return *(int *)((char *)p + 0x18); }

// 0x220DF0 BuddySockControl(sock, selector, buf, len): 'bind' getsockname, 'peer' / 'conn' getpeername, 'stat' the
// connect state (select for writable / error, then getpeername): 1 connected, 0 not yet, -1 failed is kept in
// cConnected (+0x14); other selectors -1
int BuddySockControl(BuddySockT *sock, int sel, void *buf, int len)
{
    if (buf)
        memset(buf, 0, len);
    if (sock->iSocket == -1)
        return -7;
#if defined(__EMSCRIPTEN__)
    // the web build has no network (docs/research/pc-port-web.md): no socket ever connects
    (void)sel;
    return -1;
#else
    SOCKET s = (SOCKET)sock->iSocket;
    if (sel == 'bind') {
        int l = len;
        getsockname(s, (sockaddr *)buf, &l);
        return 0;
    }
    if (sel == 'peer' || sel == 'conn') {
        int l = len;
        getpeername(s, (sockaddr *)buf, &l);
        return 0;
    }
    if (sel != 'stat')
        return -1;
    if (sock->cConnected == 0) {
        fd_set w, e;
        FD_ZERO(&w);
        FD_ZERO(&e);
        FD_SET(s, &w);
        FD_SET(s, &e);
        timeval tv = {0, 0};
        if (select(1, 0, &w, &e, &tv) != 0) {
            if (e.fd_count > 0)
                sock->cConnected = -1;
            if (w.fd_count > 0)
                sock->cConnected = 1;
        }
    }
    if (sock->cConnected > 0) {
        sockaddr_in peer;
        int l = sizeof peer;
        if (getpeername(s, (sockaddr *)&peer, &l) < 0) {
            int err = WSAGetLastError();
            if (err == WSAENOTCONN)
                sock->cConnected = -1;
        }
    }
    return sock->cConnected > 0;
#endif
}

// 0x220830 the socket list's idle callback (EaCallbackAdd by SocketCreate 0x2208D0, run by the SDK's poll thread):
// each socket's periodic callback (+0x4C, period +0x44, argument +0x48, last run +0x40). The game also frees the
// closed sockets' free chain (0x41CFE8) here; that list is a file static of buddyclient.cpp the port cannot reach,
// so closed socket nodes (0x50 bytes each) are not freed
void BuddyClientFn220830(void *arg)
{
    unsigned int now = GetTickCount();
    EaLock(0);
    for (char *s = *(char **)arg; s; s = *(char **)s) {
        unsigned int period = *(unsigned int *)(s + 0x44);
        void (*fn)(void *, int, int) = *(void (**)(void *, int, int))(s + 0x4C);
        int last = *(int *)(s + 0x40);
        if (period && fn && last != -1 && now - (unsigned int)last > period) {
            *(int *)(s + 0x40) = -1;
            fn(s, 0, *(int *)(s + 0x48));
            now = GetTickCount();
            *(int *)(s + 0x40) = (int)now;
        }
    }
    EaUnlock(0);
}

// 0x220FC0 BuddyLookupResolve: polls the XNetDnsLookup result (+0x50; XNDNS: status, count, addresses): 1 and the
// first address (host order) at +4 when resolved, -1 when it failed, unchanged while pending (WSAEINPROGRESS)
int BuddyLookupResolve(BuddyLookupT *p)
{
    int *dns = (int *)p->pHandle;
    if (dns) {
        if (dns[0] == 0) {
            p->iStatus = 1;
            if (dns[1] > 0)
                p->uAddress = ntohl((unsigned int)dns[2]);
        } else if (dns[0] != WSAEINPROGRESS) {
            p->iStatus = -1;
        }
    }
    return p->iStatus;
}

// 0x21BA90 LobbyTrackerOnColumn, the reply to LobbyTrackerSetColumn's 'sdta' request (stats columns). Simplified:
// the column request ends and reports failure (the game reads the row size as an error), so a server reply can
// never reach a trap. The game's version copies the column's cells (TagFieldGetListItem per row).
void LobbyTrackerOnColumn(void *, void *, LobbyTrackerT *view)
{
    if (!view || !(view->iUnk08 & 2))
        return;
    view->iUnk08 ^= 2;
    view->iRowSize = -1;
}

}   // extern "C"

// ---- the game's session layer (src/net/), the names of SDK functions it calls ----

// 0x2147A0 SocketLookupNew. Its src/ body (NONMATCHING) takes no argument and parses a zero; the game's reads its
// one argument ([esp+0x10] after the frame, 0x214806): the peer's entry text, as BuddyHexParse's "$<hex>" (a
// behaviour bug of the decompilation, fixed here: parsing 0 would read address 1)
extern "C" int BuddyHexParse(__int64 *pValue, unsigned int uLength, const unsigned char *pText);
extern "C" void *DirtyMemAlloc(int iSize);
extern "C" void __stdcall XNetFn_3392B4(void *);
void *Crt_2147A0(void *entry, int, int, int)
{
    unsigned char *p = (unsigned char *)DirtyMemAlloc(0xC4);
    if (!p)
        return 0;
    memset(p, 0, 0xC4);
    if (g_auXnLast[0] || g_auXnLast[1]) {
        XNetFn_3392B4(g_auXnLast);
        g_auXnLast[0] = g_auXnLast[1] = 0;
    }
    if (entry)
        BuddyHexParse((__int64 *)(p + 0x80), 8, (const unsigned char *)entry);
    return p;
}
void Crt_214820(void *p) { SocketLookupFree((SocketLookupT *)p); }                                  // 0x214820
// on3: the peer lookups of NetPollLobbyPeer 0xFD9A0's link set-up (state 0 -> 1 -> 2), logged for tools/onlinetest.py
void Crt_214840(void *p, int ms, void *entry)
{
    fprintf(stderr, "deburn3: online: peer lookup of '%s' (port %d)\n", entry ? (const char *)entry : "", ms);
    SocketLookupStart((SocketLookupT *)p, ms, (const char *)entry);
}
int Crt_214910(void *p, int *addr, int *arg)
{
    int r = SocketLookupPoll((SocketLookupT *)p, (unsigned *)addr, arg);
    if (r)
        fprintf(stderr, "deburn3: online: peer lookup done: %u.%u.%u.%u port %d\n", ((unsigned)*addr >> 24) & 255,
                (*addr >> 16) & 255, (*addr >> 8) & 255, *addr & 255, arg ? *arg : -1);
    return r;
}
// 0x20CD0 (the ICF-folded empty function) under two names
void Crt_NullSub20CD0(void *) {}
struct LobbyApiRefT;
struct SLobbyEvent;
void LobbyEventTrace(LobbyApiRefT *, const SLobbyEvent *) {}
// 0x2425D0 the voice library's shutdown of the session's voice object (+0x91B8): voice is not ported, the object is
// never made (VoipStartup), and the game's own code returns at once when the library is not started (0x41D294 == 0)
void Crt_2425D0(void *) {}

// 0xFD7D0 (message 6's receive handler, NetPlayerAddSlot in C_vt_003AC6E8.cpp): the sender (arg 2 + 8) not
// ourselves (g_netSession+0x78): its player whose state (+0x4F0) is 2 goes to 3 and is flagged (+0x4B0)
struct CNetMsgHeader;
struct CNetSession;
void HandleFD7D0(CNetMsgHeader *, int from, CNetSession *)
{
    char *ns = (char *)0x572980;                    // g_netSession (the game reads it absolutely here)
    int id = *(int *)((char *)from + 8);
    if (id == *(int *)(ns + 0x78))
        return;
    int n = *(int *)(ns + 0x28);
    for (int i = 0; i < n; i++) {
        char *pl = ((char **)(ns + 8))[i];
        if (pl && *(int *)(pl + 8) == id) {
            if (*(int *)(pl + 0x4F0) == 2) {
                *(int *)(pl + 0x4F0) = 3;
                pl[0x4B0] = 1;
                fprintf(stderr, "deburn3: online: player %d linked (message 6)\n", id);
            }
            return;
        }
    }
}

// 0xFE100 (message 0x12's receive handler): from another player (msg+4), copies the message's 0x60-byte block
// (+0x10) to the buffer at 0x4D5144 when the message's bit 0 is set (and clears it), and flags the player (+0x4F8)
void HandleFE100(CNetMsgHeader *msg, int, CNetSession *session)
{
    char *m = (char *)msg, *ns = (char *)session;
    int id = *(int *)(m + 4);
    if (id == *(int *)(ns + 0x78))
        return;
    int n = *(int *)(ns + 0x28);
    for (int i = 0; i < n; i++) {
        char *pl = ((char **)(ns + 8))[i];
        if (pl && *(int *)(pl + 8) == id) {
            void *dst = *(void **)0x4D5144;
            if (!dst)
                return;
            if (m[0] & 1) {
                memcpy(dst, m + 0x10, 0x60);
                m[0] &= ~1;
            }
            pl[0x4F8] = 1;
            return;
        }
    }
}

// ---- other names of decompiled functions (src/ names some addresses twice) ----
#pragma comment(linker, "/alternatename:_NetConnElapsed=_PortEaTick")                   // 0x243210
#pragma comment(linker, "/alternatename:_ProtoAriesTick=_PortEaTick")
#pragma comment(linker, "/alternatename:_EaRand=_PortEaTick")
#pragma comment(linker, "/alternatename:_EaFn1D2238=_PortEaTick")                       // 0x1D2238
#pragma comment(linker, "/alternatename:_LobbyApiSetPlayInfo=_LobbyApiRoomDecode")      // 0x216810
#pragma comment(linker, "/alternatename:_TagFieldMerge=_TagFieldSetMulti")              // 0x213D40
#pragma comment(linker, "/alternatename:_EaDnsPoll=_EaDnsGetResult")                    // 0x2268C0
#pragma comment(linker, "/alternatename:_EaDnsQuery=_EaDnsAddUser")                     // 0x226860
#pragma comment(linker, "/alternatename:_EaSecFn226430=_EaSecPayloadLen")               // 0x226430
#pragma comment(linker, "/alternatename:_SocketFn_2206A0=_BuddyHexParse")               // 0x2206A0
#pragma comment(linker, "/alternatename:_NetConnAddrStatus=_BuddyLocalIp")              // 0x221290
#pragma comment(linker, "/alternatename:_NetConnControl=_BuddyXboxControl")             // 0x220F90
// 0xFD710 / 0xFD720: the session's lobby callbacks (include/frontend/online/onlinefe.h) = netsession.cpp's bodies
#pragma comment(linker, "/alternatename:?NetSessionLobbyCallbackA@@YAXPAX@Z=?Func_FD710@@YA_NPAXPAUCNetSession@@@Z")
#pragma comment(linker, "/alternatename:?NetSessionLobbyCallbackB@@YAXPAX@Z=?NotifyLobbyEvent@@YA_NHPAUCNetSession@@@Z")
// 0x1BA500: the 'SPAM' request's callback is the login callback
#pragma comment(linker, "/alternatename:?LobbyStateCallback@@YAXHHHPAVCLobbyClient@@@Z=?LobbyLoginCallback@@YAXHHHPAVCLobbyClient@@@Z")
// the kernel imports above
#pragma comment(linker, "/alternatename:__imp__RtlEnterCriticalSection@4=_PortImpRtlEnter")
#pragma comment(linker, "/alternatename:__imp__RtlLeaveCriticalSection@4=_PortImpRtlLeave")
#pragma comment(linker, "/alternatename:__imp__RtlInitializeCriticalSection@4=_PortImpRtlInit")
#pragma comment(linker, "/alternatename:__imp__KeWaitForSingleObject@20=_PortImpKeWait")
