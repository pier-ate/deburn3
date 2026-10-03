// Harness driver for src/frontend/widgets/widgets_002.cpp (the tally widget's helpers).
#include "frontend/fetally.h"
#include "frontend/feicons.h"
#include "common/conv.h"
#include "common/pin.h"

static void (*volatile g_clob)();
static volatile int g_sk[16];
static CVec2 *volatile g_al;
#define ALIGNED_FRAME() CVec2 al_v(1.0f, 2.0f); g_al = &al_v


CFeHeapLayer *g_feHeapLayers;
CFeTexDict    g_feTexDict;
CFont        *g_font;
CVec4         g_feColourOne;
void *volatile g_escape002[] = { &g_feHeapLayers, &g_font, &g_feColourOne };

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

// 0x5AA60 CHudSprite::SetPromptText (font=EAX, text=ECX, this=EDI, 9 on the stack, ret 0x24).
static volatile float g_promptSinkF;
void CHudSprite::SetPromptText(CFont *font, const wchar_t *text, const CVec2 *pos, const CVec2 *pivot,
                               const CVec4 *colour, int a, int b, int c, float height, int d,
                               float maxWidth)
{
    CONV_STACK(pos); CONV_STACK(pivot); CONV_STACK(colour); CONV_STACK(a); CONV_STACK(b);
    CONV_STACK(c); CONV_STACK(height); CONV_STACK(d); CONV_STACK(maxWidth);
    g_sk[8] = *(int *)font;
    g_sk[8] += *text;
    g_clob();
    g_promptSinkF = *(float *)font;
    g_promptSinkF = *(float *)font + 1.0f;
    g_promptSinkF = *(float *)font + 2.0f;
    g_promptSinkF = *(float *)font + 3.0f;
    g_promptSinkF = *(float *)font + 4.0f;
    this->colour.x = 1.0f;
    this->pos.x = 2.0f;
    for (int i = 0; i < g_sk[8]; i++)
        g_clob();
}

static void DrawTally(CFeSpriteDef *spr, void *ctx) { g_sk[11] = (int)spr; }
// 0xB6ED0: sprite=EAX, size=ECX, pivot=EDX, anchor=ESI, two on the stack (ret 8); a leaf using XMM0 only.
void CFeTallySprite::Setup(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, int invX,
                           int invY)
{
    CONV_STACK(invX);
    CONV_STACK(invY);
    draw = DrawTally;
    m_28 = 0;
    mode = 0;
    kind = 0;
    CVec4 c;
    c.x = c.y = c.z = c.w = 1.0f;
    pos = *anchor - *pivot * *size;
    this->size = *size;
    colour = c;
    *(int *)&invSize.x = invX;
    *(int *)&invSize.y = invY;
}
// 0xB8410: this=ECX, keeps ECX.
void CFeTallyObj::FreeAll() { g_sk[9] = g_sk[10] << (int)this; }

static __declspec(noinline) void InitCaller(CFeTallyObj *t)
{
    ALIGNED_FRAME();
    t->Init(&g_feTexDict, 5, 4);
}

static __declspec(noinline) void InitCaller2(CFeTallyObj *t)
{
    ALIGNED_FRAME();
    t->Init(&g_feTexDict, 6, 3);
    g_sk[12] = g_sk[13];
}

extern "C" __declspec(dllexport) void HarnessEntry(C_vt_003AB488 *w, int parent, const wchar_t *text,
                                                   int mode, int idx)
{
    CFeTallyObj *t = (CFeTallyObj *)&w->m_tally;
    w->ResetTally();
    g_sk[0] = w->GetCount(mode);
    g_sk[1] = FeTallyPoints(mode);
    g_sk[2] = w->AddPoints(idx, mode);
    InitCaller(t);
    InitCaller2(t);
    t->FreeSprites();
    t->ShowCentre(parent, false, text);
    t->ShowLeft(parent, false, text);
    t->ShowRight(parent, false, text);
    t->Rebuild(parent, idx);
    t->FreeSprites();
}
