// Harness driver for src/cg1/online/C_vt_003AC7CC.cpp.
#include <string.h>
#include "cg1/xnetlink.h"
#include "common/pin.h"

// xonline.lib (Winsock/XNet), the CRT and EA's online library are ordinary machine code:
// standard conventions; escape the pointers they are given and write their out-buffers.
static void (*volatile g_lib)(int);
volatile int g_sink;
const void *volatile g_escape;
#define ESC(p) (g_escape = (const void *)(p))

extern "C" {
extern const char XlUserDefaultConfig[4] = { 2 };
void         NetConnStartup(const char *p) { ESC(p); g_lib(1); }
void         NetConnDisconnect() { g_lib(2); }
int          NetConnStatus(int sel, void *buf, int size) { ESC(buf); g_lib(3); return sel + size + g_sink; }
void         NetConnShutdown(int f) { g_lib(f + 4); }
void         NetConnIdle() { g_lib(5); }
const char  *SocketInAddrGetText(unsigned a) { g_lib(6); return (const char *)a + g_sink; }
XlUserRefT  *XlUserCreate(const char *p) { ESC(p); g_lib(7); return (XlUserRefT *)(p + g_sink); }
void         XlUserDestroy(XlUserRefT *r) { ESC(r); g_lib(8); }
const char  *XlUserGetRecord(XlUserRefT *r, int s) { ESC(r); g_lib(9); return (const char *)r + s; }
int          XlUserGetError(XlUserRefT *r, int s) { ESC(r); g_lib(10); return s + g_sink; }
void         XlUserSetState(XlUserRefT *r, int s) { ESC(r); g_lib(s + 11); }
int          XlUserGetState(XlUserRefT *r) { ESC(r); g_lib(12); return g_sink; }
int          XlUserGetLanguage(char *buf, int size) { ESC(buf); g_lib(13); buf[0] = (char)size; return g_sink; }
const char  *TagFieldFind(const char *rec, const char *tag) { ESC(rec); ESC(tag); g_lib(14); return rec + *tag; }
int          TagFieldGetNumber(const char *f, int def) { ESC(f); g_lib(15); return *f + def; }
int          TagFieldGetString(const char *f, char *buf, int size, const char *def) { ESC(f); ESC(buf); ESC(def); g_lib(16); buf[0] = *def; return size; }
int sprintf(char *buf, const char *fmt, ...) { ESC(buf); ESC(fmt); g_lib(17); buf[0] = *fmt; buf[1] = 0; return 1; }
char *strncpy(char *dst, const char *src, size_t n) { ESC(dst); ESC(src); g_lib(18); dst[0] = src[n]; return dst; }
}
PIN_FUNC(NetConnStartup); PIN_FUNC(NetConnDisconnect); PIN_FUNC(NetConnStatus); PIN_FUNC(NetConnShutdown);
PIN_FUNC(NetConnIdle); PIN_FUNC(SocketInAddrGetText); PIN_FUNC(XlUserCreate); PIN_FUNC(XlUserDestroy);
PIN_FUNC(XlUserGetRecord); PIN_FUNC(XlUserGetError); PIN_FUNC(XlUserSetState); PIN_FUNC(XlUserGetState);
PIN_FUNC(XlUserGetLanguage); PIN_FUNC(TagFieldFind); PIN_FUNC(TagFieldGetNumber); PIN_FUNC(TagFieldGetString);
PIN_FUNC(sprintf); PIN_FUNC(strncpy);

