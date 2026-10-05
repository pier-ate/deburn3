// Harness driver for src/frontend/screens/C_vt_003AC044.cpp.
#define SS_GLOBALS
#define SS_SETTEXT
#include "screen_standins.h"
#include "frontend/C_vt_003AB4E0.h"
#include "core/textbank.h"
#include "cg1/wstring.h"

void FormatOneString(const UTF16 *const *arg, const UTF16 *fmt, UTF16 *dst);
void __fastcall FeSetScreenHeader(int mode, CgsID id);

int g_gameMode, g_fe_463AFC, g_fe_463B20;
unsigned char g_fe_463C63;
unsigned short *g_feTextHeap;
UTF16 g_playerNames[2][18];
void *volatile g_escapeHeader[] = { &g_gameMode, &g_fe_463AFC, &g_fe_463B20, &g_fe_463C63, &g_feTextHeap, g_playerNames };

// 0xBCEF0 FeLobbyPageTextId: page=EAX, cdecl.
int FeLobbyPageTextId(int page)
{
    g_ssSink[20] = page;
    g_ssClob();
    return g_ssSink[21];
}

extern "C" __declspec(dllexport) void HarnessEntry(const UTF16 *const *arg, const UTF16 *fmt, UTF16 *dst, int mode, CgsID id)
{
    FormatOneString(arg, fmt, dst);
    FeSetScreenHeader(mode, id);
}
