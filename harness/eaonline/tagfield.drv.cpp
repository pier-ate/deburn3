// Driver for src/eaonline/tagfield.cpp. The EA online SDK is non-/GL code (tools/srcsets.py), so the call sites do
// not shape the callees; the driver only keeps every function referenced (/OPT:REF) and supplies the callees the TU
// leaves undefined.
#include "eaonline/tagfield.h"

char g_eaTagBuf[64];

extern "C" __declspec(dllexport) void HarnessEntry()
{
    TagFieldCopyStr(g_eaTagBuf, 64, "x");
    TagFieldFind(g_eaTagBuf, "NAME");
    TagFieldDelete(g_eaTagBuf, "NAME");
    TagFieldSetNumber(g_eaTagBuf, 64, "N", 5);
    TagFieldSetFlags(g_eaTagBuf, 64, "F", 5);
    TagFieldGetNumber(g_eaTagBuf, 0);
    TagFieldGetFlags(g_eaTagBuf, 0);
    TagFieldGetAddress(g_eaTagBuf, 0);
    TagFieldGetToken(g_eaTagBuf, 0);
    TagFieldSetDate(g_eaTagBuf, 64, "D", 0);
    TagFieldGetTime(g_eaTagBuf, 0);
    TagFieldSetToken(g_eaTagBuf, 64, "T", 5);
    TagFieldSetText(g_eaTagBuf, 64, "T", g_eaTagBuf);
    TagFieldSetMulti(g_eaTagBuf, 64, "a=b");
    TagFieldGetDate(g_eaTagBuf, 0, 0, 0, 0, 0, 0, 0);
    TagFieldSetAddress(g_eaTagBuf, 64, "A", 0x7F000001);
    TagFieldSetString(g_eaTagBuf, 64, "S", "v");
    TagFieldSetHex(g_eaTagBuf, 64, "H", g_eaTagBuf, 4);
    TagFieldSetCrypt(g_eaTagBuf, 64, "C", "K", "v");
    TagFieldGetListItem(g_eaTagBuf, g_eaTagBuf, 64, "d", 1, ',');
    TagFieldGetString(g_eaTagBuf, g_eaTagBuf, 64, "d");
    TagFieldGetHex(g_eaTagBuf, (unsigned char *)g_eaTagBuf, 64);
    TagFieldSetRaw(g_eaTagBuf, 64, "N=1");
    TagFieldGetStruct(g_eaTagBuf, g_eaTagBuf, 64, "l*");
}
