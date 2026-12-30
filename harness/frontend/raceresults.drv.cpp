// Harness driver for src/frontend/raceresults.cpp.
// HARNESS-LINK: d3d8ltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED
#include "core/inobject.h"
#include "frontend/raceresults.h"
#include "frontend/fesprite.h"
#include "hud/hudwidget.h"
#include "game/savegame.h"
#include "core/conv.h"
#include "../common/pin.h"
#include "frontend/screenmgr.h"
#include "game/racers.h"
#include "frontend/fecommon.h"
#include "frontend/online/lobbypage.h"
#include "frontend/online/signin.h"
#include "audio/sfxplayer.h"
#include "game/b3game.h"
#include "gamemodes/onlinemodeglobals.h"
#include "core/textbank.h"
#include "app/racetask.h"
#include "game/eventrequest.h"
#include "common/align.h"
#include "fx/fxtypes.h"
#include "vehicle/snapshotbuffer.h"
#include "camera/tracktables.h"
#include "gamemodes/racestats.h"
#include "frontend/online/gameoptions.h"
#include "render/graphicsmgr.h"
#include "gamemodes/memorymanagerxbox.h"
__declspec(align(16)) char g_statusTableStorage[0x9F8];   // 0x003F9CC0 (tools/partmember.py)
#pragma comment(linker, "/alternatename:?g_memoryManager@@3UCB3MemoryManagerXBox@@A=?g_statusTableStorage@@3PADA")
void *volatile harness_escape_g_statusTable[] = { &g_memoryManager };
CGraphicsManager g_graphicsManager;     // 0x004D6170 (tools/partmember.py)
void *volatile harness_escape_g_graphicsManager[] = { &g_graphicsManager };

CFrontEndRequest g_frontEndRequest;     // 0x00463C78
SProfileRecord  *g_profile;             // 0x0044CFBC
void *volatile g_ldEscProfile[] = { &g_profile };
extern const char *const g_feSlotTexNames[];
extern const char *const g_hudSlotTexNames[];
bool g_hudPlainMode;                    // 0x004A1D44 (byte read by the list callers)
int  g_delta;                           // 0x0073B938
SCarSlotTextures g_slots;               // 0x00464018

SGameProgress g_progress;               // 0x0044D680
CFrontEndRequest g_lsBlock;
extern float g_feFadeDuration;                      // 0x00557838
CB3Game g_game;                        // 0x004A71A0 (the game takes its address)
extern "C" char g_specialStorage[0x1C0];
char g_specialStorage[0x1C0];
#pragma comment(linker, "/alternatename:?g_splitScreenStage@@3VCStageBase@@A=_g_specialStorage")
int g_recordsKind;                           // 0x0044D670
const int g_targetGroup[20] = { 1, 2 };
static void (*volatile g_ldClob)();
static void *volatile g_ldSink;

// 0x1B760 (profile=ESI, delta=EDI, two stack args, ret 8).
void __stdcall AddCrashDamage(int delta, SProfileRecord *profile, int a, int b)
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
extern float g_fe_557870;                      // 0x00557870
extern float g_fe_5592C8;                      // 0x005592C8
SCarId g_carId;
bool HudLoadSignTextures() { g_ldClob(); return false; }
void CSpriteView::Reset() { g_ldSink = this; g_ldClob(); }
// Flag tables FindNewAwards reads (0x44D4B8.. the copy of the unlocked tables).
SProfileUnlocks g_profileCopyB;
#define g_tourCarColours IN_OBJECT(g_eventRequest, 0xc0, int (*)[16])  // 0x00463BB0
void *volatile g_ldEscFlags[] = { &g_profileCopyB, g_tourCarColours };
// 0x1BDB0 FindNewTargetGroup (cup=ECX, unused EDX, profile on the stack, ret 4).
int g_ldShift;
int __fastcall FindNewTargetGroup(int cup, int unusedEdx, int unusedStack)
{
    CONV_STACK(unusedStack);
    g_ldShift = 1 << cup;
    g_ldClob();
    return g_ldShift;
}
// 0x1E3D0 / 0x1E4C0 (flag=EAX, record=EBX, region on the stack, ret 4).
int g_ldA, g_ldB, g_ldC, g_ldD;
bool __stdcall RegionHasNewEvent(bool flag, SProfileRecord *record, int region)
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
bool __stdcall RegionHasJustUnlockedEvent(bool flag, SProfileRecord *record, int region)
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
void CSfxPlayer::Play(void *bank, CgsID id, float volume, float pitch, bool loop, float fade)
{
    CONV_STACK(id); CONV_STACK(volume); CONV_STACK(pitch); CONV_STACK(loop); CONV_STACK(fade);
    g_ldSink = bank;
    g_ldClob();
    g_ldSink = (void *)((int)id + (int)volume + (int)pitch + loop + *(int *)&fade);
}

