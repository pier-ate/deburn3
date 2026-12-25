// Stand-ins for src/frontend/online/xblserver.cpp's Activate2 (p243_fe; 0x96120).
#include "frontend/online/screens_xblserver.h"
#include "frontend/online/screens_C_vt_003AC0C0.h"
#include "frontend/online/onlinefe.h"
#include "net/fesprites.h"
#include "frontend/feheap.h"
#include "frontend/textpanel.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/xmmparam.h"
#include "common/align.h"

static void (*volatile g_actLib)(int);
static volatile int g_actSink[16];
static volatile float g_actF, g_actF2;
static void *volatile g_actAlignedPtr;
static void *volatile g_actEsc[4];

// 0x1C6850 CFeTexDict::Alloc: the real body, a leaf that clobbers EDX/ECX but no XMM register.
CFeSpriteDef *CFeTexDict::Alloc(int parent, int layer)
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
    *(int *)spr->m_38 = parent;
    return spr;
}

// 0x1C2790 CFeSpriteDef::SetupTextBox: this=ESI, height=XMM6, seven stack arguments, ret 0x1C; aligned frame.
void CFeSpriteDef::SetupTextBox(float height, const CVec2 *pos, const CVec2 *pivot, const CFeFade *fade,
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

extern CVec2 g_fe_4A2F00;
extern float g_fe_56E574;
CFont *g_font;
CFeTextBoxParams g_feTextBoxParams;
unsigned short *g_feTextHeap;
// g_fe_56E574 (the box height ShowTextPanel gets by value) is not escaped: the game loads it at its use,
// after the first Alloc (match_m21).
void *volatile g_actEscape[] = { &g_widgetMgr.m_w4A30.m_layer, &g_widgetMgr.m_w4A30.m_active, &g_widgetMgr.m_w4A30.Raw<void *>(0x30), &g_widgetMgr.m_w4A30.Raw<void *>(0x34), &g_fe_4A2F00,
                                 &g_font, &g_feTextBoxParams, &g_feTextHeap };
#include "textpanel_stubs.h"
CVec4 g_feWhite;
void DrawFePanelEx(CFeSpriteDef *spr, void *ctx) { ASM_OPAQUE(); g_actSink[12] = (int)spr; }
#include "../../../src/net/net_004.cpp"
// esc121 (as sv36_05 in C_vt_003ABE54.help.cpp): another of SetupPanelEx's game callers writes a CVec2 in
// its own body (R11), so the game's SetupPanelEx takes `this` on the stack (`push eax`). StartConnect used
// to be that caller here; with its text box now the inline ShowTextPanel this exported caller does it.
extern "C" __declspec(dllexport) void HarnessPanelAligned(CFeSpriteSetup *s, int n)
{
    CVec2 v((float)n, 2.0f);
    g_actEsc[3] = &v;
    s->SetupPanelEx(&v, &v, &v, n, 0);
}
CFeTexDict g_feTexDict;
void *volatile g_actEscape2[] = { &g_feTexDict };
