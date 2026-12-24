// Driver for src/eaonline/dirtynetxbox.cpp (non-/GL EA online SDK, tools/srcsets.py): keeps every function referenced.
#include "eaonline/dirtynetxbox.h"

extern "C" __declspec(dllexport) void HarnessEntry()
{
    SocketLookupNew((const char *)0x1234);
    SocketAddrToText((struct SockAddrT *)0x12345, (char *)0x23456, 20);
    SocketTextToAddr((struct SockAddrT *)0x12345, "1.2.3.4");
    SocketLookupStart((struct SocketLookupT *)0x12345, 1000, (const char *)0x23456);
    unsigned int uAddr;
    int iDone;
    SocketLookupPoll((struct SocketLookupT *)0x12345, &uAddr, &iDone);
    SocketLookupFree((struct SocketLookupT *)0x12345);
    SocketHtonl(0x01020304);
    SocketNtohl(0x01020304);
    SocketInAddrGetText(0x0A000001);
    SocketInTextGetAddr("10.0.0.1");
}
