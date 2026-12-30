// Stand-ins for src/frontend/online/reportplayer.cpp's Activate (p451_fe; 0x977D0): the text box and
// panel callees (as in connecting.activate.cpp), Utf8ToUnicode (real body), CFrontEndShared::Reset and the
// globals Activate touches.
#include "frontend/online/reportplayer.h"
#include "frontend/online/terms.h"
#include "frontend/online/onlinefe.h"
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
void CFeSpriteDef::SetupTextBox(float height, const CVec2 *pos, const CVec2 *pivot, const CFrontEndShared *fade,
                                const unsigned short *text, const void *params, int a, int b)
{
    g_actF = height;
    XmmBusy6();
    g_actF2 = height;
    CONV_STACK(pos);
    CONV_STACK(pivot);
    CONV_STACK(fade);
    CONV_STACK(text);
    CONV_STACK(params);
    CONV_STACK(a);
    CONV_STACK(b);
    ALIGN_NEED();
    g_actEsc[3] = (void *)pos;
    g_actEsc[2] = (void *)pivot;
    char *p = (char *)this;
    g_actSink[10] = p[8];
    g_actLib(8);
    g_actSink[14] = p[10];
    g_actSink[11] = p[9];
    g_actEsc[0] = (void *)fade;
    g_actEsc[1] = (void *)text;
    g_actEsc[2] = (void *)params;
    g_actSink[12] = a;
    g_actSink[13] = b;
}


CFeTextBoxParams g_feTextBoxParams;
// g_fe_56E788/8C (loaded by value into Setup / ShowTextPanel) are not escaped.
// esc312: re-escaped g_frontEndShared.m_strings.m_next (tools/escapeaudit.py FIELD-OF-ADDR-TAKEN: a field of an object whose address the game takes; esc305 had un-escaped it)
void *volatile g_actEscape[] = { &g_widgetMgr.m_text.m_layer, &g_widgetMgr.m_text.m_active, &g_widgetMgr.m_text.Raw<void *>(0x30), &g_widgetMgr.m_text.Raw<void *>(0x34),
                                 &g_graphicsManager.m_font, &g_feTextBoxParams, &g_frontEndShared.m_strings.m_next };
#include "textpanel_stubs.h"
void DrawFePanelEx(CFeSpriteDef *spr, void *ctx) { ASM_OPAQUE(); g_actSink[12] = (int)spr; }
#include "../../../src/frontend/render/panelexsprite.cpp"
// i4o (as sv36_05 in creategame.help.cpp): another of SetupPanelEx's game callers writes a CVec2 in its own body
// (R11), so the game's SetupPanelEx takes `this` on the stack (`push eax` at 0x97ABC); this caller reproduces that.
static void *volatile g_actAlignedPtr;
extern "C" __declspec(dllexport) void HarnessPanelAligned(CFeSpriteSetup *s, int n)
{
    CVec2 v((float)n, 2.0f);
    g_actAlignedPtr = &v;
    s->SetupPanelEx(&v, &v, &v, n, 0);
}
// 0x1B2C60 Utf8ToUnicode: dst=EAX, src=EDX (second argument of a pinned __fastcall sink), size on the stack.
static void __fastcall ActUtf8Sink(int a, const char *src) { g_actSink[15] += *src + a; }
PIN_FUNC(ActUtf8Sink);
void Utf8ToUnicode(const char *src, UTF16 *dst, int size)
{
    CONV_STACK(size);
    g_actEsc[1] = dst;
    ActUtf8Sink(1, src);
    g_actLib(0);
    g_actSink[15] += size;
}
void *volatile g_actEscape2[] = { &g_frontEndShared.m_spritePool };
