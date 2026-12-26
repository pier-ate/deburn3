// Front-end load screen / menu-selection TU (config/tu_split.csv tu 119, 0x60570-0x63B80).
// Placeholder names.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include "core/consts/oldnames.h"

// The file's own constants, in the game's order: the tables and texts further down, or none (row 122 of config/xcu/header_profiles.csv).

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants122(float r) { return r * krPopupWidth; }
#include "core/inobject.h"
#include "frontend/loadscreen.h"
#include "frontend/fesprite.h"
#include "hud/hudwidget.h"
#include "game/savegame.h"
#include "core/conv.h"
#include "core/textbank.h"
#include "game/eventrequest.h"
#include "frontend/screenmgr.h"
#include "frontend/feheap.h"
#include "frontend/fetext.h"
#include "game/racers.h"
#include "frontend/fecommon.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "audio/sfxplayer.h"
#include "game/raceobj.h"
#include "gamemodes/modec.h"
#include "net/netsession_min.h"
#include "vehicle/netsnapshot.h"
#include "camera/cartables.h"
#include "camera/tracktables.h"           // FindTrackIndex
#include "gamemodes/gamemode.h"
#include "app/racetask.h"
#include "cg1/cgsid.h"
#include "fx/fxtypes.h"
#include "cg1/packedtexture.h"
#include "cg1/hddfile.h"
#include "core/loadqueue.h"                // g_fileDevice
#include "game/locks.h"
#include "cg1/spheretree.h"               // CPackedTable
#include "app/feloadtask.h"               // FixupTextureTable
#include "frontend/online/screens_C_vt_003ABECC.h"
#include "gamemodes/racestats.h"
#include "profile/calculateddata.h"
#include "frontend/randomunlock.h"         // g_feRandom
#include <string.h>
#include <float.h>
#include "render/graphicsmgr.h"
#include "gamemodes/statustable_aae48.h"

// Link-only (RULES p572): the game reloads g_session after stores through pointers and never takes its address; the
// harness escapes it, but in the final link it is a plain extern whose loads LTCG hoists. /OPT:REF drops the array.
__declspec(selectany) void *volatile g_linkEscapeSession[] = { &g_session, &g_textBank, &g_73B8A8 };

#include "app/appstate.h"
#include "frontend/menuflow.h"

// p566: Func_60570 below is harness-visible (the B3_MVP guard is gone).
#include "cg1/twod.h"
#include "frontend/feicons.h"
#include "frontend/widgetmgr.h"
#include "core/vec4init.h"

// (CFeFade::Func_63050 below is harness-visible since p561; Func_60570 since p566)
#include "cg1/twod.h"
#include "frontend/feicons.h"
#include "frontend/widgetmgr.h"

// ---- widgetmgr.cpp before the merge (tools/filemerge.py) ----
#ifndef B3_MVP
CWidgetMgr g_widgetMgr;                 // 0x0054FF30, constructed by this TU's .CRT$XCU segment 109
#else
// MVP boot build (tools/mvplink.py): g_widgetMgr stays in the original .data blob, where it is 16-aligned like the
// original (0x54FF30). The widget Inits store CVec4 members with movaps (CB3ConnectionAnimationComponent::Init 0xC2360 at +0x4B70);
// the src-defined copy landed 8 mod 16 (even with __declspec(align(16)) on the definition) and faulted with #GP
// (mvp_loop round 6). The constructor runs on the blob storage instead, as for g_menuFlow.
#include <new>
static struct SWidgetMgrMvpInit
{
    SWidgetMgrMvpInit() { new (&g_widgetMgr) CWidgetMgr; }
} s_widgetMgrMvpInit;
#endif

// FUNCTION: 0x000603a0 ??0CWidgetMgr@@
// Only installs the member vtables; called from the dynamic initialiser 0x269510 (this in EAX).
CWidgetMgr::CWidgetMgr()
{
}

// p5x: the widgets' empty virtuals. The game's vtable slots hold 0x249B0, the `ret 4` to which the linker folded every empty member with one
// argument (CB3GameMode::NopArg), and 0x20CD0 (`ret`); they stand here, where the vtables are written, as the screens' in screenmgr.cpp.
void C_vt_003AB498::Slot0(int) {}
void CB3TableComponent::Slot0(int) {}
void C_vt_003AB4B8::Release() {}
void C_vt_003AB4D8::Slot0(int) {}
void C_vt_003AB508::Slot0(int) {}
void C_vt_003AB528::Slot0(int) {}
void CB3ChatDisplayComponent::Slot0(int) {}
void C_vt_003AB548::Slot0(int) {}
void C_vt_003AB550::Slot0(int) {}
void C_vt_003AB568::Slot0(int) {}
void C_vt_003AB570::Slot0(int) {}
void C_vt_003AB580::Slot0(int) {}
void C_vt_003AB5B0::Slot0(int) {}
void C_vt_003AB5C8::Slot0(int) {}

// ==== datadefs: generated by tools/datadefs.py (esc14); regenerate, don't hand-edit inside ====
// Definitions of globals this TU owns (owner by address: tools/datadefs.py). Initialised data first in
// address order; .bss in predicted name-hash order (docs/research/bss-order.md).
// esc71: the standalone globals that were fields of g_widgetMgr's widgets (0x550E8C, 0x553F44, 0x554948..
// 0x55495C, 0x554968..0x554994, 0x555994..0x5559A4, 0x556094, 0x55609E) are gone: the code reads them as
// members (docs/research/final-link.md "esc71").
// ==== end datadefs ====
// ---- end of it ----

extern char g_feViewMem464730[];               // 0x00464730 (the front-end sprite view's memory)
extern SVec4Init g_feColourScale3FFE70Data;  // 0x003FFE70 (1/255, 1/255, 1/255, 1)
#define g_feColourScale3FFE70 ((CVec4 &)g_feColourScale3FFE70Data)
#define g_fe559668 IN_OBJECT(g_screenMgr, 0x2d8, int *)  // 0x00559668
#define g_fe55966C IN_OBJECT(g_screenMgr, 0x2dc, int *)  // 0x0055966C
// Links a widget into the front-end widget list and gives it `layers` sprite layers (the inline CFeWidget::Register,
// on a raw widget address: +4 next, +8 first layer, +0xA active, +0xB).
static __forceinline void FeRegisterWidget(char *w, int layers)
{
    *(bool *)(w + 0xA) = false;
    *(bool *)(w + 0xB) = false;
    *(short *)(w + 8) = (short)g_feFade.m_nextLayer;
    g_feFade.m_nextLayer += layers;
    *(CFeWidget **)(w + 4) = g_feFade.m_widgets;
    g_feFade.m_widgets = (CFeWidget *)w;
}
extern char g_feViewMem464730[];               // 0x00464730 (the front-end sprite view's memory)
extern SVec4Init g_feColourScale3FFE70Data;  // 0x003FFE70 (1/255, 1/255, 1/255, 1)
#define g_feColourScale3FFE70 ((CVec4 &)g_feColourScale3FFE70Data)
#define g_fe559668 IN_OBJECT(g_screenMgr, 0x2d8, int *)  // 0x00559668
#define g_fe55966C IN_OBJECT(g_screenMgr, 0x2dc, int *)  // 0x0055966C
void Func_60570(CWidgetMgr *mgr);              // 0x00060570 (MVP draft above, unresolved in the harness)

