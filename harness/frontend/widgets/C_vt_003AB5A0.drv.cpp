// Harness driver for src/frontend/widgets/C_vt_003AB5A0.cpp.
#include "frontend/widgetmgr.h"
#include "core/rdataconst.h"
extern const float g_k3A7964 = 30.0f;
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/feicons.h"
#include "net/fesprites.h"
#include "render/eatrax.h"
#include "game/raceobj.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/align.h"
#define FE_WIDGETMGR
#include "frontend/widgets/widget_standins.h"

CTextBank *g_textBank;
CPromptButtons g_promptButtons[16];
int            g_buttonTextIds[10];
CFont     *g_font;
CFeFade    g_feFade;
char       g_feCameraTarget[16];
CB3Game   g_game;
CTexture  *g_promptIconTex[4];
static volatile float g_fsink[8];
void *volatile g_esc5A0[] = { &g_feFade, g_feCameraTarget, &g_game, g_promptIconTex };

int g_feScreenPhase;
int           g_feNextLayer;
CFeWidget    *g_feWidgets;
CFeTexDict    g_feTexDict;
void *volatile g_feEscape[] = { &g_feTexDict.m_layers, &g_feNextLayer, &g_feWidgets };
// 0x1C68C0 CFeTexDict::Free out of line: mem=EAX, layer=ECX, this on the stack, ret 4.
void CFeTexDict::Free(int layer, void *mem)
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
CFeSpriteDef *CFeTexDict::Alloc(int parent, int layer)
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
void *volatile g_escPhase[] = { &g_feScreenPhase, &g_feTexDict.m_textureId };
// 0x1C2790 CFeSpriteDef::SetupTextBox: this=ESI, height=XMM6, seven stack arguments, ret 0x1C; aligned frame.
#include "../../common/xmmparam.h"
float g_promptBoxTextH;
static volatile float g_tbF, g_tbF2;
static const void *volatile g_tbArgs[8];
static void (*volatile g_tbLib)(int);
void CFeSpriteDef::SetupTextBox(float height, const CVec2 *pos, const CVec2 *pivot, const CFeFade *fade,
                                const unsigned short *text, const void *params, int a, int b)
{
    g_tbF = height;
    XmmBusy6();
    g_tbF2 = height;
    CONV_STACK(pos);
    CONV_STACK(pivot);
    CONV_STACK(fade);
    CONV_STACK(text);
    CONV_STACK(params);
    CONV_STACK(a);
    CONV_STACK(b);
    ALIGN_NEED();
    char *p = (char *)this;
    g_feSink[10] = p[8];
    g_tbLib(8);
    g_feSink[14] = p[10];
    g_feSink[11] = p[9];
    g_tbArgs[0] = pos; g_tbArgs[1] = pivot; g_tbArgs[2] = fade; g_tbArgs[3] = text;
    g_tbArgs[4] = params; g_tbArgs[5] = (const void *)a; g_tbArgs[6] = (const void *)b;
}
CVec4 g_feWhite;
void DrawFePanelEx(CFeSpriteDef *spr, void *ctx) { ASM_OPAQUE(); g_feSink[12] = (int)spr; }
#include "../../../src/net/net_004.cpp"
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_promptBoxTextH
void *volatile g_escPrompt[] = { 0  };
// esc547 probe: the game loads g_font after the +0x84 sprite store in SetPromptTexts 0xCBE40
void *volatile g_escFont547 = &g_font;
static void (*volatile g_d47Clob)();
// 0xD4700 (this, a, b on the stack, c=EDX) and 0xD5AD0 (this=ECX): leaves of the overlay widget.
bool CB3PromptsComponent::Func_D4700(unsigned __int64 ab, int c)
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
void CB3PromptsComponent::Slot0(int arg) { g_feSink[13] = arg; }
// 0x141400 / 0x141440 CSfxPlayer front-end cues: this=EAX, call out.
static void (*volatile g_s5Clob)();
CSfxPlayer g_sfx;                       // 0x411560
float g_fe_557A60;                      // 0x557A60 the screen's transition time
void CSfxPlayer::Func_141400() { g_feSink[14] = (int)this; g_s5Clob(); }
void CSfxPlayer::Func_141440() { g_feSink[15] = (int)this; g_s5Clob(); }
void C_vt_003AB5A0::Release() { g_feSink[1] = 1; }

void DrawFeMenuText(CFeSpriteDef *spr, void *ctx) { ASM_OPAQUE(); g_feSink[4] = (int)spr; }
void *volatile g_pinDraw = (void *)&DrawFeMenuText;

// 0x1C1B20 CFeSpriteDef::SetupFontText (real body, as in C_vt_003AB538.drv.cpp).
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
void CFeSpriteDef::SetupFontText(CFont *font, const CVec2 *anchor, const CVec2 *pivot,
                                 const CVec4 *colour, const unsigned short *text,
                                 PFN_FeSpriteDraw draw, float height)
{
    float w = MeasureFontText(font, text);
    *(CFont **)&invSize.x = font;
    *(const unsigned short **)&invSize.y = text;
    *(float *)&m_28 = 1.0f / w;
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
float g_barHeight;
void DrawFeBar(CFeSpriteDef *spr, void *ctx) { g_feSink[7] = (int)spr; }
#define B3_NET005_DRAWFEBAR_STANDIN 1
#include "../../../src/net/net_005.cpp"

// 0x1C19A0 CFeSprite::SetImage: the real body.
void Draw2DSprite(CFeSprite *spr, void *ctx) { g_feSink[8] = (int)spr; }
#include "frontend/widgets/fe_setimage.h"

typedef void (C_vt_003AB5A0::*PFN_CCC90)();
PIN_METHOD(C_vt_003AB5A0, Func_CCC90, PFN_CCC90);   // virtual slot 1 in the game: this=ECX
C_vt_003AB5A0 g_w5A0;
volatile int g_pi; volatile bool g_pflag;
const unsigned short *volatile g_pText, *volatile g_pB1, *volatile g_pB2;

__declspec(noinline) void RowCallerA(int i, float x)
{
    FE_ALIGNED_FRAME();
    g_w5A0.PlaceLabel(i, x, false);
    g_w5A0.PlaceIcon(i, x);
    g_w5A0.MoveBar(x);
}
__declspec(noinline) void RowCallerB(int i, float x)
{
    FE_ALIGNED_FRAME();
    g_w5A0.PlaceLabel(i, 320.0f, false);
    g_w5A0.PlaceLabel(i, 320.0f, true);
    g_w5A0.PlaceIcon(i, 320.0f);
    g_w5A0.MoveBar(x);
}

__declspec(noinline) void PromptCaller(const unsigned short *t)
{
    FE_ALIGNED_FRAME();
    g_w5A0.Func_CD190(t);
}

// 0xCC440 is virtual slot 0: reached through the vtable, here by a qualified direct call.
__declspec(noinline) void Slot0Caller(float dt) { g_w5A0.C_vt_003AB5A0::Slot0(*(int *)&dt); }

extern "C" __declspec(dllexport) int HarnessEntry(int i, float x, char player, bool accept)
{
    Slot0Caller(x);
    RowCallerA(i, x);
    RowCallerB(i, x);
    ALIGN_UNTRUSTED_CALL(g_w5A0.SetPromptTexts(g_pi, g_pText, g_pB1, g_pB2, g_pi, g_pflag));
    ALIGN_UNTRUSTED_CALL(g_w5A0.Func_CCC90());
    PromptCaller(g_pText);
    return g_w5A0.Poll(player, accept);
}
