// Harness driver for src/frontend/flow/singleevent.cpp.
#include "core/inobject.h"
#include "frontend/toursetup.h"
#include "frontend/flow.h"
#include "vehicle/snapshotbuffer.h"
#include "common/conv.h"
#include "common/align.h"
#include "frontend/crasheventpick.h"
#include "assets/events.h"
#include "frontend/online/lobbypage.h"

extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCB3MenuFlowFSM@@A=_g_menuFlowStorage")
extern "C" char g_screenMgrStorage[0xDD70];
char g_screenMgrStorage[0xDD70];
#pragma comment(linker, "/alternatename:?g_screenMgr@@3VCScreenMgr@@A=_g_screenMgrStorage")
extern "C" int __cdecl _purecall() { return 0; }

static void (*volatile g_clob)();
static volatile int g_sink[8];

// 0x73CE0: this=ECX (copied to EDI), flag=AL, three stack args (ret 0xC).
bool CB3CrashJunctionSelectPage::Start(bool flag, int a, int b, int c)
{
    CONV_STACK(a);
    CONV_STACK(b);
    CONV_STACK(c);
    ALIGN_NEED();   // esc158: aligned in the game (alignscan: realign16); makes Finish an aligned frame
    g_sink[0] = flag;
    int t = (int)this + g_sink[6];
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
    return true;
}

// 0x8C920: this=ESI, mode=EAX.
bool CB3SingleEventGameOptionsPage::Start(int mode)
{
    ALIGN_NEED();   // esc158: plain ALIGNED in the game (alignscan)
    *(int *)((char *)this + 0x20) = mode;
    g_clob();
    g_sink[3] = (int)this;
    return true;
}

// Tour-pick globals (owners elsewhere).
#define g_requestWorldEnv IN_OBJECT(g_eventRequest, 0x14c, int *)  // 0x00463C3C
#define g_requestNumOpponents IN_OBJECT(g_eventRequest, 0x18, int *)  // 0x00463B08
#define g_fe_55BD84 IN_OBJECT(g_screenMgr, 0x29f4, int (*)[4])  // 0x0055BD84
#define g_singleEventPick IN_OBJECT(g_screenMgr, 0x2348, unsigned (*)[5])  // 0x0055B6D8
void *volatile g_escTour[] = { &g_tourEvent, &g_tourTrack, &g_requestNumOpponents, &g_tourSetup,
                               &g_requestWorldEnv, g_fe_55BD84, g_singleEventPick, &g_gameSubMode };

// 0x79FF0 (this=EDX): the real body.
void CMenuScreen::Reset()
{
    m_cursor = 0;
    m_count = 0;
    m_titleId = 0x128;
    for (int i = 0; i < 10; i++) {
        m_textIds[i] = 0x128;
        m_alwaysDisabled[i] = true;
        m_multiOnly[i] = false;
    }
    m_singlePad = false;
}

// 0x765E0 (this=EAX, scratch), plain ret; calls out.
static volatile int g_sinkAct[4];
bool CB3GenericVSelectPage::Activate()
{
    ALIGN_NEED();
    g_sinkAct[0] = m_count + m_cursor + m_titleId;
    g_clob();
    g_clob();
    return true;
}

// 0x74640 (picker=EAX, CgsID in EDX:EAX) and 0x1582D0 (CgsID on the stack, cdecl).
static volatile CgsID g_sinkId;
CgsID GetPickedCrashEvent(const SCrashEventPick *picker)
{
    ALIGN_NEED();
    g_sinkId = picker->m_index;
    g_clob();
    return g_sinkId;
}
CgsID GetEventTrack(CgsID event)
{
    ALIGN_NEED();
    g_sinkId = event;
    g_clob();
    return g_sinkId;
}

CB3OnePlayerModeSelectState g_state;

extern "C" __declspec(dllexport) void HarnessEntry(int msg, int a, int b, int c)
{
    CState *s = &g_state;
    s->OnMessage(msg, a, b, c);
}
