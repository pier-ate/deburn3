// Harness driver for src/frontend/flow/flow_014.cpp.
#include "frontend/flow.h"
#include "frontend/screenmgr.h"
#include "frontend/loadscreen.h"
#include "game/raceobj.h"
#include "app/racetask.h"
#include "app/feloader.h"
#include "gamemodes/task.h"
#include "track/series.h"
#include "vehicle/netsnapshot.h"
#include "render/graphicsmgr.h"
#include "common/conv.h"
#include "w4a_align.h"
#include "frontend/vehiclepick.h"
#include "frontend/randomunlock.h"
#include "frontend/menuflow.h"
#include "assets/vehicledb.h"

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
CFeLoader g_feLoader;
CSnapSession *g_session;
bool g_raceOver;
CgsID g_raceMusicId;
CFrontEndRequest g_frontEndRequest;
CGraphicsManager g_graphicsManager;
void *volatile g_escape[] = { &g_race, &g_frontEndRequest, &g_raceMusicId, &g_graphicsManager, &g_raceOver, &g_session };

int *g_lsBase;
// 0x2D5B0: this=EDX, stage=EAX.
// esc45: the global goes to ECX and this to EDX through a pinned __fastcall sink (recipe 16).
static void __fastcall LsSink(int a, int b) { g_sink[4] = a; g_sink[5] = b; }
static void (__fastcall *volatile g_lsSink)(int, int) = LsSink;
void CSeries::LoadStage(int stage)
{
    LsSink((int)g_lsBase, (int)this);
    m_stage = stage;
    g_sink[0] = stage;
    g_clob();
}
// 0x172F0: this=EAX, one stack arg (ret 4).
void CRaceObj::Set2f0(CFeLoader *t)
{
    if (mode == 5) {
        thing = t;
        state = 6;
    }
}
// 0x17310: this=EAX, returns al.
bool CRaceObj::IsShowingReplay() { g_sink[2] = (int)this; g_clob(); return g_sink[3] != 0; }
// 0x61E40: this=ESI.
void CFrontEndRequest::Func_61E40()
{
    g_clob();
    g_sink[4] = (int)this;
    g_clob();
    g_sink[5] += (int)this;
}
// 0x85F70: this=EBX, two stack args (ret 8).
void C_vt_003ABEEC::Activate(bool a, bool instant)
{
    CONV_STACK(a);
    CONV_STACK(instant);
    W4A_NEEDS_ALIGNED();
    int x = g_sink[6] + 1;
    int y = g_sink[6] + 2;
    g_clob();
    g_sink[7] = x + a;
    g_sink[8] = y + instant;
    g_clob();
    g_sink[9] = x + y;
    g_sink[10] = (int)this;
    g_sink[11] = (int)this + x;
}

// The task in session+0x1BC (virtual slot 6 = +0x18).
struct CTaskImpl : CTask
{
    void Slot0() { g_sink[12] = 0; }
    void Slot1() { g_sink[12] = 1; }
    void Slot2() { g_sink[12] = 2; }
    void Slot3() { g_sink[12] = 3; }
    void Slot4() { g_sink[12] = 4; }
    void Slot5() { g_sink[12] = 5; }
    void Slot6() { g_sink[12] = 6; }
    void Slot7() { g_sink[12] = 7; }
};
CTaskImpl g_taskKeep;
void *volatile g_keep = &g_taskKeep;


// Tour pick (0x6B380) stand-ins and globals.
CgsID g_tourTracks[8];
bool g_fe_463C63, g_fe_463C64;
int g_fe_463B14, g_fe_463B18;
// An extern array the compiler never sees defined, so a store through it may alias the other tour globals (the
// game keeps reloading g_fe_463B14 inside the fill loop).
extern "C" int g_tourFillStorage[16];
int g_tourFillStorage[16];
#pragma comment(linker, "/alternatename:?g_fe_463B2C@@3PAHA=_g_tourFillStorage")
void *volatile g_escTour[] = { g_tourTracks, &g_fe_463C63, &g_fe_463C64, &g_fe_463B14, &g_fe_463B18 };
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
// 0x74640 (picker=EAX, CgsID in EDX:EAX). Ours takes the picker in ECX (tried: real body, noinline real body).
static volatile CgsID g_sinkId;
CgsID GetPickedVehicle(const SVehiclePick *picker)
{
    int index = picker->m_index;
    W4A_NEEDS_ALIGNED();
    g_sinkId = index;
    g_clob();
    return g_sinkId;
}
// 0x8D630: no arguments, u64 in EDX:EAX.
CgsID PickRandomUnlocked()
{
    g_clob();
    return g_sinkId;
}
// 0x85700: this=EBX.
static int g_actArr[8];
static int g_actN;
bool C_vt_003AC0E0::Activate()
{
    g_clob();
    int *p = g_actArr;
    for (int n = g_actN; n; n--, p++) {
        g_clob();
        *p = n;
    }
    g_sink[13] = (int)this;
    g_sink[14] += (int)this;
    return true;
}
C_vt_003AC16C g_state158;

C_vt_003AC118 g_state090;

extern "C" __declspec(dllexport) void HarnessEntry(int msg, int b, int c)
{
    CState *s = &g_state090;
    s->OnMessage(msg, 0, b, c);
    CState *t = &g_state158;
    t->OnMessage(msg, 0, b, c);
}
#include "flow_013.state.cpp"
