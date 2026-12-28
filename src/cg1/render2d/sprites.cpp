// The 2D library of menus and HUD: text measuring and line breaks, the tree of frames (CGt2dFrame), and the sprites
// (rectangle, image, text, text box, grid) with their set-up functions and draw callbacks.
#include "core/consts/barrier.h"
#include "core/consts/mathconsts.h"
#include "cg1/fenode.h"
#include "frontend/fesprite.h"
#include "frontend/fegrid.h"            // CFeStyledCell, CFeTextCell
#include "frontend/scrollbar.h"
#include "core/conv.h"
#include "render/eatrax.h"      // CFont
#include "cg1/twod.h"
#include "cg1/twodtext.h"   // draw helpers of the text callbacks
#include "cg1/spheretree.h"     // CPool
#include "frontend/fedraw.h"       // DrawFeIcon
#include "vehicle/collisionhull.h"      // Vec4Min
#include "cg1/wstring.h"
struct CHudSprite;
void Draw2DTextOutlineB(CHudSprite *spr, void *ctx);   // include/hud/awardswidget.h (clashes with CFont there)

#include "frontend/fetextpos.h"

#include "core/maths.h"
#include "core/vec2.h"

// FUNCTION: 0x001c0f50
float HudFontTextWidth(const CFont *font, const unsigned short *text)
{
    const CFontGlyph *g = font->Find(*text);
    float w = -g->offset.x;
    while (*++text) {
        w = g->advance + w;
        g = font->Find(*text);
    }
    return (g->offset.x + g->uvSize.x + w) * font->texSize.x;
}

// FUNCTION: 0x001c0fe0
float MeasureFontAdvance(const CFont *font, const unsigned short *text)
{
    float w = font->Find(*text)->advance;
    for (text++; *text; text++)
        w = font->Find(*text)->advance + w;
    return font->texSize.x * w;
}

// ---- 0x001C2790 text box set-up ---------------------------------------------------------------
// 0x001C1060 (cursor=ECX, text=EDX, font=EDI, maxWidth=XMM3, then next and flag on the stack, ret 8): finds
// where the line that starts at `text` ends.
float __stdcall FeWrapLine(CFont *font, const unsigned short *text, const unsigned short **cursor, float maxWidth, const unsigned short **next, bool flag);

// FUNCTION: 0x001c1060 FeWrapLine
// The return at a break must stay written out at its three places. `best` is left without a value as in the game: with `flag`, no
// space and a first letter that is already too wide, the game returns whatever stands there.
// Skips leading spaces/newlines (stores the line start in *cursor), then walks the line measuring in font
// units: a newline ends it; past `maxWidth` (in heights of the text, as the result) the line breaks at the last space (or, with
// `flag` and no space yet, at the current character). *next gets where the next line starts; returns the line width.
float __stdcall FeWrapLine(CFont *font, const unsigned short *text, const unsigned short **cursor, float maxWidth, const unsigned short **next, bool flag)
{
    float limit = maxWidth / font->texSize.x;
    bool sawSpace = false;
    unsigned short c = *text;
    while (c == ' ' || c == 0x0A) {
        c = *++text;
        if (!c) {
            *cursor = text;
            *next = text;
            return 0.0f;
        }
    }
    *cursor = text;
    const CFontGlyph *g = font->Find(*text);
    c = *++text;
    float x = 0.0f - g->offset.x;
    float best;
    const unsigned short *brk = 0;
    if (c) {
        do {
            if (c == 0x0A) {
                float e = g->offset.x + g->uvSize.x + x;
                if (e >= limit && sawSpace) {
                    *next = brk;
                    return best * font->texSize.x;
                }
                *next = text;
                return e * font->texSize.x;
            }
            if (c == ' ') {
                float e = g->offset.x + g->uvSize.x + x;
                sawSpace = true;
                if (e >= limit) {
                    if (brk) {
                        *next = brk;
                        return best * font->texSize.x;
                    }
                    break;
                }
                brk = text;
                best = e;
            }
            if (flag && !sawSpace) {
                float e = g->offset.x + g->uvSize.x + x;
                if (limit > e)
                    best = e;
            }
            x = g->advance + x;
            g = font->Find(c);
            if (flag && !sawSpace && x >= limit) {
                x = (x - g->advance) + g->offset.x + g->uvSize.x;
                *next = text - 1;
                return x * font->texSize.x;
            }
            c = *++text;
        } while (c);
    }
    if (brk || flag) {
        if (g->offset.x + g->uvSize.x + x >= limit) {
            if (brk) {
                *next = brk;
                return best * font->texSize.x;
            }
            if (flag)
                *next = text - 1;
            return best * font->texSize.x;
        }
    }
    *next = text;
    return (g->offset.x + g->uvSize.x + x) * font->texSize.x;
}

// A CVec2 without its 8-byte alignment, for DrawFontString only: with a CVec2 in it, callers that keep an aligned stack
// (ShowDiscError 0x214B0) get other code. A matching aid, not a claim about the original source; other compilers use
// CVec2.
#if defined(_M_IX86) && defined(_MSC_VER) && _MSC_VER < 1400
struct SPackedVec2
{
    float x, y;

    SPackedVec2() {}
    SPackedVec2(float ax, float ay) : x(ax), y(ay) {}
    SPackedVec2 operator+(const SPackedVec2 &o) const
    {
        SPackedVec2 r;
        r.x = x + o.x;
        r.y = y + o.y;
        return r;
    }
    SPackedVec2 operator*(float s) const
    {
        SPackedVec2 r;
        r.x = x * s;
        r.y = y * s;
        return r;
    }
};
static inline SPackedVec2 operator*(const SPackedVec2 &a, const SPackedVec2 &b)
{
    SPackedVec2 r;
    r.x = a.x * b.x;
    r.y = a.y * b.y;
    return r;
}
#define FONT_FRAME_POINTER 1
#else
typedef CVec2 SPackedVec2;
#endif
static __forceinline const SPackedVec2 &Packed(const CVec2 &v) { return *(const SPackedVec2 *)&v; }

#ifdef FONT_FRAME_POINTER
#pragma optimize("y", off)
#endif
// FUNCTION: 0x001c1250
// Draws a zero-terminated wide string at (x, y): one textured rectangle per glyph, the pen advancing by each
// glyph's advance. The first glyph's offset is taken off the pen so it lands on x.
void __stdcall DrawFontString(CFont *font, const wchar_t *text, float x, float y, float size, const float *colour)
{
    const CFontGlyph *g = font->Find(*text);
    SPackedVec2 texSize = Packed(font->texSize);
    SPackedVec2 scale = texSize * size;
    SPackedVec2 pen(x - g->offset.x * scale.x, y);
    SPackedVec2 origin(0.0f, 0.0f);
    for (;;) {
        if (g->uv.x >= 0.0f) {
            SPackedVec2 corners[2];
            SPackedVec2 uvs[2];
            corners[0] = (Packed(g->offset) * scale) + pen;
            uvs[0] = Packed(g->uv);
            corners[1] = corners[0] + Packed(g->uvSize) * scale;
            uvs[1] = Packed(g->uv) + Packed(g->uvSize);
            Set2DTexture(font->texture);
            Draw2DRects((const C2DColour *)colour, (const CVec2 *)&origin, (const CVec2 *)corners, 1, (const CVec2 *)uvs);
        }
        text++;
        if (!*text)
            break;
        pen.x = g->advance * scale.x + pen.x;
        g = font->Find(*text);
    }
}
#ifdef FONT_FRAME_POINTER
#pragma optimize("", on)
#undef FONT_FRAME_POINTER
#endif

// FUNCTION: 0x001c1480
// Makes the digit glyphs '0'-'9' equally wide: the widest advance wins and the narrower digits are
// shifted to centre in it.
void FontEqualiseDigits(CFont *font)
{
    float widest = -3.4028235e+38f;
    for (unsigned short c = '0'; c <= '9'; c++) {
        const CFontGlyph *g = font->Find(c);
        if (g->code == c && g->advance > widest)
            widest = g->advance;
    }
    if (!(0.0f > widest)) {
        for (unsigned short c = '0'; c <= '9'; c++) {
            CFontGlyph *g = (CFontGlyph *)font->Find(c);
            if (g->code == c) {
                g->offset.x += (widest - g->advance) * 0.5f;
                g->advance = widest;
            }
        }
    }
}

// FUNCTION: 0x001c1530
CGt2dFrame *CGt2dFrame::AddChild()
{
    CFeBlock *block = kids.heap->freeList;
    if (block) {
        kids.heap->freeList = block->next;
        if (block->next)
            block->next->prev = 0;
        CFeBlock *u = kids.used;
        if (!u)
            block->next = u;
        else {
            block->next = u;
            u->prev = block;
        }
        kids.used = block;
    }
    CGt2dFrame *n = (CGt2dFrame *)(block + 1);
    n->pos.x = 0.0f;
    n->pos.y = 0.0f;
    n->parent = this;
    n->size.x = 1.0f;
    n->size.y = 1.0f;
    n->colour.x = 1.0f;
    n->colour.y = 1.0f;
    n->colour.z = 1.0f;
    n->colour.w = 1.0f;
    return n;
}

