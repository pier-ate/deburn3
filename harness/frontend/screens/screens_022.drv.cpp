// Harness driver for src/frontend/screens/screens_022.cpp.
#define SS_R7B
#define SS_GLOBALS
#define SS_FADE
#define SS_SETTEXT
#define SS_REFRESH
#define SS_D4700
#include "screen_standins.h"
#include "frontend/felobby.h"
#include "frontend/C_vt_003AB4C8.h"
#include "frontend/menudesc.h"

// 0xB9620 Open: this and mode on the stack, ret 8; holds a 16-aligned object (realign16 frame).
static float *volatile g_p16;
bool C_vt_003AB4F0::Open(int mode)
{
    CONV_STACK_THIS();
    CONV_STACK(mode);
    __declspec(align(16)) float a16[4] = { 0, 0, 0, 0 };
    g_p16 = a16;
    g_ssClob();
    m_style = (char)mode;
    return true;
}

char g_fe_559F8C[8];
char g_fe_3EAFD8[0x40];
signed char g_onlineActivePlayer;
float g_fe_572104[16];

// 0xEF170: this=ESI, header=EAX, centreX=XMM1, body on the stack (ret 4).
void C_vt_003AB4C8::Func_EF170(const SMenuHeader *header, float centreX, const SMenuBody *body)
{
    CONV_STACK(body);
    SS_NEED();
    g_ssSink[3] = (int)header;
    g_ssSink[4] = header->columns;
    g_ssF[0] = centreX;
    XmmBusy1();
    g_ssF[1] = centreX;
    g_ssSink[5] = (int)body + (int)this;
    g_ssClob();
    g_ssSink[6] = (int)this;
}
// 0xEF600: this on the stack, scale=XMM5, item/on on the stack, ret 0xC.
void C_vt_003AB4C8::SetItem(int item, int on, float scale)
{
    CONV_STACK_THIS();
    CONV_STACK(item);
    CONV_STACK(on);
    SS_NEED();
    g_ssF[2] = scale;
    XmmBusy5();
    g_ssF[3] = scale;
    g_ssSink[7] = item + on;
    g_ssClob();
}
// The bool overload shares the 0xEF600 body (same symbol address, both declared).
void C_vt_003AB4C8::SetItem(int item, bool on, float scale) { SetItem(item, (int)on, scale); }

void C_vt_003AC0D0::Slot0() {}
void C_vt_003AC0D0::Slot1() {}
static C_vt_003AC0D0 g_screen;
static volatile bool g_inX;
void *volatile g_p22Escape[] = { g_fe_559F8C, &g_screen, g_fe_3EAFD8, &g_onlineActivePlayer };

extern "C" __declspec(dllexport) void HarnessEntry()
{
    ALIGN_PROVIDER();               // the callers (0x674A0, 0x69460) have `and esp,-8` frames
    g_screen.Func_82FC0(g_inX);     // called from FlowOptionsResult (0x674A0) and 0x69460
}
