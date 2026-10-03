// Harness driver for src/frontend/widgets/C_vt_003AB4B8.cpp.
#include "frontend/C_vt_003AB4B8.h"
#include "frontend/fecommon.h"
#include "game/raceobj.h"
#include "game/input.h"
#include "common/conv.h"
#include "common/pin.h"

static void (*volatile g_clob)();
static volatile int g_sk[8];

CFeHeapLayer *g_feHeapLayers;
int           g_feNextLayer;
CFeWidget    *g_feWidgets;
int           g_feTextureId;
CFeTexDict    g_feTexDict;
CRaceObj      g_race;
void *volatile g_escape4B8[] = { &g_feHeapLayers, &g_feNextLayer, &g_feWidgets, &g_feTextureId, &g_race };
void Draw2DSprite(CFeSprite *spr, void *ctx) { g_sk[7] = (int)spr; }

// 0x1C68C0 FeFree out of line (mem=EAX, layer=ECX, this on the stack, ret 4).
void CFeTexDict::Free(void *mem, int layer)
{
    CONV_STACK_THIS();
    FreeInline(mem, layer);
}
// 0x1C6850: this=ECX, layer=EAX, parent on the stack (ret 4); a leaf like the real one.
CFeSpriteDef *CFeTexDict::Alloc(int layer, int parent)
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
    g_sk[0] = numActive;
    g_clob();
    return g_sk[1] != 0;
}

// 0xC2FC0: this=EBX, both on the stack (ret 8).
void C_vt_003AB4B8::CreateEntry(int slot, int car)
{
    CONV_STACK(slot);
    CONV_STACK(car);
    g_sk[2] = slot + car;
    g_clob();
    g_sk[3] = m_layer;
}

void C_vt_003AB4B8::Release() {}
C_vt_003AB4B8 g_w4B8;

extern "C" __declspec(dllexport) void HarnessEntry(CFeWidget *w, int arg)
{
    w->Slot0(arg);
    g_w4B8.Reset();                     // 0x77BA9: push 0x555D50
    g_w4B8.Init();                      // 0x60DAE: lea eax,[edi+0x5E20]; tail jmp
}