// FUNCTION: 0x00060570 Func_60570
// (mgr=EDI; matched in the ddc project.)
// Initialises the 45 front-end widgets of g_widgetMgr: each one is linked into g_feFade.m_widgets (0x557A58) with its run of
// sprite layers from g_feFade.m_nextLayer (0x557A54), either by its own Init or inline here, and its handles are cleared.
// Without it every widget has layer 0 and CFeFade::Reset (0x63670) finds no widget to release.
void Func_60570(CWidgetMgr *mgr)
{
    char *m = (char *)mgr;
    char *w;
    ((C_vt_003AB478 *)&mgr->m_w0000)->Init();
    FeRegisterWidget(m + 0x7580, 1);
    mgr->m_w0070.Init();
    w = m + 0x5d60;
    FeRegisterWidget(w, 3);
    *(int *)(w + 0x20) = 0;
    *(int *)(w + 0x30) = 0;
    *(int *)(w + 0x34) = 0;
    *(int *)(w + 0x38) = 0;
    *(int *)(w + 0x3c) = 0;
    *(int *)(w + 0x40) = 0;
    *(int *)(w + 0x44) = 0;
    *(int *)(w + 0x48) = 0;
    *(int *)(w + 0x4c) = 0;
    *(int *)(w + 0x50) = 0;
    mgr->m_w60C0.Init();
    w = m + 0xa60;
    FeRegisterWidget(w, 1);
    *(int *)(w + 0xc) = 0;
    *(int *)(w + 0x14) = 0;
    *(int *)(w + 0x10) = 0;
    w = m + 0xa7c;
    FeRegisterWidget(w, 2);
    *(int *)(w + 0xc) = 0;
    *(int *)(w + 0x10) = 0;
    *(int *)(w + 0x14) = 0;
    *(int *)(w + 0x18) = 0;
    w = m + 0x4160;
    FeRegisterWidget(w, 2);
    *(int *)(w + 0x864) = 0;
    *(int *)(w + 0x860) = 0;
    *(int *)(w + 0x868) = 0;
    mgr->m_w61C0.Init();
    w = m + 0xa98;
    FeRegisterWidget(w, 3);
    *(int *)(w + 0xc) = 0;
    *(int *)(w + 0x10) = 0;
    *(int *)(w + 0x14) = 0;
    *(int *)(w + 0x18) = 0;
    mgr->m_w5B58.Init();
    w = m + 0x6ed0;
    FeRegisterWidget(w, 1);
    *(int *)(w + 0xc) = 0;
    *(int *)(w + 0x10) = 0;
    *(int *)(w + 0x14) = 0;
    *(int *)(w + 0x18) = 0;
    mgr->m_w0AC4.Init();
    mgr->m_w0C8C.Init();
    mgr->m_w0B9C.Init();
    FeRegisterWidget(m + 0xce8, 1);
    w = m + 0xd08;
    FeRegisterWidget(w, 1);
    *(int *)(w + 0x14) = 0;
    *(int *)(w + 0x20) = 0;
    *(int *)(w + 0x18) = 0;
    *(int *)(w + 0x1c) = 0;
    *(int *)(w + 0xc) = 0;
    *(int *)(w + 0x10) = 0;
    FeRegisterWidget(m + 0xf08, 2);
    w = m + 0xe38;
    *(int *)(w + 0xc) = 0;
    *(int *)(w + 0x10) = 0;
    FeRegisterWidget(w, 1);
    mgr->m_w4B00.Init();
    w = m + 0x68f0;
    FeRegisterWidget(w, 2);
    *(int *)(w + 0x88) = 0;
    *(int *)(w + 0x8c) = 0;
    w = m + 0x49d0;
    FeRegisterWidget(w, 2);
    *(int *)(w + 0xc) = 0;
    w = m + 0x4a10;
    FeRegisterWidget(w, 1);
    *(int *)(w + 0x14) = 0;
    w = m + 0x5a80;
    FeRegisterWidget(w, 3);
    *(int *)(w + 0x30) = 0;
    w = m + 0x4bf0;
    FeRegisterWidget(w, 3);
    *(int *)(w + 0xe70) = 0;
    *(int *)(w + 0xe6c) = 0;
    w = m + 0x4a30;
    FeRegisterWidget(w, 2);
    *(int *)(w + 0x30) = 0;
    *(int *)(w + 0x34) = 0;
    w = m + 0x4a70;
    *(int *)(w + 0x18) = 0;
    *(int *)(w + 0x1c) = 0;
    FeRegisterWidget(w, 2);
    FeRegisterWidget(m + 0x6078, 1);
    mgr->m_w5AD0.Init();
    mgr->m_w6428.Init();
    w = m + 0x6548;
    FeRegisterWidget(w, 3);
    *(int *)(w + 0xd4) = 1;
    *(int *)(w + 0x10) = 0;
    *(int *)(w + 0x1c) = 0;
    *(int *)(w + 0x28) = 0;
    *(int *)(w + 0x14) = 0;
    *(int *)(w + 0x20) = 0;
    *(int *)(w + 0x2c) = 0;
    *(int *)(w + 0x18) = 0;
    *(int *)(w + 0x24) = 0;
    *(int *)(w + 0x30) = 0;
    mgr->m_w6620.Init();
    w = m + 0x5d20;
    FeRegisterWidget(w, 2);
    *(int *)(w + 0xc) = 0;
    *(int *)(w + 0x10) = 0;
    *(int *)(w + 0x18) = 0;
    w = m + 0xf40;
    FeRegisterWidget(w, 3);
    *(int *)(w + 0x48) = 0;
    *(int *)(w + 0x4c) = 0;
    w = m + 0x4ad0;
    FeRegisterWidget(w, 2);
    *(int *)(w + 0xc) = 0;
    *(int *)(w + 0x10) = 0;
    *(int *)(w + 0x14) = 0;
    *(int *)(w + 0x18) = 0;
    *(int *)(w + 0x1c) = 0;
    *(int *)(w + 0x20) = 0;
    *(int *)(w + 0x24) = 0;
    *(int *)(w + 0x28) = 0;
    FeRegisterWidget(m + 0x4aa0, 2);
    w = m + 0x4aa0;
    *(int *)(w + 0x18) = 0;
    *(int *)(w + 0x20) = 0;
    *(int *)(w + 0x24) = 0;
    *(int *)(w + 0x1c) = 0;
    *(int *)(w + 0x28) = 0;
    *(int *)(w + 0x2c) = 0;
    *(int *)(w + 0xc) = 0;
    *(int *)(w + 0x10) = 0;
    *(int *)(w + 0x14) = 0;
    w = m + 0x5b3c;
    FeRegisterWidget(w, 2);
    *(int *)(w + 0xc) = 0;
    *(int *)(w + 0x10) = 0;
    *(int *)(w + 0x14) = 0;
    *(int *)(w + 0x18) = 0;
    mgr->m_w0D80.Init();
    FeRegisterWidget(m + 0x6468, 2);
    FeRegisterWidget(m + 0x6828, 1);
    FeRegisterWidget(m + 0x6868, 2);
    w = m + 0x6ef0;
    FeRegisterWidget(w, 1);
    *(int *)(w + 0x680) = 0;
    *(int *)(w + 0x684) = 0;
    *(int *)(w + 0x688) = 0;
    w = m + 0x7634;
    FeRegisterWidget(w, 2);
    *(int *)(w + 0x18) = 0;
    w = m + 0xe70;
    FeRegisterWidget(w, 2);
    *(int *)(w + 0x80) = 0;
    *(int *)(w + 0x84) = 0;
    mgr->m_w5E20.Init();
}

