// Stand-in callees for src/hud/hud_012.cpp (CB3HUDScore::Refresh): sprite pool, text layout (copied from hud_standins.h without its widget stand-ins).
// Stand-ins shared by the HUD widget drivers (included by harness/hud/<tu>.standins.cpp).
// They are definitions of functions owned by other TUs, written so that LTCG gives them the same
// register conventions as the originals. Each notes the original convention.
#include <xmmintrin.h>

#include "hud/hudwidget.h"
#include "common/conv.h"

// ---- sprite pools (0x1C6850 alloc: this=ECX, pool=EAX, parent on stack, ret 4;
//      0x1C68C0 free: this on stack, pool=ECX, sprite=EAX, ret 4)
struct CPoolNode
{
    CPoolNode  *next;
    CPoolNode  *prev;
    CHudSprite  spr;
};
struct CPoolHeader
{
    char        pad[0x10];
    CPoolNode  *freeList;
};
struct CPoolRec
{
    int          id;
    CPoolHeader *hdr;
    CPoolNode   *used;
    int          pad;
};

CFeSpriteDef *CFeTexDict::Alloc(int parentId, int pool)
{
    CHudSprite *parent = (CHudSprite *)parentId;
    CPoolRec *rec = &((CPoolRec *)((CHudView *)this)->pools)[pool];
    CPoolNode *n = rec->hdr->freeList;
    if (n) {
        rec->hdr->freeList = n->next;
        if (n->next)
            n->next->prev = 0;
        n->next = rec->used;
        if (rec->used)
            rec->used->prev = n;
        rec->used = n;
    }
    n->spr.parent = parent;
    return (CFeSpriteDef *)&n->spr;
}

// The pool index is used as a shift count so that it arrives in ECX like the game's (the stand-in's
// arithmetic is not the game's; only the interface and the clobbers matter).
int g_poolShiftBase = 1;
void CFeTexDict::Free(int pool, void *mem)
{
    CHudSprite *spr = (CHudSprite *)mem;
    CONV_STACK_THIS();
    CPoolNode *n = (CPoolNode *)((char *)spr - 8);
    CPoolRec *rec = (CPoolRec *)((char *)((CHudView *)this)->pools + (g_poolShiftBase << pool));
    if (n->next)
        n->next->prev = n->prev;
    if (n->prev) {
        n->prev->next = n->next;
        n->prev = 0;
    } else {
        rec->used = n->next;
    }
    n->next = rec->hdr->freeList;
    if (n->next)
        n->next->prev = n;
    rec->hdr->freeList = n;
}

// ---- 0xF67B0 text measure (text=EAX, flags on the stack, caller pops, ret XMM0) and 0xF68E0
//      text layout (sprite + 7 more on the stack, ret 0x20, pivot=ECX, text=EAX)
struct CGlyph
{
    float  advance;     // 0x00
    char   pad04[0x10 - 4];
    float  left;        // 0x10
    char   pad14[0x18 - 0x14];
    float  width;       // 0x18
    unsigned short ch;  // 0x1C
    char   pad1e[2];
};

struct CFontGlyphs
{
    char    pad[0x1C];
    CGlyph *end;        // 0x1C
    CGlyph *hash[128];  // 0x20
};

static CGlyph *FindGlyph(CFontGlyphs *f, unsigned short c)
{
    CGlyph *g = f->hash[c & 0x7F];
    while (g->ch != c && g != f->end)
        g++;
    return g;
}

float HudMeasureText(const wchar_t *text, unsigned char flags)
{
    CFontGlyphs *font = (CFontGlyphs *)g_hudFont;
    float spacing = 0.0f;
    if (flags & 0x20)
        spacing = FindGlyph(font, ' ')->width * 0.5f;
    CGlyph *g = FindGlyph(font, *text);
    bool any = g->advance >= 0.0f;
    float w = 0.0f;
    if (!(flags & 0x40))
        w -= g->left;
    for (text++; *text; text++) {
        w = g->width + w + spacing;
        g = FindGlyph(font, *text);
        if (!any && g->advance >= 0.0f)
            any = true;
    }
    if (!any)
        return 0.0f;
    return w + g->left + g->width;
}

inline CVec4 MinV(const CVec4 *a, const CVec4 *b)
{
    CVec4 r;
    __asm
    {
        mov     esi, a
        mov     edi, b
        movaps  xmm0, [esi]
        minps   xmm0, [edi]
        movaps  r, xmm0
    }
    return r;
}

