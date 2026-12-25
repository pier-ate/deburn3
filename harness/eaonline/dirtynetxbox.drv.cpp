// Driver for src/eaonline/dirtynetxbox.cpp (non-/GL EA online SDK, tools/srcsets.py): keeps every function referenced.
#include "eaonline/dirtynetxbox.h"

extern "C" __declspec(dllexport) void HarnessEntry()
{
    SocketLookupNew((const char *)0x1234);
    SocketLookupStart((struct SocketLookupT *)0x12345, 1000, (const char *)0x23456);
    unsigned int uAddr;
    int iDone;
    SocketLookupPoll((struct SocketLookupT *)0x12345, &uAddr, &iDone);
    SocketLookupFree((struct SocketLookupT *)0x12345);
}
