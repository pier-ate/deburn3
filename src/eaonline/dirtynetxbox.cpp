// EA online SDK: DirtyNetXbox, socket address helpers (.text 0x2147A0-0x214CD0, config/tu_split_eaonline.csv ea3).
// Non-/GL C compiled as C++ with C linkage (tools/srcsets.py).
#include "eaonline/dirtynetxbox.h"

extern "C" {

// sockaddr_in shaped (the address bytes sit at +4)
typedef struct SockAddrT
{
    unsigned short uFamily;     // +0x00
    unsigned short uPort;       // +0x02
    unsigned char aAddr[4];     // +0x04
    char aZero[8];              // +0x08
} SockAddrT;

void SocketAddrToText(SockAddrT *pAddr, char *pText, int iLen);         // 0x214AB0 ("a.b.c.d")
void SocketTextToAddr(SockAddrT *pAddr, const char *pText);             // 0x214A30

char g_acInAddrText[20]; // 0x41CD40

int __stdcall XOnlineTaskClose(void *pXnDns);                             // XDK 0x31AA8B
void OnlineFree(void *pMem);                                            // 0x1FEDC0 (CRT free)

typedef struct SocketLookupT
{
    char aUnk00[0x54];
    void *pXnDns;               // +0x54 XNetDnsLookup result, 0 when none
} SocketLookupT;

// FUNCTION: 0x00214820 _SocketLookupFree
void SocketLookupFree(SocketLookupT *pLookup)
{
    if (pLookup->pXnDns != 0)
    {
        XOnlineTaskClose(pLookup->pXnDns);
    }
    OnlineFree(pLookup);
}

// FUNCTION: 0x00214BF0 _SocketHtonl (NONMATCHING the game builds ecx = (x & 0xFF) << 8 with `xor ecx,ecx; mov ch,al` and reads the top byte from a reloaded argument; tried: mask-and-shift chain, (unsigned char) casts, (unsigned short)(x << 8); suspect: byte locals or a macro; best score 25)
unsigned int SocketHtonl(unsigned int uAddr)
{
    return (((((((unsigned char)uAddr << 8) | (unsigned char)(uAddr >> 8)) << 8) | (unsigned char)(uAddr >> 16)) << 8) | (uAddr >> 24));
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