// The session object's slot 6 (see CTask in gamemodes/task.h): the lap/round count.
struct CSessionIface
{
    virtual void S0(); virtual void S1(); virtual void S2(); virtual void S3(); virtual void S4();
    virtual void S5();
    virtual int  S6();
};

// FUNCTION: 0x00060dc0
// Fills in the load screen block's lap/progress counters (current, total, flags) and layout offsets.
void Func_60DC0(CFrontEndRequest *block)
{
    block->m_D4 = true;
    if (block->m_online) {
        CB3GameMode *mode = *(CB3GameMode **)((char *)g_session + 0x1B8);
        block->m_round = (signed char)mode->V62();
        CSessionIface *session = (CSessionIface *)g_session;
        signed char total = (signed char)session->S6();
        block->m_numRounds = total;
        block->m_DA = true;
        block->m_moreRounds = block->m_round < total;
    } else {
        if (g_game.lapCounter.IsOnLastLap()) {
            block->m_DA = true;
            block->m_moreRounds = g_game.lapCounter.lap[0] + 1 < g_game.lapCounter.numLaps[0];
        } else {
            block->m_moreRounds = true;
        }
        block->m_round = g_game.lapCounter.lap[0] + 1;
        block->m_numRounds = g_game.lapCounter.numLaps[0];
        block->m_player = g_game.lapCounter.lap[1];
    }
    block->m_statsTextId = 0x9B9;
    block->m_statRows = 0x70;
    block->m_resultTextId = 0x371 + (block->m_moreRounds ? 0x649 : 0);
    if (block->m_teams) {
        unsigned char doubled = block->m_player;
        doubled <<= 1;
        block->m_statRows = 0x170;
        block->m_player = doubled;
    } else {
        block->m_statRows = 0xF0;
    }
    if (block->m_moreRounds || !block->m_DA)
        block->m_promptRows = 0;
}

// FUNCTION: 0x00060ee0
// Fixed layout values, and (when flagged) the mode pair chosen by the mode at g_raceState+0x1794.
void Func_60EE0(CFrontEndRequest *block)
{
    block->m_D4 = true;
    block->m_recordRows = 0x10;
    block->m_statRows = 0x200;
    block->m_statsTextId = 0x9B4;
    if (block->m_inSeries) {
        switch (*(int *)((char *)&g_raceState + 0x1794)) {
        case 0:
            block->m_headingStyle = 3;
            block->m_medal = 2;
            break;
        case 1:
            block->m_headingStyle = 2;
            block->m_medal = 1;
            break;
        case 2:
            block->m_headingStyle = 1;
            block->m_medal = 0;
            break;
        default:
            block->m_headingStyle = 4;
            break;
        }
    }
}
void Func_61F20(char *table);

// FUNCTION: 0x00060f60
// Result layout of the versus/online block: how the local score compares with the other side picks the
// flags (m_wins[0]/m_wins[1], added to g_game's win counters) and, offline with one side done, the state byte.
void Func_60F60(CFrontEndRequest *block)
{
    char *opponentPool = 0;
    block->m_statRows = 0x70;
    if (block->m_online) {
        int localId = -1;
        for (int i = 0; i < g_netSession.m_numPlayers; i++) {
            if (g_netSession.m_players[i])
                localId = *(int *)((char *)g_netSession.m_players[i] + 8);
        }
        int slot = 0;
        for (; slot < g_netSession.m_numSlots; slot++) {
            if (localId == g_netSession.m_slots[slot].id)
                break;
        }
        if (block->m_teams)
            block->m_statRows = 0x170;
    } else {
        opponentPool = (char *)&g_raceState.racerPool[1] + 0x16D0;
        if (!block->m_teams) {
            int myScore = g_73B938;
            int theirScore = *(int *)((char *)&g_raceState.racerPool[1] + 0x1768);
            if (myScore > theirScore) {
                block->m_wins[0] = 1;
                block->m_wins[1] = 0;
            } else if (myScore < theirScore) {
                block->m_wins[0] = 0;
                block->m_wins[1] = 1;
            } else {
                block->m_wins[0] = 1;
                block->m_wins[1] = 1;
            }
            *(int *)((char *)&g_game + 0x2D7C0) += block->m_wins[0];
            *(int *)((char *)&g_game + 0x2D7C4) += block->m_wins[1];
        }
        if (block->m_teams)
            block->m_recordRows = 0x20;
    }
    block->m_D4 = true;
    if (block->m_teams) {
        block->m_statsTextId = 0x9B7;
        return;
    }
    block->m_statsTextId = 0x9B6;
    if (block->m_online) {
        if (!block->m_moreRounds) {
            block->m_titleStyle = 0xD;
            Func_61F20((char *)block);
        }
    } else {
        int theirScore = *(int *)(opponentPool + 0x98);
        if (g_73B938 > theirScore)
            block->m_titleStyle = 0xB;
        else
            block->m_titleStyle = (g_73B938 < theirScore) ? 12 : 10;
    }
    int flags = block->m_statRows;
    block->m_statRows = flags | 0x80;
}

// FUNCTION: 0x000610d0
// Sets up the result screen layout for the race outcome: in a ranked/online result (m_inSeries) the heading
// and caption texts and the mode follow the player's rank; otherwise they depend on whether the race
// time beats the track's best.
void Func_610D0(CFrontEndRequest *screen)
{
    screen->m_recordRows = 0xD;
    screen->m_statRows = 1;
    screen->m_pointRows[0] = false;
    screen->m_pointRows[1] = false;
    int headingId;
    int captionId;
    if (screen->m_inSeries) {
        screen->m_statsTextId = 0x9B2;
        switch (*(int *)((char *)&g_raceState.racerPool[0] + 0x1740)) {
        default:
            headingId = 0x343;
            captionId = 0x318;
            screen->m_headingStyle = 4;
            break;
        case 2:
            headingId = 0x340;
            captionId = 0x315;
            screen->m_headingStyle = 1;
            screen->m_medal = 0;
            break;
        case 1:
            headingId = 0x341;
            captionId = 0x316;
            screen->m_headingStyle = 2;
            screen->m_medal = 1;
            break;
        case 0:
            headingId = 0x342;
            captionId = 0x317;
            screen->m_headingStyle = 3;
            screen->m_medal = 2;
            break;
        }
    } else {
        float bestTime = FLT_MAX;
        screen->m_statsTextId = 0x9B1;
        CgsID track = *(CgsID *)&g_raceState.f0c;
        char *trackRecord = (char *)&g_progress + FindTrackIndex(track) * 0x230;
        if (trackRecord)
            bestTime = *(float *)(trackRecord + 0x88);
        if (bestTime > *(float *)((char *)&g_raceState.racerPool[0] + 0x170C)) {
            headingId = 0x346;
            captionId = 0x348;
            screen->m_headingStyle = 1;
        } else {
            headingId = 0x347;
            captionId = 0x349;
            screen->m_headingStyle = 4;
        }
    }
    screen->m_heading = g_textBank->strings[headingId];
    if (captionId < 0xF90)
        screen->m_caption = g_textBank->strings[captionId];
}