// FUNCTION: 0x001c15a0
CGt2dFrame *CGt2dFrame::AddChildAt(const CVec2 *pos, const CVec2 *size, const CVec4 *colour)
{
    CFeBlock *block = kids.heap->freeList;
    if (block) {
        kids.heap->freeList = block->next;
        if (block->next)
            block->next->prev = 0;
        CFeBlock *u = kids.used;
        if (!u)
            block->next = u;
        else {
            block->next = u;
            u->prev = block;
        }
        kids.used = block;
    }
    CGt2dFrame *n = (CGt2dFrame *)(block + 1);
    n->parent = this;
    n->pos = *pos;
    n->size = *size;
    n->colour = *colour;
    return n;
}

// FUNCTION: 0x001c1610
// Frees a node (not a root: it must have a parent): its children first, then the node itself from its parent's list into the pool.
void FeFreeRootSprite(CFeSpriteDef *def)
{
    CGt2dFrame *node = (CGt2dFrame *)def;
    node->FreeChildren();
    CFeBlockList *list = &node->parent->kids;
    CFeBlock *block = (CFeBlock *)node - 1;
    if (block->next)
        block->next->prev = block->prev;
    if (block->prev) {
        block->prev->next = block->next;
        block->prev = 0;
    } else {
        list->used = block->next ? block->next : 0;     // the test must stay, though it changes nothing
    }
    block->next = list->heap->freeList;
    if (block->next)
        block->next->prev = block;
    list->heap->freeList = block;
}

// FUNCTION: 0x001c1670
// Places a node in its parent's saved rectangle: the saved position, size and colour become this
// node's values scaled into `clip` (a parent's savedPos/savedSize/savedColour block), then the
// children follow with this node's saved block.
void CGt2dFrame::Sync(const CVec2 *clip)
{
    // clip is a parent's {pos, size, colour} block (the savedPos/savedSize/savedColour of CGt2dFrame)
    savedPos = clip[0] + clip[1] * pos;
    savedSize = clip[1] * size;
    savedColour = colour * *(const CVec4 *)&clip[2];
    for (CFeBlock *k = kids.used; k; k = k->next)
        ((CGt2dFrame *)(k + 1))->Sync(&savedPos);
}

// FUNCTION: 0x001c1740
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

// FUNCTION: 0x001c17a0
void CGt2dScene::SaveRect()
{
    CGt2dFrame *n = m_root;
    // pos and size are copied as four plain dwords, the colour with one movaps
    int *dst = (int *)&n->savedPos;
    const int *src = (const int *)&n->pos;
    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
    dst[3] = src[3];
    n->savedColour = n->colour;
    for (CFeBlock *k = m_root->kids.used; k; k = k->next)
        ((CGt2dFrame *)(k + 1))->Sync(&m_root->savedPos);
}

// Place, size and colour of a sprite. The root of a view starts as a white square of size 1.
struct SRect2D
{
    CVec2 pos;
    CVec2 size;
    CVec4 colour;
    void SetUnit()
    {
        pos.x = 0.0f;
        pos.y = 0.0f;
        SetUnitSize();
    }
    void SetUnitSize()
    {
        // Must stay component loops, not six named stores. VC unrolls them into the same six stores, but the
        // unrolled loop keeps its base pointer in a register (`add eax,0x20` after the two folded pos stores).
        int i;
        for (i = 0; i < 2; i++)
            (&size.x)[i] = 1.0f;
        for (i = 0; i < 4; i++)
            (&colour.x)[i] = 1.0f;
    }
};
// The head of the list of a sprite's children.
struct SView2DLink
{
    void *m_owner;
    int   m_next;
    void Init(void *owner) { m_owner = owner; m_next = 0; }
};
// The root of a 2D view, a CGt2dFrame (cg1/fenode.h) with the view behind it. Its rectangles stay SRect2D for SetUnit's loops.
struct SView2DRoot
{
    SRect2D     a;                      // +0x00
    SRect2D     b;                      // +0x20 the saved rectangle
    SView2DLink m_link;                 // +0x40
    struct CGt2dFrame *parent;          // +0x48 none
    void       *view;                   // +0x4C no reader found
};
// A view (CSpriteView) as its set-up sees it: the pool of its sprites, and the root they hang from.
struct SPoolView2D : CPool
{
    SView2DRoot *m_root;                // +0x14
};

// FUNCTION: 0x001c17f0 ?InitPoolView2D@@YAHHHPAUCSpriteView@@H@Z
// Gives the view its root node (at `rootAddress`), initialises the pool of `frameCount` nodes behind it and returns the end of the
// pool memory.
// bytesLeft (the caller's remaining buffer size) is never read, but InitSpriteView 0x1C6660 must pass it; the byte
// count passed to CPool::Init is the same kind of parameter (probably for a check in the debug build).
int InitPoolView2D(int rootAddress, int frameCount, CSpriteView *view, int bytesLeft)
{
    SPoolView2D *v = (SPoolView2D *)view;
    SView2DRoot *root = (SView2DRoot *)rootAddress;
    v->m_root = root;
    root->a.SetUnit();
    char *poolMem = (char *)&root[1];
    v->m_root->b.SetUnit();
    v->m_root->m_link.Init(v);
    v->m_root->parent = 0;
    v->m_root->view = v;
    int bytes = frameCount * 0x60 + 0x10;
    v->Init(0x50, 0x10, frameCount, v->m_root, poolMem, bytes);
    return (int)poolMem + bytes;
}
void Draw2DSprite(CFeSprite *spr, void *ctx);

// FUNCTION: 0x001c18a0 ?SetupRect@CFeSpriteDef@@QAEXPBUCVec2@@00PBUCVec4@@@Z
void CFeSpriteDef::SetupRect(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, const CVec4 *colour)
{
    CVec2 off = *pivot * *size;
    pos = *anchor - off;
    this->size = *size;
    this->colour = *colour;
    draw = (PFN_FeSpriteDraw)Draw2DSprite;
}

// FUNCTION: 0x001c1930
// Draw callback of a plain coloured rectangle sprite.
void Draw2DSprite(CFeSprite *spr, void *ctx)
{
    CVec2 rect[2];
    rect[0] = spr->pos;
    rect[1] = CVec2(spr->pos.x + spr->size.x, spr->pos.y + spr->size.y);
    CVec2 origin(0.0f, 0.0f);
    Draw2DFlatRects(&spr->colour, &origin, rect, 1);
}

// FUNCTION: 0x001c19a0
void CFeSprite::SetImage(const CVec2 *pos, const CVec2 *pivot, const CVec2 *size,
                         const CVec4 *colour, CTexture *texture, const CVec2 *uv0,
                         const CVec2 *uv1, int flags)
{
    CONV_STACK_THIS();
    CONV_STACK(pos);
    CONV_STACK(texture);
    CONV_STACK(flags);
    int *raw = (int *)this;
    raw[0xC] = (int)texture;
    raw[0xD] = flags;
    raw[8] = ((const int *)uv0)[0];
    raw[9] = ((const int *)uv0)[1];
    raw[0xA] = ((const int *)uv1)[0];
    raw[0xB] = ((const int *)uv1)[1];
    CVec2 off = *size * *pivot;
    this->pos = *pos - off;
    this->size = *size;
    this->colour = *colour;
    // the textured-rect callback 0x1C1A60, not the flat Draw2DSprite 0x1C1930
    draw = (PFN_FeSpriteFn)Draw2DImage;
}

// FUNCTION: 0x001c1a60
// Draw callback of a textured rectangle sprite (ctx = the sprite's uv/texture/palette block).
void Draw2DImage(CFeSprite *spr, CFeImageCtx *ctx)
{
    CVec2 rect[2];
    rect[0] = spr->pos;
    rect[1] = CVec2(spr->pos.x + spr->size.x, spr->pos.y + spr->size.y);
    CTexture *tex = ctx->texture;
    int pal = ctx->palette;
    if (pal == 0) {
        Set2DTexture(tex);
    } else {
        if (g_2dBatchCount > 0)
            Flush2D();
        D3DDevice_SetPalette(0, (&tex->palette)[pal]);
        g_2dBoundTexture = tex;
        g_2dTexture = tex;
    }
    Draw2DRects((const C2DColour *)&spr->colour, &g_2dZero, rect, 1, (const CVec2 *)ctx);
}

// FUNCTION: 0x001c1b20 ?SetupFontText@CFeSpriteDef@@QAEXMPAUCFont@@PBUCVec2@@1PBUCVec4@@PBGP6AXPAU1@PAX@Z@Z
// Lays out a string in a font: invSize/drawData keep the font, the text and 1/width; the sprite is
// `height` high and as wide as the text, placed at anchor - pivot * size.
void CFeSpriteDef::SetupFontText(float height, CFont *font, const CVec2 *anchor, const CVec2 *pivot, const CVec4 *colour, const unsigned short *text, PFN_FeSpriteDraw draw)
{
    float w = HudFontTextWidth(font, text);
    // The three stores must go through named pointers.
    CFont **fontSlot = (CFont **)&invSize.x;
    const unsigned short **textSlot = (const unsigned short **)&invSize.y;
    float *invWidth = (float *)&drawData;
    *fontSlot = font;
    *textSlot = text;
    float sw = w * height;
    *invWidth = 1.0f / w;
    // `sz` must stand before `off`, and the product must build its own CVec2: this keeps their places on the stack.
    CVec2 sz(sw, height);
    CVec2 off(*pivot * CVec2(sw, height));
    pos = *anchor - off;
    size = sz;
    this->colour = *colour;
    this->draw = draw;
}

