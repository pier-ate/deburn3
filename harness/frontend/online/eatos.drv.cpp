// Harness driver for src/frontend/online/eatos.cpp.
#include "frontend/online/screens_eatos.h"
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"
CTextBank *g_textBank;
#define ONL_WIDGETMGR
#define ONL_ESCAPE_SCREEN_GLOBALS
#include "online_standins.h"

extern const unsigned g_eaMonthDays[13];
const unsigned g_eaMonthDays[13] = { 118, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
void *g_fe_57C1C4;
ProtoHttpRefT *g_fe_57C1B8;
void *(*g_onlineAlloc)(int size, int flags);
void (*g_onlineFree)(void *mem);
static void *volatile g_crtEsc[8];
extern "C" void ProtoHttpDestroy(ProtoHttpRefT *http) { g_crtEsc[0] = http; g_onlClob(); }
PIN_FUNC(ProtoHttpDestroy);

void COnlineScreen3ABF3C::Slot0() {}
COnlineScreen3ABF3C g_screenDob;
SEaEntry g_entries[4];

extern "C" __declspec(dllexport) void HarnessEntry(int n)
{
    g_screenDob.ClampMonth();           // this in ECX
    g_screenDob.ClampDay();             // this in EAX
    g_entries[n & 3].Init(n, (char)n, n * 3);
}