// FUNCTION: 0x000611f0
// Fills the series results screen: the stage reached against the series length picks the title, caption
// and button texts (ids below 0xF90 are looked up in the text bank).
void Func_611F0(CFrontEndRequest *block)
{
    block->m_DA = true;
    block->m_round = *(signed char *)&g_game.series.stage + 1;
    int stageCount = *(int *)(*(char **)((char *)&g_game.series + 8) + 0x38);
    block->m_numRounds = stageCount;
    block->m_moreRounds = block->m_round < block->m_numRounds;
    block->m_recordRows = 0xD;
    int headingId;
    if (*(short *)&g_block73B8A0 == 6) {
        headingId = 0x324;
        block->m_headingStyle = 4;
    } else {
        headingId = 0x34A;
        block->m_headingStyle = 1;
    }
    int place = *(short *)&g_block73B8A0;
    int titleId = g_73B8A8;
    int captionId = place + 0x34E;
    if (titleId == 2)
        titleId = 0x257;
    else
        titleId = place + 0x30C;
    if (block->m_moreRounds) {
        block->m_promptRows = 0xF;
        block->m_statsTextId = 0x9BB;
    } else {
        int racerCount = g_raceState.numRacers;
        int firstUnfinished = 0;
        block->m_statsTextId = 0x9B8;
        block->m_resultTextId = 0x371;
        block->m_promptRows = 1;
        block->m_statRows = 9;
        for (; firstUnfinished < racerCount; firstUnfinished++) {
            if (!*((unsigned char *)&g_game.series + 0x44 + firstUnfinished))
                break;
        }
        switch (firstUnfinished) {
        case 0:
            block->m_seriesMedal = 0;
            break;
        case 1:
            block->m_seriesMedal = 1;
            break;
        case 2:
            block->m_seriesMedal = 2;
            break;
        default:
            block->m_seriesMedal = 3;
            break;
        }
        block->m_placeTextId = firstUnfinished + 0x30D;
        block->m_titleStyle = 3;
    }
    if (titleId < 0xF90)
        block->m_title = g_textBank->strings[titleId];
    if (headingId < 0xF90)
        block->m_heading = g_textBank->strings[headingId];
    if (captionId < 0xF90)
        block->m_caption = g_textBank->strings[captionId];
}

// FUNCTION: 0x00061370
// esc78: `movsx ecx,[mode]; dec ecx; je` is a one-case switch (the switch temp takes ECX); every if form put it in EDX.
// Layout and caption ids for the two-player screen: the pair of text ids depends on the mode
// (g_block73B8A0's first word) and the session flag is copied when a session exists.
void Func_61370(CFrontEndRequest *block)
{
    block->m_recordRows = 13;
    block->m_statRows = 9;
    block->m_statsTextId = 0xB19;
    char *sess = (char *)g_session + 8;
    if (sess)
        block->m_E0 = sess[0x78];
    int t0, t1, t2;
    switch (*(short *)&g_block73B8A0) {
    case 1:
        t0 = 0x32A; t1 = 0x32C; t2 = 0x32E;
        block->m_headingStyle = 1;
        block->m_medal = 0;
        break;
    default:
        t0 = 0x32B; t1 = 0x32D; t2 = 0x32F;
        block->m_headingStyle = 4;
        break;
    }
    block->m_title = g_textBank->strings[t0];
    if (t1 < 0xF90)
        block->m_heading = g_textBank->strings[t1];
    if (t2 < 0xF90)
        block->m_caption = g_textBank->strings[t2];
}

// FUNCTION: 0x00061420
// Sets up the result screen layout for the lobby/online outcome: picks the title, heading and
// caption text ids and the mode by the lobby state (g_73B8A8 2/3) or by the finishing place in g_block73B8A0.
void Func_61420(CFrontEndRequest *block)
{
    block->m_recordRows = 0xD;
    block->m_statRows = 9;
    block->m_statsTextId = 0x9B0;
    int titleId;
    int headingId;
    int captionId;
    if (g_73B8A8 == 2) {
        headingId = 0x257;
        block->m_medal = 3;
        captionId = 0x318;
        block->m_headingStyle = 4;
        titleId = headingId;
    } else if (g_73B8A8 == 3) {
        headingId = 0x345;
        block->m_medal = 3;
        captionId = 0x318;
        block->m_headingStyle = 4;
        titleId = headingId;
    } else {
        short place = *(short *)&g_block73B8A0;
        switch (place) {
        case 1:
            headingId = 0x321;
            captionId = 0x315;
            block->m_headingStyle = 1;
            block->m_medal = 0;
            break;
        case 2:
            headingId = 0x322;
            captionId = 0x316;
            block->m_headingStyle = 2;
            block->m_medal = 1;
            break;
        case 3:
            headingId = 0x323;
            captionId = 0x317;
            block->m_headingStyle = 3;
            block->m_medal = 2;
            break;
        default:
            headingId = 0x324;
            captionId = 0x318;
            block->m_headingStyle = 4;
            break;
        }
        if (!block->m_inSeries) {
            block->m_medal = 3;
            captionId = *(short *)&g_block73B8A0 + 0x318;
        }
        titleId = *(short *)&g_block73B8A0 + 0x30C;
        if (titleId >= 0xF90)
            goto skipTitle;
    }
    block->m_title = g_textBank->strings[titleId];
skipTitle:
    if (headingId < 0xF90)
        block->m_heading = g_textBank->strings[headingId];
    if (captionId < 0xF90)
        block->m_caption = g_textBank->strings[captionId];
}

// FUNCTION: 0x00061570
// The racer-info block (racer+0x1984) of the racer with the smallest timer (racer+0x16DC) among
// those with a non-null +0x16D8 and the flag at +0x1772; racer 0's when none qualifies.
void *FindLoadScreenRacerInfo()
{
    char *found = (char *)g_raceState.racers[0];
    float best = 3.4028235e+38f;
    for (int i = 0; i < g_raceState.numRacers; i++) {
        char *r = (char *)g_raceState.racers[i];
        if (*(int *)(r + 0x16D8) != 0 && *(bool *)(r + 0x1772) && best > *(float *)(r + 0x16DC)) {
            best = *(float *)(r + 0x16DC);
            found = r;
        }
    }
    return found + 0x1984;
}

// The body of FormatWithText (0x62B00) for a plain text pointer: expands `fmt` with `text` (an empty string when null).
static __forceinline void FormatCaption(const UTF16 *text, const UTF16 *fmt, UTF16 *dst)
{
    struct { UTF16 empty[0x1E]; const UTF16 *str; } t;
    t.empty[0] = 0;
    t.str = text;
    WStrFormat(dst, fmt, t.str ? t.str : t.empty, 0, 0, 0);
}

