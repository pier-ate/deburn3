#include "common/pin.h"
// .rdata const objects at their original addresses (core/rdataconst.h)
extern const float g_k39B2B0 = 0.35f;
extern const float g_k384A80 = 0.15f;
extern const float g_k3A69B4 = 0.2f;
extern const float g_k397EE0 = 144.0f;
extern const float g_k3A69C0 = 0.9f;
extern const float g_k396EB0 = 320.0f;
extern const float g_k3A7950 = 20.0f;
// Harness driver for src/frontend/widgets/C_vt_003AB4D0.cpp.
// HARNESS-LINK: /d2:"-inlT56 -inlfcsw20"
#define FE_WIDGETMGR
#define FE_ALLOC
#define FE_SETUPTEXT
#define FE_FONTTEXT
#define FE_FONTTEXT_GAMEBODY
#define FE_FREEROOT_FUNC
#include "widget_standins.h"
#include "assets/events.h"
#include "assets/vehicledb.h"
#include "game/savegame.h"
#include "frontend/C_vt_003AB5D8.h"
#include "net/fesprites.h"
#include "net/netsession_min.h"
#include "app/feloader.h"
#include "frontend/femisc.h"
#include "game/raceobj.h"
#include "common/align.h"
#include "audio/sfxplayer.h"
#include "camera/screenlayout.h"
#include "cg1/uilist.h"
#include "game/eventrequest.h"

SProfileRecord *g_profile;
CFeTexDict g_feTexDict;
void *volatile g_drvEscapeLayers = &g_feTexDict.m_layers;
char       g_feCameraTarget[16];
CVec4      g_feColourFade, g_feColourOn, g_feColourOff, g_feColourSelected;
float      g_fe_5715F8, g_fe_5716D8, g_fe_5717A8, g_fe_571570;
float      g_feBlendScale;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_5717A8, g_fe_571570, g_fe_5715F8, g_fe_5716D8
// esc312: re-escaped g_profile (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_drvEscape[] = { &g_feColourSelected, &g_feColourFade, &g_feBlendScale,
                                 g_feCameraTarget, &g_feTexDict.m_textureId, &g_textBank, &g_profile };
static volatile int g_sink[8];

// 0x158400 GetRegionCourseStatus: cdecl.
int GetRegionCourseStatus(int region, int course, SProfileRecord *profile)
{
    CONV_STACK(region);
    CONV_STACK(course);
    CONV_STACK(profile);
    g_sink[0] = region + course;
    g_sink[1] = (int)profile;
    g_feClob();
    return g_sink[2];
}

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

// 0xD77A0 FeDrawFlash: the real body (src/frontend/widgets/C_vt_003AB4D0.cpp, p493_fe).
void FeDrawFlash(CFeFlashSprite *spr, void *ctx);
void *volatile g_drvEscape2[] = { (void *)FeDrawFlash };

