// Harness driver for src/frontend/screens/C_vt_003AC0A4.cpp.
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "audio/soundmgr.h"
#include "game/racers.h"
#include "gamemodes/modec.h"
#include "fx/fxtypes.h"
#include "game/raceobj.h"
#include "gamemodes/gamemode.h"
#include "vehicle/netsnapshot.h"
#include "gamemodes/moderules.standins.h"
#include "common/conv.h"
#include "common/align.h"

extern "C" char g_widgetMgrStorage[0x7640];
char g_widgetMgrStorage[0x7640];
#pragma comment(linker, "/alternatename:?g_widgetMgr@@3VCWidgetMgr@@A=_g_widgetMgrStorage")
extern "C" int __cdecl _purecall() { return 0; }

static void (*volatile g_clob)();
static volatile int g_sink[16];

CRaceState g_raceState;
CBreakerState g_breakerState;
float g_audioTime;
float g_audio4AE1FC;
int g_73B938;
void *volatile g_escape[] = { &g_raceState, &g_audioTime, &g_audio4AE1FC, &g_73B938, &g_widgetMgrStorage, &g_breakerState, &g_race, &g_session };

// 0xB69A0: this=EAX.
void C_vt_003AB488::ResetTally()
{
    g_sink[0] = (int)this;
    g_clob();
}
// 0xB5AE0 (slot 1, called directly): this=ECX.
void C_vt_003AB488::Release() { ALIGN_NEED(); g_sink[1] = (int)this; g_clob(); }
void C_vt_003AB488::Slot0(int arg) { g_sink[2] = arg; }
// 0xB5D80: type=EAX, arg=ECX, tally=EDX, extra on the stack (ret 4).
void __stdcall TallyStartRow(int type, int arg, C_vt_003AB488 *tally, int extra)
{
    CONV_STACK(extra);
    ALIGN_NEED();
    g_sink[3] = type;
    g_sink[4] = arg;
    g_sink[5] = (int)tally;
    g_clob();
    g_sink[6] = extra;
}
// 0xCA700: this, pos, last on the stack (ret 0xC).
void C_vt_003AB4C0::Func_CA700(int pos, bool last)
{
    CONV_STACK_THIS();
    CONV_STACK(pos);
    CONV_STACK(last);
    g_sink[7] = pos;
    g_clob();
    g_sink[8] = last;
}
void C_vt_003AB4C0::Slot0(int arg) { g_sink[9] = arg; }
void C_vt_003AB4C0::Release() { g_clob(); }

// 0x73490 (this=ESI, flag on the stack, ret 4).
void C_vt_003AC0A4::Func_73490(bool flag)
{
    CONV_STACK(flag);
    ALIGN_NEED();
    char *p = (char *)this;
    g_clob();
    g_sink[10] = p[8];
    g_sink[11] = flag;
    g_sink[12] = p[9];
}
// 0x73AE0-style session object: [g_session+0x1B8] slot 40 is called, +0x1BC compared with g_race.series.
CSnapSession *g_session;
CRaceObj g_race;
void C_vt_003AC0A4::Slot0() {}
void C_vt_003AC0A4::Slot1() {}
C_vt_003AC0A4 g_screen;
C_vt_003AB488 g_dummyTally;             // keeps the vtables (and so the declared convention of Release) alive
C_vt_003AB4C0 g_dummyHelp;

extern "C" __declspec(dllexport) bool HarnessEntry(C_vt_003AC0A4 *s, bool flag, int sel)
{
    bool r = false;
    ALIGN_PROVIDER();                   // the callers (0x72CC0, 0x73060) have `and esp,-8` frames

    s->Slot2();
    if (sel == 0)
        r = s->Func_72FE0();            // 0x72DFE: mov esi,...
    else if (sel == 1)
        s->Func_73950();                // 0x73290
    else if (sel == 2)
        s->Func_732E0();                // 0x73060 calls it with this in ESI
    else if (sel == 5)
        s->Func_73060();                // 0x72F22: mov eax,esi
    else
        s->Func_739F0(flag);            // 0x7321D
    return r;
}