// FUNCTION: 0x000615d0 (h5p 60 -> MATCH: each arm calls the same inline, FormatCaption, which owns the text struct. History: esc170 135 -> 104: one WStrFormat call per flagB arm, each with its own fmt local (the game pushes the flagB arm's args itself and jumps into the shared `lea edi; xor ebx,ebx; push edi; call` tail; one shared fmt local 136, dst local 150); WStrFormat's arg4 is already EBX here, and the WStrFormat1 wrapper changes nothing (104). Left: ours keeps fmt in EBX (game EBP, saved at entry; ours saves EBP only around the racer loop), so the game's 3 pushes vs our 2 shift every [esp] slot by 4; the flagA switch's block layout (game: `done` in CL, case 5 tail-duplicated into the 0x357/0x35A arm) differs; tried: `char *r` outside the loop, fmt declared at the top (both 104). Earlier: orig keeps ebp (pushed at entry) for the format string and edx for the lobby state; tried: fmt local per arm / hoisted / direct m_heading; esc381 91 -> 60: per-arm calls again on top of the later fixes (the shared call had drifted back in): a fmt local in both arms 60, block->m_heading read inline in the flagB arm 62, in both arms 69; the arms' args, the tail and the flag/switch layout now agree. Left: fmt in EBX where the game has EBP (saved at entry with EBX, so every [esp] is 4 off); no change from fmt declared at block or function scope (60), allDone as int 80; esc383: flagB arms swapped (`if (!flagB)` first) 99)
// f9d (read only): our build also uses EBP for the racer loop's `[r+0x16D8]` load but saves it around the loop
// (`push ebp` after the `jle`, `pop ebp` at the loop exit), because nothing else lives in EBP; the game saves EBP at
// entry because fmt lives there too. So the one open point is fmt's home (EBX free in both at that point).
// Sets up the result screen layout for the lobby outcome (block = ESI): the three texts and the mode
// by the lobby state (g_73B8A8) and whether every racer has finished; the 0x359 caption is a format
// string filled with a racer's info block.
void Func_615D0(CFrontEndRequest *block)
{
    block->m_recordRows = 0xE;
    block->m_statRows = 9;
    bool flagA = false;
    bool flagB = false;
    int first, second, third;
    if (g_73B8A8 == 2) {
        second = 0x257;
        block->m_medal = 3;
        third = 0xF90;
        block->m_headingStyle = 4;
        first = second;
    } else if (g_73B8A8 == 3) {
        second = 0x345;
        block->m_medal = 3;
        third = 0x318;
        block->m_headingStyle = 4;
        first = second;
    } else {
        bool allDone = true;
        {
            int i = 0;
            while (i < g_raceState.numRacers) {
                char *r = (char *) g_raceState.racers[i];
                if (*(char *)(r + 0x1170) == 0) {
                    if (*(int *)(r + 0x16D8) == 0) {
                        allDone = false;
                    }
                }
                i++;
            }
        }
        if ((g_73B8A8 == 1) && (*(bool *)((char *) & g_raceState.racerPool[0] + 0x1770))) {
            block->m_headingStyle = 4;
            first = 0x36F;
            second = 0x359;
            third = 0xF90;
            flagB = true;
        } else if (!(g_73B8A8 == 4 && !(*(bool *)((char *) & g_raceState.racerPool[0] + 0x1770)) && !allDone)) {
            switch (g_73B8A8) {
            case 1 :
                flagA = false;
                break;
            case 4 :
                flagA = !(*(bool *)((char *) & g_raceState.racerPool[0] + 0x1770));
                break;
            case 5 :
                flagA = (*(bool *)((char *) & g_raceState.racerPool[0] + 0x1770));
                break;
            }
            if ((*(bool *)((char *) & g_raceState.racerPool[0] + 0x1770)) != flagA) {
                first = 0x358;
                block->m_headingStyle = 4;
            } else {
                first = 0x357;
                block->m_headingStyle = 1;
            }
            if (flagA) {
                second = 0x35A;
                third = 0x35C;
            } else {
                second = 0x359;
                third = 0x35B;
            }
        } else {
            block->m_headingStyle = 4;
            first = 0x36F;
            second = 0x263;
            third = 0xF90;
            flagB = true;
        }
    }
    if (first < 0xF90) {
        block->m_title = g_textBank->strings[first];
    }
    if (second < 0xF90) {
        block->m_heading = g_textBank->strings[second];
    }
    if (0xF90 > third) {
        block->m_caption = g_textBank->strings[third];
    }
    if (second == 0x359) {
        if (flagB)
            FormatCaption((const UTF16 *)((char *) & g_raceState.racerPool[0] + 0x1984), block->m_heading, block->m_headingText);
        else
            FormatCaption((const UTF16 *) FindLoadScreenRacerInfo(), block->m_heading, block->m_headingText);
        block->m_heading = block->m_headingText;
    }
}

// FUNCTION: 0x000617d0
// Fills a load-screen block with the race result layout (block = ESI): the first text by the lobby
// state (g_73B8A8); then, for a ranked result (m_inSeries), heading/caption/mode by the player's rank,
// otherwise by whether the race value beats the track record.
void Func_617D0(CFrontEndRequest *block)
{
    block->m_recordRows = 2;
    block->m_statRows = 9;
    block->m_statsTextId = 0x9B3;
    block->m_pointRows[1] = false;
    block->m_pointRows[2] = false;
    block->m_pointRows[3] = false;
    int firstTextId;
    switch (g_73B8A8) {
    case 4:
    case 5:
        firstTextId = 0x330;
        break;
    case 1:
        firstTextId = 0x323;
        break;
    default:
        firstTextId = 0x331;
        break;
    }
    int headingId;
    int captionId;
    if (block->m_inSeries) {
        switch (*(int *)((char *)&g_raceState.racerPool[0] + 0x1744)) {
        case 0:
            headingId = 0x334;
            captionId = 0x317;
            block->m_headingStyle = 3;
            block->m_medal = 2;
            break;
        case 1:
            headingId = 0x333;
            captionId = 0x316;
            block->m_headingStyle = 2;
            block->m_medal = 1;
            break;
        case 2:
            headingId = 0x332;
            captionId = 0x315;
            block->m_headingStyle = 1;
            block->m_medal = 0;
            break;
        default:
            headingId = 0x335;
            captionId = 0x318;
            block->m_headingStyle = 4;
            break;
        }
    } else {
        int bestRecord = 0x7FFFFFFF;
        CgsID track = *(CgsID *)&g_raceState.f0c;
        char *record = (char *)&g_progress + FindTrackIndex(track) * 0x230;
        if (record)
            bestRecord = *(int *)(record + 0x114);
        if (*(int *)((char *)&g_raceState.racerPool[0] + 0x1738) > bestRecord) {
            headingId = 0x337;
            captionId = 0x339;
            block->m_headingStyle = 1;
        } else {
            headingId = 0x338;
            captionId = 0x33A;
            block->m_headingStyle = 4;
        }
    }
    if (firstTextId < 0xF90)
        block->m_title = g_textBank->strings[firstTextId];
    if (headingId < 0xF90)
        block->m_heading = g_textBank->strings[headingId];
    if (captionId < 0xF90)
        block->m_caption = g_textBank->strings[captionId];
}

// FUNCTION: 0x00061930
// Layout and caption ids for the mode that ranks the local racer (first-place / last-place texts):
// the rank (1.. numRacers, or 1 when the racer has no place yet) picks the mode pair and the three ids.
void Func_61930(CFrontEndRequest *block)
{
    block->m_recordRows = 13;
    block->m_statRows = 9;
    block->m_statsTextId = 0x9B5;
    short place = *(short *)((char *)&g_raceState.racerPool[0] + 0x16D2);
    int rank = 1;
    if (place != -1)
        rank = g_raceState.numRacers - place + 1;
    int t1, t2;
    switch (rank) {
    case 1:
        t1 = 0x328;
        t2 = 0x315;
        block->m_headingStyle = 1;
        block->m_medal = 0;
        break;
    case 2:
        t1 = 0x329;
        t2 = 0x316;
        block->m_headingStyle = 2;
        block->m_medal = 1;
        break;
    case 3:
        t1 = 0x329;
        t2 = 0x317;
        block->m_headingStyle = 3;
        block->m_medal = 2;
        break;
    default:
        t1 = 0x329;
        t2 = 0x318;
        block->m_headingStyle = 4;
        break;
    }
    int t0 = rank + 0x30C;
    if (t0 < 0xF90)
        block->m_title = g_textBank->strings[t0];
    if (t1 < 0xF90)
        block->m_heading = g_textBank->strings[t1];
    if (t2 < 0xF90)
        block->m_caption = g_textBank->strings[t2];
}

