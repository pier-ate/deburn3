// Harness driver for src/frontend/screens/C_vt_003AC0E8.cpp.
#define SS_GLOBALS
#define SS_FADE
#define SS_OPEN
#define SS_SETTEXT
#define SS_REFRESH
#include "screen_standins.h"
#include "frontend/p17_fe.h"
#include "game/savegame.h"
#include "gamemodes/savestate.h"
#include "../flow/w4a_align.h"

unsigned short *g_feTextHeap;
unsigned short *g_fe_467730[2];
CSaveDevice g_saveDevice;
void *volatile g_escapeP[] = { &g_feTextHeap, &g_fe_467730 };

// 0x1B4520: this in ECX, root in EAX.
int CSaveDevice::CountSaves(const char *root)
{
    g_ssSink[20] = (int)root << (int)this;
    g_ssClob();
    return g_ssSink[20];
}
// 0x18810: no arguments.
void StopSaveFlow() { g_ssClob(); g_ssSink[21] = 1; }
// 0x189C0: no arguments.
void ResetSaveFlows() { g_ssClob(); g_ssSink[22] = 1; g_ssClob(); }
// 0x70ED0: this on the stack, ret 4.
void CPopupView::Start()
{
    CONV_STACK_THIS();
    g_ssClob();
    g_ssSink[23] = m_result;
}

CPopupView *volatile g_otherPopup;

extern "C" __declspec(dllexport) void HarnessEntry(int id)
{
    CPopupViewEx *p = (CPopupViewEx *)g_otherPopup;
    p->Show();
    p->Notify(id);
}
