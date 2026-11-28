// Driver for src/eaonline/protoaries.cpp (non-/GL EA online SDK, tools/srcsets.py): keeps every function referenced.
#include "eaonline/protoaries.h"

ProtoAriesT g_eaAries;
char g_eaAriesBuf[64];

extern "C" __declspec(dllexport) void HarnessEntry()
{
    char *pText;
    unsigned int uKind;
    unsigned int uType;

    ProtoAriesCreate(0x8000);
    ProtoAriesDestroy(&g_eaAries);
    ProtoAriesStatus(&g_eaAries, 'stat');
    ProtoAriesDisconnect(&g_eaAries);
    ProtoAriesControl(&g_eaAries, 1);
    ProtoAriesSetCert(&g_eaAries, g_eaAriesBuf, 0x54);
    ProtoAriesSend(&g_eaAries, 'ping', 0, g_eaAriesBuf, -1);
    ProtoAriesPeek(&g_eaAries, &uKind, &uType, &pText);
    ProtoAriesRecv(&g_eaAries, &uKind, &uType, g_eaAriesBuf, 64);
    ProtoAriesConnect(&g_eaAries, "host", 0x7F000001, 80);
}
