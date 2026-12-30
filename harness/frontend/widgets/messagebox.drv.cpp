// Harness driver for src/frontend/widgets/messagebox.cpp.
#include "core/inobject.h"
#include "frontend/widgetmgr.h"
#include "core/rdataconst.h"
#include "render/graphicsmgr.h"
extern const float g_k3A7964 = 30.0f;
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/feicons.h"
#include "frontend/barsprites.h"
#include "render/eatrax.h"
#include "game/b3game.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/align.h"
#define FE_WIDGETMGR
#include "frontend/widgets/widget_standins.h"

CB3Game   g_game;
#define g_promptIconTex IN_OBJECT(g_carSlots, 0x5d4, CGtTexture *(*)[])  // 0x004645EC
static volatile float g_fsink[8];
void *volatile g_esc5A0[] = { &g_frontEndShared, &g_frontEndShared.m_white, &g_game, g_promptIconTex };

void *volatile g_feEscape[] = { &g_frontEndShared.m_spritePool.m_layers, &g_frontEndShared.m_nextLayer, &g_frontEndShared.m_widgets };
// 0x1C68C0 CFeSpritePool::Free out of line: mem=EAX, layer=ECX, this on the stack, ret 4.
void CFeSpritePool::Free(int layer, void *mem)
{
    CONV_STACK_THIS();
    g_feSink[8] = (int)mem;
    g_feSink[9] = layer;
    CFeBlock *block = (CFeBlock *)g_feSink[10];
    CFeBlock *next = block->next;
    block->next = next->prev;
    next->prev = (CFeBlock *)m_layers;
}
// 0x1C6850 Alloc: this=ECX, layer=EAX, parent on the stack; holds an 8-aligned local.
CFeSpriteDef *CFeSpritePool::Alloc(int parent, int layer)
{
    ALIGN_NEED();
    CFeBlockList *list = &m_layers[layer].blocks;
    CFeBlock *b = list->heap->freeList;
    if (b) {
        list->heap->freeList = b->next;
        if (b->next)
            b->next->prev = 0;
        b->next = list->used;
        if (list->used)
            list->used->prev = b;
        list->used = b;
    }
    CFeSpriteDef *s = (CFeSpriteDef *)(b + 1);
    *(int *)((char *)s + 0x38) = parent;
    return s;
}
void *volatile g_escPhase[] = { &g_frontEndShared.m_phase, &g_frontEndShared.m_spritePool.m_rootNode };
// 0x1C2790 CFeSpriteDef::SetupTextBox: this=ESI, height=XMM6, seven stack arguments, ret 0x1C; aligned frame.
#include "../../common/xmmparam.h"

static volatile float g_tbF, g_tbF2;
static const void *volatile g_tbArgs[8];
static void (*volatile g_tbLib)(int);
// (esc678) the real sprites.cpp body, from messagebox.r2d5.cpp; was a stand-in ending in an opaque call.
void DrawFePanelEx(CFeSpriteDef *spr, void *ctx) { ASM_OPAQUE(); g_feSink[12] = (int)spr; }
#include "../../../src/frontend/render/panelexsprite.cpp"
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_promptBoxTextH
void *volatile g_escPrompt[] = { 0  };
// esc547 probe: the game loads g_graphicsManager.m_font after the +0x84 sprite store in SetPromptTexts 0xCBE40
void *volatile g_escFont547 = &g_graphicsManager.m_font;
static void (*volatile g_d47Clob)();
// 0xD4700 (this, a, b on the stack, c=EDX) and 0xD5AD0 (this=ECX): leaves of the overlay widget.
bool CB3PromptsComponent::Prepare(unsigned __int64 ab, int c)
{
    int a = (int)ab, b = (int)(ab >> 32);
    CONV_STACK_THIS(); CONV_STACK(ab);
    ALIGN_NEED();
    // esc363: the game's opening (a, b, c stored into m_10/m_14/m_18 at entry); summing c into a sink
    // left it on the stack (4 dwords, ret 0x10; game c=EDX, ret 0xC).
    char *p = (char *)this;
    p[0xA] = 1;
    p[0xB] = 0;
    *(int *)(p + 0x10) = a;
    *(int *)(p + 0x14) = b;
    *(int *)(p + 0x18) = c;
    g_feSink[10] = a + b;
    int keep = g_feSink[3];          // ESI/EBP live across a call as in the game (else c=ESI, 193/161)
    g_d47Clob();
    g_feSink[4] = keep + *(int *)(p + 0x1C);
    return true;
}
void CB3PromptsComponent::Release() { ALIGN_NEED(); g_feSink[12] <<= (int)this; g_feSink[13] = g_feSink[14] / g_feSink[15]; }
void CB3PromptsComponent::UpdateFrame(int arg) { g_feSink[13] = arg; }
// 0x141400 / 0x141440 CSfxPlayer front-end cues: this=EAX, call out.
static void (*volatile g_s5Clob)();
void CSfxPlayer::PlayVertical() { g_feSink[14] = (int)this; g_s5Clob(); }
void CSfxPlayer::PlaySelect() { g_feSink[15] = (int)this; g_s5Clob(); }
void CB3MessageBoxComponent::Release() { g_feSink[1] = 1; }

