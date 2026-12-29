// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/frontend/online/gameoptions.cpp.
#include "frontend/online/gameoptions.h"
#define FE_DEFINE_SCREEN_GLOBALS
#define FE_STANDIN_MENUACCEPT
#define FE_STANDIN_PLAY
#include "../fe_standins.h"
#include "frontend/randomunlock.h"
#include "assets/idlist.h"
#include "assets/events.h"
#include "cg1/cgsid.h"
#include "game/savegame.h"
#include "render/graphicsmgr.h"
#include "../../../src/cg1/valuedb/cgsid.cpp"
#include "../../../src/assets/vehiclelist.cpp"
const CgsID g_trackVariants[kNumTrackVariants] = { 3, 4 };
void *volatile g_escapeECC[] = { &g_game.trackList, &g_feRandom };
bool __stdcall OpenOnlineGameOptions(void *request, void *screen, bool flag);
char g_eccGame[0x30];                  // the lobby game record handed to 0x995F0
void *volatile g_escapeGame[] = { g_eccGame };
CgsID PickRandomTrackB();
CgsID __stdcall PickRandomTrackInRegion(int region);
CgsID g_pickOutB;
const int g_vehicleCategory[ONL_NUM_VEHICLES] = { 1 };
extern const int g_categoryTextIds[];
int g_language;
bool CFeListPos::Next()
{
    if (pos + 1 >= count)
        return false;
    pos++;
    return true;
}
// 0x17810/0x17850/0x17890/0x178D0/0x17910: this=EDX, player=AL, returns AL.
static void __fastcall MenuSink(int a, int b) { g_feSink[8] = a + b; g_feClob2(); }
PIN_FUNC(MenuSink);
bool CInput::MenuBack(char player) { g_feSink[9] = player; MenuSink(6, (int)this); return g_feSink[10] != 0; }
bool CInput::MenuUp(char player) { g_feSink[9] = player; MenuSink(2, (int)this); return g_feSink[11] != 0; }
bool CInput::MenuDown(char player) { g_feSink[9] = player; MenuSink(3, (int)this); return g_feSink[12] != 0; }
bool CInput::MenuLeft(char player) { g_feSink[9] = player; MenuSink(0, (int)this); return g_feSink[13] != 0; }
bool CInput::MenuRight(char player) { g_feSink[9] = player; MenuSink(1, (int)this); return g_feSink[14] != 0; }
// 0x99B90, 0x99E20, 0x9A0D0, 0x9A3A0, 0x9A8D0: this=EAX, call out.
#include "core/vec4.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/xmmparam.h"
#include "common/align.h"
#include "frontend/widgetmgr.h"
#include "frontend/voptionsselect.h"
#include "frontend/feicons.h"
#include "frontend/online/terms.h"
#include "textpanel_stubs.h"            // esc153: 0x9A3A0/0x9A8D0 expand the ShowTextPanel twin
#include "audio/sfxplayer.h"
#include "core/textbank.h"
#include "frontend/menudesc.h"
static CVec2 *volatile g_eccAl;
#define ECC_FRAME() CVec2 ecc_v(1.0f, 2.0f); g_eccAl = &ecc_v
static void (*volatile g_eccClob)();
static volatile int g_eccSink[8];
static volatile int g_eccSh;
static volatile float g_eccF[4];
// 0x1582D0 GetEventTrack: cdecl, id on the stack, returns EDX:EAX.
static volatile CgsID g_eccTrack;
CgsID GetEventTrack(CgsID id) { g_eccTrack = id; g_eccClob(); return g_eccTrack; }
// 0x1BCC0 SProfileRecord::IsTrackOpen: `this` unused, id on the stack (ret 8).
SProfileRecord *g_profile;              // 0x0044CFBC
void *volatile g_escapeProfileECC = &g_profile;
bool SProfileRecord::IsTrackOpen(CgsID id) { g_eccTrack = id; g_eccClob(); return g_eccSink[4] != 0; }
void CB3OnlineGameOptionsPage::Release() {}

