// Harness driver for src/frontend/widgets/C_vt_003AB570.cpp.
#define FE_WIDGETMGR
#define FE_FEFREE
#define FE_FREEROOT
#define FE_ALLOC
#include "widget_standins.h"

void C_vt_003AB570::Slot0(int arg) { g_feClob(); }   // elsewhere in the TU
C_vt_003AB570 g_widget;
#include "core/textbank.h"
extern const int g_modeTextIdsOn0[], g_modeTextIdsOn1[], g_modeTextIdsOff1[], g_modeTextIdsOff2[], g_modeTextIds3[], g_messageTextIds[];
CTextBank *g_textBank;                              // 0x004D532C
const int g_modeTextIdsOn0[16] = { 1, 2 };
const int g_modeTextIdsOn1[16] = { 3, 4 };
const int g_modeTextIdsOff1[16] = { 5, 6 };
const int g_modeTextIdsOff2[16] = { 7, 8 };
const int g_modeTextIds3[16] = { 9, 10 };
const int g_messageTextIds[16] = { 11, 12 };
unsigned short *g_feTextHeap;
extern const unsigned g_milestoneNeed[10] = { 2 };
typedef void (C_vt_003AB570::*PFN_BuildMilestoneTexts)();
PIN_METHOD(C_vt_003AB570, BuildMilestoneTexts, PFN_BuildMilestoneTexts);
int g_modeArg[2];
const unsigned short *volatile g_modeOut[2];
void *volatile g_textEscape[] = { &g_textBank, &g_widget, &g_feTextHeap };
const unsigned short *ModeTextOn(int index, int mode);
const unsigned short * __stdcall ModeTextOff(int index, int mode, C_vt_003AB570 *widget);

extern "C" __declspec(dllexport) void HarnessEntry()
{
    CFeWidget *w = &g_widget;
    w->Release();
    g_widget.BuildMilestoneTexts();
    g_modeOut[0] = (const unsigned short *)(int)g_widget.Func_D6320(g_modeArg[0], g_modeArg[1], g_modeArg[0], g_modeArg[1]);
    g_modeOut[0] = ModeTextOn(g_modeArg[0], g_modeArg[1]);
    g_modeOut[1] = ModeTextOff(g_modeArg[0], g_modeArg[1], &g_widget);
}
