// Harness driver for src/frontend/loadscreen.cpp.
// HARNESS-LINK: d3d8ltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED
#include "frontend/loadscreen.h"
#include "frontend/fesprite.h"
#include "hud/hudwidget.h"
#include "game/savegame.h"
#include "core/conv.h"
#include "../common/pin.h"
#include "frontend/screenmgr.h"
#include "game/racers.h"
#include "frontend/fecommon.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "frontend/online/screens_C_vt_003ABE34.h"
#include "audio/sfxplayer.h"
#include "game/raceobj.h"
#include "gamemodes/modec.h"
#include "core/textbank.h"
#include "app/racetask.h"
#include "game/eventrequest.h"
#include "common/align.h"
#include "fx/fxtypes.h"
#include "vehicle/netsnapshot.h"
#include "camera/tracktables.h"
#include "gamemodes/racestats.h"
#include "frontend/online/screens_C_vt_003ABECC.h"

CFrontEndRequest g_frontEndRequest;     // 0x00463C78
SProfileRecord  *g_profile;             // 0x0044CFBC
void *volatile g_ldEscProfile[] = { &g_profile };
int g_44D14C;                          // 0x0044D14C
void *volatile g_ldEsc44D14C = &g_44D14C;
CTexDict        *g_feTextures;          // 0x004D41D0
CTexDict        *g_hudTextures;         // 0x004D1FE0
extern const char *const g_feSlotTexNames[];
extern const char *const g_hudSlotTexNames[];
bool g_hudPlainMode;                    // 0x004A1D44 (byte read by the list callers)
int  g_delta;                           // 0x0073B938
SCarSlotTextures g_slots;               // 0x00464018

CRaceState g_raceState;                 // 0x0073A184
SGameProgress g_progress;               // 0x0044D680
CLoadScreenBlock g_lsBlock;
extern CFeFade g_feFade;
extern float g_fe_557838;                      // 0x00557838
COnlinePlayerInput g_onlinePlayers[8];  // 0x004AE724
CSfxPlayer g_sfx;                       // 0x00411560
CB3Game g_game;                        // 0x004A71A0 (the game takes its address)
SBlock200 g_block73B8A0;
char g_modeA[0x70];
extern "C" char g_specialStorage[0x1C0];
char g_specialStorage[0x1C0];
#pragma comment(linker, "/alternatename:?g_special@@3VCLink@@A=_g_specialStorage")
int g_44D15C, g_44D160, g_44D670;           // 0x0044D15C, 0x0044D160, 0x0044D670
bool g_fe_5A3759;
CTextBank *g_textBank;                  // 0x004D532C
int g_73B8A8;
const int g_goalCarTable[20] = { 1, 2 };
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
extern "C" char g_feObjStorage[0x2100];
char g_feObjStorage[0x2100];
#pragma comment(linker, "/alternatename:?g_feObject@@3UCFeObject@@A=_g_feObjStorage")
extern float g_fe_557870;                      // 0x00557870
extern float g_fe_5592C8;                      // 0x005592C8
CCarSlots g_carSlots;
SCarId g_carId;
CBreakerState g_breakerState;           // 0x00739C60
bool HudLoadSignTextures() { g_ldClob(); return false; }
void CSpriteView::Reset() { g_ldSink = this; g_ldClob(); }
// Flag tables RefreshMenuLists reads (0x44D00B.. saved profile, 0x44D4B8.. its copy).
bool g_goalDoneCopy[20], g_profileGoalsCopy[20], g_44D0F0[10], g_44D0FA[10];  extern bool g_44D5F4[];  extern bool g_44D5EA[];  extern bool g_44D5E0[];
bool g_goalExtraCopy[10], g_cupDone[5], g_44D127[3], g_profileCopyB[0x43];  extern bool g_44D617[];  extern bool g_44D612[];  extern bool g_44D608[];
bool g_savedGoalMet[kNumGoals], g_vehicleUnlocked[0x43];
int g_tourRaceArgs[16];
void *volatile g_ldEscFlags[] = { g_goalDoneCopy, g_profileGoalsCopy,g_44D5F4, g_44D0F0, g_44D5E0, g_44D0FA, g_44D5EA, g_goalExtraCopy, g_44D608, g_cupDone, g_44D612, g_44D127, g_44D617, g_profileCopyB, g_savedGoalMet, g_vehicleUnlocked, g_tourRaceArgs };
// 0x1BDB0 NextOpenCup (cup=ECX, unused EDX, profile on the stack, ret 4).
int g_ldShift;
int __fastcall NextOpenCup(int cup, int unusedEdx, int unusedStack)
{
    CONV_STACK(unusedStack);
    g_ldShift = 1 << cup;
    g_ldClob();
    return g_ldShift;
}
// 0x1E3D0 / 0x1E4C0 (flag=EAX, record=EBX, region on the stack, ret 4).
int g_ldA, g_ldB, g_ldC, g_ldD;
bool __stdcall Func_1E3D0(bool flag, SProfileRecord *record, int region)
{
    CONV_STACK(region);
    g_ldSink = (void *)(flag + 0);
    int x = g_ldA, y = g_ldB;
    g_ldClob();
    ((int *)record)[0] = region + x + y;
    g_ldClob();
    g_ldA = x + 1; g_ldB = y + 2; g_ldSink = (void *)(x * y);
    g_ldA = x - 1; g_ldB = y - 2;
    return ((int *)record)[1] != 0;
}
bool __stdcall Func_1E4C0(bool flag, SProfileRecord *record, int region)
{
    CONV_STACK(region);
    g_ldSink = (void *)(flag + 4);
    int x = g_ldC, y = g_ldD;
    g_ldClob();
    ((int *)record)[4] = region + x + y;
    g_ldClob();
    g_ldC = x + 1; g_ldD = y + 2; g_ldSink = (void *)(x * y);
    g_ldC = x - 1; g_ldD = y - 2;
    return ((int *)record)[5] != 0;
}