// FUNCTION: 0x001c1bf0
void CFeSpriteDef::SetupStyledText(float u0, float u1, float height, const unsigned short *text, const CVec2 *anchor, const CVec2 *pivot, const CVec2 *scale, int style, const CVec4 *colour, CFont *font)
{
    SetupFontText(height, font, anchor, pivot, colour, text, g_2dTextDraw[style]);
    CVec2 ts(scale->x / size.x, scale->y / size.y);
    textScale = *(CFeTextScale *)&ts;
}

// FUNCTION: 0x001c1c50
void CFeSpriteDef::SetupCaptionText(float u0, float u1, float height, const unsigned short *text, const CVec2 *anchor,
                                    const CVec2 *pivot, const CVec4 *colour, CFont *font,
                                    int extra)
{
    SetupFontText(height, font, anchor, pivot, colour, text, DrawFeCaptionText);
    CVec2 ts(1.0f / size.x, 1.0f / size.y);
    textScale = *(CFeTextScale *)&ts;
    *(int *)&drawParam = extra;
}

// The shadow and the outline that are drawn behind the letters of a caption, so that it can be read on any picture. Both consist
// of four copies of the text, `outline` away from the text's place (the shadow's: moved by `shadow`). The outline is black.
struct CFeCaptionStyle
{
    CVec4 colour;           // of the shadow (its alpha is scaled by the sprite's alpha squared)
    CVec2 shadow;           // +0x10 the shadow's offset, in the units of the text's size
    CVec2 outline;          // +0x18 how far the four copies stand off, in the same units
};
// What SetupCaptionText stores in the sprite (CFeTextCtx plus the style and the scale).
struct CFeCaptionCtx
{
    CFont                 *font;
    const unsigned short  *text;
    float                  invWidth;
    const CFeCaptionStyle *style;
    CVec2                  scale;
};

// CFont::Find 's loop with the code kept as an int, compared as a character.
static __forceinline const CFontGlyph *FindGlyphByInt(const CFont *font, int c)
{
    const CFontGlyph *g = font->buckets[c & 0x7F];
    while (g->code != (unsigned short)c && g != font->last)
        g++;
    return g;
}

// Slants one text corner: the further above `bottom`, the further right.
static __forceinline void SkewX(float &x, float y, float bottom, float slant)
{
    x += (bottom - y) * slant;
}

static __forceinline void SetXY(CVec2 &p, float x, float y)
{
    p.x = x;
    p.y = y;
}

// FUNCTION: 0x001c1cb0
// Lays the string out glyph by glyph as a triangle strip: each visible glyph writes four corners and
// four UVs in the slots n+1..n+4 and its first corner once more in slot n; between two glyphs one more slot repeats the end of the
// strip so far, so that nothing shows between them. The corners are skewed by the slant factor. Returns the vertex count.
int FeTextRectsA(CFeSpriteDef *spr, CFeTextCtx *ctx)
{
    CONV_STACK(ctx);
    const unsigned short *text = ctx->text;
    CFont *font = ctx->font;
    const CFontGlyph *g = FindGlyphByInt(font, *text);
    CVec2 *c = g_2dCorners;
    CVec2 *u = g_2dUVs;
    unsigned int n = 0;
    float bottom = spr->size.y;
    bottom += spr->pos.y;
    float top = spr->pos.y;
    float slant = (spr->size.x * ctx->invWidth) * g_2dTextSlant / (spr->size.y * 2.0f);
    CVec2 texSize = ctx->font->texSize;
    CVec2 scale = spr->size * texSize;
    float w = ctx->invWidth * scale.x;
    float x = spr->pos.x;
    x = x - g->offset.x * w;
    CVec2 glyphScale(w, scale.y);
    for (;;) {
        if (g->uv.x >= 0.0f) {
            if (n > 0x1f7)
                return n;
            c[3] = g->offset * glyphScale + CVec2(x, top);
            u[3] = g->uv;
            c[2] = c[3] + g->uvSize * glyphScale;
            u[2] = g->uv + g->uvSize;
            SetXY(c[1], c[3].x, c[2].y);
            SetXY(u[1], u[3].x, u[2].y);
            SetXY(c[4], c[2].x, c[3].y);
            SetXY(u[4], u[2].x, u[3].y);
            SkewX(c[1].x, c[1].y, bottom, slant);
            SkewX(c[2].x, c[2].y, bottom, slant);
            float &x3 = c[3].x;             // must be taken before the copy
            c[0] = c[1];
            SkewX(x3, c[3].y, bottom, slant);
            SkewX(c[4].x, c[4].y, bottom, slant);
            u[0] = u[1];
            c += 5;
            u += 5;
            n += 5;
        }
        text++;
        if (*text == 0)
            return n;
        if (n > 0x1fb)
            return n;
        c[0] = c[-1];
        u[0] = u[-1];
        c++;
        u++;
        n++;
        x = g->advance * w + x;
        g = ctx->font->Find(*text);
    }
}

// FUNCTION: 0x001c2080
void Draw2DTextA(CFeSpriteDef *spr, CFeTextCtx *ctx)
{
    int n = FeTextRectsA(spr, ctx);
    if (n > 0) {
        Set2DTexture(ctx->font->texture);
        CVec2 origin(0.0f, 0.0f);
        // FeTextRectsA lays out a triangle strip (5 points per glyph and 1 between two), so this is the strip 0x1C7710, not the
        // rectangle list 0x1C7430 of set B (call 0x1C20F5).
        Draw2DTexturedStrip(&spr->colour, &origin, g_2dCorners, n, g_2dUVs);
    }
}

// A shadowed text's part of the sprite: the shadow's offset (the sprite's textScale, in text sizes) is behind the text.
struct SFeShadowTextCtx { CFeTextCtx text; int pad; CVec2 offset; };

// FUNCTION: 0x001c2110
// Draw callback of a text with a drop shadow: the string in black at the shadow's offset, then in its own colour.
void Draw2DTextShadowA(CFeSpriteDef *spr, CFeTextCtx *ctx)
{
    int n = FeTextRectsA(spr, ctx);
    if (n > 0) {
        const CFont *font = ctx->font;
        const SFeShadowTextCtx *shadowCtx = (const SFeShadowTextCtx *)ctx;
        CVec4 shadow;
        shadow.x = 0.0f;
        shadow.y = 0.0f;
        shadow.z = 0.0f;
        shadow.w = spr->colour.w;
        DrawTexStrip(&shadow, spr->size * shadowCtx->offset, n, font->texture);
        DrawStripRef(&spr->colour, CVec2(0.0f, 0.0f), n);
    }
}

// FUNCTION: 0x001c2210 ?Draw2DTextOutlineA@@YAXPAUCFeSpriteDef@@PAUCFeTextCtx@@@Z
// Draw callback of a text with an outline: the string in black at four offsets, then in its own colour. The negated
// offsets must stay written out, and `origin` must be declared first and assigned after.
void Draw2DTextOutlineA(CFeSpriteDef *spr, CFeTextCtx *ctx)
{
    int n = FeTextRectsA(spr, ctx);
    if (n > 0) {
        const CFont *font = ctx->font;
        const CVec2 *scale = (const CVec2 *)((const float *)ctx + 4);
        CVec4 shadow;
        shadow.x = 0.0f;
        shadow.y = 0.0f;
        shadow.z = 0.0f;
        shadow.w = spr->colour.w;
        CVec2 origin;
        origin = *scale * spr->size;
        DrawTexStrip(&shadow, origin, n, font->texture);
        DrawStripRef(&shadow, Vec2(0.0f - origin.x, 0.0f - origin.y), n);
        origin.x = 0.0f - origin.x;
        DrawStripRef(&shadow, origin, n);
        DrawStripRef(&shadow, Vec2(0.0f - origin.x, 0.0f - origin.y), n);
        DrawStripRef(&spr->colour, CVec2(0.0f, 0.0f), n);
    }
}

// FUNCTION: 0x001c23e0
// Caption text with a shadow and an outline: the rectangles drawn four times in the style colour (around its
// offset), four times in black around the text, then once in the sprite colour.
void DrawFeCaptionText(CFeSpriteDef *spr, void *vctx)
{
    CFeCaptionCtx *ctx = (CFeCaptionCtx *)vctx;
    const CFeCaptionStyle *style = ctx->style;
    int n = FeTextRectsA(spr, (CFeTextCtx *)ctx);
    if (n > 0) {
        CVec2 size = spr->size * ctx->scale;
        CVec4 black;
        black.x = 0.0f;
        black.y = 0.0f;
        black.z = 0.0f;
        float a2 = spr->colour.w * spr->colour.w;
        black.w = a2;
        CVec2 outline = style->outline * size;
        CVec4 col = style->colour;
        CVec2 shadow = size * style->shadow;
        col.w = col.w * a2;
        Set2DTexture(ctx->font->texture);
        DrawStripRef(&col, Vec2(shadow.x + outline.x, shadow.y + outline.y), n);
        DrawStripRef(&col, Vec2(shadow.x - outline.x, shadow.y - outline.y), n);
        outline.x = 0.0f - outline.x;
        DrawStripRef(&col, Vec2(shadow.x + outline.x, shadow.y + outline.y), n);
        DrawStripRef(&col, Vec2(shadow.x - outline.x, shadow.y - outline.y), n);
        DrawStripRef(&black, outline, n);
        DrawStripRef(&black, Vec2(0.0f - outline.x, 0.0f - outline.y), n);
        outline.x = 0.0f - outline.x;
        DrawStripRef(&black, outline, n);
        DrawStripRef(&black, Vec2(0.0f - outline.x, 0.0f - outline.y), n);
        DrawStripRef(&spr->colour, CVec2(0.0f, 0.0f), n);
    }
}

