// Driver for src/eaonline/eaonline_226500.cpp (non-/GL EA online SDK, tools/srcsets.py): keeps every function referenced.
#include "eaonline/eaonline_226500.h"

EaDnsInfoT g_eaInfo;
char g_eaBuf[0x100];
int g_eaLen;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    EaDnsListT *pList = EaDnsCreate();
    EaDnsAddUser(pList, (const unsigned char *)g_eaBuf, g_eaBuf, 4);
    EaDnsAddHost(pList, 0, g_eaBuf, 4);
    EaDnsGetResult(pList, g_eaBuf, &g_eaLen, &g_eaInfo);
    EaDnsDestroy(pList);
}
