#include "core/inobject.h"
#include "common/pin.h"
// .rdata const objects at their original addresses (core/rdataconst.h)
extern const float g_k39B2B0 = 0.35f;
extern const float g_k384A80 = 0.15f;
extern const float g_k3A69B4 = 0.2f;        // q18x: cg1/input/pad.cpp has it
extern const float g_k397EE0;
extern const float g_k3A69C0 = 0.9f;
extern const float g_k396EB0 = 320.0f;      // (q37x: no longer defined in satnav.cpp)
extern const float g_k3A7950 = 20.0f;
// Harness driver for src/frontend/widgets/satnav.cpp.
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"
#define FE_WIDGETMGR
#define FE_ALLOC
#define FE_SETUPTEXT
#define FE_FONTTEXT
#define FE_FONTTEXT_GAMEBODY
#define FE_FREEROOT_FUNC
#include "widget_standins.h"
#include "assets/events.h"
#include "assets/progressiondata.h"
#include "game/savegame.h"
#include "frontend/scrollbar.h"
#include "frontend/barsprites.h"
#include "net/netsession.h"
#include "app/feloader.h"
#include "frontend/femisc.h"
#include "game/b3game.h"
#include "common/align.h"
#include "audio/sfxplayer.h"
#include "camera/screenlayout.h"
#include "cg1/uilist.h"
#include "game/eventrequest.h"

SProfileRecord *g_profile;
void *volatile g_drvEscapeLayers = &g_frontEndShared.m_spritePool.m_layers;
  

// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_5717A8, g_fe_571570, g_fe_5715F8, g_fe_5716D8
// esc312: re-escaped g_profile (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_drvEscape[] = { &g_frontEndShared.m_selected,                                 &g_frontEndShared.m_white, &g_frontEndShared.m_spritePool.m_rootNode, &g_textBank, &g_profile };
static volatile int g_sink[8];

// c1x: GetRegionCourseStatus 0x158400 is the real events.cpp body (.d80e0.cpp).

// 0x157B40: profile=EBX, region and course on the stack (caller pops).
int GetCourseStatus(int region, int course, SProfileRecord *profile)
{
    CONV_STACK(region);
    CONV_STACK(course);
    // esc198: profile=EBX by recipe 5 (used after a call and twice after a loop, never inside it); the old
    // body built all-stack (standinaudit --conv: regs[-] stack[+4,+8,+c]).
    g_sink[3] = region + course;
    g_feClob();
    int *p = (int *)&g_sink[0];
    for (int n = g_sink[7]; n; n--, p++) {
        g_feClob();
        *p = n;
    }
    g_sink[4] = (int)profile;
    g_feClob();
    g_sink[5] = (int)profile;
    return g_sink[6];
}

// 0xD77A0 FeDrawFlash: the real body (src/frontend/widgets/satnav.cpp, p493_fe).
void FeDrawFlash(CFeFlashSprite *spr, void *ctx);
void *volatile g_drvEscape2[] = { (void *)FeDrawFlash };

// --- 0xD9730 UpdateFrame (in src): its callees and globals ---
static void *volatile g_psink0[4];
// 0xDE220 UpdateIntro is the real body in src now (p542_fe).
// esc35: the game body has fsin (0xE168D) but ASM_OPAQUE() here costs 0xE1F10 (142->156): left transparent, unexplained
// 0xE12D0 UpdateZoom is the real body in src now (p499_fe); its externs (dynamic initialisers in the game):



// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_5717C4, g_fe_57176C, g_fe_571794, g_fe_571748, g_fe_5717B8, g_fe_57177C, g_fe_571630, g_fe_571598, g_fe_5715FC, g_fe_57164C, g_fe_5716F4, g_fe_571798, g_fe_571620
void *volatile g_drvEscapeE12D0[] = { 0  };
// 0xDAED0 / 0xDB4E0: this on the stack, ret 4, realign the stack. 0xDD9C0: this=EAX.
// 0xDAED0 is the real body in src now; its externs:
extern float g_junctionMovieStartTime;
CVec2 g_junctionMarkerPos, g_junctionMovieAnchor;
extern bool g_junctionChanging;
CVec2 g_satNavPanelOffsets[8];
#define g_movieNumber IN_OBJECT(g_game, 0x2d0a8, int *)  // 0x004D4248
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_junctionChanging, g_junctionMovieStartTime
// esc312: re-escaped g_movieNumber (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_drvEscapeDAED0[] = { &g_junctionMarkerPos, &g_junctionMovieAnchor, g_satNavPanelOffsets, &g_movieNumber };
extern CB3SatNavComponent g_picker;
static __declspec(noinline) void CallDAED0()
{
    ALIGN_PROVIDER();
    g_picker.OpenEntryView();
}
// 0xDB4E0 and 0xD8530 are the real bodies in src now (p539_fe).
static __declspec(noinline) void CallDB4E0()
{
    ALIGN_PROVIDER();
    g_picker.UpdateEntryView();
}
static __declspec(noinline) void CallD8530(int i)
{
    // R7d: this=EBX stays direct only when no aligned local lives in the caller (the game's callers 0x74940 /
    // 0x74C60 are realigning functions, but their aligned objects sit in other frames).
    g_picker.Prepare(0, i, 0);
    g_picker.Prepare(1, i, 1);
    g_picker.Prepare(1, i, 2);
}
 
extern void *g_junctionMovieSprite;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_junctionMovieSprite
void *volatile g_drvEscapeSfx[] = { &g_frontEnd, &g_frontEndShared.m_progress, &g_frontEndShared.m_phase, &g_frontEndShared.m_spritePool };
// 0x154A0: this=EDI (kept), calls out.
void CB3FrontEnd::CloseMovie()
{
    char *p = (char *)g_sink[6];
    g_feClob();
    p[0x60] = ((char *)this)[0x234];
    g_feClob();
    p[0x61] = ((char *)this)[0x235];
}
// 0x152E0: this on the stack, ret 4.
void CB3FrontEnd::StopMovieSound() { CONV_STACK_THIS(); g_feClob(); g_sink[7] = 1; }
// 0x151D0: this=ESI (used twice after the call), returns AL.
bool CB3FrontEnd::OpenMovieFile()
{
    g_feClob();
    g_sink[0] = (int)this;
    g_feClob();
    g_sink[1] += (int)this;
    return g_sink[2] != 0;
}
// 0x1C68C0: mem=EAX, layer=ECX, this on the stack, ret 4.
// esc676: CFeSpritePool::Free = the real batch2d.cpp body (r2d6 case file).
CB3SatNavComponent g_picker;
// The layout table is const data in the game; raw storage keeps LTCG from folding the index (R: 0xE1AF0).
extern "C" short g_layoutPointsStorage[64];
short g_layoutPointsStorage[64] = { 1, 2 };
#pragma comment(linker, "/alternatename:?g_layoutPoints@@3QBUCLayoutPoint@@B=_g_layoutPointsStorage")
void *volatile g_drvEscapeLayout[] = { g_layoutPointsStorage };
// 0xDA910 is the real body in the src file now; its data:
extern const CVec2 kEntrySize;          // 0x408128
const void *volatile g_drvEscapeDA0B0[] = { &kEntrySize };   // the game reloads both at every use (0xDA0B0)

// 0xFB810 CFeSpriteSetup::SetupBar: the real body gives the real convention.
static void *volatile g_psink[4];
static volatile float g_fsink[4];
void DrawFeBar(CFeSpriteDef *spr, void *ctx) { ASM_OPAQUE();   /* esc35: original is opaque (calls asm, tools/standinaudit.py) */ g_sink[7] = (int)spr; }
#define B3_NET005_DRAWFEBAR_STANDIN 1
#include "../../../src/frontend/render/barsprite.cpp"
#include "frontend/randomunlock.h"
// 0xD6D20 is the real body in the src file now. Its callees:
void DrawFeMenuText(CFeSpriteDef *spr, void *ctx) { ASM_OPAQUE(); g_sink[7] = (int)spr; }   // 0xF29B0 (address taken only)
CFeFlashSprite g_flashA, g_flashB;
CFeSpritePair  g_pair;
CVec2 g_v[4];
CVec4 g_c;
float g_f;
void *volatile g_drvEscape3[] = { &g_f };

// The game's callers hold 16-aligned frames (0xDC3E0, 0xDD850, 0xE12D0).
extern float g_fe4A1D68;

