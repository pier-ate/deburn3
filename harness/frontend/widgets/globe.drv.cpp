// Harness driver for src/frontend/widgets/globe.cpp.
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "frontend/fe3d.h"
#include "common/conv.h"
#include "widget_standins.h"
#include "common/pin.h"
#include "gamemodes/memorymanagerxbox.h"

static void (*volatile g_clob)();
static volatile int g_sk[8];

__declspec(align(16)) char g_statusTableStorage[0x9F8];   // 0x003F9CC0 (tools/partmember.py)
#pragma comment(linker, "/alternatename:?g_memoryManager@@3UCB3MemoryManagerXBox@@A=?g_statusTableStorage@@3PADA")
void *volatile harness_escape_g_statusTable[] = { &g_memoryManager };
extern CGlobeMesh *g_globeMesh;
// esc305: not escaped (game never takes the address, stores it directly; tools/escapeaudit.py DIRECT-RW): g_globeMesh
void *volatile g_escape530[] = { &g_frontEndShared.m_spritePool.m_rootNode, &g_memoryManager.m_globeData, &g_frontEndShared.m_spritePool.m_layers };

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
// 0xF30F0 (this=EAX)
bool InitGlobeSprite(CFeSpriteDef *spr)
{
    g_sk[0] = (int)spr;
    FE_ALIGNED_FRAME();
    g_clob();
    return g_sk[1] != 0;
}

CB3GlobeComponent g_w530;
typedef void (__fastcall CB3GlobeComponent::*PFN_C7C20)(int);
PIN_METHOD(CB3GlobeComponent, TurnTo, PFN_C7C20);   // keeps this=ECX, target=EDX

static __declspec(noinline) void CallerA() { FE_ALIGNED_FRAME(); g_w530.Show(); g_sk[4] = g_sk[5]; }
static __declspec(noinline) void CallerB() { FE_ALIGNED_FRAME(); g_w530.Show(); g_sk[6] = g_sk[7]; }

static __declspec(noinline) void CallerC(int sel) { g_w530.Prepare(sel); g_sk[2] = g_sk[3]; }   // 0x74B98: mov ebx,0x555C90

// 0xC6720 is vtable slot 0 (reached through the widget list): this=ECX, dt on the stack.
static __declspec(noinline) void CallerD(int dt) { g_w530.CB3GlobeComponent::UpdateFrame(dt); }

extern "C" __declspec(dllexport) void HarnessEntry(int target)
{
    FE_ALIGNED_FRAME();
    CallerD(target);
    CallerA();                         // 0xA4A5C: mov esi,0x555C90
    CallerB();
    g_w530.Show();
    g_w530.Release();
    g_w530.TurnTo(target);          // 0x74EE9: mov edx,[edi+8]; mov ecx,0x555C90
}

// esc480: Prepare's caller chain must not carry HarnessEntry's FE_ALIGNED_FRAME (R7d, esc422): called from the
// aligned entry, `this` stayed on the stack (ret 8); from this plain export it arrives in EBX as in the game.
extern "C" __declspec(dllexport) void HarnessEntry2(int target)
{
    CallerC(target);
}
