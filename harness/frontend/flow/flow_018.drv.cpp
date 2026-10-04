// Harness driver for src/frontend/flow/flow_018.cpp.
#include "frontend/p17_fe.h"
#include "audio/soundmgr.h"
#include "app/racetask.h"
#include "app/feloader.h"
#include "gamemodes/task.h"
#include "vehicle/netsnapshot.h"
#include "common/conv.h"
#include "w4a_align.h"

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCMenuFlow@@A=_g_menuFlowStorage")
extern "C" char g_screenMgrStorage[0xDD70];
char g_screenMgrStorage[0xDD70];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
extern "C" int __cdecl _purecall() { return 0; }

static void (*volatile g_clob)();
static volatile int g_sink[16];

CRaceObj g_race;
CFeFade g_feFade;
void *g_feCurrentScreen;
bool g_feFlag_55927D;
int g_fe_463AF0;
int g_fe_463AFC;
float g_audioTime;
CgsID g_raceMusicId;
CFeLoader g_feLoader;
CSnapSession *g_session;
bool g_fe_463D49, g_fe_463D4A, g_fe_463D4E, g_fe_463D4F;
unsigned short *g_fe_467730[2];
void *volatile g_escape[] = { &g_race, &g_feFade, &g_raceMusicId, &g_fe_463AFC };

// 0x63670: this=EAX, calls out.
void CFeFade::Reset() { char *d = (char *)this; d[0] = 0; d[1] = 0; g_clob(); }
// 0x2D510: this=ECX.
void CSeriesNextView::Slot5() {
    W4A_NEEDS_ALIGNED(); g_sink[0] = (int)this; g_clob(); }
// 0x72600: this=EBX, two stack args.
void CScreenView0D78::Show(int code, int textId)
{
    CONV_STACK(code);
    CONV_STACK(textId);
    W4A_NEEDS_ALIGNED();
    int a = g_sink[1] + 1;
    int b = g_sink[1] + 2;
    g_clob();
    g_sink[2] = a;
    g_sink[3] = b;
    g_clob();
    g_sink[4] = a + b;
    g_sink[5] = (int)this;
    g_sink[14] = (int)this + a;
}
// 0x78DD0: this=EBX, value=EAX.
void CScreenView2A08::Func_78DD0(int value)
{
    g_sink[6] = value;
    W4A_NEEDS_ALIGNED();
    int a = g_sink[1] + 1;
    int b = g_sink[1] + 2;
    g_clob();
    g_sink[7] = a;
    g_sink[8] = b;
    g_clob();
    g_sink[9] = a + b;
    g_sink[10] = (int)this;
    g_sink[15] = (int)this + b;
}
// 0x8D790: screen on the stack, ret 4.
void __stdcall Func_8D790(C_vt_003ABF14 *screen)
{
    CONV_STACK(screen);
    g_clob();
    g_sink[11] = (int)screen;
}
// 0x89DC0: flag=AL, screen on the stack, ret 4.
bool C_vt_003ABE0C::Func_89DC0(bool flag)
{
    C_vt_003ABE0C *screen = this;
    CONV_STACK_THIS();
    g_sink[12] = flag;
    g_clob();
    g_sink[13] = (int)screen;
    return true;
}
// 0x73CE0: this=ECX (copied to EDI), flag=AL, three stack args (ret 0xC).
void C_vt_003ABEBC::Start(bool flag, int a, int b, int c)
{
    CONV_STACK(a);
    CONV_STACK(b);
    CONV_STACK(c);
    g_sink[0] = flag;
    int t = (int)this + g_sink[6];
    W4A_NEEDS_ALIGNED();
    int i = g_sink[7] + a + b + c;
    int j = g_sink[8];
    g_clob();
    g_sink[2] = i;
    g_sink[3] = j;
    g_sink[9] = t;
    g_clob();
    g_sink[4] = i;
    g_sink[10] = j;
    g_sink[11] = t;
}
// 0x87AD0 / 0x87B40: this=EAX, list=ECX, a on the stack (ret 4).
bool CMaskScreenView::Func_87AD0(const unsigned short *list, bool a)
{
    CONV_STACK(a);
    ((char *)this)[0] = 1;
    int n1 = g_sink[9];
    g_sink[1] = n1 << (int)list;
    W4A_NEEDS_ALIGNED();
    g_clob();
    g_sink[2] = a;
    return g_sink[3] != 0;
}
bool CMaskScreenView::Func_87B40(const unsigned short *list, bool a)
{
    CONV_STACK(a);
    ((char *)this)[1] = 1;
    int n4 = g_sink[9];
    g_sink[4] = n4 << (int)list;
    W4A_NEEDS_ALIGNED();
    g_clob();
    g_sink[5] = a;
    return g_sink[6] != 0;
}
// 0x87BA0: this=EAX, a and list on the stack (ret 8).
bool CMaskScreenView::Func_87BA0(bool a, const unsigned short *list)
{
    CONV_STACK(a);
    CONV_STACK(list);
    ((char *)this)[2] = 1;
    W4A_NEEDS_ALIGNED();
    g_clob();
    g_sink[7] = a + (int)list;
    return g_sink[8] != 0;
}

C_vt_003AC1D8 g_state228;
C_vt_003AC1C8 g_state528;
CFlowSel1C4 g_sel1;
CFlowSel1D4 g_sel2;

// Stand-ins for 0x6B920 / 0x6C410 (the callers).
extern "C" __declspec(dllexport) void HarnessEntry(int msg, int b, int code, bool a)
{
    CState *s = &g_state228;
    s->OnMessage(msg, 0, b, 0);
    s = &g_state528;
    s->OnMessage(msg, 0, b, 0);
    FlowStepA(&g_sel1, code);
    FlowStepB(&g_sel1, a, (signed char)code);
    FlowStepC(&g_sel2);
}
