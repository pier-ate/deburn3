// HARNESS-LINK: /FORCE:UNRESOLVED
// Harness driver for src/frontend/widgets/C_vt_003AB578.cpp.
// .rdata const objects at their original addresses (core/rdataconst.h)
extern const float g_k3A69C4 = 0.1f;
extern const float g_k395D54 = 140.0f;
extern const float g_k3A2808 = 500.0f;
extern const float g_k3A7F34 = 10.0f;
#include "frontend/widgets/w3b_feheap.h"
#define FE_REAL_FREEROOT
#include "widget_standins.h"
#include "frontend/felobby.h"

CFeLobby       g_feLobby;
float          g_feTune[0x24];
// m22w: aligned apart from g_carCursorArrowPivot: Open's loop compares with the end of this array (0x570098), which must
// not be the address of another object.
__declspec(align(32)) CVec2 g_carCursorPos[2];
float          g_fe_557A60;
int            g_feScreenPhase;
void *volatile g_escape578[] = { &g_feLobby, &g_widgetMgr.m_w60C0.m_phys, &g_widgetMgr.m_w60C0.m_a4, &g_widgetMgr.m_w60C0.m_slotB,
                                 &g_fe_557A60, &g_feScreenPhase };

C_vt_003AB578 g_w578;

extern "C" __declspec(dllexport) int HarnessEntry(CFeWidget *w, int slot, float dt)
{
    reinterpret_cast<C_vt_003AB578 *>(0x556358)->Open(slot != 0);   // OpenCarShow: esi = 0x556358, push bool (esc251, ddc)
    g_w578.Init();                  // 0x60A76: lea eax,[edi+0x6428]
    w->Release();
    w->Slot0(*(int *)&dt);
    return g_feLobby.SlotIndex(slot);    // 0x71A2C: eax=slot, ecx=0x5560F0
}

// esc251: Open (0xBEC10)'s callees and data, ported from decompdecomp's driver.
// Stand-in for CFeTexDict::Alloc (0x1C6850): this=ECX, layer=EAX, parent on the stack, ret 4 (the callers' call sites).
CFeSpriteDef *CFeTexDict::Alloc(int parent, int layer)
{
    CONV_STACK(parent);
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

#include "cg1/fenode.h"
#include "core/textbank.h"
#include "track/texdict.h"

// i5x: 0x1C1740, the real body: 0xBF860's TU-local FreeRootInline calls it (undefined it is an opaque cdecl call).
void CGt2dFrame::FreeChildren()
{
    for (CFeBlock *k = kids.used; k; k = k->next)
        ((CGt2dFrame *)(k + 1))->FreeChildren();
    CFeBlock *head = kids.used;
    if (head) {
        CFeBlock *last = head;
        while (last->next)
            last = last->next;
        last->next = kids.heap->freeList;
        if (last->next)
            last->next->prev = last;
        kids.heap->freeList = head;
        kids.used = 0;
    }
}
CTextBank *g_textBank;                  // 0x004D532C
CFont     *g_fontSmall;                 // 0x004D6188
CTexDict  *g_feTextures;                // 0x004D41D0
CVec4      g_feItemColour;              // 0x00557880
CVec2      g_carCursorTextPivot;        // 0x00406A20
__declspec(align(32)) CVec2 g_carCursorArrowPivot;   // 0x00406A28 (m22w: see g_carCursorPos)
CVec2      g_carCursorArrowSize;        // 0x00406A30
CVec2      g_carCursorArrowUV0;         // 0x00406A50
CVec2      g_carCursorArrowUV1;         // 0x00406A58
CVec2      g_carCursorTextOffset;       // 0x00406A60
CVec2      g_carCursorArrowOffset;      // 0x00406A68
CVec2      g_carCursorScale;            // 0x00406A70
CVec2      g_carCursorRootPos;          // 0x00406A78
CVec2      g_carCursorRootSize;         // 0x00406A80
CVec4      g_carCursorArrowColourB;     // 0x00406A90
CVec4      g_carCursorArrowColourA;     // 0x00406AA0
// g_feItemColour is not escaped: Open loads it once before the first HudFontTextWidth call and keeps it in
// XMM4 across both texts' sprite stores, so nothing the game stores through a pointer can reach it.
void *volatile g_escape578b[] = { &g_textBank, &g_fontSmall, &g_feTextures };

// 0x1C0F50 HudFontTextWidth: font=EDI, text=EDX, XMM0 (a leaf: the caller keeps XMM2-XMM4 across it).
__declspec(noinline) float HudFontTextWidth(const CFont *font, const unsigned short *text)
{
    const CFontGlyph *g = font->Find(*text);
    float w = -g->offset.x;
    while (*++text) {
        w = g->advance + w;
        g = font->Find(*text);
    }
    return (g->offset.x + g->uvSize.x + w) * font->texSize.x;
}

// esc330: the two sprite draw callbacks 0xBEC10 stores (address taken only) were undefined, so both function
// pointers were the /FORCE:UNRESOLVED address (tools/foldaudit.py FOLD/DATA/unres). Distinct bodies.
static volatile int g_drawCbSink[2];
void Draw2DImage(CFeSprite *spr, CFeImageCtx *ctx) { g_drawCbSink[0] = (int)spr + (int)ctx; }   // 0x1C1A60
void Draw2DTextA(CFeSpriteDef *spr, CFeTextCtx *ctx) { g_drawCbSink[1] = (int)spr - (int)ctx; } // 0x1C2080