// --- 0xD9730 Slot0 (in src): its callees and globals ---
static void *volatile g_psink0[4];
// 0xDE220 Func_DE220 is the real body in src now (p542_fe).
// esc35: the game body has fsin (0xE168D) but ASM_OPAQUE() here costs 0xE1F10 (142->156): left transparent, unexplained
// 0xE12D0 Func_E12D0 is the real body in src now (p499_fe); its externs (dynamic initialisers in the game):
float g_fe_571598 = 0.0f, g_fe_5716F4 = 0.0f, g_fe_5715FC = 0.1f, g_fe_57176C = 0.2f, g_fe_5717C4 = 0.3f, g_fe_571798 = 0.5f;
float g_fe_571620 = 10.0f, g_fe_571794 = 5.0f, g_fe_571748 = 4.0f, g_fe_5717B8 = 2.0f, g_fe_571630 = 2.5f;
float g_fe_57164C = 320.0f, g_fe_57177C = 240.0f;
extern const CVec4 g_fe408150 =CVec4(_mm_set1_ps(1.0f));
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_5717C4, g_fe_57176C, g_fe_571794, g_fe_571748, g_fe_5717B8, g_fe_57177C, g_fe_571630, g_fe_571598, g_fe_5715FC, g_fe_57164C, g_fe_5716F4, g_fe_571798, g_fe_571620
void *volatile g_drvEscapeE12D0[] = { 0  };
// 0xDAED0 / 0xDB4E0: this on the stack, ret 4, realign the stack. 0xDD9C0: this=EAX.
// 0xDAED0 is the real body in src now; its externs:
float g_fe4A1D5C, g_fe57173C_4, g_fe57173C_8, g_fe57173C_14, g_fe57173C_18;
bool g_fe4A1D6C;
CVec2 g_fe4080E8(2.0f, 2.0f);
CVec2 g_fe4131C8[8];
int g_fe_4D4248;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe4A1D6C, g_fe4A1D5C, g_fe57173C_18
// esc329: re-escaped g_fe57173C_8 (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
// esc312: re-escaped g_fe_4D4248 (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_drvEscapeDAED0[] = { &g_fe57173C_4, &g_fe57173C_14, &g_fe4080E8, g_fe4131C8, &g_fe_4D4248, &g_fe57173C_8 };
extern CB3SatNavComponent g_picker;
static __declspec(noinline) void CallDAED0()
{
    ALIGN_PROVIDER();
    g_picker.Func_DAED0();
}
// 0xDB4E0 and 0xD8530 are the real bodies in src now (p539_fe).
static __declspec(noinline) void CallDB4E0()
{
    ALIGN_PROVIDER();
    g_picker.Func_DB4E0();
}
static __declspec(noinline) void CallD8530(int i)
{
    // R7d: this=EBX stays direct only when no aligned local lives in the caller (the game's callers 0x74940 /
    // 0x74C60 are realigning functions, but their aligned objects sit in other frames).
    g_picker.Func_D8530(0, i, 0);
    g_picker.Func_D8530(1, i, 1);
    g_picker.Func_D8530(1, i, 2);
}
float g_feFadeRate, g_fe57173C = 1.25f;
void *volatile g_escFadeRate[] = { &g_feFadeRate, &g_fe57173C };
CB3FrontEnd g_frontEnd;
float g_fe_557A60;
int g_feScreenPhase;
void *g_fe4A1D58;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe4A1D58
void *volatile g_drvEscapeSfx[] = { &g_frontEnd, &g_fe_557A60, &g_feScreenPhase, &g_feTexDict };
// 0x154A0: this=EDI (kept), calls out.
void CB3FrontEnd::Func_154A0()
{
    char *p = (char *)g_sink[6];
    g_feClob();
    p[0x60] = pad[0x230];
    g_feClob();
    p[0x61] = pad[0x231];
}
// 0x152E0: this on the stack, ret 4.
void CB3FrontEnd::StopMovie() { CONV_STACK_THIS(); g_feClob(); g_sink[7] = 1; }
// 0x151D0: this=ESI (used twice after the call), returns AL.
bool CB3FrontEnd::StreamReady()
{
    g_feClob();
    g_sink[0] = (int)this;
    g_feClob();
    g_sink[1] += (int)this;
    return g_sink[2] != 0;
}
// 0x1C68C0: mem=EAX, layer=ECX, this on the stack, ret 4.
// esc676: CFeTexDict::Free = the real render2d_006.cpp body (r2d6 case file).
CB3SatNavComponent g_picker;
// The layout table is const data in the game; raw storage keeps LTCG from folding the index (R: 0xE1AF0).
extern "C" short g_layoutPointsStorage[64];
short g_layoutPointsStorage[64] = { 1, 2 };
#pragma comment(linker, "/alternatename:?g_layoutPoints@@3QBUCLayoutPoint@@B=_g_layoutPointsStorage")
void *volatile g_drvEscapeLayout[] = { g_layoutPointsStorage };
// 0xDA910 is the real body in the src file now; its data:
float g_fe408128 = 40.0f, g_fe40812C = 40.0f;   // 0x408128, 0x40812C
void *volatile g_drvEscapeDA0B0[] = { &g_fe408128, &g_fe40812C };   // the game reloads both at every use (0xDA0B0)

