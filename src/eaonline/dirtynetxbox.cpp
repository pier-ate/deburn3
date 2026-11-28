// EA online SDK: DirtyNetXbox, socket address helpers (.text 0x2147A0-0x214CD0, config/tu_split_eaonline.csv ea3).
// Non-/GL C compiled as C++ with C linkage (tools/srcsets.py).
#include "eaonline/dirtynetxbox.h"
#include <string.h>   // memset / memcmp: intrinsics under /O2

extern "C" {

// sockaddr_in shaped (the address bytes sit at +4)
typedef struct SockAddrT
{
    unsigned short uFamily;     // +0x00
    unsigned short uPort;       // +0x02
    unsigned char aAddr[4];     // +0x04
    char aZero[8];              // +0x08
} SockAddrT;

char *SocketAddrToText(SockAddrT *pAddr, char *pText, int iLen);        // 0x214AB0 ("a.b.c.d")
int SocketTextToAddr(SockAddrT *pAddr, const char *pText);              // 0x214A30

char g_acInAddrText[20]; // 0x41CD40
unsigned int g_auXnLast[2];     // 0x41CD38 (the XNet address the last lookup object registered)

int __stdcall XOnlineTaskClose(void *pXnDns);                             // XDK 0x31AA8B
void __stdcall XNetFn_3392B4(void *pAddr);                              // XDK 0x3392B4 (stdcall, one argument)
void OnlineFree(void *pMem);                                            // 0x1FEDC0 (CRT free)
void *DirtyMemAlloc(int iSize);                                         // 0x1B9070
void SocketFn_2206A0(void *pDst, int iSize, int iValue);                // 0x2206A0 (another module)

typedef struct SocketLookupT
{
    char aUnk00[0x54];
    void *pXnDns;               // +0x54 XNetDnsLookup result, 0 when none
    char aUnk58[0x28];
    unsigned char aXnAddr[8];   // +0x80 filled by SocketFn_2206A0
    char aUnk88[0x3C];
} SocketLookupT;                // 0xC4 bytes

// FUNCTION: 0x002147A0 _SocketLookupNew (NONMATCHING ours keeps a zero in EBP (extra push/pop) and stores both auZero words after the cmpsd set-up; the game stores auZero[0] right after the memset, uses EAX for the zeroing and has a dead `xor edx,edx`; tried: memset of auZero / g_auXnLast (51); best score 45)
SocketLookupT *SocketLookupNew(void)
{
    SocketLookupT *pLookup;
    unsigned int auZero[2];

    pLookup = (SocketLookupT *)DirtyMemAlloc(sizeof(SocketLookupT));
    if (pLookup == 0)
    {
        return 0;
    }
    memset(pLookup, 0, sizeof(SocketLookupT));
    auZero[0] = 0;
    auZero[1] = 0;
    if (memcmp(g_auXnLast, auZero, sizeof(auZero)) != 0)
    {
        XNetFn_3392B4(g_auXnLast);
        g_auXnLast[0] = 0;
        g_auXnLast[1] = 0;
    }
    SocketFn_2206A0(pLookup->aXnAddr, 8, auZero[1]);
    return pLookup;
}

// FUNCTION: 0x00214820 _SocketLookupFree
void SocketLookupFree(SocketLookupT *pLookup)
{
    if (pLookup->pXnDns != 0)
    {
        XOnlineTaskClose(pLookup->pXnDns);
    }
    OnlineFree(pLookup);
}

// FUNCTION: 0x00214A30 _SocketTextToAddr (NONMATCHING the game indexes `[esi+ebp+4]` with i in ESI and pAddr in EBP and keeps the zero in dl; ours strength-reduces to a running pointer; tried: for and do-while loops; best score 73)
// "a.b.c.d" into the four address bytes; 0, or -1 (address cleared) when the text is not four numbers
int SocketTextToAddr(SockAddrT *pAddr, const char *pText)
{
    int i;

    i = 0;
    do
    {
        pAddr->aAddr[i] = 0;
        while ((*pText >= '0') && (*pText <= '9'))
        {
            pAddr->aAddr[i] = (unsigned char)((pAddr->aAddr[i] * 10) + (*pText & 15));
            pText++;
        }
        if (*pText != ((i >= 3) ? 0 : '.'))
        {
            pAddr->aAddr[1] = 0;
            pAddr->aAddr[0] = 0;
            pAddr->aAddr[3] = 0;
            pAddr->aAddr[2] = 0;
            return -1;
        }
        i++;
        pText++;
    } while (i < 4);
    return 0;
}

// the decimal digits of one address byte, no leading zeros
#define SOCKET_BYTE_TEXT(pOut, uByte)       \
    if ((uByte) > 99)                       \
    {                                       \
        *(pOut)++ = (char)(((uByte) / 100) + '0'); \
        (uByte) %= 100;                     \
    }                                       \
    if ((uByte) > 9)                        \
    {                                       \
        *(pOut)++ = (char)(((uByte) / 10) + '0'); \
        (uByte) %= 10;                      \
    }                                       \
    *(pOut)++ = (char)((uByte) + '0');

// FUNCTION: 0x00214AB0 _SocketAddrToText (NONMATCHING the game divides with `mov ecx,100; cdq; idiv ecx` and reuses the remainder in edx (a divisor that is not folded to a multiply), ours uses the multiply-by-reciprocal; tried: `#pragma optimize("s")` (198, worse); suspect: variable divisors / a /Os-style helper; best score 136)
// "a.b.c.d" into pText (needs 16 characters); returns pText
char *SocketAddrToText(SockAddrT *pAddr, char *pText, int iLen)
{
    char *pOut = pText;
    int iByte;

    if (iLen <= 0)
    {
        return 0;
    }
    if (iLen < 16)
    {
        *pText = '\0';
        return 0;
    }
    iByte = pAddr->aAddr[0];
    SOCKET_BYTE_TEXT(pOut, iByte)
    *pOut++ = '.';
    iByte = pAddr->aAddr[1];
    SOCKET_BYTE_TEXT(pOut, iByte)
    *pOut++ = '.';
    iByte = pAddr->aAddr[2];
    SOCKET_BYTE_TEXT(pOut, iByte)
    *pOut++ = '.';
    iByte = pAddr->aAddr[3];
    SOCKET_BYTE_TEXT(pOut, iByte)
    *pOut = '\0';
    return pText;
}

// FUNCTION: 0x00214BF0_SocketHtonl (NONMATCHING the game builds ecx = (x & 0xFF) << 8 with `xor ecx,ecx; mov ch,al` and reads the top byte from a reloaded argument; tried: mask-and-shift chain, (unsigned char) casts, (unsigned short)(x << 8); suspect: byte locals or a macro; best score 25)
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
