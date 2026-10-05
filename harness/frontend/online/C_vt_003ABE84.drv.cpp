// Harness driver for src/frontend/online/C_vt_003ABE84.cpp.
#include "frontend/online/screens_C_vt_003ABE84.h"
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"
#define ONL_ALIGNED_CALLEE
#include "online_standins.h"

#include "frontend/widgetmgr.h"
#include "frontend/menudesc.h"
#include "core/textbank.h"
#include "common/xmmparam.h"
#include "common/align.h"
extern "C" char g_widgetMgrStorage[0x7640];
char g_widgetMgrStorage[0x7640];
#pragma comment(linker, "/alternatename:?g_widgetMgr@@3VCWidgetMgr@@A=_g_widgetMgrStorage")
static volatile float g_beF[4];
CTextBank   *g_textBank;
float        g_fe_572104[9];
void *volatile g_escapeBE84[] = { &g_textBank, g_fe_572104, g_widgetMgrStorage };
// 0xEF170: this=ESI, header=EAX, centreX=XMM1, body on the stack (ret 4).
void C_vt_003AB4C8::Func_EF170(const SMenuHeader *header, float centreX, const SMenuBody *body)
{
    CONV_STACK(body);
    ONL_ALIGNED_FRAME();
    g_onlSink[3] = (int)header;
    g_onlSink[11] = header->columns;
    g_beF[0] = centreX;
    XmmBusy1();
    g_beF[1] = centreX;
    g_onlSink[4] = (int)body + (int)this;
    g_onlClob();
    g_onlSink[5] = (int)this;
}
// 0xEF600: this on the stack, scale=XMM5, item/on on the stack, ret 0xC.
void C_vt_003AB4C8::SetItem(int item, int on, float scale)
{
    CONV_STACK_THIS();
    CONV_STACK(item);
    CONV_STACK(on);
    ONL_ALIGNED_FRAME();
    g_beF[2] = scale;
    XmmBusy5();
    g_beF[3] = scale;
    g_onlSink[6] = item + on;
    g_onlClob();
}

void COnlineScreen3ABE84::Slot1() {}
COnlineScreen3ABE84 g_screenBE84;

// 0xB2860: this=EDI (kept), calls out.
void COnlineScreen3ABE84::Func_B2860()
{
    ONL_ALIGNED_FRAME();
    char *p = (char *)this;
    g_onlClob();
    for (int i = 0; i < 4; i++) { g_onlClob(); g_onlSink[0] += p[i]; }
    g_onlSink[1] = p[5];
}
// 0xB2B90: this on the stack, ret 4.
void COnlineScreen3ABE84::Func_B2B90() { CONV_STACK_THIS(); ONL_ALIGNED_FRAME(); g_onlSink[2] = m_650; g_onlClob(); }

extern "C" __declspec(dllexport) void HarnessEntry()
{
    ONL_ALIGNED_FRAME();
    CScreen *s = &g_screenBE84;
    s->Slot0();
}

extern "C" __declspec(dllexport) void HarnessEntry2(unsigned short count)
{
    ALIGN_PROVIDER();
    g_screenBE84.ShowMenu(count);   // 0xB27B9: this=EDI
}