// 0x141010 CSfxPlayer::Play: channel=EAX, id/volume/pitch/loop/fade on the stack, ret 0x18.
void CSfxPlayer::Play(int channel, CgsID id, float volume, float pitch, bool loop, float fade)
{
    CONV_STACK(id); CONV_STACK(volume); CONV_STACK(pitch); CONV_STACK(loop); CONV_STACK(fade);
    g_ldSink = (void *)channel;
    g_ldClob();
    g_ldSink = (void *)((int)id + (int)volume + (int)pitch + loop + *(int *)&fade);
}

void *volatile g_ldEscape[] = { &g_textBank, &g_sfx, &g_game, &g_block73B8A0, &g_73B8A8, &g_onlinePlayers, &g_fe_557838, &g_feFade, &g_frontEndRequest, &g_slots, &g_raceState, &g_progress, &g_lsBlock, &g_special, &g_carSlots, &g_feObject, &g_fe_557870, &g_fe_5592C8, &g_modeA, &g_fe_5A3759, &g_feTextures, &g_hudTextures, &g_breakerState };
PIN_FUNC(LoadHudSlotTextures);
extern const UTF16 *g_text;
const UTF16 *g_text;
UTF16 g_buf[64];
int  g_out[8];

// 0x158640 (cdecl, camera_001.cpp)
// (loop like the original: clobbers EAX/ECX/EDX but no XMM)
CgsID g_ldTrackIds[8];
int FindTrackIndex(CgsID id)
{
    for (int i = 0; i < 8; i++) {
        if (g_ldTrackIds[i] == id)
            return i;
    }
    return -1;
}
PIN_FUNC(FindTrackIndex);

