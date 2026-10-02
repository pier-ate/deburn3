// Harness driver for src/frontend/screens/screens_013.cpp: the call sites in 0x8F580.
#include "frontend/menuoption.h"
#include "core/textbank.h"

CTextBank *g_textBank;
COption g_items[8];
extern bool g_flag;
bool g_flag;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    g_items[0].InitAction(0x3C9, 0, 0);
    g_items[1].InitAction(0x3F9, !g_flag, 0);
}
