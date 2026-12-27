// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/frontend/online/rankingchoice.cpp.
#include "frontend/online/rankingchoice.h"
#include "core/rdataconst.h"
extern const float g_k398CC0 = 240.0f;
#define FE_STANDIN_PLAY
#define FE_STANDIN_FADE
#define FE_DEFINE_SCREEN_GLOBALS
#include "../fe_standins.h"
#define ONL_ALIGNED_CALLEE
#define ONL_WIDGETS
#define ONL_ESCAPE_SCREEN_GLOBALS
#include "online_standins.h"

#include "frontend/widgetmgr.h"
#include "frontend/menudesc.h"
#include "core/textbank.h"
#include "common/xmmparam.h"
#include "common/align.h"
#include "assets/idlist.h"
#include "assets/events.h"
#include "assets/vehicledb.h"
#include "frontend/onlineflowscreens.h"
extern const CgsID g_crashEventIds[kNumCrashEventIds];
const CgsID g_crashEventIds[kNumCrashEventIds] = { 0x1111, 0x2222 };
extern const CgsID g_trackVariants[kNumTrackVariants];
const CgsID g_trackVariants[kNumTrackVariants] = { 0x3333, 0x4444 };
void *volatile g_escapeBE84c[] = { (void *)g_crashEventIds};
extern const int g_optionTextIds[36]; const int g_optionTextIds[36] = { 0x524, 0x525 };
void *volatile g_escapeBE84b[] = { &g_game.trackList};
// 0x158640 FindTrackIndex: cdecl, id on the stack.
int FindTrackIndex(CgsID id) { g_onlSink[12] = (int)id; g_onlClob(); return g_onlSink[13]; }
// 0xF0D30 CB3VOptionsSelectComponent::SetItemEnabled: this=ESI, on=AL, item=EDI (both kept across calls).
void CB3VOptionsSelectComponent::SetItemEnabled(int item, bool on)
{
    char *p = (char *)this;
    g_onlSink[3] = on;
    g_onlClob();
    g_onlSink[4] = p[1] + p[2];
    g_onlClob();
    g_onlSink[5] = p[3] + item;
    g_onlClob();
    g_onlSink[6] = p[4] + item;
    CVec2 v(1.0f, 2.0f);
    g_onlAlignedPtr = &v;
}
extern "C" char g_widgetMgrStorage[0x7640];
char g_widgetMgrStorage[0x7640];
#pragma comment(linker, "/alternatename:?g_widgetMgr@@3VCWidgetMgr@@A=_g_widgetMgrStorage")
static volatile float g_beF[4];
static volatile float s_krItemTextCentreX[9]; extern const float krItemTextCentreX[9] = { s_krItemTextCentreX[0], s_krItemTextCentreX[1], s_krItemTextCentreX[2], s_krItemTextCentreX[3], s_krItemTextCentreX[4], s_krItemTextCentreX[5], s_krItemTextCentreX[6], s_krItemTextCentreX[7], s_krItemTextCentreX[8] };
void *volatile g_escapeBE84[] = { &g_textBank, (void *)krItemTextCentreX, g_widgetMgrStorage };
// 0xEF170: this=ESI, header=EAX, centreX=XMM1, body on the stack (ret 4).
bool CB3VOptionsSelectComponent::Func_EF170(const SMenuHeader *header, float centreX, const SMenuBody *body)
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
    return true;
}
// 0xEF600: this on the stack, scale=XMM5, item/on on the stack, ret 0xC.
void CB3VOptionsSelectComponent::SetItem(int item, int on, float scale)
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

void CB3OnlineSelectTrackPage::Slot1() {}
CB3OnlineSelectTrackPage g_screenBE84;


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

extern "C" __declspec(dllexport) int HarnessEntry3()
{
    ALIGN_PROVIDER();
    return ((COnlineScreenSelection *)&g_screenBE84)->Func_B2520();    // 0x6F405: this=ESI
}
