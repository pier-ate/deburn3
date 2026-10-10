// Harness driver for src/frontend/screens/C_vt_003AC06C.cpp (m19: C_vt_003AC06C::Show 0x86F70; Slot0 0x871D0
// is still a B3_MVP draft).
#define SS_GLOBALS
#define SS_R7B
#define SS_SETTEXT
#define SS_REFRESH
#define SS_D4700
#define SS_ALLOC
#define SS_FADE
#define SS_SETUPRECT
#include "screen_standins.h"
#include "app/feloader.h"
#include "core/textbank.h"

int   g_fe_4D4248;
int   g_fe_4D4244;
float g_fe_56FDE8;
float g_fe_56FD58;
CVec4 g_feListColour;
CFeLoader g_feLoader;
void *volatile g_ac06cEscape[] = { &g_fe_4D4248, &g_fe_56FDE8, &g_fe_56FD58, &g_feListColour, &g_feLoader };

// 0x154A0 CFeLoader::Func_154A0: this=EDI, calls out.
void CFeLoader::Func_154A0()
{
    // A local live across the calls takes ESI, leaving EDI to `this` (headdu.drv.cpp).
    char *p = (char *)g_ssSink[27];
    g_ssClob();
    p[0x60] = pad[0x230];
    g_ssClob();
    p[0x61] = pad[0x231];
}
// 0x152E0 CFeLoader::StopMovie: this on the stack.
void CFeLoader::StopMovie()
{
    CONV_STACK_THIS();
    g_ssClob();
    g_ssSink[7] = (int)this;
}
// 0xB9C30 Start (this=ESI, mode on the stack, ret 4; holds a 16-aligned object) and 0xBA100 Update (this=ESI).
void C_vt_003AB4F0::Start(int mode)
{
    CONV_STACK(mode);
    ALIGN_NEED();
    g_ssClob();
    m_style = (char)mode;
    g_ssSink[8] = (int)this;
}
void C_vt_003AB4F0::Update()
{
    g_ssClob();
    g_ssSink[9] = (int)this;
    g_ssClob();
    g_ssSink[10] = (int)this;
}
// 0xCB5F0: this=EBX, arg on the stack, ret 4.
void C_vt_003AB5C0::Func_CB5F0(int arg)
{
    CONV_STACK(arg);
    ALIGN_NEED();
    g_ssClob();
    g_ssSink[11] = (int)this;
    g_ssClob();
    g_ssSink[12] = (int)this + arg;
}

extern "C" __declspec(dllexport) void HarnessEntry()
{
    C_vt_003AC06C *s = &g_screenMgr.m_s37F8;
    s->Show(g_ssSink[0], g_ssSink[1], g_ssSink[2] != 0, g_ssF[0]);     // 0x67880-style call: this=ECX, text=EAX
    s->Show(0xF90, 1, true, 0.5f);
}