CB3Game g_game;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_5715B0
void *volatile g_drvEscapeDAC70[] = { &g_game, &g_frontEndShared.m_spritePool };
// esc236: g_fe4A1D68 is written once in the game (0xDD850) and never read or address-taken; escaping it here
// let the store alias this+0x252 (ours stored before the loop-guard compare, the game after it).
void *volatile g_drvEscapeDD850[] = { &g_sfx };
// 0x141010 CSfxPlayer::Play: channel=EAX, id/volume/pitch/loop/fade on the stack, ret 0x18.
void CSfxPlayer::Play(void *bank, CgsID id, float volume, float pitch, bool loop, float fade)
{
    CONV_STACK(id); CONV_STACK(volume); CONV_STACK(pitch); CONV_STACK(loop); CONV_STACK(fade);
    g_sink[6] = (int)bank;
    g_feClob();
    g_sink[7] = (int)id + (int)volume + (int)pitch + loop + *(int *)&fade;
}
// 0x1C0520 SUiPanel::Init: the real body, satnav.uipanel.cpp (i4w).
SCrashEventPath g_crashEventPaths[4];
SLocationPath g_locationPaths[32];
float g_trackOutlineSides[8];
CCarSlots g_carSlots;
void *volatile g_drvEscapeE1CA0[] = { &g_carSlots, g_crashEventPaths, g_locationPaths };
static __declspec(noinline) void CallE1CA0(float t)
{
    CVec4 al;
    al.x = t;
    g_psink[3] = &al;
    g_picker.UpdateTrackOutline(t);
}
static __declspec(noinline) void CallDAC70()
{
    g_picker.UpdateTrackIcons();
}
static __declspec(noinline) void CallDD850(float t)
{
    g_picker.UpdateListCursor(t);
}
static __declspec(noinline) void CallBars(float t)
{
    CVec4 al;
    al.x = t;
    g_psink[3] = &al;
    g_picker.PlaceBar(t);
    g_picker.UpdateBars(t);
}

// 0xE09F0 is the real function now (src). 0xDF960: this=EAX, holds an aligned frame.
extern void *g_junctionMarkerSprite;
extern bool g_eventListBuilt;
// g_fe571668 not escaped (esc250): the game only writes it from its dynamic initialiser, never takes its address,
// so 0xE1F10 loads it before its own +0x704 store.

// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_junctionMarkerSprite
// esc339: re-escaped g_eventListBuilt (esc305 had un-escaped it as DIRECT-RW; escaped alone, harness --score all 0xD8530 1405 -> 1401,
// nothing worse; with g_junctionMarkerSprite too it is 0xDAED0 456 -> 449 but 0xDB4E0 1409 -> 1437, see below)
// esc336: kept un-escaped as a trade-off: escaping g_junctionMarkerSprite gives 0xDAED0 456 -> 449 but 0xDB4E0 1409 -> 1437.
// i3w: g_eventListBuilt is no longer escaped either: it does not escape in the whole-program link, and 0xD8530 scores 713 -> 689
// without the escape (nothing else in the TU changes).
static __declspec(noinline) void CallE0740()
{
    ALIGN_PROVIDER();
    g_picker.BuildEventSlots();
}
static __declspec(noinline) void CallE0E80()
{
    ALIGN_PROVIDER();
    g_picker.LeaveLocation();
}
// 0xD6670 (FeOpenNamePanel) is the real body in the src file now (p=ECX, slot=EDI, u=XMM0; realigns the stack).
static __declspec(noinline) void CallE0080(float t)
{
    CVec2 al(t, t);
    g_psink[3] = &al;
    g_picker.UpdateLocationSlots(t);
}

