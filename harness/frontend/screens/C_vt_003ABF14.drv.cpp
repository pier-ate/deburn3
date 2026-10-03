// Harness driver for src/frontend/screens/C_vt_003ABF14.cpp.
#include "cg1/xnetlink.h"

int XNetLinkTakePending(CXNetLink *link);
extern "C" char g_xnetLinkStorage[sizeof(CXNetLink)];
char g_xnetLinkStorage[sizeof(CXNetLink)];
#pragma comment(linker, "/alternatename:?g_xnetLink@@3VCXNetLink@@A=_g_xnetLinkStorage")
extern CXNetLink g_xnetLink;

extern "C" __declspec(dllexport) int HarnessEntry()
{
    return XNetLinkTakePending(&g_xnetLink);
}
