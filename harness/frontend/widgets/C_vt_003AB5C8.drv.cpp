// Harness driver for src/frontend/widgets/C_vt_003AB5C8.cpp.
#include "frontend/feheap.h"
#include "frontend/C_vt_003AB5C8.h"
#include "frontend/C_vt_003AB5D8.h"
#include "frontend/fesprite.h"
#include "frontend/fecommon.h"
#include "common/conv.h"
#include "common/pin.h"
#include "common/align.h"
CFeHeapLayer *g_feHeapLayers;
int           g_feNextLayer;
CFeWidget    *g_feWidgets;
void *volatile harness_escape_feHeapLayers = &g_feHeapLayers;
CFeTexDict g_feTexDict;
// 0x1C68C0 FeFree out of line (mem=EAX, layer=ECX, this on the stack, ret 4).
void CFeTexDict::Free(void *mem, int layer)
{
    CONV_STACK_THIS();
    FreeInline(mem, layer);
}

static void (*volatile g_clob)();
static volatile int g_sk[16];

CVec4 g_feWhite, g_feTextColour, g_feTextColour2;
CTextBank *g_textBank;
struct CTexture *g_feSettingsTexture;
int g_feTextureId;
void Draw2DSprite(CFeSprite *spr, void *ctx) { g_sk[7] = (int)spr; }

// 0x1C6850: the real body; this=ECX, layer=EAX, parent on the stack (ret 4).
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

#include "frontend/widgets/fe_setimage.h"
void CFeSprite::SetText(const CVec2 *pos, const CVec4 *colour, const CVec4 *colour2, float height,
                        float scale, unsigned char flags, float maxWidth, const CVec2 *pivot,
                        const unsigned short *text)
{
    CONV_STACK_THIS();
    CONV_STACK(pos);
    CONV_STACK(colour);
    CONV_STACK(colour2);
    CONV_STACK(height);
    CONV_STACK(scale);
    CONV_STACK(flags);
    CONV_STACK(maxWidth);
    g_sk[0] = (int)text;
    g_sk[1] = (int)pivot;
    g_clob();
    this->pos = *pos;
    this->colour = *colour;
    this->colour.w = colour2->w + height + scale + maxWidth + flags;
}

// 0xD3060 stand-in: this on the stack (ret 4).
void C_vt_003AB5C8::Layout()
{
    CONV_STACK_THIS();
    ALIGN_NEED();                       // 0xD3060 has an 8-aligned frame: SetValue pads for it (push ecx)
    g_sk[2] = m_current;
    g_clob();
}

void C_vt_003AB5C8::Slot0(int arg) {}
C_vt_003AB5C8 g_w5C8;

// The only caller of SetValue (0x804D0) realigns (`and esp,-8`), so SetValue has an aligned entry (R7b).
static int g_setValueArg;
static __declspec(noinline) void CallSetValueAligned()
{
    ALIGN_PROVIDER();
    g_w5C8.SetValue(g_setValueArg);     // 0x805E8: push 1; mov eax,0x556478
}

extern "C" __declspec(dllexport) void HarnessEntry(CFeWidget *w, int v)
{
    g_w5C8.BuildPanel();                // 0xD3840 (this=ESI)
    w->Release();
    g_setValueArg = v;
    CallSetValueAligned();
}