// What DrawTextBox reads from the sprite's own data (+0x20 .. +0x37).
struct SFeTextBoxData
{
    CVec2                 invSize;      // +0x20 (1 / size)
    const unsigned short *text;         // +0x28
    const void           *params;       // +0x2C (CFeTextBoxParams)
    int                   flags;        // +0x30
    float                 maxWidth;     // +0x34 the width of the lines, in heights of the text (FeWrapLine)
};

// FUNCTION: 0x001c2790 ?SetupTextBox@CFeSpriteDef@@
// Lays `text` out in the box, `width` wide: counts the wrapped lines to get the box height, then fills in the sprite. The data
// from +0x20 to +0x37 must be written through one pointer and in this order.
void CFeSpriteDef::SetupTextBox(float width, const CVec2 *pos, const CVec2 *pivot, const CFeFade *fade,
                                const unsigned short *text, const void *params, int flags, int drawKind)
{
    const CFeTextBoxParams *p = (const CFeTextBoxParams *)params;
    float maxWidth = width / p->size;
    float boxH = 0.0f - p->lineGap;
    const unsigned short *cursor = text;
    const unsigned short *next;
    do {
        bool breakWords = (flags & 0x64) == 0x64;
        FeWrapLine(p->font, cursor, &cursor, maxWidth, &next, breakWords);
        if (cursor == next)
            break;
        boxH = (p->size + p->lineGap) + boxH;
        cursor = next;
    } while (*next != 0);
    CVec2 sz(width, boxH);
    SFeTextBoxData *data = (SFeTextBoxData *)&invSize;
    data->invSize = CVec2(1.0f, 1.0f) / sz;
    data->text = text;
    data->params = params;
    data->maxWidth = maxWidth;
    data->flags = flags;
    CVec2 org = *pos - *pivot * sz;
    PFN_FeSpriteDraw fn = g_2dTextBoxDraw[drawKind];
    this->pos = org;
    this->size = sz;
    colour = *(const CVec4 *)fade;
    draw = fn;
}

// ---- 0x001C2BC0 text box draw ---------------------------------------------------------------
struct CFeTextBoxCtx                    // = &sprite->invSize as SetupTextBox filled it
{
    CVec2                 invSize;      // +0x00
    const unsigned short *text;         // +0x08
    const CFeTextBoxParams *params;     // +0x0C
    int                   flags;        // +0x10
    float                 maxWidth;     // +0x14 of a line, in heights of the text
};
// The draw callbacks of the set-up functions. The table takes their addresses, so they keep the plain calling
// convention.
void Draw2DTextBoxA(CFeSpriteDef *spr, CFeTextBoxCtx *ctx);         // 0x1C2BC0
void Draw2DTextBoxShadowA(CFeSpriteDef *spr, CFeTextBoxCtx *ctx);   // 0x1C2D90
void Draw2DTextBoxOutlineA(CFeSpriteDef *spr, CFeTextBoxCtx *ctx);  // 0x1C3020
// g_2dTextDraw 0x3A7ADC, g_2dEllipsis 0x3A7B60 and g_2dTextDrawB 0x3A7B80 stand in basicsprites.cpp, celldraw.cpp and celltext.cpp, the files whose constants they lie among
extern const float g_2dTextAlign[4] = { 0.0f, 0.0f, 1.0f, 0.5f }; // 0x003A7B08
extern PFN_FeSpriteDraw const g_2dTextBoxDraw[] = {     // 0x003A7B18: text boxes by style (SetupTextBox)
    (PFN_FeSpriteDraw)Draw2DTextBoxA,
    (PFN_FeSpriteDraw)Draw2DTextBoxShadowA,
    (PFN_FeSpriteDraw)Draw2DTextBoxOutlineA,
};
extern const unsigned short g_2dEllipsis[];             // 0x003A7B60 (celldraw.cpp)
// 0x001C28E0, below: builds the rectangles of one line, returns their count.
int FeTextBoxRectsA(CFont *font, const CVec2 *scale2, float size, float maxWidth, CFeSpriteDef *spr,
                    const unsigned short **cursor, float align, int flags);

// FUNCTION: 0x001c28e0
// Builds the rectangles of one wrapped line of a text box (cursor advances to the next line). Returns their count; without a visible
// glyph -1 for a line that ends in a line break (the text goes on), else 0 (the callers stop).
int FeTextBoxRectsA(CFont *font, const CVec2 *scale2, float size, float maxWidth, CFeSpriteDef *spr,
                    const unsigned short **cursor, float align, int flags)
{
    CVec2 sc;
    CVec2 *corner = g_2dCorners;
    CVec2 *uv = g_2dUVs;
    int n = 0;
    CVec2 base = *scale2 * size;
    // The original keeps the line cursor in the (by then dead) flags slot: flags is address-taken.
    const unsigned short *&p = *(const unsigned short **)&flags;
    const unsigned short *next;
    float x = spr->pos.x;               // must be read before the FeWrapLine call
    CVec2 ts = font->texSize;           // must be copied first and then multiplied
    sc = CVec2(ts.x, ts.y) * base;      // must not be `ts * base`
    float lineW = FeWrapLine(font, *cursor, &p, maxWidth, &next, (flags & 0x64) == 0x64);
    x = (spr->size.x - base.x * lineW) * align + x;     // must stand before the return for an empty line
    *cursor = next;
    if (*p == 0)
        return 0;
    unsigned short c = *p;
    const CFontGlyph *g = font->Find(c);
    CVec2 pen;
    pen.x = x - g->offset.x * sc.x;
    pen.y = spr->pos.y;
    for (;;) {
        if (c == 0x0A || c == 0x0D) {
            if (++p == next)
                break;
            c = *p;
            g = font->Find(c);
            continue;
        }
        if (g->uv.x >= 0.0f) {
            CVec2 off = g->offset * sc;
            CVec2 tl = off + CVec2(pen.x, pen.y);
            *corner++ = tl;
            *uv++ = g->uv;
            CVec2 ext = g->uvSize * sc;
            *corner++ = tl + ext;
            *uv++ = g->uv + g->uvSize;
            n++;
        }
        if (++p == next)
            return n;       // only a line that ends in a line break turns 0 into -1
        c = *p;
        pen.x += g->advance * sc.x;
        g = font->Find(c);
    }
    if (n == 0)
        n = -1;
    return n;
}

// FUNCTION: 0x001c2bc0 ?Draw2DTextBoxA@@YAXPAUCFeSpriteDef@@PAUCFeTextBoxCtx@@@Z
// Draw callback of SetupTextBox (set A): draws the wrapped lines one after the other, only those from firstLine to firstLine +
// lastLine (lastLine -1: all, also those before firstLine). The order of the locals must stay, and ctx->params must be read again at every use.
void Draw2DTextBoxA(CFeSpriteDef *spr, CFeTextBoxCtx *ctx)
{
    bool over;                          // must stay a flag of its own
    int n;
    const unsigned short *text = ctx->text;
    CFont *font = ctx->params->font;
    float size = ctx->params->size;
    CVec2 scale2 = spr->size * ctx->invSize;
    C2DTexture *tex = font->texture;
    float align = g_2dTextAlign[ctx->flags & 3];
    float lineH = (ctx->params->lineGap + ctx->params->size) * scale2.y;
    float y = 0.0f;
    int line = 0;
    int first = ctx->params->firstLine;
    int last;
    if (ctx->params->lastLine == -1)
        last = -1;
    else
        last = ctx->params->lastLine + first;
    Set2DTexture(tex);
    while (*text != 0) {
        n = FeTextBoxRectsA(font, &scale2, size, ctx->maxWidth, spr, &text, align, ctx->flags);
        if (n == 0)
            break;
        if (last == -1 || (line >= first && line <= last)) {
            if (n != -1) {
                CVec2 origin(0.0f, y);
                Draw2DRects((const C2DColour *)&spr->colour, &origin, g_2dCorners, n, g_2dUVs);
            }
        }
        over = (last != -1) && (line > last);
        if (over)
            break;
        y += lineH;
        line++;
    }
}

