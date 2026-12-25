// Driver for src/eaonline/dirtynet.cpp (non-/GL EA online SDK, tools/srcsets.py): keeps every function referenced. (p4x)
#include "eaonline/dirtynetxbox.h"

extern "C" __declspec(dllexport) void HarnessEntry()
{
    SocketAddrToText((struct SockAddrT *)0x12345, (char *)0x23456, 20);
    SocketTextToAddr((struct SockAddrT *)0x12345, "1.2.3.4");
    SocketHtonl(0x01020304);
    SocketNtohl(0x01020304);
    SocketInAddrGetText(0x0A000001);
    SocketInTextGetAddr("10.0.0.1");
}
