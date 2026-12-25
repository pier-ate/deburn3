// Driver for src/eaonline/netconnxbox.cpp (non-/GL EA online SDK, tools/srcsets.py): keeps every function referenced.
#include "eaonline/netconnxbox.h"

extern "C" __declspec(dllexport) void HarnessEntry()
{
    NetConnStartup("");
    NetConnClose();
    NetConnStatus('open', 0, 0);
    NetConnShutdown(0);
    NetConnQuery("", (void *)0x23456, 16);
    NetConnConnect((const void *)0x12345, "dev");
}
