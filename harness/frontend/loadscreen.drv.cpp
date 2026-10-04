// Harness driver for src/frontend/loadscreen.cpp.
#include "frontend/loadscreen.h"
#include "frontend/fesprite.h"
#include "hud/hudwidget.h"
#include "game/savegame.h"
#include "core/conv.h"
#include "../common/pin.h"
#include "frontend/screenmgr.h"
#include "game/racers.h"

CFrontEndRequest g_frontEndRequest;     // 0x00463C78
SProfileRecord  *g_profile;             // 0x0044CFBC
CTexDict        *g_feTextures;          // 0x004D41D0
CTexDict        *g_hudTextures;         // 0x004D1FE0
const char *const g_feSlotTexNames[kNumFeSlotTextures] = { "a" };
const char *const g_hudSlotTexNames[kNumHudSlotTextures] = { "b" };
bool g_hudPlainMode;                    // 0x004A1D44 (byte read by the list callers)
int  g_delta;                           // 0x0073B938
SCarSlotTextures g_slots;               // 0x00464018

CRaceState g_raceState;                 // 0x0073A184
CLoadScreenBlock g_lsBlock;
CFeFade g_feFade;
static void (*volatile g_ldClob)();
static void *volatile g_ldSink;

// 0x1B760 (profile=ESI, delta=EDI, two stack args, ret 8).
void __stdcall ProfileAdd(int delta, SProfileRecord *profile, int a, int b)
{
    CONV_STACK(a); CONV_STACK(b);
    g_ldClob();
    ((int *)profile)[0x44 / 4] += delta;
    ((int *)profile)[0x48 / 4] += delta;
}
// 0x1BE60 ApplyProfile (record=EAX).
void ApplyProfile(SProfileRecord *record)
{
    g_ldSink = record;
    g_ldClob();
}
// 0x62470 (ret 4).
void __stdcall RefreshMenuLists(CFrontEndRequest *req)
{
    CONV_STACK(req);
    g_ldSink = req;
    g_ldClob();
}

void *volatile g_ldEscape[] = { &g_feFade, &g_frontEndRequest, &g_slots, &g_raceState, &g_lsBlock, &g_feTextures, &g_hudTextures };
PIN_FUNC(LoadHudSlotTextures);
extern const UTF16 *g_text;
const UTF16 *g_text;
UTF16 g_buf[64];
int  g_out[8];

extern "C" __declspec(dllexport) void HarnessEntry(int a, int b)
{
    g_out[0] = NextList0(&g_frontEndRequest, g_hudPlainMode, g_frontEndRequest.m_list0[0]);
    g_out[1] = NextList1(&g_frontEndRequest, g_hudPlainMode, g_frontEndRequest.m_list1[0]);
    g_out[2] = NextList2(&g_frontEndRequest, g_hudPlainMode, g_frontEndRequest.m_list2[0]);
    g_out[3] = NextList3(&g_frontEndRequest, g_hudPlainMode, g_frontEndRequest.m_list3[0]);
    g_out[4] = NextList4(&g_frontEndRequest, g_hudPlainMode, g_frontEndRequest.m_list4[0]);
    g_out[5] = NextList5(&g_frontEndRequest, g_hudPlainMode, g_frontEndRequest.m_list5[0]);
    g_out[6] = NextList6(&g_frontEndRequest, g_hudPlainMode, g_frontEndRequest.m_list6[0]);
    ApplyPendingProfile(&g_frontEndRequest, g_delta, a, b);
    FormatWithText(&g_text, g_text, g_buf);
    LoadFeSlotTextures(&g_slots);
    LoadHudSlotTextures(&g_slots);
    g_feFade.Reset();
    g_ldSink = FindLoadScreenRacerInfo();
    Func_60EE0(&g_lsBlock);
}