static __declspec(noinline) void Call63590() { ALIGN_PROVIDER(); g_ldSink = (void *)g_feObject.Func_63590(); }
static __declspec(noinline) void Call636D0() { g_feObject.Func_636D0(); }
void __stdcall Func_61FC0(const void *request);
void Func_60570(CWidgetMgr *mgr);
// CFeFade::Func_63050 0x63050: data owned by other TUs.
extern char g_feViewMem464730[];        // 0x00464730
CVec4 g_feColourScale3FFE70;            // 0x003FFE70 (1/255, 1/255, 1/255, 1)
int   g_fe559668;                       // 0x00559668
int   g_fe55966C;                       // 0x0055966C
void *volatile g_ldEsc63050[] = { g_feViewMem464730, &g_feColourScale3FFE70, &g_fe559668, &g_fe55966C };
// Func_60570: the widget list (owned by the widgets TU; every widget's Init writes them).
extern int g_feNextLayer;               // 0x00557A54
extern CFeWidget *g_feWidgets;                 // 0x00557A58
void *volatile g_ldEsc60570[] = { &g_feNextLayer, &g_feWidgets };
// 0x1C6660 InitSpriteView: totalSize=ECX, nodeCount=EDX, four on the stack, ret 0x10. Unpinned LTCG-custom
// (esc268/esc293): the pinned __fastcall sink homes totalSize=ECX, nodeCount=EDX on entry.
static void __fastcall ISVRegs(int totalSize, int nodeCount) { g_ldSink = (void *)(totalSize * nodeCount); }
PIN_FUNC(ISVRegs);
void __stdcall InitSpriteView(int nodeCount, int totalSize, CSpriteView *view, int numPools, int layers, void *mem)
{
    CONV_STACK(view); CONV_STACK(numPools); CONV_STACK(layers); CONV_STACK(mem);
    ISVRegs(totalSize, nodeCount);
    g_ldClob();
    g_ldSink = view;
    g_ldSink = mem;
    g_ldSink = (void *)(numPools + layers);
}
extern "C" __declspec(dllexport) void HarnessEntry(int a, int b)
{
    g_out[0] = NextList0(&g_frontEndRequest, g_frontEndRequest.m_list0[0], g_hudPlainMode);
    g_out[1] = NextList1(&g_frontEndRequest, g_frontEndRequest.m_list1[0], g_hudPlainMode);
    g_out[2] = NextList2(&g_frontEndRequest, g_frontEndRequest.m_list2[0], g_hudPlainMode);
    g_out[3] = NextList3(&g_frontEndRequest, g_frontEndRequest.m_list3[0], g_hudPlainMode);
    g_out[4] = NextList4(&g_frontEndRequest, g_frontEndRequest.m_list4[0], g_hudPlainMode);
    g_out[5] = NextList5(&g_frontEndRequest, g_frontEndRequest.m_list5[0], g_hudPlainMode);
    g_out[6] = NextList6(&g_frontEndRequest, g_frontEndRequest.m_list6[0], g_hudPlainMode);
    ApplyPendingProfile(&g_frontEndRequest, g_delta, a, b);
    RefreshMenuLists(&g_frontEndRequest);
    FormatWithText(g_buf, g_text, g_text);
    LoadFeSlotTextures(&g_slots);
    LoadHudSlotTextures(&g_slots);
    g_feFade.Reset();
    g_feFade.Func_63050();                              // 0x63050 (this=ESI; called from 0x6BD8E.. in the original; p561)
    g_ldSink = FindLoadScreenRacerInfo();
    Func_60EE0(&g_lsBlock);
    Func_60F60(&g_lsBlock);
    Func_611F0(&g_lsBlock);
    Func_61370(&g_lsBlock);
    ResetFrontEndRequest(&g_frontEndRequest);
    Func_61BF0(&g_frontEndRequest);
    FeStartScreenForward(&g_feFade, a, b != 0);
    FeStartScreenBack(&g_feFade, a, b != 0);
    Func_61930(&g_lsBlock);
    Func_61A20(&g_lsBlock);
    Func_61AA0(&g_lsBlock);
    g_out[7] = FindGoalSlot(&g_frontEndRequest, a, b, g_hudPlainMode);
    ResetMenuSelection(&g_frontEndRequest);
    Func_61F20((char *)&g_frontEndRequest);
    g_frontEndRequest.Func_61E40();
    Call63590();
    Call636D0();
    g_out[0] += FindCarOfClass(&g_frontEndRequest, g_hudPlainMode, a, b);
    g_carSlots.Set(a, g_carId, b);
    g_out[1] += g_carSlots.Func_62EE0();
    g_out[2] += g_carSlots.Func_62BD0();
    Func_60DC0(&g_lsBlock);
    Func_610D0(&g_lsBlock);
    Func_615D0(&g_lsBlock);
    Func_617D0(&g_lsBlock);
    Func_61420(&g_lsBlock);
    Func_61CF0(a != 0, &g_lsBlock);
    Func_61FC0(&g_frontEndRequest);     // 0x61FC0 (p560)
}
