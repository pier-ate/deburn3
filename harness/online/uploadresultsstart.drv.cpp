// Harness driver for src/online/uploadresultsstart.cpp.
#define SS_GLOBALS
#define SS_FADE
#define SS_SETTEXT
#define SS_R7B
#define SS_REFRESH
#define SS_CA090
#define SS_CA090_HELPEBX        // esc143: this=EAX, help=EBX as the game
#include "../frontend/screens/screen_standins.h"
#include "frontend/menuflow.h"
#include "frontend/online/onlinefe.h"
#include "frontend/helpbar.h"
#include "frontend/barsprites.h"
#include "core/textbank.h"
#include "render/eatrax.h"           // CFont / CFontGlyph for the SetupFontText stand-in
#include "render/graphicsmgr.h"
bool __stdcall FeUploadResultsStart(void *screen);

CGraphicsManager g_graphicsManager;     // 0x004D6170 (tools/partmember.py)
void *volatile harness_escape_g_graphicsManager[] = { &g_graphicsManager };
extern CVec2 g_uploadResultsPanelPivot;
// g_menuFlow as raw storage: defining a CB3MenuFlowFSM would need its constructor and every flow vtable
extern "C" char g_menuFlowStorage[0x970];
char g_menuFlowStorage[0x970];
#pragma comment(linker, "/alternatename:?g_menuFlow@@3VCB3MenuFlowFSM@@A=_g_menuFlowStorage")
void *volatile g_s003Escape[] = { &g_widgetMgr.m_text.m_layer, &g_widgetMgr.m_text.m_active, &g_widgetMgr.m_text.Raw<void *>(0x30), &g_widgetMgr.m_text.Raw<void *>(0x34), &g_graphicsManager.m_font,
                                  &g_menuFlow, &g_uploadResultsPanelPivot };
static void DrawDummyA(CFeSpriteDef *spr, void *ctx) { g_ssSink[0] = (int)spr + (int)ctx; }
static void DrawDummyB(CFeSpriteDef *spr, void *ctx) { g_ssSink[1] = (int)spr - (int)ctx; }
static void DrawDummyC(CFeSpriteDef *spr, void *ctx) { g_ssSink[2] = (int)spr ^ (int)ctx; }
PFN_FeSpriteDraw const g_2dTextDrawB[] = { DrawDummyA, DrawDummyB, DrawDummyC };

// 0xB9620 CB3BackgroundComponent::Open: this and mode on the stack, ret 8 (realigns).
bool CB3BackgroundComponent::Open(int mode)
{
    ALIGN_NEED();
    CONV_STACK_THIS();
    CONV_STACK(mode);
    g_ssClob();
    m_style = (char)mode;
    return true;
}
void CB3HelpBarComponent::UpdateFrame(int arg) { g_ssSink[3] = arg; }
void CB3HelpBarComponent::Release() { g_ssClob(); }
CB3HelpBarComponent g_dummyHelp;

// 0x1C1B20 CFeSpriteDef::SetupFontText: this=ESI, font=EAX, height=XMM2, 5 stack args, ret 0x14.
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
    CONV_STACK(text);       // esc351: the game passes text on the stack (+0x10); without this LTCG put it in EBX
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

// 0x1C6850 CFeSpritePool::Alloc: the real body (batch2d.cpp). i9s: with the sink stand-in (SS_ALLOC) the caller's
// store of the texture id into its stack slot came after `push ecx` (8 left; the whole-program link had 0).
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

// 0xFAD30 CFeSpriteSetup::SetupPanelEx: the real body.
#include "../../src/frontend/render/panelexsprite.cpp"

// w56c (as sv36_05 in creategame.help.cpp): another of SetupPanelEx's game callers writes a CVec2 in its
// own body (R11), so the game's SetupPanelEx takes `this` on the stack (`push eax` before the call here).
static void *volatile g_s003AlignedPtr;
extern "C" __declspec(dllexport) void HarnessPanelAligned(CFeSpriteSetup *s, int n)
{
    CVec2 v((float)n, 2.0f);
    g_s003AlignedPtr = &v;
    s->SetupPanelEx(&v, &v, &v, n, 0);
}

// esc143: SetHelp still takes help on the stack here (`push ebx; mov ebx,[esp+8]`, game: EBX direct);
// tried: no ALIGN_PROVIDER (98), no SS_R7B (76, same), a second plain noinline SetHelp caller (76, same).
extern "C" __declspec(dllexport) bool HarnessEntry(void *screen)
{
    ALIGN_PROVIDER();
    return FeUploadResultsStart(screen);          // 0x6E2E5: push 0x565060
}

// Stand-ins for FeUploadResultsStart's remaining externals (p62_new left the driver unlinked).
#include "common/pin.h"
void DrawFePanelEx(CFeSpriteDef *spr, void *ctx) { ASM_OPAQUE(); g_ssSink[24] = (int)spr + (int)ctx; }
