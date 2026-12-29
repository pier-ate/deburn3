// Harness driver for src/frontend/flow/records.cpp.
#include "frontend/flow.h"
#include "frontend/flowscreens.h"
#include "common/conv.h"
#include "w4a_align.h"

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCB3MenuFlowFSM@@A=_g_menuFlowStorage")
extern "C" char g_screenMgrStorage[0xDD70];
char g_screenMgrStorage[0xDD70];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
extern "C" int __cdecl _purecall() { return 0; }

static void (*volatile g_clob)();
static volatile int g_sink[8];

// 0x89950: this=ESI (kept, never written), mode on the stack, ret 4.
bool __stdcall ShowRecordsSelect(CB3RecordsSelectPage *self, int mode)
{
    CONV_STACK(mode);
    W4A_NEEDS_ALIGNED();
    g_clob();
    CB3RecordsSelectPage *page = self;
    g_sink[1] = page->m_choiceA;
    g_clob();
    g_sink[2] = page->m_choiceB;
    g_sink[0] = mode;
    return true;
}

// esc511: the game's OpenDetail calls 0xD3AF0 with a constant `this` in EDI and 0xCAE70 with (a, b), then
// stores a and b into the screen and switches on a. These two callees give the stand-in the game's
// a=EAX / b=EBX (esc363's call-free forms gave a=ESI b=EDI at best).
struct OdThing { int x; };
OdThing g_odThing;
static __declspec(noinline) void OdEdiCallee(OdThing *t) { W4A_NEEDS_ALIGNED(); t->x = g_sink[0]; g_clob(); t->x++; }
static __declspec(noinline) void OdCallee(int a, int b) { g_sink[2] = a; g_sink[3] = b; g_clob(); }

// 0x80730: screen on the stack (ret 4), a=EAX, b=EBX (kept across calls).
bool __stdcall OpenDetail(CB3MyBurnoutRecordsPage *screen, int a, int b)
{
    CONV_STACK(screen);
    W4A_NEEDS_ALIGNED();
    g_clob();
    OdEdiCallee(&g_odThing);
    OdCallee(a, b);
    ((int *)screen)[1] = a;
    ((int *)screen)[2] = b;
    switch (a) {
    case 0: g_sink[4] = 0; g_clob(); break;
    case 1: g_sink[5] = 1; g_clob(); break;
    case 2: g_sink[6] = g_sink[7]; g_clob(); break;
    }
    return true;
}

CB3MyBurnoutRecordsState g_state2C8;
CB3RecordsSelectPage *volatile g_otherChoice;   // a second `this`, so the stand-in keeps it as a parameter
CB3MyBurnoutRecordsPage *volatile g_otherDetail;

extern "C" __declspec(dllexport) void HarnessEntry(int msg, int b, int c)
{
    CState *s = &g_state2C8;
    s->OnMessage(msg, 0, b, c);
    ShowRecordsSelect(g_otherChoice, b);
    OpenDetail(g_otherDetail, b, c);
}
