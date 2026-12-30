// Stand-ins for src/frontend/online/nameentry.cpp's Activate (p513_fe; 0x90FC0): the text box and panel
// callees (as in reportplayer.activate.cpp), the roster list widget's callees (as in
// friendslist.roster.cpp), CFrontEndShared::Reset, Prepare and the globals Activate touches.
#include "frontend/online/nameentry.h"
#include "frontend/online/terms.h"
#include "frontend/online/onlinefe.h"
#include "frontend/online/boardinput.h"
#include "frontend/onscreenkeyboard.h"
#include "frontend/scrollbar.h"
#include "frontend/fecommon.h"
#include "frontend/fesprite.h"
#include "frontend/screenmgr.h"
#include "frontend/barsprites.h"
#include "frontend/feheap.h"
#include "frontend/textpanel.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/xmmparam.h"
#include "common/align.h"
#include "render/graphicsmgr.h"

static void (*volatile g_actLib)(int);
static volatile int g_actSink[16];
static volatile float g_actF, g_actF2;
static void *volatile g_actEsc[4];

// 0x63670 CFrontEndShared::Reset: this=EAX, calls out.
void CFrontEndShared::Reset() { char *d = (char *)this; d[0] = 0; d[1] = 0; g_actLib(0); }

// 0x1C6850 CFeSpritePool::Alloc: the real body, a leaf that clobbers EDX/ECX but no XMM register.
// (inline: the game expands it at every site of Activate)
inline CFeSpriteDef *CFeSpritePool::Alloc(int parent, int layer)
{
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

typedef CFeSpriteDef *(CFeSpritePool::*PFN_ActAlloc)(int, int);
PIN_METHOD(CFeSpritePool, Alloc, PFN_ActAlloc);

// i6o: FeWrapLine 0x1C1060 and CFeSpriteDef::SetupTextBox 0x1C2790 (this=ESI, height=XMM6, seven stack arguments,
// ret 0x1C) with the bodies of src/cg1/render2d/sprites.cpp. They write only XMM0-5: Activate keeps 1.0 in XMM7
// across the call (loaded at 0x915B8, used at 0x91903). The old stand-in ended in an opaque call, which clobbers every
// XMM register (139 -> 89); a leaf that only clobbers XMM0-5 lost Activate's this=EBX (955).
#include "cg1/font.h"
struct CFeTextBoxLayout                 // the 0x571DA0 block (CFeTextBoxParams)
{
    CVec2  offset;                      // +0x00
    float  size;                        // +0x08
    float  scale;                       // +0x0C
    CFont *font;                        // +0x10
    short  firstLine;                   // +0x14
    short  lastLine;                    // +0x16
};
static void ActTextBoxDraw(CFeSpriteDef *spr, void *ctx) { g_actEsc[0] = spr; }
PFN_FeSpriteDraw const g_2dTextBoxDraw[] = { ActTextBoxDraw, ActTextBoxDraw };
float __stdcall FeWrapLine(CFont *font, const unsigned short *text, const unsigned short **cursor, float scale, const unsigned short **next, bool flag)
{
    float limit = scale / font->texSize.x;
    bool sawSpace = false;
    unsigned short c = *text;
    while (c == ' ' || c == 0x0A) {
        c = *++text;
        if (!c) {
            *next = text;
            *cursor = text;
            return 0.0f;
        }
    }
    *cursor = text;
    const CFontGlyph *g = font->Find(*text);
    c = *++text;
    float x = 0.0f - g->offset.x;
    float best;
    const unsigned short *brk = 0;
    if (c) {
        do {
            if (c == 0x0A) {
                float e = g->offset.x + g->uvSize.x + x;
                if (e >= limit && sawSpace)
                    goto atBreak;
                *next = text;
                return e * font->texSize.x;
            }
            if (c == ' ') {
                float e = g->offset.x + g->uvSize.x + x;
                sawSpace = true;
                if (e >= limit) {
                    if (brk)
                        goto atBreak;
                    goto tail;
                }
                brk = text;
                best = e;
            }
            if (flag && !sawSpace) {
                float e = g->offset.x + g->uvSize.x + x;
                if (limit > e)
                    best = e;
            }
            x = g->advance + x;
            g = font->Find(c);
            if (flag && !sawSpace && x >= limit) {
                x = (x - g->advance) + g->offset.x + g->uvSize.x;
                *next = text - 1;
                return x * font->texSize.x;
            }
            c = *++text;
        } while (c);
    }
tail:
    if (brk || flag) {
        if (g->offset.x + g->uvSize.x + x >= limit) {
            if (!brk) {
                if (flag)
                    *next = text - 1;
                return best * font->texSize.x;
            }
            goto atBreak;
        }
    }
    *next = text;
    return (g->offset.x + g->uvSize.x + x) * font->texSize.x;
atBreak:
    *next = brk;
    return best * font->texSize.x;
}
void CFeSpriteDef::SetupTextBox(float height, const CVec2 *pos, const CVec2 *pivot, const CFrontEndShared *fade,
                                const unsigned short *text, const void *params, int a, int b)
{
    const CFeTextBoxLayout *p = (const CFeTextBoxLayout *)params;
    float scale = height / p->size;
    float boxH = 0.0f - p->scale;
    const unsigned short *cursor = text;
    const unsigned short *next;
    do {
        bool full = (a & 0x64) == 0x64;
        FeWrapLine(p->font, cursor, &cursor, scale, &next, full);
        if (cursor == next)
            break;
        boxH = (p->size + p->scale) + boxH;
        cursor = next;
    } while (*next != 0);
    CVec2 sz(height, boxH);
    drawData = (int)text;
    *(const void **)&drawParam = params;
    *(float *)((char *)this + 0x34) = scale;
    CVec2 *inv = &invSize;
    *inv = CVec2(1.0f, 1.0f) / sz;
    *(int *)((char *)this + 0x30) = a;
    CVec2 org = *pos - *pivot * sz;
    PFN_FeSpriteDraw fn = g_2dTextBoxDraw[b];
    this->pos = org;
    this->size = sz;
    colour = *(const CVec4 *)fade;
    draw = fn;
}

CFeTextBoxParams g_feTextBoxParams;
// esc312: re-escaped g_frontEndShared.m_strings.m_next (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_actEscape[] = { &g_widgetMgr.m_text.m_layer, &g_widgetMgr.m_text.m_active, &g_widgetMgr.m_text.Raw<void *>(0x30), &g_widgetMgr.m_text.Raw<void *>(0x34),
                                 &g_graphicsManager.m_font, &g_feTextBoxParams, &g_frontEndShared.m_strings.m_next };
