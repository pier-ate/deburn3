// Stand-ins for the callees of src/eaonline/tagfield.cpp that are not decompiled yet (non-/GL, plain cdecl).
#include "eaonline/tagfield.h"

extern "C" {

int sprintf(char *pDst, const char *pFmt, ...)    // 0x243215 (CRT)
{
    return (int)pDst + (int)pFmt;
}

unsigned int NetTimeGetSeconds(void)    // 0x21C540: time(0)
{
    return 0x12345678;
}

int TagFieldSetRaw(char *pRecord, int iLength, const char *pField)    // 0x213280
{
    return iLength + (int)pField + (int)pRecord;
}

}