// FUNCTION: 0x001c2d90
// Draw callback of SetupTextBox (set A) with a drop shadow: each wrapped line is drawn twice, first in
// black (own alpha) at the box offset, then in the sprite colour. Only the lines from firstLine to firstLine + lastLine; all lines
// when firstLine is -1, none when lastLine is -1 (probably a mistake: Draw2DTextBoxA draws all then).
void Draw2DTextBoxShadowA(CFeSpriteDef *spr, CFeTextBoxCtx *ctx)
{
    const unsigned short *text = ctx->text;
    const CFeTextBoxParams *p = ctx->params;
    CFont *font = ctx->params->font;                  // must stand before size, and tex after scale2
    float size = p->size;
    float lineH = p->lineGap + p->size;       // the sum must stand before the scale2 product
    CVec2 scale2 = spr->size * ctx->invSize;
    C2DTexture *tex = font->texture;
    lineH = lineH * scale2.y;
    float align = g_2dTextAlign[ctx->flags & 3];
    CVec2 off;
    // ONLY-MATCHING: scale2 * p->offset; the volatile read keeps scale2.x the left operand of the product.
    off = CVec2(*(MATCH_VOLATILE float *)&scale2.x * p->offset.x, scale2.y * p->offset.y);
    int firstLine = ctx->params->firstLine;
    bool toEnd = ctx->params->lastLine == -1;       // no line limit
    CVec4 shadow;
    shadow.x = 0.0f;
    shadow.y = 0.0f;
    shadow.z = 0.0f;
    shadow.w = spr->colour.w;
    float y = 0.0f;
    int line = 0;
    int first = firstLine;
    int last = toEnd ? -1 : ctx->params->lastLine + first;
    Set2DTexture(tex);
    while (*text != 0) {
        int n = FeTextBoxRectsA(font, &scale2, size, ctx->maxWidth, spr, &text, align, ctx->flags);
        if (n == 0)
            break;
        if (first == -1 || (line >= first && line <= last)) {
            if (n != -1) {
                CVec2 origin(0.0f, y);
                CVec2 shadowAt = off + origin;
                Draw2DRects((const C2DColour *)&shadow, &shadowAt, g_2dCorners, n, g_2dUVs);
                Draw2DRects((const C2DColour *)&spr->colour, &origin, g_2dCorners, n, g_2dUVs);
            }
        }
        y += lineH;
        line++;
    }
}

// FUNCTION: 0x001c3020
// The same with a four-way outline: black copies at (+x,+y), (-x,-y), (-x,+y), (+x,-y) of the scaled box
// offset, then the sprite colour; every wrapped line is drawn.
void Draw2DTextBoxOutlineA(CFeSpriteDef *spr, CFeTextBoxCtx *ctx)
{
    const unsigned short *text = ctx->text;
    CFont *font = ctx->params->font;            // the order font, size, scale2, tex, lineH, align must stay
    float size = ctx->params->size;
    CVec2 scale2;
    scale2 = spr->size * ctx->invSize;
    C2DTexture *tex = font->texture;
    float lineH = (ctx->params->lineGap + ctx->params->size) * scale2.y;
    float align = g_2dTextAlign[ctx->flags & 3];
    CVec2 off;
    off = CVec2(scale2.x * ctx->params->offset.x, scale2.y * ctx->params->offset.y);    // must be written per component
    CVec4 shadow;
    shadow.x = 0.0f;
    shadow.y = 0.0f;
    shadow.z = 0.0f;
    shadow.w = spr->colour.w;
    float y = 0.0f;
    Set2DTexture(tex);
    while (*text != 0) {
        int n = FeTextBoxRectsA(font, &scale2, size, ctx->maxWidth, spr, &text, align, ctx->flags);
        if (n == 0)
            break;
        if (n != -1) {
            CVec2 base(0.0f, y);
            for (int k = 2; k != 0; k--) {
                CVec2 o1 = off + base;
                Draw2DRects((const C2DColour *)&shadow, &o1, g_2dCorners, n, g_2dUVs);
                CVec2 o2 = base - off;
                Draw2DRects((const C2DColour *)&shadow, &o2, g_2dCorners, n, g_2dUVs);
                off.x = -off.x;
            }
            Draw2DRects((const C2DColour *)&spr->colour, &base, g_2dCorners, n, g_2dUVs);
        }
        y += lineH;
    }
}

void FeDrawAnchoredRect(CFeSpriteDef *spr, void *ctx);      // 0x1C35B0 (draw callback, address taken)
void MeasureSpriteGrid(CFeSpriteDef *spr);                // 0x1C4A60 (sprite=ESI)

// FUNCTION: 0x001c32c0
// Sets the sprite up as the grid `data` (SFeGridLayout) at anchor - pivot * size.
void CFeSpriteDef::SetupAnchoredRect(const void *data, const CVec2 *anchor, const CVec4 *colour, const CVec2 *pivot, const CVec2 *size)
{
    source = data;
    sourceArg = *(int *)&nodeBytes[0];
    invSize = *anchor;
    *(CVec2 *)&drawData = *pivot;       // must be one CVec2 copy
    CVec2 off = *pivot * *size;
    pos = *anchor - off;
    this->size = *size;
    this->colour = *colour;
    draw = FeDrawAnchoredRect;
    MeasureSpriteGrid(this);
}

// One row or column: the gap in front of it (a) and its size (b); their sum leads to the next one. As SFeGridMetric below.
struct CFeTextMetric { float a, b, c; };
// The grid of an anchored-rect sprite (kept at CFeSpriteDef +0x30), the same record as SFeGridLayout below; not a text.
struct CFeTextLayout
{
    char           pad0[8];
    int            lines;               // +0x08 the rows
    int            cols;                // +0x0C
    CFeTextMetric *rows;                // +0x10
    CFeTextMetric *colv;                // +0x14
};

// FUNCTION: 0x001c3380
// The top left corner of row `index` of a grid sprite.
CVec2 * __stdcall FeTextCharPos(CFeSpriteDef *text, CVec2 *out, int index)
{
    CONV_STACK(text);       // must stay: 0xED6C0, which calls this, depends on it
    CFeSpriteDef *text_0 = text;
    CFeTextLayout *lay = *(CFeTextLayout * *)& text_0->textScale;
    if (!lay) {
        out->x = 0.0f;
        out->y = 0.0f;
        return out;
    } else if (!lay || index < 0 || index > lay->lines) {
        out->x = 0.0f;
        out->y = 0.0f;
        return out;
    }
    CVec2 r = text_0->pos;
    float y = r.y;
    {
        int i = 0;
        while (i < index) {
            y = ((CFeTextLayout *)* (CFeTextLayout * *)& text_0->textScale)->rows[i].b + y + ((CFeTextLayout *)* (CFeTextLayout * *)& text_0->textScale)->rows[i].a;
            i++;
        }
    }
    r.x = lay->colv[0].a + r.x;
    r.y = lay->rows[index].a + y;
    *out = r;
    return out;
}

// FUNCTION: 0x001c34a0
// The size of row `index` of a grid sprite: its height and the width of all columns.
CVec2 * __stdcall FeTextCharSize(CFeSpriteDef *text, CVec2 *out, int index)
{
    CONV_STACK(text);       // as in FeTextCharPos
    CFeTextLayout *lay = *(CFeTextLayout **)&text->textScale;
    if (!lay || index < 0 || index > lay->lines) {
        out->x = 0.0f;
        out->y = 0.0f;
        return out;
    }
    CFeTextMetric *rows = lay->rows;
    CFeTextMetric *cv = lay->colv;
    CVec2 r;
    r.y = rows[index].b;
    r.x = cv[0].b;
    int n = lay->cols;
    for (int i = 1; i < n; i++) {
        r.x += cv[i].a;
        r.x += cv[i].b;
    }
    *out = r;
    return out;
}


// A laid-out grid of cells (the data of an anchored-rect sprite, CFeSpriteDef +0x30; draw callback 0x1C35B0): the tables of the
// menus and of the results. A cell draws itself: a text, a number, a picture.
struct SFeGridCell
{
    void (*draw)(CVec2 *pos, CVec2 *size, int arg, void *view, int cellArg);   // +0x00 (0 = empty cell)
    int   m04;
    int   cellArg;                      // +0x08
};
// A row or a column: the space in front of it and its size.
struct SFeGridMetric { float offset, extent, c; };
// The whole table: the rows, the columns and the cells, row by row. The screens have theirs as fixed data.
struct SFeGridLayout
{
    char           pad0[8];
    int            rows;                // +0x08
    int            cols;                // +0x0C
    SFeGridMetric *rowv;                // +0x10
    SFeGridMetric *colv;                // +0x14
    SFeGridCell   *cells;               // +0x18 (rows * cols)
    int            arg;                 // +0x1C
};
// What the draw callback is given: which table to draw, and where.
struct SFeGrid
{
    char           pad0[0x10];
    SFeGridLayout *layout;              // +0x10
    CFeIconXform  *view;                // +0x14 how places on the screen are turned into places in the table
};

// FUNCTION: 0x001c35b0 FeDrawAnchoredRect
// Draw callback of SetupAnchoredRect: walks the grid and calls each cell's draw function with its position
// and size. `spr` is really the CVec2 position, `ctx` the grid.
void FeDrawAnchoredRect(CFeSpriteDef *spr, void *ctx)
{
    const CVec2 *p = (const CVec2 *)spr;
    SFeGrid *g = (SFeGrid *)ctx;
    CVec2 pos, start;
    pos = start = (*p - g->view->offset) / g->view->scale;
    int rows = g->layout->rows;
    int cols = g->layout->cols;
    for (int r = 0; r < rows; r++) {
        pos.x = start.x;
        pos.y = g->layout->rowv[r].offset + pos.y;
        for (int c = 0; c < cols; c++) {
            const SFeGridLayout *lay = g->layout;
            int col = c;
            pos.x = lay->colv[col].offset + pos.x;
            CVec2 size;
            size.x = lay->colv[col].extent;
            size.y = lay->rowv[r].extent;
            if (lay->cells[r * cols + c].draw)
                g->layout->cells[r * cols + c].draw(&pos, &size, g->layout->arg, g->view, g->layout->cells[r * cols + c].cellArg);
            pos.x = g->layout->colv[c].extent + pos.x;
        }
        pos.y = g->layout->rowv[r].extent + pos.y;
    }
}

