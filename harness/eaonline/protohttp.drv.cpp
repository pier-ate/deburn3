// Driver for src/eaonline/protohttp.cpp (non-/GL EA online SDK, tools/srcsets.py): keeps every function referenced.
#include "eaonline/protohttp.h"

ProtoHttpT g_eaHttp;
char g_eaBuf[64];

extern "C" __declspec(dllexport) void HarnessEntry()
{
    ProtoHttpCreate(16);
    ProtoHttpDestroy(&g_eaHttp);
    ProtoHttpRequest(&g_eaHttp, g_eaBuf, 3);
    ProtoHttpUpdate(&g_eaHttp);
    ProtoHttpStatus(&g_eaHttp, 'done');
    ProtoHttpRecv(&g_eaHttp, g_eaBuf, 1, 64);
}
