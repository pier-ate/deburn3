// Harness driver for src/net/ipaddress.cpp. Call sites:
// - IpFromString: `push edi; call; mov [esi+0x56c],eax` (0x1B6A51, 0x1B6D12);
// - IpToString: `push ip; lea edx,[esp+x]; push edx; call` (0x1B7FE5, ...);
// - SeqDiff: a=AX (clock, 0 if 0xFFFF), b=CX (word load), window=DX=0x5555, result `cmp ax,0xb4`
//   (0x101D76);
// - SetAddress: `push ip; mov edx,esi; call` (0xFD932).
#include <stdio.h>
#include <stdarg.h>
#include "common/pin.h"

struct CNetPlayerAddr
{
    char     pad[0x14];
    char     addrText[16];
    unsigned addr;
    void SetAddress(unsigned int ip);
};

unsigned int   IpFromString(const char *text);
void           IpToString(char *text, unsigned int ip);
unsigned short SeqDiff(unsigned short a, unsigned short b, unsigned short window);

// CRT stand-ins (cdecl varargs). The indirect call makes LTCG treat EAX/ECX/EDX as clobbered.
static int CrtSink(const char *s) { return *s; }
static int (*volatile g_crt)(const char *) = CrtSink;
extern "C" int __cdecl sscanf(const char *s, const char *f, ...) { return g_crt(s) + g_crt(f); }
extern "C" int __cdecl _snprintf(char *b, size_t n, const char *f, ...) { return g_crt(b) + g_crt(f) + (int)n; }
PIN_FUNC(sscanf);
PIN_FUNC(_snprintf);

struct CPlayerStandIn
{
    CNetPlayerAddr  a;
    char            pad[0x56c - sizeof(CNetPlayerAddr)];
    unsigned int    ip;         // +0x56C
    char            pad2[0x4d84 - 0x570];
    unsigned short  stamp;      // +0x4D84
};

int  g_netClock;
char g_text[16];
int  g_late;

extern "C" __declspec(dllexport) void HarnessEntry(CPlayerStandIn *p, const char *s, unsigned int ip)
{
    p->ip = IpFromString(s);
    if (p->a.addr != ip) {
        char buf[16];
        IpToString(buf, ip);
        g_text[0] = buf[1];
    }
    if (p->stamp != 0xFFFF) {
        unsigned short clock = (unsigned short)g_netClock;
        if (clock == 0xFFFF)
            clock = 0;
        if (SeqDiff(clock, p->stamp, 0x5555) > 0xb4)
            g_late = 1;
    }
    p->a.SetAddress(ip);
}