// 0xFB810 CFeSpriteSetup::SetupBar: the real body gives the real convention.
static void *volatile g_psink[4];
static volatile float g_fsink[4];
float g_barHeight;
void DrawFeBar(CFeSpriteDef *spr, void *ctx) { ASM_OPAQUE();   /* esc35: original is opaque (calls asm, tools/standinaudit.py) */ g_sink[7] = (int)spr; }
#define B3_NET005_DRAWFEBAR_STANDIN 1
#include "../../../src/net/net_005.cpp"
// 0xD6D20 is the real body in the src file now. Its callees:
void DrawFeMenuText(CFeSpriteDef *spr, void *ctx) { ASM_OPAQUE(); g_sink[7] = (int)spr; }   // 0xF29B0 (address taken only)
CFeFlashSprite g_flashA, g_flashB;
CFeSpritePair  g_pair;
CVec2 g_v[4];
CVec4 g_c;
float g_f;
void *volatile g_drvEscape3[] = { &g_f };

// The game's callers hold 16-aligned frames (0xDC3E0, 0xDD850, 0xE12D0).
CSfxPlayer g_sfx;
float g_fe4A1D68;
float g_fe_5715B0 = 1.0f;
CB3Game g_game;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_5715B0
void *volatile g_drvEscapeDAC70[] = { &g_game, &g_feTexDict };
// esc236: g_fe4A1D68 is written once in the game (0xDD850) and never read or address-taken; escaping it here
// let the store alias this+0x252 (ours stored before the loop-guard compare, the game after it).
void *volatile g_drvEscapeDD850[] = { &g_sfx };
// 0x141010 CSfxPlayer::Play: channel=EAX, id/volume/pitch/loop/fade on the stack, ret 0x18.
void CSfxPlayer::Play(int channel, CgsID id, float volume, float pitch, bool loop, float fade)
{
    CONV_STACK(id); CONV_STACK(volume); CONV_STACK(pitch); CONV_STACK(loop); CONV_STACK(fade);
    g_sink[6] = channel;
    g_feClob();
    g_sink[7] = (int)id + (int)volume + (int)pitch + loop + *(int *)&fade;
}
// 0x1C0520 SUiPanel::Init: this=ESI, list=EDI, five stack arguments, ret 0x14 (a header inline called out of line).
void SUiPanel::Init(const CVec2 *origin, const CVec2 *scale, const CVec4 *color, float f, int count, SUiItemList *list)
{
    CONV_STACK(origin); CONV_STACK(scale); CONV_STACK(color); CONV_STACK(f); CONV_STACK(count);
    // f32a: `this` needs more uses than `list` (w16a: most uses -> ESI); the stand-in had list=ESI, this=EDI, so every
    // caller built the two registers crossed (0xDAED0 96 -> 86).
    g_sink[1] = (int)this;
    g_sink[5] = (int)this;
    g_feClob();   // esc418 tried: game set xmm0-5/ecx/edx + a store through an unknown pointer: TU 11696 -> 11773 (0xE1CA0 50 -> 91)
    g_sink[2] += (int)list + (int)this;
    g_sink[3] = (int)list;
    g_sink[4] += (int)this;
}
SPickList5 g_fe_419B90[4];
SPickList2 g_fe_41A360[32];
float g_fe_39F530[8];
CCarSlots g_carSlots;
void *volatile g_drvEscapeE1CA0[] = { &g_carSlots, g_fe_419B90, g_fe_41A360 };
static __declspec(noinline) void CallE1CA0(float t)
{
    CVec4 al;
    al.x = t;
    g_psink[3] = &al;
    g_picker.Func_E1CA0(t);
}
static __declspec(noinline) void CallDAC70()
{
    g_picker.Func_DAC70();
}
static __declspec(noinline) void CallDD850(float t)
{
    g_picker.Func_DD850(t);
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
void *g_fe4A1D50;
bool g_fe4A1D54;
// g_fe571668 not escaped (esc250): the game only writes it from its dynamic initialiser, never takes its address,
// so 0xE1F10 loads it before its own +0x704 store.
float g_fe571668;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe4A1D50
// esc339: re-escaped g_fe4A1D54 (esc305 had un-escaped it as DIRECT-RW; escaped alone, harness --score all 0xD8530 1405 -> 1401,
// nothing worse; with g_fe4A1D50 too it is 0xDAED0 456 -> 449 but 0xDB4E0 1409 -> 1437, see below)
// esc336: kept un-escaped as a trade-off: escaping g_fe4A1D50 gives 0xDAED0 456 -> 449 but 0xDB4E0 1409 -> 1437.
void *volatile g_drvEscapeE0E80[] = { &g_fe4A1D54 };
static __declspec(noinline) void CallE0740()
{
    ALIGN_PROVIDER();
    g_picker.Func_E0740();
}
static __declspec(noinline) void CallE0E80()
{
    ALIGN_PROVIDER();
    g_picker.Func_E0E80();
}
// 0xD6670 (FeSlotSlideTo) is the real body in the src file now (p=ECX, slot=EDI, u=XMM0; realigns the stack).
float g_feSlideOffsets[4] = { 10.0f, 0.0f, 10.0f, 0.0f };   // 0x408130 (.data)
static __declspec(noinline) void CallE0080(float t)
{
    CVec2 al(t, t);
    g_psink[3] = &al;
    g_picker.Func_E0080(t);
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
#pragma comment(linker, "/alternatename:?g_eventGroups@@3QBQB_KB=_g_eventGroupsStorage")
#pragma comment(linker, "/alternatename:?g_layoutBoxes@@3QBUCLayoutBox@@B=_g_layoutBoxesStorage")
void *volatile g_drvEscapeTables[] = { g_eventsStorage, g_eventGroupsStorage, g_layoutBoxesStorage };
// 0x1582D0 / 0x158790: cdecl, outside the picker's TU.
static volatile CgsID g_trackSink;
CgsID GetEventTrack(CgsID event) { g_trackSink = event; g_feClob(); return g_trackSink; }
PIN_FUNC(GetEventTrack);
static CVec2 g_trackPt;
const CVec2 *GetTrackPoint(CgsID id) { g_trackSink = id; g_feClob(); return &g_trackPt; }
PIN_FUNC(GetTrackPoint);
// 0xE0740: this=EBX, holds an 8-aligned frame; 0xDC3E0: this=EDI, realigns the stack.
float g_fePickStart = 0.4f, g_feLayoutRefW = 416.0f, g_fe571610 = 656.0f, g_fe571778 = 400.0f, g_fe4A1D64;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_feLayoutRefW, g_fePickStart, g_fe571610, g_fe4A1D64, g_fe571778
void *volatile g_drvEscapeE0250[] = { 0  };
// 0xDC3E0 is the real body in the src file now (p532_fe); the game's one caller is 0xE0CA0.
static __declspec(noinline) void CallDC3E0()
{
    g_picker.Func_DC3E0();
}
static __declspec(noinline) void CallE0250(float t)
{
    CVec2 al(t, t);
    g_psink[3] = &al;
    g_picker.Func_E0250(t);
}
static __declspec(noinline) void CallDF6E0()
{
    CVec2 al(1.0f, 2.0f);
    g_psink[3] = &al;
    g_picker.Func_DF6E0();
}
static __declspec(noinline) void CallDDCF0()
{
    CVec2 al(3.0f, 4.0f);
    g_psink[3] = &al;
    g_picker.Func_DDCF0();
}
static __declspec(noinline) void CallE0CA0()
{
    CVec4 al;
    al.x = 1.0f;
    g_psink[3] = &al;
    g_picker.Func_E0CA0();
}


extern "C" __declspec(dllexport) int HarnessEntry(float t, int i)
{
    int r = 0;
    CB3SatNavComponent *p = &g_picker;
    r += p->IndexOfId(i);
    p->RefreshStatus();
    r += p->Func_D80E0(p->m_region, i);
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
    g_picker.CB3SatNavComponent::Slot0(i);
    CallDD850(t);
    CallDAC70();
    CallE1CA0(t);
    p->Func_E1AF0(t);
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
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCMenuFlow@@A=_g_menuFlowStorage")
void *volatile g_drvEscape4[] = { g_menuFlowStorage };

int        g_feNextLayer;
CFeWidget *g_feWidgets;
void *volatile g_drvEscapeInit[] = { &g_feNextLayer, &g_feWidgets };