// Callees of 0x9A8D0 / 0x9BBA0.
extern "C" char g_widgetMgrStorage[0x7640];
char g_widgetMgrStorage[0x7640];
#pragma comment(linker, "/alternatename:?g_widgetMgr@@3VCWidgetMgr@@A=_g_widgetMgrStorage")
extern CVec2 g_gameOptionsPanelPivot;
CGraphicsManager g_graphicsManager;     // 0x004D6170 (tools/partmember.py)
void *volatile harness_escape_g_graphicsManager[] = { &g_graphicsManager };
CFeTextBoxParams g_feTextBoxParams;
static volatile float s_krItemTextCentreX[9]; extern const float krItemTextCentreX[9] = { s_krItemTextCentreX[0], s_krItemTextCentreX[1], s_krItemTextCentreX[2], s_krItemTextCentreX[3], s_krItemTextCentreX[4], s_krItemTextCentreX[5], s_krItemTextCentreX[6], s_krItemTextCentreX[7], s_krItemTextCentreX[8] };
extern const int g_raceTypeTextIds[4];
extern const int g_raceTypeTextIds[];
void *volatile g_eccEsc2[] = { &g_widgetMgr.m_text.m_layer, &g_widgetMgr.m_text.m_active, &g_widgetMgr.m_text.Raw<void *>(0x30), &g_widgetMgr.m_text.Raw<void *>(0x34), &g_gameOptionsPanelPivot, &g_graphicsManager.m_font, &g_frontEndShared.m_spritePool,
                               &g_feTextBoxParams, &g_frontEndShared.m_spritePool.m_rootNode, &g_sfx, &g_textBank };
