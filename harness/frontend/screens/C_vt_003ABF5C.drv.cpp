// Harness driver for src/frontend/screens/C_vt_003ABF5C.cpp.
#define SS_R7B
#define SS_GLOBALS
#include "screen_standins.h"
#include "frontend/felobby.h"
#include "frontend/C_vt_003AB4C0.h"
#include "camera/cartables.h"

CFeLobby g_feLobby;
CFeHelpText g_fe_46889C;
const int g_carNameIds[NUM_CARS] = { 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31,
    32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60,
    61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77 };
void *volatile g_p19Escape[] = { &g_feLobby, &g_fe_46889C, &g_textBank };

// 0xBEA70: this=ECX, slot=EAX, returns EDX:EAX.
unsigned __int64 CFeLobby::SlotCar(int slot)
{
    ALIGN_NEED();
    g_ssSink[0] = slot;
    g_ssSink[5] <<= (int)this;
    g_ssClob();
    return ((unsigned __int64)g_ssSink[1] << 32) | (unsigned)g_ssSink[6];
}
// 0x158A60: cdecl, CgsID on the stack.
int FindCarIndex(CgsID id) { ALIGN_NEED(); g_ssSink[2] = (int)id + (int)(id >> 32); g_ssClob(); return g_ssSink[3]; }
// 0xCA090 SetHelp: this=EAX, help=EBX (two longer-lived locals take ESI/EDI), width=XMM0, list and b on the stack.
void C_vt_003AB4C0::SetHelp(const CFeHelpText *help, float width, CFeListPos *list, int b)
{
    ALIGN_NEED();
    CONV_STACK(list);
    CONV_STACK(b);
    g_ssF[11] = width;
    g_ssSink[2] = (int)this + m_layer;
    int x = g_ssSink[12] + 1;
    int y = g_ssSink[12] + 2;
    g_ssClob();
    g_ssSink[13] = x + (int)list + b;
    g_ssSink[14] = y + (int)help->text;
    g_ssClob();
    g_ssSink[15] = x + y + (int)help;
}
// 0xCAD90 (virtual slot 1, called directly): this=ECX.
void C_vt_003AB4C0::Release() { ALIGN_NEED(); ((CSsPinned *)this)->Touch(); }
void C_vt_003AB4C0::Slot0(int arg) { g_ssSink[4] = arg; }

void C_vt_003ABF5C::Slot0() {}
void C_vt_003ABF5C::Slot1() {}
C_vt_003ABF5C g_screen;

extern "C" __declspec(dllexport) void HarnessEntry()
{
    ALIGN_PROVIDER();               // the caller (0x80DE0) has an `and esp,-8` frame
    g_screen.Func_80FF0();          // 0x80EA5: this=ESI
}