void *volatile g_ldEscape[] = { &g_textBank, &g_sfx, &g_game, &g_localFinishedScore, &g_localFinishState, &g_pads, &g_feFadeDuration, &g_frontEndShared, &g_frontEndRequest, &g_slots, &g_raceState, &g_progress, &g_lsBlock, &g_splitScreenStage, &g_carSlots, &g_frontEndShared, &g_fe_557870, &g_fe_5592C8, &g_onlineCoOpCrash, &g_onlineStage, &g_feTextures, &g_hudTextures, &g_crashScore };
PIN_FUNC(LoadHudSlotTextures);
extern const UTF16 *g_text;
const UTF16 *g_text;
UTF16 g_buf[64];
int  g_out[8];

// 0x158640 (cdecl, tracklookup.cpp)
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

static __declspec(noinline) void Call63590() { ALIGN_PROVIDER(); g_ldSink = (void *)g_frontEndShared.Restart(); }
static __declspec(noinline) void Call636D0() { g_frontEndShared.Update(); }
void __stdcall OnRaceFinished(const void *request);
void InitFrontEndWidgets(CWidgetMgr *mgr);
// CFrontEndShared::Init 0x63050: data owned by other TUs.
#include "core/vec4init.h"
extern char g_feSpriteViewMemory[];        // 0x00464730
extern const CVec4F kColourScale;  // 0x003FFE70 (1/255, 1/255, 1/255, 1)
#define g_fe559668 IN_OBJECT(g_screenMgr, 0x2d8, int *)  // 0x00559668
#define g_fe55966C IN_OBJECT(g_screenMgr, 0x2dc, int *)  // 0x0055966C
void *volatile g_ldEsc63050[] = { g_feSpriteViewMemory, (void *)&kColourScale, &g_fe559668, &g_fe55966C };
// InitFrontEndWidgets: the widget list (owned by the widgets TU; every widget's Init writes them).
void *volatile g_ldEsc60570[] = { &g_frontEndShared.m_nextLayer, &g_frontEndShared.m_widgets };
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
    g_out[0] = NextNewTargetGroup(&g_frontEndRequest, g_frontEndRequest.m_newTargetGroups[0], g_hudPlainMode);
    g_out[1] = NextNewSignature(&g_frontEndRequest, g_frontEndRequest.m_newSignatures[0], g_hudPlainMode);
    g_out[2] = NextNewSpecialEvent(&g_frontEndRequest, g_frontEndRequest.m_newSpecialEvents[0], g_hudPlainMode);
    g_out[3] = NextNewSpecialGold(&g_frontEndRequest, g_frontEndRequest.m_newSpecialGolds[0], g_hudPlainMode);
    g_out[4] = NextNewHeadline(&g_frontEndRequest, g_frontEndRequest.m_newHeadlines[0], g_hudPlainMode);
    g_out[5] = NextNewSeries(&g_frontEndRequest, g_frontEndRequest.m_newSeries[0], g_hudPlainMode);
    g_out[6] = NextNewVideo(&g_frontEndRequest, g_frontEndRequest.m_newVideos[0], g_hudPlainMode);
    ApplyPendingProfile(&g_frontEndRequest, g_delta, a, b);
    FindNewAwards(&g_frontEndRequest);
    FormatWithText(g_buf, g_text, g_text);
    LoadFeSlotTextures(&g_slots);
    LoadHudSlotTextures(&g_slots);
    g_frontEndShared.Reset();
    g_frontEndShared.Init();                              // 0x63050 (this=ESI; called from 0x6BD8E.. in the original; p561)
    g_ldSink = FindWinnerName();
    FillCrashResults(&g_lsBlock);
    FillTwoPlayerCrashResults(&g_lsBlock);
    FillGrandPrixResults(&g_lsBlock);
    FillFaceOffResults(&g_lsBlock);
    ResetFrontEndRequest(&g_frontEndRequest);
    ResetAwardState(&g_frontEndRequest);
    FeStartScreenForward(&g_frontEndShared, a, b != 0);
    FeStartScreenBack(&g_frontEndShared, a, b != 0);
    FillEliminatorResults(&g_lsBlock);
    FillTwoPlayerRaceResults(&g_lsBlock);
    FillTwoPlayerRoadRageResults(&g_lsBlock);
    g_out[7] = NextNewTarget(&g_frontEndRequest, a, b, g_hudPlainMode);
    ResetCarSlots(&g_carSlots);
    FillOnlineTeamResult(&g_frontEndRequest);
    g_frontEndRequest.CacheSessionFlags();
    Call63590();
    Call636D0();
    g_out[0] += FindCarOfClass(&g_frontEndRequest, g_hudPlainMode, a, b);
    g_carSlots.Set(a, g_carId, b);
    g_out[1] += g_carSlots.UpdateLoadPicture();
    g_out[2] += g_carSlots.LoadDirectory();
    FillCrashPartyResults(&g_lsBlock);
    FillLapResults(&g_lsBlock);
    FillOnlineRoadRageResults(&g_lsBlock);
    FillRoadRageResults(&g_lsBlock);
    FillRaceResults(&g_lsBlock);
    UpdateResultTotals(a != 0, &g_lsBlock);
    OnRaceFinished(&g_frontEndRequest);     // 0x61FC0 (p560)
}