void Draw2DTextB(CFeSpriteDef *spr, CFeTextCtx *ctx);

// FUNCTION: 0x001c3750
// Draws a styled cell's text transformed by xf like DrawFeCellTextXformA (0x1C3DB0), after fitting it to the
// width limit->x (set B: draw callbacks 0x1C51A0 / 0x1C5500): the cell's string is copied into buf and cut back (with an
// ellipsis) until it fits, but one character always stays; the cell's height is the glyph width scale. buf may be null: then the
// cell's own string is used unchanged. The origin is pos + limit * cell pivot.
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell)
{
    CVec4 white;
    white.x = 1.0f;
    white.y = 1.0f;
    white.z = 1.0f;
    white.w = 1.0f;
    if (*cell->text == 0)
        return;
    const unsigned short *text;
    if (buf) {
        WStrCopy(buf, cell->text);
        CFont *font = cell->font;
        text = buf;
        float textWidth = HudFontTextWidth(font, buf);
        float w = textWidth * cell->height;
        if (limit->x < w) {
            float dots = HudFontTextWidth(font, g_2dEllipsis) * cell->height;
            int n = WStrLen(buf);
            w = HudFontTextWidth(cell->font, buf) * cell->height;
            while ((1 < n) && dots + w > limit->x) {
                buf[--n] = 0;
                w = HudFontTextWidth(cell->font, buf) * cell->height;
            }
            WStrCat(buf, g_2dEllipsis);
        }
    } else {
        text = cell->text;
    }
    CVec2 off = *limit * cell->pivot;
    CVec2 at = *pos + off;
    const CVec2 *pivot = &cell->pivot;
    CFeSpriteDef spr;
    switch (cell->style) {
    case CELLSTYLE_PLAIN:
        spr.SetupFontText(cell->height, cell->font, &at, pivot, &cell->colour, text, (PFN_FeSpriteDraw)Draw2DTextB);
        break;
    case CELLSTYLE_SHADOW:
    case CELLSTYLE_OUTLINE:
        spr.SetupStyledTextB(0.0f, 0.0f, cell->height, &at, pivot, text, &cell->scale, cell->style, &cell->colour, cell->font);
        break;
    case CELLSTYLE_CAPTION:
        spr.SetupCaptionTextB(0.0f, 0.0f, cell->height, text, &at, pivot, &cell->colour, cell->font, (int)cell);
        break;
    }
    SFeIconRect out;
    out.pos = spr.pos;
    out.size = spr.size;
    out.colour = spr.colour;
    CVec2 scaled;                       // must be declared first and assigned after
    scaled = xf->scale * out.pos;
    out.pos = xf->offset + scaled;
    out.size = xf->scale * out.size;
    CVec4 tint = out.colour * xf->tint;
    out.colour = Vec4Min(tint, white);
    ((void (*)(SFeIconRect *, void *))spr.draw)(&out, &spr.invSize);
}

// FUNCTION: 0x001c3a80
// Draws a styled cell's text transformed by xf like DrawFeCellTextXformA (0x1C3DB0), after fitting it to the
// width limit->x (set A: draw callbacks 0x1C2080 / 0x1C2210): the cell's string is copied into buf and cut back (with an
// ellipsis) until it fits, the cell's height being the glyph width scale. buf may be null: then the cell's own
// string is used unchanged. The origin is pos + limit * cell pivot.
void DrawFeCellFitA(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell)
{
    CVec4 white;
    white.x = 1.0f;
    white.y = 1.0f;
    white.z = 1.0f;
    white.w = 1.0f;
    if (*cell->text == 0)
        return;
    const unsigned short *text;
    if (buf) {
        WStrCopy(buf, cell->text);
        CFont *font = cell->font;
        text = buf;
        float textWidth = HudFontTextWidth(font, buf);
        float w = textWidth * cell->height;
        if (limit->x < w) {
            float dots = HudFontTextWidth(font, g_2dEllipsis) * cell->height;
            int n = WStrLen(buf);
            w = HudFontTextWidth(cell->font, buf) * cell->height;
            while ((0 < n) && dots + w > limit->x) {
                buf[--n] = 0;
                w = HudFontTextWidth(cell->font, buf) * cell->height;
            }
            WStrCat(buf, g_2dEllipsis);
        }
    } else {
        text = cell->text;
    }
    CVec2 off = *limit * cell->pivot;
    CVec2 at = *pos + off;
    const CVec2 *pivot = &cell->pivot;
    CFeSpriteDef spr;
    switch (cell->style) {
    case CELLSTYLE_PLAIN:
        spr.SetupFontText(cell->height, cell->font, &at, pivot, &cell->colour, text, (PFN_FeSpriteDraw)Draw2DTextA);
        break;
    case CELLSTYLE_SHADOW:
    case CELLSTYLE_OUTLINE:
        spr.SetupStyledText(0.0f, 0.0f, cell->height, text, &at, pivot, &cell->scale, cell->style, &cell->colour, cell->font);
        break;
    case CELLSTYLE_CAPTION:
        spr.SetupCaptionText(0.0f, 0.0f, cell->height, text, &at, pivot, &cell->colour, cell->font, (int)cell);
        break;
    }
    SFeIconRect out;
    out.pos = spr.pos;
    out.size = spr.size;
    out.colour = spr.colour;
    CVec2 scaled;                       // must be declared first and assigned after
    scaled = xf->scale * out.pos;
    out.pos = xf->offset + scaled;
    out.size = xf->scale * out.size;
    CVec4 tint = out.colour * xf->tint;
    out.colour = Vec4Min(tint, white);
    ((void (*)(SFeIconRect *, void *))spr.draw)(&out, &spr.invSize);
}

// FUNCTION: 0x001c3db0
// Draws a styled cell's string (set A) at pos + offset * cell pivot, transformed by xf like DrawFeIcon:
// the sprite is set up in place (as FeGetCellTextSizeA does), then scaled, offset and tinted (clamped to
// white) and drawn through its own callback. The third argument is unused.
void DrawFeCellTextXformA(const CVec2 *pos, const CVec2 *offset, int unused, const CFeIconXform *xf, CFeStyledCell *cell)
{
    CVec4 white;
    white.x = 1.0f;
    white.y = 1.0f;
    white.z = 1.0f;
    white.w = 1.0f;
    if (*cell->text == 0)
        return;
    CFeSpriteDef spr;
    const CVec2 *pivot = &cell->pivot;
    CVec2 off = *offset * *pivot;
    CVec2 at = *pos + off;
    switch (cell->style) {
    case CELLSTYLE_PLAIN:
        spr.SetupFontText(cell->height, cell->font, &at, pivot, &cell->colour, cell->text, (PFN_FeSpriteDraw)Draw2DTextA);
        break;
    case CELLSTYLE_SHADOW:
    case CELLSTYLE_OUTLINE:
        spr.SetupStyledText(0.0f, 0.0f, cell->height, cell->text, &at, pivot, &cell->scale, cell->style, &cell->colour, cell->font);
        break;
    case CELLSTYLE_CAPTION:
        spr.SetupCaptionText(0.0f, 0.0f, cell->height, cell->text, &at, pivot, &cell->colour, cell->font, (int)cell);
        break;
    }
    SFeIconRect out;
    out.pos = spr.pos;
    out.size = spr.size;
    out.colour = spr.colour;
    CVec2 scaled;                       // must be declared first and assigned after
    scaled = xf->scale * out.pos;
    out.pos = xf->offset + scaled;
    out.size = out.size * xf->scale;
    CVec4 tint = out.colour * xf->tint;
    out.colour = Vec4Min(tint, white);
    ((void (*)(SFeIconRect *, void *))spr.draw)(&out, &spr.invSize);
}

// FUNCTION: 0x001c4030
// Draws a cell's text transformed by xf like DrawFeCellTextXformA, after fitting it to the width limit->x:
// the cell's string is copied into buf and cut back (with an ellipsis) until it fits. buf may be null:
// then the cell's own string is used unchanged. The origin is pos + limit * cell pivot.
void DrawFeCellTextFit(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeTextCell *cell)
{
    CVec4 white;
    white.x = 1.0f;
    white.y = 1.0f;
    white.z = 1.0f;
    white.w = 1.0f;
    if (*cell->text == 0)
        return;
    const unsigned short *text;
    if (buf) {
        // cell->params must be read again after every call and store.
        WStrCopy(buf, cell->text);
        text = buf;
        CFont *font = cell->params->font;
        float w = HudFontTextWidth(font, buf) * cell->params->size;
        if (w > limit->x) {             // w must stand before the test
            const unsigned short *ellipsis = g_2dEllipsis;  // .rdata 0x3A7B60
            float dots = HudFontTextWidth(font, ellipsis) * cell->params->size;
            int n = WStrLen(buf);
            w = HudFontTextWidth(font, buf) * cell->params->size;
            while ((0 < n) && dots + w > limit->x) {
                buf[--n] = 0;
                w = HudFontTextWidth(cell->params->font, buf)
                  * cell->params->size;
            }
            WStrCat(buf, ellipsis);
        }
    } else {
        text = cell->text;
    }
    CVec2 off;                          // must be declared first and assigned after
    off = *limit * cell->pivot;
    CVec2 at = *pos + off;
    float boxWidth = (cell->width == -1.0f) ? cell->right - pos->x : cell->width;
    CFeSpriteDef spr;
    spr.SetupTextBox(boxWidth, &at, &cell->pivot, (const CFeFade *)cell, text, cell->params, cell->flags, cell->drawKind);
    SFeIconRect out;
    out.pos = spr.pos;
    out.size = spr.size;
    out.colour = spr.colour;
    CVec2 scaled = xf->scale * out.pos;
    out.pos = xf->offset + scaled;
    out.size = out.size * xf->scale;
    CVec4 tint = out.colour * xf->tint;
    out.colour = Vec4Min(tint, white);
    ((void (*)(SFeIconRect *, void *))spr.draw)(&out, &spr.invSize);
}