#include "textpanel_stubs.h"
void DrawFePanelEx(CFeSpriteDef *spr, void *ctx) { ASM_OPAQUE(); g_actSink[12] = (int)spr; }
#include "../../../src/frontend/render/panelexsprite.cpp"
extern CVec2 g_nameEntryPanelPivot;
void *volatile g_actEscape2[] = { &g_frontEndShared.m_spritePool };

#include "common/leafclob.h"
// 0xE3140 (this=EAX, row on the stack, ret 4). i6o: as in harness/frontend/screens/crashselect.drv.cpp (w61b), the
// game's body writes only XMM0-3 and EAX/ECX/EDX: Activate keeps the row pitch in XMM5 across the row loop.
static __declspec(noinline) void ActClobE3140()
{
    CLOB_XMM0(); CLOB_XMM1(); CLOB_XMM2(); CLOB_XMM3(); CLOB_ECX(); CLOB_EDX();
}
void CB3ScrollVSelectComponent::LayoutLabel(int row)
{
    CONV_STACK(row);
    g_actSink[6] = row + (int)this;
    ActClobE3140();
}
// 0x1C1A60 Draw2DImage: the draw callback stored in the arrow sprites.
void Draw2DImage(CFeSprite *spr, CFeImageCtx *ctx) { g_actEsc[0] = spr; g_actEsc[1] = ctx; g_actLib(0); }
void *volatile g_actPinDraw = (void *)&Draw2DImage;

// 0xFB810 CFeSpriteSetup::SetupBar: the real body gives the real convention.
// m56x: escaped, as in the whole-program link and in barsprite.drv.cpp (0xFB810 needs it, esc284): 0x90FC0 was 0 here and 64 there.
void *volatile g_actEscBar[] = { &g_barHeight };
void DrawFeBar(CFeSpriteDef *spr, void *ctx) { g_actEsc[2] = spr; }
#define B3_NET005_DRAWFEBAR_STANDIN 1
#include "../../../src/frontend/render/barsprite.cpp"

void *volatile g_actEscape3[] = { &g_feSharedIconTextures };      // re-read for the second arrow (0x9146D)

static volatile float s_krOnlineDownArrowAnchorX[1]; extern const float krOnlineDownArrowAnchorX = s_krOnlineDownArrowAnchorX[0];
static volatile float s_krLobbyLabelPivotX[1]; extern const float krLobbyLabelPivotX = s_krLobbyLabelPivotX[0];
static volatile float s_krScrollLobbyAnchorY[1]; extern const float krScrollLobbyAnchorY = s_krScrollLobbyAnchorY[0];
static volatile float s_krRowPitch[1]; extern const float krRowPitch = s_krRowPitch[0];
static volatile float s_krVSelectScrollArrowOffset[1]; extern const float krVSelectScrollArrowOffset = s_krVSelectScrollArrowOffset[0];
static volatile float s_krScrollBarClearance[1]; extern const float krScrollBarClearance = s_krScrollBarClearance[0];
static volatile float s_krScrollListMenuExtentX[1]; extern const float krScrollListMenuExtentX = s_krScrollListMenuExtentX[0];
CFeUVRect g_iconRects[32];              // 0x005576B0

// 0xCD7F0: this=ECX (kept), calls out.
struct CActPinned { __declspec(noinline) void Touch() { g_actSink[13] = (int)this; g_actLib(0); } };
typedef void (CActPinned::*PFN_ActTouch)();
PIN_METHOD(CActPinned, Touch, PFN_ActTouch);
bool CB3OnScreenKeyboardComponent::Prepare() { ALIGN_NEED(); ((CActPinned *)this)->Touch(); g_actSink[14] = 1; return true; }