CgsID PickRandomCrashEvent() { CgsID id = g_eccSh; return id; }
struct CEccPinned { void Touch(); };
void CEccPinned::Touch() { g_eccSink[7] = (int)this; g_eccClob(); }
typedef void (CEccPinned::*PFN_EccTouch)();
PFN_EccTouch volatile g_eccPinTouch = &CEccPinned::Touch;
// 0x141440 CSfxPlayer::PlaySelect: this=EAX, calls out.
void CSfxPlayer::PlaySelect() { g_eccSink[5] = m_inGame; g_eccClob(); }
// 0xEDD80 / 0xF0910 / 0xD5AD0 Release (called directly or through the vtable): this=ECX.
void CB3TextComponent::Release() { ((CEccPinned *)this)->Touch(); g_eccSink[6] = 3; }
void CB3VOptionsSelectComponent::Release() { ((CEccPinned *)this)->Touch(); }
void CB3PromptsComponent::Release() { g_eccClob(); m_active = false; }
// 0xF0CB0 SetItemValue: this=EDX, item=ECX, on on the stack, ret 4.
static void __fastcall EccSinkFast2(int a, int b) { g_eccSink[0] = a + b; g_eccClob(); }
PIN_FUNC(EccSinkFast2);
void CB3VOptionsSelectComponent::SetItemValue(int item, int on)
{
    CONV_STACK(on);
    EccSinkFast2(item, (int)this);
    g_eccSink[1] = on;
}
// 0xD4700: this, a, b on the stack, c=EDX, ret 0xC.
static void __fastcall EccSinkFast(int a, int b) { g_eccSink[2] = a + b; g_eccClob(); }
PIN_FUNC(EccSinkFast);
bool CB3PromptsComponent::Prepare(unsigned __int64 ab, int c)
{
    int a = (int)ab, b = (int)(ab >> 32);
    CONV_STACK_THIS();
    CONV_STACK(ab);
    EccSinkFast(0, c);
    g_eccSink[3] = a + b + (int)this;
    return true;
}
// 0xD5DA0 (this=ESI, three stack args, ret 0xC).
void CB3PromptsComponent::SetPrompts(unsigned __int64 ab, int c)
{
    int a = (int)ab, b = (int)(ab >> 32);
    CONV_STACK(ab);
    CONV_STACK(c);
    g_eccSink[4] = a + b + c;
    g_eccClob();
    g_eccSink[5] = ((volatile int *)this)[1];
    g_eccSink[6] = ((volatile int *)this)[2];
}
// 0xEF170: this=ESI, header=EAX, centreX=XMM1, body on the stack (ret 4).
bool CB3VOptionsSelectComponent::OpenList(const SMenuHeader *header, float centreX, const COption *body)
{
    CONV_STACK(body);
    ECC_FRAME();
    g_eccSink[3] = (int)header;
    g_eccSink[4] = header->numRows;
    g_eccF[0] = centreX;
    XmmBusy1();
    g_eccF[1] = centreX;
    g_eccSink[5] = (int)body + (int)this;
    g_eccClob();
    g_eccSink[6] = (int)this;
    return true;
}
// 0xEF600: this on the stack, scale=XMM5, item/on on the stack, ret 0xC.
void CB3VOptionsSelectComponent::SetItem(int item, int on, float scale)
{
    CONV_STACK_THIS();
    CONV_STACK(item);
    CONV_STACK(on);
    ECC_FRAME();
    g_eccF[2] = scale;
    XmmBusy5();
    g_eccF[3] = scale;
    g_eccSink[6] = item + on;
    g_eccClob();
}
// 0xF0D30 CB3VOptionsSelectComponent::SetItemEnabled: this=ESI, on=AL, item=EDI (both kept across calls).
void CB3VOptionsSelectComponent::SetItemEnabled(int item, bool on)
{
    char *p = (char *)this;
    g_eccSink[0] = on;
    g_eccClob();
    g_eccSink[1] = p[1] + p[2];
    g_eccClob();
    g_eccSink[2] = p[3] + item;
    g_eccClob();
    g_eccSink[3] = p[4] + item;
    CVec2 v(1.0f, 2.0f);
    g_eccAl = &v;
}
extern const int g_trackTextIds[36]; const int g_trackTextIds[36] = { 0x524, 0x525 };
void DrawFePanelEx(CFeSpriteDef *spr, void *ctx) { ASM_OPAQUE(); g_eccSink[0] = (int)spr; }
#include "../../../src/frontend/render/panelexsprite.cpp"
// 0x1C6850 CFeSpritePool::Alloc: the real body (leaf, clobbers EDX/ECX only).
CFeSpriteDef *CFeSpritePool::Alloc(int parent, int layer)
{
    CONV_STACK(parent);
    CFeHeap *heap = m_layers[layer].blocks.heap;
    CFeBlockList *list = &m_layers[layer].blocks;
    CFeBlock *block = heap->freeList;
    if (block) {
        heap->freeList = block->next;
        if (block->next)
            block->next->prev = 0;
        if (list->used) {
            block->next = list->used;
            list->used->prev = block;
        } else {
            block->next = 0;
        }
        list->used = block;
    }
    CFeSpriteDef *spr = (CFeSpriteDef *)(block + 1);
    *(int *)spr->nodeBytes = parent;
    return spr;
}
// 0x1C2790 CFeSpriteDef::SetupTextBox: this=ESI, height=XMM6, seven stack arguments, ret 0x1C; aligned frame.
static volatile float g_eccFa, g_eccFb;
void CFeSpriteDef::SetupTextBox(float height, const CVec2 *pos, const CVec2 *pivot, const CFrontEndShared *fade,
                                const unsigned short *text, const void *params, int a, int b)
{
    g_eccFa = height;
    XmmBusy6();
    g_eccFb = height;
    CONV_STACK(pos);
    CONV_STACK(pivot);
    CONV_STACK(fade);
    CONV_STACK(text);
    CONV_STACK(params);
    CONV_STACK(a);
    CONV_STACK(b);
    ALIGN_NEED();
    char *p = (char *)this;
    g_eccClob();
    // esc121: three reads of `this` after the opaque call give this=ESI (one read left it on the stack).
    g_eccSink[0] = p[8];
    g_eccSink[0] = p[9];
    g_eccSink[0] = p[10];
    g_eccSink[1] = (int)pos;
    g_eccSink[2] = (int)pivot;
    g_eccSink[3] = (int)fade;
    g_eccSink[4] = (int)text;
    g_eccSink[5] = (int)params;
    g_eccSink[6] = a;
    g_eccSink[7] = b;
}
CB3OnlineGameOptionsPage g_screenECC;

void AlignedCaller(int n)
{
    ECC_FRAME();
    g_screenECC.UpdateRaceMenu();
    g_screenECC.m_mode = n;
    g_screenECC.SetupCrashOptions();
}
extern "C" __declspec(dllexport) void HarnessEntry()
{
    ECC_FRAME();
    AlignedCaller(1);
    g_screenECC.m_mode = 5;
    g_screenECC.BuildOptionList();
    CScreen *s = &g_screenECC;
    s->Update();
    g_pickOutB = PickRandomTrackB();
    g_pickOutB = PickRandomTrackInRegion(g_screenECC.m_mode);
    SelectOnlineTrack(&g_screenECC, g_pickOutB);
    OpenOnlineGameOptions(g_eccGame, &g_screenECC, g_eccSink[0] != 0);
}