// ---- 0x001C4320 icon draw --------------------------------------------------------------------------
// FUNCTION: 0x001c4320
// Draws one icon: the image sprite is placed at pos + size * pivot, then drawn transformed by
// b (scaled, offset, tinted and clamped to white) through its own draw callback.
// The declaration (fedraw.h) keeps `b` an int and `row` the row view; both are the icon's data here.
void DrawFeIcon(CVec2 *pos, const CVec2 *size, int a, int b, CFeIconRow *row)
{
    const CFeIconXform *xf = (const CFeIconXform *)b;
    const CFeIconData *icon = (const CFeIconData *)row;
    CVec4 white;
    CVec2 off;          // must stay, though only assigned and never read
    white.x = 1.0f;
    white.y = 1.0f;
    white.z = 1.0f;
    white.w = 1.0f;
    CFeSprite spr;
    {
        CVec2 at;       // must have a block of its own, up to SetImage
        {
            off = *size * icon->pivot;
            at = *pos + *size * icon->pivot;
        }
        spr.SetImage(&at, &icon->pivot, &icon->size, &icon->colour, icon->texture, &icon->uv0, &icon->uv1, 0);
    }
    SFeIconRect out;
    out.pos = spr.pos;
    out.size = spr.size;
    out.colour = spr.colour;
    {
        CVec2 scaled = out.pos * xf->scale;
        out.pos = scaled + xf->offset;
    }
    out.size = out.size * xf->scale;
    out.colour = Vec4Min(out.colour * xf->tint, white);
    ((void (*)(SFeIconRect *, void *))spr.draw)(&out, spr.context);
}

// FUNCTION: 0x001c4510
// Draws a plain coloured box placed at pos + size * pivot (minus box size * pivot), transformed by xf like
// DrawFeIcon; the sprite fields are written directly. ONLY-MATCHING forms: `box`, `tmp1` and the repeated sum.
void DrawFeIconAnchored(const CFeIconXform *xf, const CFeImageBox *icon, const CVec2 *pos, const CVec2 *size)
{
    const CVec2 *tmp0 = pos;
    CONV_STACK(tmp0);
    CONV_STACK(size);
    CFeSprite spr;
    CVec4 white;
    white.x = 1.0f;
    white.y = 1.0f;
    white.z = 1.0f;
    white.w = 1.0f;
    CVec2 off;
    off = *size * icon->pivot;
    CVec2 at;
    const CFeImageBox *box = icon;
    CVec2 tmp1 = off;
    at = *pos + tmp1;
    at = *pos + tmp1;                   // repeated on purpose, must stay
    spr.pos = at - (icon->size * icon->pivot);
    spr.size = box->size;
    spr.colour = icon->colour;
    spr.draw = Draw2DSprite;
    SFeIconRect out;
    out.pos = spr.pos;
    out.size = spr.size;
    out.colour = spr.colour;
    CVec2 scaled = xf->scale * out.pos;
    out.pos = scaled + xf->offset;
    out.size = xf->scale * out.size;
    CVec4 tint;
    tint = xf->tint;
    tint = out.colour * tint;
    out.colour = Vec4Min(tint, white);
    ((void(*)(SFeIconRect *, void *)) spr.draw)(&out, spr.context);
}
void Draw2DTextB(CFeSpriteDef *spr, CFeTextCtx *ctx);

// FUNCTION: 0x001c4750
// Lays a styled cell's string out (set B: draw callbacks 0x1C51A0 / 0x1C5500) and returns the size it took.
void FeGetCellTextSize(CVec2 *out, int unused, CFeStyledCell *cell)
{
    CVec2 anchor(0.0f, 0.0f);
    CVec2 pivot(0.0f, 0.0f);
    const unsigned short *text = cell->text;
    if (*text == 0) {
        *out = CVec2(0.0f, 0.0f);
        return;
    }
    CFeSpriteDef spr;
    const float zero = 0.0f;
    switch (cell->style) {
    case CELLSTYLE_PLAIN:
        spr.SetupFontText(cell->height, cell->font, &anchor, &pivot, &cell->colour, text, (PFN_FeSpriteDraw)Draw2DTextB);
        break;
    case CELLSTYLE_SHADOW:
    case CELLSTYLE_OUTLINE:
        spr.SetupStyledTextB(0.0f, 0.0f, cell->height, &anchor, &pivot, text, &cell->scale, cell->style, &cell->colour, cell->font);
        break;
    case CELLSTYLE_CAPTION:
        spr.SetupCaptionTextB(zero, zero, cell->height, text, &anchor, &pivot, &cell->colour, cell->font, (int)cell);
        break;
    }
    *out = spr.size;
}

// FUNCTION: 0x001c4850
// The same for set A (draw callbacks 0x1C2080 / 0x1C23E0); reached through the cell's callback table.
void FeGetCellTextSizeA(CVec2 *out, int unused, CFeStyledCell *cell)
{
    CVec2 anchor(0.0f, 0.0f);
    CVec2 pivot(0.0f, 0.0f);
    if (*cell->text == 0) {
        *out = CVec2(0.0f, 0.0f);
        return;
    }
    CFeSpriteDef spr;
    switch (cell->style) {
    case CELLSTYLE_PLAIN:
        spr.SetupFontText(cell->height, cell->font, &anchor, &pivot, &cell->colour, cell->text, (PFN_FeSpriteDraw)Draw2DTextA);
        break;
    case CELLSTYLE_SHADOW:
    case CELLSTYLE_OUTLINE:
        spr.SetupStyledText(0.0f, 0.0f, cell->height, cell->text, &anchor, &pivot, &cell->scale, cell->style, &cell->colour, cell->font);
        break;
    case CELLSTYLE_CAPTION:
        spr.SetupCaptionText(0.0f, 0.0f, cell->height, cell->text, &anchor, &pivot, &cell->colour, cell->font, (int)cell);
        break;
    }
    *out = spr.size;
}

// FUNCTION: 0x001c4950
// Cell text: lays the cell's string out as a text box and returns the size it took.
void FeTextCellSize(CVec2 *out, int unused, CFeTextCell *cell)
{
    CVec2 pos(0.0f, 0.0f);
    CVec2 pivot(0.0f, 0.0f);
    const unsigned short *text = cell->text;
    if (*text == 0) {
        *out = CVec2(0.0f, 0.0f);
        return;
    }
    float boxWidth = (cell->width == -1.0f) ? cell->right : cell->width;
    CFeSpriteDef spr;
    spr.SetupTextBox(boxWidth, &pos, &pivot, (const CFeFade *)cell, text, cell->params, cell->flags, cell->drawKind);
    *out = spr.size;
}

// Draws nothing: gives the size of a cell with a picture (the measure callback).
// FUNCTION: 0x001c4a00
void FeGetIconSize(CVec2 *out, int unused, CFeIconData *data)
{
    CFeSprite spr;
    CVec2 pos(0.0f, 0.0f);
    spr.SetImage(&pos, &data->pivot, &data->size, &data->colour, data->texture, &data->uv0,
                 &data->uv1, 0);
    *out = spr.size;
}

// The same table as the measure pass sees it, which works out the sizes before anything is drawn. A row or column: `flexible`
// ones get the size of their largest cell.
struct SFeMeasureMetric { float offset, extent; bool flexible; };
// A cell, which says itself how large it is.
struct SFeMeasureCell
{
    void *draw;                                            // +0x00
    void (*measure)(CVec2 *out, int arg, int cellArg);     // +0x04 (cdecl)
    int   cellArg;                                         // +0x08
};
// The grid of an anchored-rect sprite (CFeSpriteDef +0x30; SFeGridLayout with its
// first cell dword a draw callback (+0x00) and the measure callback (+0x04)).
struct SFeMeasureGrid
{
    float             maxW, maxH;                          // +0x00 (maxW -1 = neither is looked at)
    int               rows, cols;                          // +0x08
    SFeMeasureMetric *rowv;                                // +0x10
    SFeMeasureMetric *colv;                                // +0x14
    SFeMeasureCell   *cells;                               // +0x18
};
#define FE_GRID(s) (*(SFeMeasureGrid **)&(s)->source)

