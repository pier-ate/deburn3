// Stand-ins for src/frontend/online/gamebrowser.cpp's 0xAA2F0 (ShowJoinProgress): the text box and panel
// callees (copied from creategame.help.cpp, which serves 0x98BC0).
#include "frontend/online/gamebrowser.h"
#include "frontend/online/terms.h"
#include "frontend/online/onlinefe.h"
#include "frontend/feheap.h"
#include "frontend/feicons.h"
#include "frontend/barsprites.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/xmmparam.h"
#include "common/align.h"
#include "render/graphicsmgr.h"

static void (*volatile g_jnLib)(int);
static volatile int g_jnSink[16];
static volatile float g_jnF, g_jnF2;
static void *volatile g_jnEsc[4];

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
    g_jnF = height;
    XmmBusy6();
    g_jnF2 = height;
    CONV_STACK(pos);
    CONV_STACK(pivot);
    CONV_STACK(fade);
    CONV_STACK(text);
    CONV_STACK(params);
    CONV_STACK(a);
    CONV_STACK(b);
    ALIGN_NEED();
    g_jnEsc[3] = (void *)pos;
    g_jnEsc[2] = (void *)pivot;
    // esc121: `this` read only after the opaque call and every argument stored on its own (no sum
    // expression needing extra registers), so `this` arrives directly in ESI as in the game.
    char *p = (char *)this;
    g_jnLib(8);
    g_jnSink[10] = p[8];
    g_jnSink[14] = p[10];
    g_jnSink[11] = p[9];
    g_jnSink[0] = (int)pos;
    g_jnSink[2] = (int)pivot;
    g_jnSink[3] = (int)fade;
    g_jnSink[4] = (int)text;
    g_jnSink[5] = (int)params;
    g_jnSink[6] = a;
    g_jnSink[7] = b;
}

extern CVec2 g_gameBrowserPanelPivot;
extern float g_fe_56F024;
CFeTextBoxParams g_feTextBoxParams;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_56F024
void *volatile g_jnEscape[] = { &g_gameBrowserPanelPivot, &g_graphicsManager.m_font, &g_feTextBoxParams, &g_frontEndShared.m_spritePool.m_rootNode };
void DrawFePanelEx(CFeSpriteDef *spr, void *ctx) { ASM_OPAQUE(); g_jnSink[12] = (int)spr; }
#include "../../../src/frontend/render/panelexsprite.cpp"
// k1o: SetupPanelEx needs one caller with a CVec2 of its own (as most of the game's callers have), or its `this`
// arrives in EAX instead of on the stack once Slot0 reaches it only through aligned-free wrappers.
__declspec(noinline) void JoinPanelCaller(CFeSpriteSetup *panel)
{
    CVec2 pivot(0.0f, 1.0f);
    g_jnF = pivot.x;
    panel->SetupPanelEx(&g_gameBrowserPanelPivot, &g_gameBrowserPanelPivot, &g_gameBrowserPanelPivot, 0x1b, g_jnSink[3]);
}
