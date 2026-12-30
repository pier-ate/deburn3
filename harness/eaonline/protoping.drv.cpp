// Driver for src/eaonline/protoping.cpp (non-/GL EA online SDK, tools/srcsets.py): keeps every function referenced.
#include "eaonline/protoping.h"

ProtoPingResponseT g_eaInfo;
char g_eaBuf[0x100];
int g_eaLen;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    ProtoPingRefT *pList = ProtoPingCreate();
    ProtoPingRequest(pList, (const unsigned char *)g_eaBuf, g_eaBuf, 4);
    ProtoPingRequestServer(pList, 0, g_eaBuf, 4);
    ProtoPingResponse(pList, g_eaBuf, &g_eaLen, &g_eaInfo);
    ProtoPingDestroy(pList);
}
