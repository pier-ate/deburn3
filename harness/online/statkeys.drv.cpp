// Harness driver for src/online/statkeys.cpp.
#include "frontend/widgetmgr.h"
#include "frontend/online/onlinefe.h"
#include "net/netsession_min.h"
#include "online/statkeys.h"
#include "common/pin.h"
CTextBank *g_textBank;
#define ONL_WIDGETMGR
#define ONL_POLL
#define ONL_CCC90
#define ONL_PROMPTTEXTS
#define ONL_ERRORTEXT
#include "../frontend/online/online_standins.h"

extern "C" char g_netSessionStorage[0x30E00];
char g_netSessionStorage[0x30E00];
#pragma comment(linker, "/alternatename:?g_netSession@@3UCNetSession@@A=_g_netSessionStorage")

extern "C" __declspec(dllexport) void HarnessEntry(int code)
{
    ShowLobbyError(code);
}
