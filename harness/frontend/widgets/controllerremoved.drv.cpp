// Harness driver for src/frontend/widgets/controllerremoved.cpp.
#include "frontend/controllerremoved.h"
#include "frontend/fecommon.h"
#include "game/b3game.h"
#include "game/input.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/xmmparam.h"
#include "common/align.h"
#include "common/leafclob.h"
#include "core/textbank.h"
#include "score/crashmessage.h"
#include "frontend/online/terms.h"
#include "render/graphicsmgr.h"

static void (*volatile g_clob)();
static volatile int g_sk[8];
static void *volatile g_ptrEsc;
static volatile float g_fl, g_fl2;
CGraphicsManager g_graphicsManager;     // 0x004D6170 (tools/partmember.py)
void *volatile harness_escape_g_graphicsManager[] = { &g_graphicsManager };
CFeTextBoxParams g_feTextBoxParams;
extern float g_fe_570394;
CVec2 g_controllerMessageMargin;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_fe_570394
void *volatile g_escB[] = { &g_textBank, &g_graphicsManager.m_font };

CFrontEndShared g_frontEndShared;                       // 0x00557880 (tools/partmember.py)
void *volatile harness_escape_g_feFade[] = { &g_frontEndShared };
CB3Game      g_game;
void *volatile g_escape4B8[] = { &g_frontEndShared.m_spritePool.m_layers, &g_frontEndShared.m_nextLayer, &g_frontEndShared.m_widgets, &g_frontEndShared.m_spritePool.m_rootNode, &g_game };
void Draw2DSprite(CFeSprite *spr, void *ctx) { g_sk[7] = (int)spr; }

// 0x1C68C0 FeFree out of line (mem=EAX, layer=ECX, this on the stack, ret 4).
void CFeSpritePool::Free(int layer, void *mem)
{
    CONV_STACK_THIS();
    FreeInline(mem, layer);
}
// 0x1C6850: this=ECX, layer=EAX, parent on the stack (ret 4); a leaf like the real one.
CFeSpriteDef *CFeSpritePool::Alloc(int parent, int layer)
{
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

// 0x17750 CInput::ActivePadsConnected: this=EDX; walks the active pads.
bool CInput::ActivePadsConnected()
{
    for (char i = 0; i < kNumPlayers; i++) {
        if (padAssigned[i] && pads[padOfPlayer[i]].device->port == -1)
            return false;
    }
    return true;
}

// FormatInt 0x589E0: value=EAX, dst/fmt on the stack, caller-pop.
void FormatInt(const int *value, UTF16 *dst, const UTF16 *fmt)
{
    CONV_STACK(dst);
    CONV_STACK(fmt);
    g_sk[2] = *value + 1;
    g_clob();
    g_ptrEsc = (void *)dst;
    g_ptrEsc = (void *)fmt;
}
// 0x1C2790 SetupTextBox: the real sprites.cpp body, from controllerremoved.r2d5.cpp (esc678; was the esc415
// clobber-set stand-in).

void CB3ControllerRemovedComponent::Release() {}
CB3ControllerRemovedComponent g_w4B8;

extern "C" __declspec(dllexport) void HarnessEntry(CFeWidget *w, int arg)
{
    w->UpdateFrame(arg);
    g_w4B8.Reset();                     // 0x77BA9: push 0x555D50
    g_w4B8.Init();                      // 0x60DAE: lea eax,[edi+0x5E20]; tail jmp
}