// FUNCTION: 0x00061a20
// Result layout for the mode that compares the first two scores (the lower side wins).
void Func_61A20(CFrontEndRequest *block)
{
    block->m_recordRows = 13;
    block->m_statRows = 14;
    block->m_statsTextId = 0x9B0;
    // volatile: keeps the original's 16-bit loads (plain reads widen to dword loads)
    MATCH_VOLATILE short *pa = (MATCH_VOLATILE short *)((char *)&g_raceState.racerPool[0] + 0x16D0);
    MATCH_VOLATILE short *pb = (MATCH_VOLATILE short *)((char *)&g_raceState.racerPool[1] + 0x16D0);
    short a = *pa, b = *pb;
    if (a < b) {
        block->m_wins[0] = 1;
        block->m_titleStyle = 11;
    } else if (a > b) {
        block->m_wins[1] = 1;
        block->m_titleStyle = 12;
    } else {
        block->m_wins[0] = 1;
        block->m_wins[1] = 1;
        block->m_titleStyle = 10;
    }
    *(int *)((char *)&g_game + 0x2D7C0) += block->m_wins[0];
    *(int *)((char *)&g_game + 0x2D7C4) += block->m_wins[1];
}

// FUNCTION: 0x00061aa0
// Result layout for the mode where a side wins by reaching 5.
void Func_61AA0(CFrontEndRequest *block)
{
    block->m_recordRows = 12;
    block->m_statRows = 8;
    block->m_statsTextId = 0x9B3;
    if (*(int *)((char *)&g_raceState.racerPool[0] + 0x16D8) == 5)
        block->m_wins[0] = 1;
    if (*(int *)((char *)&g_raceState.racerPool[1] + 0x16D8) == 5)
        block->m_wins[1] = 1;
    if (block->m_wins[0] == block->m_wins[1])
        block->m_titleStyle = 10;
    else
        block->m_titleStyle = (block->m_wins[1] < block->m_wins[0]) ? 11 : 12;
    *(int *)((char *)&g_game + 0x2D7C0) += block->m_wins[0];
    *(int *)((char *)&g_game + 0x2D7C4) += block->m_wins[1];
}

// FUNCTION: 0x00061b20
// Resets the menu-selection block to its start-up values (request=EAX).
void ResetFrontEndRequest(CFrontEndRequest *request)
{
    request->m_title = 0;
    request->m_heading = 0;
    request->m_caption = 0;
    request->m_headingStyle = 4;
    request->m_resultTextId = 0x370;
    request->m_statsTextId = 0x36F;
    request->m_placeTextId = 0x354;
    request->m_recordRows = 0;
    request->m_statRows = 0;
    request->m_promptRows = 0;
    request->m_medal = 3;
    request->m_seriesMedal = 3;
    request->m_CC = 3;
    request->m_inSeries = false;
    request->m_grandPrix = false;
    request->m_moreRounds = false;
    request->m_onlinePending = false;
    request->m_D4 = false;
    request->m_twoPlayers = false;
    request->m_online = false;
    request->m_crashParty = false;
    request->m_crashEvent = false;
    request->m_teams = false;
    request->m_DA = false;
    request->m_round = 1;
    request->m_numRounds = 1;
    request->m_player = 0;
    request->m_numNewEvents = 0;
    request->m_titleStyle = 5;
    request->m_E0 = 0;
    *(short *)request->m_wins = 0;                      // the two and the four below in one store each, as the game
    *(int *)request->m_pointRows = 0x01010101;
    request->m_398 = -1;
    request->m_dirty = false;
}

// FUNCTION: 0x00061bf0
// Resets the request's per-session state (only when the reset flag at +0x39D is set): the two
// seven-entry tables, the profile counters, the -1 list heads and the twelve "unlocked" slots.
void Func_61BF0(CFrontEndRequest *request)
{
    if (!request->m_awardsShown)
        return;
    SProfileRecord *profile = g_profile;
    int *entry = request->m_prevTotals;             // [-7] = the same entry of m_totals
    for (char count = 4; count; count--, entry++) {
        entry[-7] = 0;
        entry[0] = 0;
    }
    entry = request->m_prevTotals + 4;
    for (char count = 3; count; count--, entry++) {
        entry[-7] = 0;
        entry[0] = 0;
    }
    request->m_60 = 0;
    request->m_64 = 0;
    if (profile == 0) {
        request->m_prevPoints = 0;
        request->m_prevTakedowns = 0;
        request->m_prevCrashTotal = 0;
    } else {
        request->m_prevPoints = *(int *)((char *)profile + 0x40);
        request->m_prevTakedowns = *(int *)((char *)profile + 0x200) + g_calculatedData.m_offlineTakedowns;
        request->m_prevCrashTotal = *(int *)((char *)profile + 0x44);
    }
    request->m_listA[0] = -1;
    request->m_list0[0] = -1;
    request->m_list1[0] = -1;
    request->m_list2[0] = -1;
    request->m_list3[0] = -1;
    request->m_list7[0] = -1;
    request->m_list4[0] = -1;
    request->m_list5[0] = -1;
    request->m_list6[0] = -1;
    request->m_crashFactor = 9;
    request->m_totalsRound = 1;
    request->m_countsForProfile = false;
    request->m_newRecord = false;
    request->m_onlineRaceDone = false;
    request->m_onlineCrashDone = false;
    request->m_awardsShown = false;
    for (int slot = 0; slot < 12; slot++) {
        request->m_count[slot] = 1;
        request->m_used[slot] = 1;
    }
}

// FUNCTION: 0x00061cf0
// Refreshes the load screen block's running totals: from the race state when `fromRace`, else
// shifts the previous totals and adds the new increments from the race state.
void Func_61CF0(bool fromRace, CFrontEndRequest *block)
{
    if (fromRace) {
        unsigned char flags = *(unsigned char *)(((char *)& g_raceState) + 0x17B0);
        int kind;
        if (1 & flags) {
            kind = 4;
        } else if (g_breakerState.m_4fa) {
            kind = 9;
        } else if (flags & 4) {
            kind = 6;
        } else {
            if ((flags & 2) != 2)
                kind = 9;
            else
                kind = ((flags & 2) != 2) ? 9 : 5;
        }
        block->m_crashFactor = kind;
        block->m_60 = *(int *)(((char *)& g_raceState) + 0x17A0);
        block->m_64 = *(int *)(((char *)& g_raceState) + 0x17AC);
        block->m_onlineCrashDone = block->m_online;
    } else {
        if (block->m_round == 1) {
            for (char slot = 0; slot < 4; slot++)
                block->m_totals[slot] = 0;
            for (char slot = 4; slot < 7; slot++)
                block->m_totals[slot] = 0;
        } else if (block->m_totalsRound == block->m_round) {
            {
                char slot = 0;
                while (slot < 4) {
                    block->m_totals[slot] = block->m_prevTotals[slot];
                    slot++;
                }
            }
            {
                char slot = 4;
                while (slot < 7) {
                    block->m_totals[slot] = block->m_prevTotals[slot];
                    slot++;
                }
            }
        }
        const int *increments = (const int *)(((char *)& g_raceState) + 0x17C8);
        for (char slot = 0; slot < 4; slot++) {
            int *totals = block->m_totals;
            int previous = totals[slot];
            block->m_prevTotals[slot] = previous;
            block->m_totals[slot] = previous + increments[slot];
        }
        for (char slot = 4; slot < 7; slot++) {
            int previous = block->m_totals[slot];
            block->m_prevTotals[slot] = previous;
            block->m_totals[slot] = previous + increments[slot];
        }
        block->m_totalsRound = block->m_round;
        block->m_onlineRaceDone = block->m_online;
    }
}


