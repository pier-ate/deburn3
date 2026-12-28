// EA online SDK: DirtyNet, socket addresses as text and their byte order. C code, compiled without /GL (see tagfield.cpp).
// It must be a file of its own, apart from dirtynetxbox.cpp: the order of the functions and of the zero data in memory
// (0x41CD38 is dirtynetxbox.cpp's, 0x41CD40 this file's) shows that the original had two.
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

// FUNCTION: 0x00214A30 _SocketTextToAddr
// "a.b.c.d" into the four address bytes; 0, or -1 (address cleared) when the text is not four numbers. An empty number
// counts as 0, one over 255 isn't noticed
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

// FUNCTION: 0x00214AB0 _SocketAddrToText
// "a.b.c.d" into pText; returns pText, or 0 when iLen is below 16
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
// the mirror of SocketNtohl: the word stored into a byte array, which must stay, and read back byte by byte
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

// The address a.b.c.d as a number has a in its highest byte, here and in SocketInTextGetAddr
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
