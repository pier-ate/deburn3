// Harness driver for src/frontend/screens/screens_022.cpp.
#define SS_R7B
#define SS_GLOBALS
#define SS_FADE
#define SS_SETTEXT
#define SS_REFRESH
#define SS_D4700
#include "core/inobject.h"
#include "screen_standins.h"
#include "frontend/felobby.h"
#include "frontend/C_vt_003AB4C8.h"
#include "frontend/menudesc.h"

// 0xB9620 Open: this and mode on the stack, ret 8; holds a 16-aligned object (realign16 frame).
static float *volatile g_p16;
bool CB3BackgroundComponent::Open(int mode)
{
    CONV_STACK_THIS();
    CONV_STACK(mode);
    __declspec(align(16)) float a16[4] = { 0, 0, 0, 0 };
    g_p16 = a16;
    g_ssClob();
    m_style = (char)mode;
    return true;
}

#define g_fe_559F8C IN_OBJECT(g_screenMgr, 0xbfc, char (*)[8])  // 0x00559F8C
extern char g_fe_3EAFD8[];
#define g_onlineActivePlayer IN_OBJECT(g_game, 0x7ba5, signed char *)  // 0x004AED45
float g_fe_572104[16];

// 0xEF170: this=ESI, header=EAX, centreX=XMM1, body on the stack (ret 4).
bool CB3VOptionsSelectComponent::Func_EF170(const SMenuHeader *header, float centreX, const SMenuBody *body)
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
    return true;
}
// 0xEF600: this on the stack, scale=XMM5, item/on on the stack, ret 0xC.
void CB3VOptionsSelectComponent::SetItem(int item, int on, float scale)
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

void C_vt_003AC0D0::Slot0() {}
void C_vt_003AC0D0::Slot1() {}
static C_vt_003AC0D0 g_screen;
static volatile bool g_inX;
void *volatile g_p22Escape[] = { g_fe_559F8C, &g_screen, g_fe_3EAFD8, &g_onlineActivePlayer,
                                 &g_textBank };   // esc417: the game re-reads g_textBank in the body loop

extern "C" __declspec(dllexport) void HarnessEntry()
{
    ALIGN_PROVIDER();               // the callers (0x674A0, 0x69460) have `and esp,-8` frames
    g_screen.Func_82FC0(g_inX);     // called from FlowOptionsResult (0x674A0) and 0x69460
}