// FUNCTION: 0x001c4a60
// Lays out the cells' sizes: every flexible row/column takes the largest cell it holds, the totals are
// clamped to the grid's maximum (the last row/column gives way) and the sprite's size and position follow.
// The grid pointer must be reached both through the reference and through the field itself: the game reads it again.
void MeasureSpriteGrid(CFeSpriteDef *spr)
{
    int r, c;
    SFeMeasureGrid *&grid = FE_GRID(spr);
    int rows = grid->rows;
    int cols = grid->cols;
    for (r = 0; r < rows; r++) {
        if (grid->rowv[r].flexible)
            grid->rowv[r].extent = 0.0f;
    }
    for (c = 0; c < cols; c++) {
        if (grid->colv[c].flexible)
            grid->colv[c].extent = 0.0f;
    }
    for (r = 0; r < rows; r++) {
        for (c = 0; c < cols; c++) {
            if (FE_GRID(spr)->cells[r * cols + c].measure) {
                CVec2 size;
                grid->cells[r * cols + c].measure(&size, spr->sourceArg, grid->cells[r * cols + c].cellArg);
                if (grid->rowv[r].flexible)
                    grid->rowv[r].extent = MaxF(grid->rowv[r].extent, size.y);
                if (grid->colv[c].flexible)
                    grid->colv[c].extent = MaxF(grid->colv[c].extent, size.x);
            }
        }
    }
    CVec2 total(0.0f, 0.0f);
    for (r = 0; r < rows; r++)
        total.y = total.y + grid->rowv[r].extent + grid->rowv[r].offset;
    for (c = 0; c < cols; c++)
        total.x += grid->colv[c].extent + grid->colv[c].offset;
    if (grid->maxW != -1.0f) {
        if (total.x > grid->maxW) {
            FE_GRID(spr)->colv[cols - 1].extent -= total.x - FE_GRID(spr)->maxW;
            total.x = FE_GRID(spr)->maxW;
        }
        if (total.y > grid->maxH) {
            FE_GRID(spr)->rowv[rows - 1].extent -= total.y - FE_GRID(spr)->maxH;
            total.y = FE_GRID(spr)->maxH;
        }
    }
    spr->size = total;
    spr->pos = spr->invSize - *(CVec2 *)&spr->drawData * total;
}

// FUNCTION: 0x001c4ee0
void CFeSpriteDef::SetupStyledTextB(float u0, float u1, float height, const CVec2 *anchor, const CVec2 *pivot, const unsigned short *text, const CVec2 *scale, int style, const CVec4 *colour, CFont *font)
{
    SetupFontText(height, font, anchor, pivot, colour, text, g_2dTextDrawB[style]);
    CVec2 ts(scale->x / size.x, scale->y / size.y);
    textScale = *(CFeTextScale *)&ts;
}

// FUNCTION: 0x001c4f40
void CFeSpriteDef::SetupCaptionTextB(float u0, float u1, float height, const unsigned short *text, const CVec2 *anchor,
                                     const CVec2 *pivot, const CVec4 *colour, CFont *font,
                                     int extra)
{
    SetupFontText(height, font, anchor, pivot, colour, text, DrawFeCaptionTextB);
    CVec2 ts(1.0f / size.x, 1.0f / size.y);
    textScale = *(CFeTextScale *)&ts;
    *(int *)&drawParam = extra;
}

// ---- 0x001C4FA0 text rectangles (set B) ----------------------------------------------------------
// CFont::Find with the character as an int.
static __forceinline const CFontGlyph *FeFindGlyphInt(const CFont *font, int c)
{
    const CFontGlyph *g = font->buckets[c & 0x7F];
    while (g->code != (unsigned short)c && g != font->last)
        g++;
    return g;
}
// FUNCTION: 0x001c4fa0
// Lays the string out glyph by glyph from the sprite's top-left, writing one rectangle (two
// corners, two UVs) per visible glyph into g_2dCorners / g_2dUVs; returns the rectangle count.
int FeTextRectsB(CFeSpriteDef *spr, CFeTextCtx *ctx)
{
    CONV_STACK(spr);
    CONV_STACK(ctx);
    const unsigned short *text = ctx->text;
    CFont *font = ctx->font;
    unsigned short c = *text;
    const CFontGlyph *g = font->Find(c);
    CVec2 *corner = g_2dCorners;        // these three must stand right after the first lookup
    CVec2 *uv = g_2dUVs;
    int n = 0;
    CVec2 ts;
    ts = font->texSize;
    CVec2 scale;
    scale = spr->size * ts;
    float w = ctx->invWidth * scale.x;
    float x = spr->pos.x - g->offset.x * w;
    float y = spr->pos.y;
    for (;;) {
        if (g->uv.x >= 0.0f) {
            CVec2 tl = g->offset * CVec2(w, scale.y) + CVec2(x, y);
            *corner++ = tl;
            *uv++ = g->uv;
            CVec2 ext = g->uvSize * CVec2(w, scale.y);
            *corner++ = tl + ext;
            *uv++ = g->uv + g->uvSize;
            n++;
        }
        text++;
        c = *text;
        if (c == 0)
            return n;
        x = g->advance * w + x;
        g = ctx->font->Find(c);
    }
}

// FUNCTION: 0x001c51a0
void Draw2DTextB(CFeSpriteDef *spr, CFeTextCtx *ctx)
{
    int n = FeTextRectsB(spr, ctx);
    if (n > 0) {
        Set2DTexture(ctx->font->texture);
        CVec2 origin(0.0f, 0.0f);
        Draw2DRects((const C2DColour *)&spr->colour, &origin, g_2dCorners, n, g_2dUVs);
    }
}

// FUNCTION: 0x001c5230
// Text sprite with a drop shadow: the rectangles first in black (own alpha) at the scaled offset,
// then in the sprite colour. `font` must be read at the top of the block.
void Draw2DTextShadowB(CFeSpriteDef *spr, CFeTextCtx *ctx)
{
    int n = FeTextRectsB(spr, ctx);
    if (n > 0) {
        const CFont *font = ctx->font;
        const SFeShadowTextCtx *shadowCtx = (const SFeShadowTextCtx *)ctx;
        CVec4 shadow;
        shadow.x = 0.0f;
        shadow.y = 0.0f;
        shadow.z = 0.0f;
        shadow.w = spr->colour.w;
        DrawTexRects(&shadow, spr->size * shadowCtx->offset, n, font->texture);
        DrawRectsRef(&spr->colour, CVec2(0.0f, 0.0f), n);
    }
}

// FUNCTION: 0x001c5330 ?Draw2DTextOutlineB@@YAXPAUCHudSprite@@PAX@Z
// Text sprite with a four-way outline: the rectangles in black (own alpha) at (+x,+y), (-x,-y),
// (-x,+y), (+x,-y) of the scaled offset, then in the sprite colour. Reached through 0x3A7B88. The negated offsets
// must stay written out.
void Draw2DTextOutlineB(CHudSprite *hudSpr, void *hudCtx)
{
    CFeSpriteDef *spr = (CFeSpriteDef *)hudSpr;
    CFeTextCtx   *ctx = (CFeTextCtx *)hudCtx;
    int n = FeTextRectsB(spr, ctx);
    if (n > 0) {
        const CFont *font = ctx->font;
        const CVec2 *scale = (const CVec2 *)((const float *)ctx + 4);
        CVec4 shadow;
        shadow.x = 0.0f;
        shadow.y = 0.0f;
        shadow.z = 0.0f;
        shadow.w = spr->colour.w;
        CVec2 origin = *scale * spr->size;
        DrawTexRects(&shadow, origin, n, font->texture);
        DrawRectsRef(&shadow, Vec2(0.0f - origin.x, 0.0f - origin.y), n);
        origin.x = 0.0f - origin.x;
        DrawRectsRef(&shadow, origin, n);
        DrawRectsRef(&shadow, Vec2(0.0f - origin.x, 0.0f - origin.y), n);
        DrawRectsRef(&spr->colour, CVec2(0.0f, 0.0f), n);
    }
}

// FUNCTION: 0x001c5500
// Set B of DrawFeCaptionText (0x1C23E0): the same outlined caption through the rectangle list. The game
// runs the eight ring draws as two 2-pass loops (outline.x is negated each pass). The scaled size must be built with
// Vec2, not with the CVec2 product.
void DrawFeCaptionTextB(CFeSpriteDef *spr, void *vctx)
{
    CFeCaptionCtx *ctx = (CFeCaptionCtx *)vctx;
    const CFeCaptionStyle *style = ctx->style;
    CVec2 size = Vec2(spr->size.x * ctx->scale.x, spr->size.y * ctx->scale.y);
    CVec4 black;
    black.x = 0.0f;
    black.y = 0.0f;
    black.z = 0.0f;
    CVec2 shadow;
    shadow = size * style->shadow;
    CVec2 outline = size * style->outline;
    float a2 = spr->colour.w * spr->colour.w;
    black.w = a2;
    CVec4 col = style->colour;
    int n = FeTextRectsB(spr, (CFeTextCtx *)ctx);
    if (n > 0) {
        col.w *= a2;
        const CFont *font = ctx->font;
        Set2DTexture(font->texture);
        for (int i = 0; i < 2; i++) {
            DrawRectsRef(&col, Vec2(shadow.x + outline.x, shadow.y + outline.y), n);
            DrawRectsRef(&col, Vec2(shadow.x - outline.x, shadow.y - outline.y), n);
            outline.x = 0.0f - outline.x;
        }
        float ny = 0.0f - outline.y;
        for (int i = 0; i < 2; i++) {
            DrawRectsRef(&black, outline, n);
            float nx = 0.0f - outline.x;
            DrawRectsRef(&black, Vec2(nx, ny), n);
            outline.x = nx;
        }
        DrawRectsRef(&spr->colour, CVec2(0.0f, 0.0f), n);
    }
}

// ==== data this file owns (values and order from the XBE) ====
CVec2 g_2dZero(0.0f, 0.0f);                              // 0x004A42C0
// ==== end of data ====
