// EA online SDK: DirtyNet, socket address text and byte order (.text 0x214A30-0x214CD0, config/tu_split_eaonline.csv).
// Non-/GL C compiled as C++ with C linkage (tools/srcsets.py). (p4x) An object of its own: a function that calls one
// further down in its file is written behind it, and SocketLookupPoll 0x214910 (dirtynetxbox.cpp), which calls
// SocketHtonl, stands in front of all of these; the zero data agree (0x41CD38 dirtynetxbox.cpp's, 0x41CD40 this file's).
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

char g_acInAddrText[20]; // 0x41CD40

// The decimal digits at pText into *pByte; returns the first character after them. Through the byte's address the
// index in SocketTextToAddr stays an index, as in the game.
static __forceinline const char *SocketParseByte(unsigned char *pByte, const char *pText)
{
    *pByte = 0;
    while ((*pText >= '0') && (*pText <= '9'))
    {
        *pByte = (unsigned char)((*pByte * 10) + (*pText & 15));
        pText++;
    }
    return pText;
}

// FUNCTION: 0x00214A30 _SocketTextToAddr (k1s 73 -> MATCH: the digit loop as an inlined helper that takes the byte's
// address. Earlier notes: the game indexes `[esi+ebp+4]` with i in ESI and pAddr in EBP and keeps the zero in dl; ours strength-reduces to a running pointer; tried: for and do-while loops; best score 73)
// "a.b.c.d" into the four address bytes; 0, or -1 (address cleared) when the text is not four numbers
int SocketTextToAddr(SockAddrT *pAddr, const char *pText)
{
    int i;

    i = 0;
    do
    {
        pText = SocketParseByte(&pAddr->aAddr[i], pText);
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
        *(pOut)++ = (char)(((uByte) / 10) + '0'); \
        (uByte) %= 10;                      \
    }                                     \
    if ((uByte) > 9)                        \
    {                                       \
        *(pOut)++ = (char)(((uByte) / 10) + '0'); \
        (uByte) %= 10;                      \
    }                                       \
    *(pOut)++ = (char)((uByte) + '0');

// FUNCTION: 0x00214AB0 _SocketAddrToText (k1s 136 -> MATCH: a byte over 99 writes its tens digit in the same arm; ours
// left a zero tens digit out ("10.105.0.1" as "10.15.0.1"). Earlier notes, wrong: the game divides with `mov ecx,100; cdq; idiv ecx` and reuses the remainder in edx (a divisor that is not folded to a multiply), ours uses the multiply-by-reciprocal; tried: `#pragma optimize("s")` (198, worse); suspect: variable divisors / a /Os-style helper; best score 136)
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

// FUNCTION: 0x00214BF0 _SocketHtonl
// the mirror of SocketNtohl: the word stored into a byte array and read back byte by byte (ea16e: every shift /
// mask expression of the value itself scored 25-31; the array gives the game's `mov ch, al` and the reload)
unsigned int SocketHtonl(unsigned int uAddr)
{
    unsigned char aByte[4];

    *(unsigned int *)aByte = uAddr;
    return (((((aByte[0] << 8) | aByte[1]) << 8) | aByte[2]) << 8) | aByte[3];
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