// Const tables of the game, as raw storage so LTCG does not fold the lookups (0xE0250, 0xE0CA0).
extern "C" unsigned __int64 g_eventsStorage[8];
extern "C" const unsigned __int64 *g_eventGroupsStorage[8];
extern "C" short g_layoutBoxesStorage[96];
unsigned __int64 g_eventsStorage[8] = { 1 };
static const unsigned __int64 s_grp[2] = { 5, 6 };
const unsigned __int64 *g_eventGroupsStorage[8] = { s_grp };
short g_layoutBoxesStorage[96] = { 1, 2, 3 };
#pragma comment(linker, "/alternatename:?g_events@@3QB_KB=_g_eventsStorage")
#pragma comment(linker, "/alternatename:?g_eventGroups@@3PAPB_KA=_g_eventGroupsStorage")
#pragma comment(linker, "/alternatename:?g_layoutBoxes@@3QBUCLayoutBox@@B=_g_layoutBoxesStorage")
void *volatile g_drvEscapeTables[] = { g_eventsStorage, g_eventGroupsStorage, g_layoutBoxesStorage };
// c1x: GetEventTrack 0x1582D0 and GetTrackPoint 0x158790 are the real bodies (.d80e0.cpp, .camera002.cpp).
// 0xE0740: this=EBX, holds an 8-aligned frame; 0xDC3E0: this=EDI, realigns the stack.
extern float g_entryViewTime;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_feLayoutRefW, g_fePickStart, g_fe571610, g_entryViewTime, g_fe571778
void *volatile g_drvEscapeE0250[] = { 0  };
// 0xDC3E0 is the real body in the src file now (p532_fe); the game's one caller is 0xE0CA0.
static __declspec(noinline) void CallDC3E0()
{
    g_picker.OpenEventList();
}
static __declspec(noinline) void CallE0250(float t)
{
    CVec2 al(t, t);
    g_psink[3] = &al;
    g_picker.UpdateEventSlots(t);
}
static __declspec(noinline) void CallDF6E0()
{
    CVec2 al(1.0f, 2.0f);
    g_psink[3] = &al;
    g_picker.EndIntro();
}
static __declspec(noinline) void CallDDCF0()
{
    CVec2 al(3.0f, 4.0f);
    g_psink[3] = &al;
    g_picker.OpenIntro();
}
static __declspec(noinline) void CallE0CA0()
{
    CVec4 al;
    al.x = 1.0f;
    g_psink[3] = &al;
    g_picker.OpenLocation();
}


extern "C" __declspec(dllexport) int HarnessEntry(float t, int i)
{
    int r = 0;
    CB3SatNavComponent *p = &g_picker;
    r += p->IndexOfId(i);
    p->RefreshStatus();
    r += p->CountEvents(p->m_region, i);
    r += p->MovePrev();
    r += p->MoveNext();
    FeSetPairAlpha(&g_pair, t);
    g_flashA.CopyFrom(&g_flashB);
    g_flashA.Init(&g_v[0], &g_v[1], &g_v[2], &g_c, t, i, true, false, true);
    g_flashA.SetPhase(0.0f, t - g_f);
    FeSetPulseRect(&g_flashA, &g_v[1], &g_v[0], t - g_f);
    r += (int)FeBlend(t, i);
    g_picker.PlaceBar(t);
    g_picker.UpdateBars(t);
    g_picker.CB3SatNavComponent::UpdateFrame(i);
    CallDD850(t);
    CallDAC70();
    CallE1CA0(t);
    p->MoveCursorLines(t);
    p->Init();
    CallE0080(t);
    CallE0CA0();
    CallE0E80();
    p->Release();
    CallDAED0();
    CallDB4E0();
    CallD8530(i);
    CallDF6E0();
    CallDDCF0();
    CallDC3E0();
    return r;
}

extern "C" char g_menuFlowStorage[0x970];         // g_menuFlow (m_current is the old g_netEventSink, esc132)
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCB3MenuFlowFSM@@A=_g_menuFlowStorage")
void *volatile g_drvEscape4[] = { g_menuFlowStorage };

void *volatile g_drvEscapeInit[] = { &g_frontEndShared.m_nextLayer, &g_frontEndShared.m_widgets };
// ---- the driver of widgets_006.cpp until q2x (tools/filemerge.py) ----
const CgsID g_ev0[2] = { 5, 6 };

// 0x1582D0 GetEventTrack (cdecl, outside... in LTCG but address-taken: standard).
static volatile CgsID g_trackSink;
PIN_FUNC(GetEventTrack);


extern "C" __declspec(dllexport) int HarnessEntry_widgets_006()
{
    CB3SatNavComponent *w = &g_widgetMgr.m_satNav;
    CgsID a = w->CurrentTrack();
    CgsID b = w->SelectedId();
    g_feSink[5] = (int)(a + b);
    CVec2 aligned(1.0f, 2.0f);
    g_feSink[3] = (int)&aligned;
    g_feSink[4] = (int)&g_frontEndShared.m_spritePool.m_rootNode;
    if (w->IsSelectedLocked())       // 0x7480C: test al,al
        g_feClob();
    return 0;
}