void DrawFeMenuText(CFeSpriteDef *spr, void *ctx) { ASM_OPAQUE(); g_feSink[4] = (int)spr; }
void *volatile g_pinDraw = (void *)&DrawFeMenuText;

// 0x1C1B20 CFeSpriteDef::SetupFontText (real body, as in profilemessagebox.drv.cpp).
static __declspec(noinline) float MeasureFontText(const CFont *font, const unsigned short *text)
{
    const CFontGlyph *g = font->Find(*text);
    float w = -g->offset.x;
    while (*++text) {
        w = g->advance + w;
        g = font->Find(*text);
    }
    return (g->offset.x + g->uvSize.x + w) * font->texSize.x;
}
void CFeSpriteDef::SetupFontText(float height, CFont *font, const CVec2 *anchor, const CVec2 *pivot, const CVec4 *colour, const unsigned short *text, PFN_FeSpriteDraw draw)
{
    float w = MeasureFontText(font, text);
    *(CFont **)&invSize.x = font;
    *(const unsigned short **)&invSize.y = text;
    *(float *)&drawData = 1.0f / w;
    float sw = w * height;
    CVec2 sz(sw, height);
    CVec2 off(pivot->x * sw, pivot->y * height);
    pos = CVec2(anchor->x - off.x, anchor->y - off.y);
    size = sz;
    this->colour = *colour;
    this->draw = draw;
    __asm xorps xmm3, xmm3
}

// 0xFB810 CFeSpriteSetup::SetupBar: the real body.
void DrawFeBar(CFeSpriteDef *spr, void *ctx) { g_feSink[7] = (int)spr; }
#define B3_NET005_DRAWFEBAR_STANDIN 1
#include "../../../src/frontend/render/barsprite.cpp"

// 0x1C19A0 CFeSprite::SetImage: the real body.
void Draw2DSprite(CFeSprite *spr, void *ctx) { g_feSink[8] = (int)spr; }
#include "frontend/widgets/fe_setimage.h"

typedef void (CB3MessageBoxComponent::*PFN_CCC90)();
PIN_METHOD(CB3MessageBoxComponent, DoRelease, PFN_CCC90);   // virtual slot 1 in the game: this=ECX
CB3MessageBoxComponent g_w5A0;
volatile int g_pi; volatile bool g_pflag;
const unsigned short *volatile g_pText, *volatile g_pB1, *volatile g_pB2;

__declspec(noinline) void RowCallerA(int i, float x)
{
    FE_ALIGNED_FRAME();
    g_w5A0.PlaceLabel(i, x, false);
    g_w5A0.PlaceIcon(i, x, false);
    g_w5A0.MoveBar(x);
}
__declspec(noinline) void RowCallerB(int i, float x)
{
    FE_ALIGNED_FRAME();
    g_w5A0.PlaceLabel(i, 320.0f, false);
    g_w5A0.PlaceLabel(i, 320.0f, true);
    g_w5A0.PlaceIcon(i, 320.0f, true);
    g_w5A0.MoveBar(x);
}

__declspec(noinline) void PromptCaller(const unsigned short *t)
{
    FE_ALIGNED_FRAME();
    g_w5A0.SetText(t);
}

// 0xCC440 is virtual slot 0: reached through the vtable, here by a qualified direct call.
__declspec(noinline) void Slot0Caller(float dt) { g_w5A0.CB3MessageBoxComponent::UpdateFrame(*(int *)&dt); }

extern "C" __declspec(dllexport) int HarnessEntry(int i, float x, char player, bool accept)
{
    Slot0Caller(x);
    RowCallerA(i, x);
    RowCallerB(i, x);
    ALIGN_UNTRUSTED_CALL(g_w5A0.SetPromptTexts(g_pi, g_pText, g_pB1, g_pB2, g_pi, g_pflag));
    g_w5A0.DoRelease();        // m10w: direct, from an unaligned frame, as the game's callers (0x86800 ..): keeps `mov ecx` ahead of the pops
    PromptCaller(g_pText);
    return g_w5A0.Poll(player, accept);
}

// ---- the driver of widgets_003.cpp until q2x (tools/filemerge.py) ----
extern "C" char g_widgetMgrStorage[0x7640];
extern char g_widgetMgrStorage[0x7640];
#pragma comment(linker, "/alternatename:?g_widgetMgr@@3VCWidgetMgr@@A=_g_widgetMgrStorage")
extern int g_buttonTextIds[];

// 0xCBE40 stand-in: this=ECX, flag=AL, five stack arguments, ret 0x14.
static void (*volatile g_clobCBE40)();
static volatile int g_sinkCBE40[4];
struct CPinnedCBE40 { void Touch(); };
void CPinnedCBE40::Touch() { g_sinkCBE40[3] = (int)this; g_clobCBE40(); }
typedef void (CPinnedCBE40::*PFN_TouchCBE40)();
PFN_TouchCBE40 volatile g_pinTouchCBE40 = &CPinnedCBE40::Touch;

extern "C" __declspec(dllexport) void HarnessEntry_widgets_003(int id, const unsigned short *t)
{
    // 0x75E8D: text from the text bank, style 0xF, flag 0
    g_widgetMgr.m_messageBox.SetPrompt(3, g_textBank->strings[id], 0xF, false);
    // 0x88466
    g_widgetMgr.m_messageBox.SetPrompt(8, t, 1, false);
}
