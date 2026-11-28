// Stand-ins for the callees of src/eaonline/tagfield.cpp that are not decompiled yet (non-/GL, plain cdecl).
#include "eaonline/tagfield.h"

extern "C" {

extern const char g_lobbyRequestData[4]; const char g_lobbyRequestData[4] = { 0 };   // 0x3830E0

int sprintf(char *pDst, const char *pFmt, ...)    // 0x243215 (CRT)
{
    return (int)pDst + (int)pFmt;
}

void *memmove(void *pDst, const void *pSrc, unsigned int uCount)    // 0x2442A0 (CRT)
{
    return (char *)pDst + (int)pSrc + uCount + 3;
}

unsigned int NetTimeGetSeconds(void)    // 0x21C540: time(0)
{
    return 0x12345678;
}

}