inline CVec4 Scale(const CVec4 &a, float s)
{
    CVec4 r;
    float t = s;
    *(__m128 *)&r = _mm_mul_ps(*(const __m128 *)&a, _mm_load1_ps(&t));
    return r;
}

void HudDrawText(CHudSprite *spr, void *ctx);
void HudDrawTextClipped(CHudSprite *spr, void *ctx);
void HudDrawNothing(CHudSprite *spr, void *ctx);

// esc230: CHudSprite::SetText is a __forceinline view of CFeSprite::SetText 0xF68E0 (hud/hudwidget.h).
// esc429: the game's convention (this + 7 on the stack, text=EAX, pivot=ECX, ret 0x20) as in
// hud_006.standins.cpp (esc425/esc427); the full-body form took this in EBX, ret 0x1c.
// esc691: the real body (hud_012.settext.cpp includes src/frontend/render/render_004.cpp) replaces both.
#define H12_SETTEXT_REAL
#define H12_SETTEXT_OWN
#ifdef H12_SETTEXT_REAL
#elif defined(H12_SETTEXT_OWN)
int g_h12SetTextSink;
void (*volatile g_h12SetTextFp)();
void CFeSprite::SetText(const CVec2 *volatile pos, const CVec4 *volatile colour, const CVec4 *volatile colour2,
                        float height, float scale, unsigned char flags, float maxWidth, const CVec2 *pivot,
                        const wchar_t *text)
{
    CONV_STACK_THIS(); CONV_STACK(height); CONV_STACK(pos);
    CONV_STACK(scale); CONV_STACK(flags); CONV_STACK(maxWidth);
    g_h12SetTextSink = (int)text;
    g_h12SetTextSink += (int)pivot;
    g_h12SetTextFp();
    CHudSprite *spr = (CHudSprite *)this;
    spr->pos = *pos;
    spr->colour = *colour;
    spr->colour.w = colour2->w + height + scale + maxWidth + flags;
}
#else
void CFeSprite::SetText(const CVec2 *pos, const CVec4 *colour, const CVec4 *colour2, float height,
                        float scale, unsigned char flags, float maxWidth, const CVec2 *pivot,
                        const wchar_t *text)
{
    CHudSprite *spr = (CHudSprite *)this;
    CVec4 white;
    white.x = white.y = white.z = white.w = 1.0f;
    float w = HudMeasureText(text, flags);
    float sx, inv = 0.0f;
    HudDrawFn fn;
    if (w > 0.0f) {
        sx = MinF(w * height * scale, maxWidth);
        inv = 1.0f / w;
        fn = (flags & 0x10) ? HudDrawTextClipped : HudDrawText;
    } else {
        sx = height;
        fn = HudDrawNothing;
    }
    CVec4 c;
    if (flags & 8) {
        c = *colour;
    } else {
        c.x = c.y = c.z = 1.0f;
        c.w = colour->w;
    }
    CVec2 offset(pivot->x * sx, pivot->y * height);
    spr->pos = CVec2(pos->x - offset.x, pos->y - offset.y);
    spr->size = CVec2(sx, height);
    spr->colour = c;
    spr->draw = fn;
    *(const wchar_t **)&spr->u = text;
    unsigned char *b = (unsigned char *)spr + 0x30;
    float *f = (float *)((char *)spr + 0x24);
    f[1] = 1.0f / sx;
    f[2] = 1.0f / height;
    f[0] = inv;
    CVec4 c1 = Scale(MinV(colour, &white), 255.0f);
    b[0] = (unsigned char)c1.x;
    b[1] = (unsigned char)c1.y;
    b[2] = (unsigned char)c1.z;
    CVec4 c2 = Scale(MinV(colour2, &white), 255.0f);
    b[4] = (unsigned char)c2.x;
    b[5] = (unsigned char)c2.y;
    b[6] = (unsigned char)c2.z;
    b[3] = flags;
    b[7] = 0;
}
#endif


void DrawSplitBar(CHudSprite *spr, void *ctx) { spr->u = *(float *)ctx; }
void HudDrawText(CHudSprite *spr, void *ctx) { spr->v = 1.0f; }
void HudDrawTextClipped(CHudSprite *spr, void *ctx) { spr->v = 2.0f; }
void HudDrawNothing(CHudSprite *spr, void *ctx) {}