// FUNCTION: 0x00061e00
// Applies a pending profile change (this = the request block in EBX).
void __stdcall ApplyPendingProfile(CFrontEndRequest *req, int delta, int a, int b)
{
    CONV_STACK(a);
    if (req->m_dirty) {
        req->m_dirty = false;
        SProfileRecord *profile = g_profile;
        ProfileAdd(delta, profile, a, b);
        ApplyProfile(profile);
        RefreshMenuLists(req);
    }
}

static inline bool IsTeamModeSession_61E40()
{
    if (!g_session)
        return false;
    char *m = *(char **)((char *)g_session + 0x1B8);
    if (m == (char *)&g_game + 0x2DB54 || m == (char *)&g_game + 0x2DC04 || m == g_modeA)
        return true;
    return false;
}

// FUNCTION: 0x00061e40
// Caches session-dependent flags in the request block (this=ESI).
void CFrontEndRequest::Func_61E40()
{
    CB3GameMode *mode = *(CB3GameMode **)((char *)g_session + 0x1B8);
    m_inSeries = *(void **)((char *)g_session + 0x1BC) == (void *)&g_game.series;
    m_twoPlayers = ((g_session && (void *)g_session == (void *)&g_special) || mode->V39() || mode->V40()) ? 1 : 0;
    m_online = g_fe_5A3759;
    m_onlinePending = m_online;
    bool b;
    if (!g_session)
        b = false;
    else {
        CB3GameMode *gm = *(CB3GameMode **)((char *)g_session + 0x1B8);
        if (!gm)
            b = false;
        else
            b = gm->V38();
    }
    m_crashParty = b;
    m_teams = IsTeamModeSession_61E40();
    m_totalsOnly = 1;
}

// FUNCTION: 0x00061f20
// Net game: when the table's state byte is 0xD and its flags are set, the state becomes 0xB, 10 or
// 12 by comparing the local racer's counter with the last known player's slot (table = EBX).
void Func_61F20(char *table)
{
    if (table[0xDF] == 0xD && table[0xD8] && !table[0xD7] && table[0xD5]) {
        int id = -1;
        for (int i = 0; i < g_netSession.m_numPlayers; i++) {
            if (g_netSession.m_players[i])
                id = *(int *)((char *)g_netSession.m_players[i] + 8);
        }
        SNetSlot *slot = g_netSession.FindSlot(id);
        if (slot && *((char *)*(void **)((char *)g_session + 0x1B8) + 0x73)) {
            int other = *(int *)((char *)slot + 0x40);
            if (g_73B938 > other)
                table[0xDF] = 0xB;
            else
                table[0xDF] = (g_73B938 < other) ? 12 : 10;
        }
    }
}

// ---- mvp_loop52: the end-of-race request (race finish -> results screen) ----
struct SRecords;
bool __stdcall SubmitRaceRecords(SRecords *records, int flags, bool twoPlayers);       // 0x1EE80 (profile_002)
void SelectEventOrVehicle(int level, SProfileRecord *record);                          // 0x1DFC0 (profile_001)
void __stdcall Profile_1B820(int amount, SProfileRecord *record, CgsID car, CgsID track, bool flag);  // 0x1B820
void AddClamped(SProfileRecord *record, int amount);                                   // 0x1B6F0
void MarkGoals(SProfileRecord *record, const unsigned *mask);                          // 0x1BC90
extern int g_44D670;                    // 0x0044D670 (SubmitRaceRecords' result code)
#define g_teamRules2 IN_OBJECT(g_game, 0x2db54, CB3GameMode *)  // 0x004D4CF4 (g_game+0x2DB54)
#define g_modeNoGoalsB IN_OBJECT(g_game, 0x2dbac, CB3GameMode *)  // 0x004D4D4C (g_game+0x2DBAC)
#define g_teamRules3 IN_OBJECT(g_game, 0x2dc5c, CB3GameMode *)  // 0x004D4DFC (g_game+0x2DC5C)
void __stdcall RefreshMenuLists(CFrontEndRequest *request);

// FUNCTION: 0x00061fc0
// (w25b 126 -> MATCH: the track is one CgsID read once and handed to ProfileAdd as its two halves, declared before
// `before`; Func_61CF0's flag is read as a bool; earlier: esc607 SubmitRaceRecords stand-in conventions, esc518 level
// switch, bool flag reads)
// The race is over (C_vt_003A9D50::Func_26D30 and the other mode slot-2 bodies, request = g_frontEndRequest):
// resets the request block, picks the results layout by the mode's kind (slot 12) and the block's flags,
// submits the race to the records, and (unless the race is the special link or a no-goals mode) credits the
// finished race (racerPool[0]'s result copy at +0x16D0) to the profile, then rebuilds the menu lists.
void __stdcall Func_61FC0(const void *request)
{
    CFrontEndRequest *req = (CFrontEndRequest *)request;
    CLink *cur = g_game.current;
    CB3GameMode *mode = cur->mode;
    ResetFrontEndRequest(req);
    req->Func_61E40();
    req->m_totalsOnly = false;
    int kind = mode->V12();
    if (req->m_online)
        req->m_promptRows = 9;
    else
        req->m_promptRows = 3;
    switch (kind) {
    case 0:
        req->m_crashEvent = true;
        if (req->m_crashParty)
            Func_60DC0(req);
        else if (req->m_twoPlayers)
            Func_60F60(req);
        else
            Func_60EE0(req);
        break;
    case 2:
        Func_610D0(req);
        break;
    case 1:
        if (req->m_inSeries) {
            int t = *(int *)(*(char **)((char *)&g_game.series + 8) + 0x30);
            switch (t) {
            case 1:
                Func_61420(req);
                break;
            case 2:
                req->m_grandPrix = true;
                Func_611F0(req);
                break;
            case 8:
                Func_61370(req);
                break;
            }
        } else if (req->m_twoPlayers)
            Func_61A20(req);
        else
            Func_61420(req);
        break;
    case 3:
        if (req->m_online)
            Func_615D0(req);
        else if (req->m_twoPlayers)
            Func_61AA0(req);
        else
            Func_617D0(req);
        break;
    case 4:
        Func_61930(req);
        break;
    }
    bool submitted = SubmitRaceRecords((SRecords *)&g_progress, req->m_recordRows, req->m_twoPlayers);
    req->m_newRecord = (submitted || req->m_newRecord) ? 1 : 0;
    req->m_CC = g_44D670;
    if (req->m_inSeries) {
        int v = req->m_grandPrix ? req->m_seriesMedal : req->m_medal;
        int level;
        switch (v) {
        case 0:
            level = 3;
            break;
        case 1:
            level = 2;
            break;
        case 2:
            level = 1;
            break;
        default:
            level = 0;
            break;
        }
        SelectEventOrVehicle(level, g_profile);
    }
    SProfileRecord *prof = g_profile;
    char *p = (char *)prof;
    CLink *link = g_game.current;
    CB3GameMode *m2 = link->mode;
    bool counted = !(link == &g_special || m2 == &g_teamRules2 || m2 == &g_modeNoGoalsB
                     || m2 == &g_teamRules3);
    req->m_countsForProfile = counted;
    if (counted) {
        CgsID track = *(const CgsID *)((char *)cur + 8);
        int before = g_calculatedData.m_numEventsUnlocked + g_calculatedData.m_numCrashesUnlocked;
        char *racer = (char *)&g_raceState.racerPool[0];
        char *res = racer + 0x16D0;
        if (req->m_crashEvent) {
            if (req->m_online && req->m_twoPlayers)
                req->m_dirty = true;
            else
                ProfileAdd(*(int *)(res + 0x98), prof, (int)track, (int)(track >> 32));
            if (req->m_online)
                ++*(int *)(p + 0x338);
            else
                ++*(int *)(p + 0x340);
        } else {
            CgsID car = *(const CgsID *)(racer + 0x1970);
            int idx = FindCarIndex(car);
            if (idx != -1)
                ++*(int *)(p + 0x48 + idx * 4);
            if (req->m_online)
                *(int *)(p + 0x208) += *(int *)(res + 0xA4);
            else
                *(int *)(p + 0x204) += *(int *)(res + 0xA4);
            prof->RecordBestB(*(float *)(res + 0x64), car, track);
            if (req->m_online)
                ++*(int *)(p + 0x334);
            else
                ++*(int *)(p + 0x33C);
            Profile_1B820(*(int *)(res + 0x68), prof, car, track, req->m_online);
            prof->RecordBestA(*(float *)(res + 0x5C), car, track);
            AddClamped(prof, *(int *)(res + 0x4C));
            MarkGoals(prof, (const unsigned *)res);
            if (req->m_grandPrix) {
                *(int *)((char *)&g_game + 0x2E0C0) += *(int *)(res + 0x4C);
                *(int *)((char *)&g_game + 0x2E0C4) += *(int *)(res + 0x68);
            }
        }
        ApplyProfile(prof);
        req->m_numNewEvents = (signed char)(g_calculatedData.m_numEventsUnlocked - before + g_calculatedData.m_numCrashesUnlocked);
        Func_61CF0(req->m_crashEvent, req);
    } else
        memcpy(&g_profileCopyB, &g_calculatedData, sizeof(SProfileUnlocks));
    for (int i = 0; i < 12; i++)
        req->m_used[i] = req->m_count[i];
    RefreshMenuLists(req);
    int n = 0;
    for (int i = 0; i < 12; i++) {
        n += req->m_count[i];
        if (i <= 8)
            n--;
    }
    if ((!req->m_grandPrix || !req->m_moreRounds) && n > 0)
        req->m_promptRows &= ~6;
}