INT WSAAPI XNetUnregisterKey(const XNKID *k) { ESC(k); g_lib(20); return g_sink; }
DWORD WSAAPI XNetGetTitleXnAddr(XNADDR *a) { ESC(a); g_lib(21); a->ina.s_addr = g_sink; return g_sink; }
int WSAAPI closesocket(SOCKET s) { g_lib(22); return (int)s + g_sink; }
int WSAAPI WSAGetLastError() { g_lib(23); return g_sink; }
u_long WSAAPI htonl(u_long v) { g_lib(24); return v + g_sink; }
u_short WSAAPI htons(u_short v) { g_lib(25); return (u_short)(v + g_sink); }
int WSAAPI sendto(SOCKET s, const char *b, int n, int f, const struct sockaddr *to, int tl)
{ ESC(b); ESC(to); g_lib(26); return (int)s + n + f + tl; }
int WSAAPI recvfrom(SOCKET s, char *b, int n, int f, struct sockaddr *from, int *fl)
{ ESC(b); ESC(from); ESC(fl); g_lib(27); from->sa_family = (u_short)n; *fl = f; return (int)s + g_sink; }
int WSAAPI select(int n, fd_set *r, fd_set *w, fd_set *e, const struct timeval *t)
{ ESC(r); ESC(w); ESC(e); ESC(t); g_lib(28); r->fd_count = n; return g_sink; }
int WSAAPI send(SOCKET s, const char *b, int n, int f) { ESC(b); g_lib(29); return (int)s + n + f; }
int WSAAPI recv(SOCKET s, char *b, int n, int f) { ESC(b); g_lib(30); b[0] = (char)f; return (int)s + n; }
SOCKET WSAAPI socket(int a, int t, int p) { g_lib(31); return (SOCKET)(a + t + p + g_sink); }
int WSAAPI bind(SOCKET s, const struct sockaddr *a, int l) { ESC(a); g_lib(32); return (int)s + l; }
int WSAAPI ioctlsocket(SOCKET s, long c, u_long *a) { ESC(a); g_lib(33); *a = c; return (int)s; }
PIN_FUNC(XNetUnregisterKey); PIN_FUNC(XNetGetTitleXnAddr); PIN_FUNC(closesocket); PIN_FUNC(WSAGetLastError);
PIN_FUNC(htonl); PIN_FUNC(htons); PIN_FUNC(sendto); PIN_FUNC(recvfrom); PIN_FUNC(select); PIN_FUNC(send);
PIN_FUNC(recv); PIN_FUNC(socket); PIN_FUNC(bind); PIN_FUNC(ioctlsocket);

static int (*volatile g_pick)();
CXNetLink g_link;               // g_netSession + 0x92A8 (0x57BC28)
unsigned char *g_packet;
SXlUserList g_list;

// 0x1B7EF0 (online_001): packet in ECX, length in ESI.
extern "C" __declspec(dllexport) int HarnessParity(int len)
{
    g_pick();
    return CheckPacketParity(g_packet, len) ? 1 : g_sink;
}

// 0x6D195: `push eax` (key at +0x198).
extern "C" __declspec(dllexport) void HarnessKey(char *p)
{
    SetTitleKey(p + 0x198);
}

// 0xFC420 (session reset, link in ESI) and 0xFC5D0 (`lea eax, [edi+0x92a8]`).
extern "C" __declspec(dllexport) int HarnessSession(char *session)
{
    g_pick();
    reinterpret_cast<CXNetLink *>(session + 0x92a8)->Reset();
    g_pick();
    return reinterpret_cast<CXNetLink *>(session + 0x92a8)->Connect();
}

// 0xB3340: `push ebx; mov edi, 0x57bc28; call`.
extern "C" __declspec(dllexport) int HarnessUsers(char *p)
{
    SXlUserList *list = (SXlUserList *)(p + 0x6c);
    list->m_count = 0;
    return g_link.UpdateUsers(list) ? 1 : 0;
}

extern "C" __declspec(dllexport) int HarnessVirtual(CXNetLink *link, int which, void *buf)
{
    DWORD a, b;
    void *p;
    switch (which) {
    case 0: link->Disconnect(); break;
    case 1: link->SendTo(buf, which, 0x0a000001, 1000); break;
    case 2: return link->RecvFrom(&p, &a, &b);
    case 8: return link->GetType(1, 2);
    case 10: return link->Send(buf, 4);
    case 11: return link->Recv(buf, 4);
    }
    return 0;
}
