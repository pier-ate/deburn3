// Stand-ins for the callees of src/eaonline/tagfield.cpp that are not decompiled yet (non-/GL, plain cdecl).
#include "eaonline/tagfield.h"

extern "C" {

int sprintf(char *pDst, const char *pFmt, ...)    // 0x243215 (CRT)
{
    return (int)pDst + (int)pFmt;
}

// 0x2442A0 (CRT). It really moves the bytes (p4x): tools/difftest.py runs TagFieldSetRaw 0x213280 with it.
void *memmove(void *pDst, const void *pSrc, unsigned int uCount)
{
    char *pTo = (char *)pDst;
    const char *pFrom = (const char *)pSrc;

    if (pTo <= pFrom)
    {
        while (uCount-- != 0)
        {
            *pTo++ = *pFrom++;
        }
    }
    else
    {
        while (uCount-- != 0)
        {
            pTo[uCount] = pFrom[uCount];
        }
    }
    return pDst;
}

unsigned int NetTimeGetSeconds(void)    // 0x21C540: time(0)
{
    return 0x12345678;
}

}