// The menu lists: what g_calculatedData has open and g_profileCopyB, its copy from before the race, has not.
#define g_tourRaceArgs IN_OBJECT(g_eventRequest, 0xc0, int (*)[])  // 0x00463BB0 (src/track/C_vt_003AA0F8.cpp)
int __fastcall NextOpenCup(int cup, int unusedEdx, int unusedStack);    // 0x1BDB0 (profile_001.cpp)
bool __stdcall Func_1E3D0(bool flag, SProfileRecord *record, int region);   // 0x1E3D0 (profile_001.cpp)
bool __stdcall Func_1E4C0(bool flag, SProfileRecord *record, int region);   // 0x1E4C0 (profile_001.cpp)

// The first index after `cur` set in the first table but not in the second (-1 = none).
static __forceinline int NextUnset(const bool *a, const bool *b, int n, int cur)
{
    int i = cur + 1;
    for (; i < n; i++) {
        if (a[i] && !b[i])
            return i;
    }
    return -1;
}

static __forceinline bool IsPlain(const SProfileRecord *p)
{
    if (p->m_49A)
        return false;
    return true;
}

// FUNCTION: 0x00062470
// Rebuilds the menu lists of the request block (one pass per list), then picks the region the
// menu starts on.
void __stdcall RefreshMenuLists(CFrontEndRequest *request)
{
    SProfileRecord *profile = g_profile;
    for (int listIdx = 0; listIdx < 12; listIdx++) {
        int entry = -1;
        request->m_count[listIdx] = 0;
        do {
            switch (listIdx) {
            case 0:
                entry = NextUnset(g_calculatedData.m_targetMet, g_profileCopyB.m_targetMet, 20, entry);
                request->m_listA[request->m_count[0]++] = entry;
                break;
            case 1:
                entry = NextOpenCup(entry, 0, (int)profile);
                request->m_list0[request->m_count[1]++] = entry;
                break;
            case 2:
                entry = NextUnset(g_calculatedData.m_signatureDone, g_profileCopyB.m_signatureDone, 20, entry);
                request->m_list1[request->m_count[2]++] = entry;
                break;
            case 3:
                entry = NextUnset(g_calculatedData.m_specialUnlocked, g_profileCopyB.m_specialUnlocked, 10, entry);
                request->m_list2[request->m_count[3]++] = entry;
                break;
            case 4:
                entry = NextUnset(g_calculatedData.m_specialGold, g_profileCopyB.m_specialGold, 10, entry);
                request->m_list3[request->m_count[4]++] = entry;
                break;
            case 7:
                entry = NextUnset(g_calculatedData.m_carUnlocked, g_profileCopyB.m_carUnlocked, 0x43, entry);
                request->m_list7[request->m_count[7]++] = entry;
                break;
            case 6:
                entry = NextUnset(g_calculatedData.m_seriesOpen, g_profileCopyB.m_seriesOpen, 5, entry);
                request->m_list5[request->m_count[6]++] = entry;
                break;
            case 5:
                entry = NextUnset(g_calculatedData.m_headlineDone, g_profileCopyB.m_headlineDone, 10, entry);
                request->m_list4[request->m_count[5]++] = entry;
                break;
            case 8:
                entry = NextUnset(g_calculatedData.m_videoOpen, g_profileCopyB.m_videoOpen, 3, entry);
                request->m_list6[request->m_count[8]++] = entry;
                break;
            case 9:
            case 10:
            case 11:
                entry = -1;
                break;
            }
        } while (entry != -1);
    }
    request->m_398 = -1;
    int currentRegion = g_tourRaceArgs[8];
    for (int region = 0; region < 3; region++) {
        if (region != currentRegion && Func_1E3D0(IsPlain(profile), profile, region)) {
            if (currentRegion != 0 && Func_1E4C0(IsPlain(profile), profile, 0)) {
                request->m_398 = 0;
                return;
            }
            if (currentRegion != 1 && Func_1E4C0(IsPlain(profile), profile, 1)) {
                request->m_398 = 1;
                return;
            }
            if (currentRegion != 2 && Func_1E4C0(IsPlain(profile), profile, 2))
                request->m_398 = 2;
            return;
        }
    }
}

static __forceinline void SetColourF(CVec4 &c, const float &r, const float &g, const float &b, const float &a)
{
    c.x = r;
    c.y = g;
    c.z = b;
    c.w = a;
}

static inline void SetColourP(CVec4 *c, float r, float g, float b, float a)
{
    c->x = r;
    c->y = g;
    c->z = b;
    c->w = a;
}

static inline void SetColourI(CVec4 &c, int r, int g, int b, float a)
{
    c.x = (float)r;
    c.y = (float)g;
    c.z = (float)b;
    c.w = a;
}
