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
    TagFieldGetNumber(g_eaTagBuf, 0);
    TagFieldGetFlags(g_eaTagBuf, 0);
    TagFieldGetAddress(g_eaTagBuf, 0);
    TagFieldGetToken(g_eaTagBuf, 0);
}
