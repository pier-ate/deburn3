// Stand-ins shared by the HUD widget drivers (included by harness/hud/<tu>.standins.cpp).
// They are definitions of functions owned by other TUs, written so that LTCG gives them the same
// register conventions as the originals. Each notes the original convention.
#include <xmmintrin.h>

#include "hud/hudwidget.h"
#include "common/conv.h"
#include "render/graphicsmgr.h"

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

// h7d: a driver that links the real batch2d.cpp (harness/hud/<tu>.r2d6.cpp) defines HUD_REAL_RENDER2D006 first, and
// this header then leaves out Alloc / Free / Flush2D / Set2DMode.
#ifndef HUD_REAL_RENDER2D006
CFeSpriteDef *CFeSpritePool::Alloc(int parentId, int pool)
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
void CFeSpritePool::Free(int pool, void *mem)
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
#endif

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
    CFontGlyphs *font = (CFontGlyphs *)g_graphicsManager.m_font;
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
// esc425: a unit that needs the game's convention (this + 7 on the stack, text=EAX, pivot=ECX, ret 0x20)
// defines HUD_SETTEXT_OWN and its own stand-in (takedowns.standins.cpp).
#ifndef HUD_SETTEXT_OWN
void CFeSprite::SetText(const CVec2 *pos, const CVec2 *pivot, const CVec4 *colour, const CVec4 *colour2, float height, float scale, const wchar_t *text, unsigned char flags, float maxWidth)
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

void HudDrawText(CHudSprite *spr, void *ctx) { spr->v = 1.0f; }
void HudDrawTextClipped(CHudSprite *spr, void *ctx) { spr->v = 2.0f; }
void HudDrawNothing(CHudSprite *spr, void *ctx) {}

#ifdef HUD_OWN_FTOL2            // the unit links the CRT-like _ftol2 from a .nogl.cpp (hud/escapedistance): this one is unused
#define _ftol2 HudUnusedFtol2
#endif
extern "C" __declspec(naked) void _ftol2()
{
    __asm
    {
        fistp   qword ptr [esp - 8]
        mov     eax, [esp - 8]
        mov     edx, [esp - 4]
        ret
    }
}
#ifdef HUD_OWN_FTOL2
#undef _ftol2
#endif

void DrawSplitBar(CHudSprite *spr, void *ctx)
{
    spr->u = *(float *)ctx;
}

// ---- 0x4E100 CB3HUDComponent::Init: this + 4 ints on the stack (ret 0x14), nPools=CX, player=AL
//      0x53DE0 CB3HUDComponent::Register: this=ECX, owner=EDX, player=EAX, 3 ints on the stack (ret 0xC)
//      0x53BE0 CB3HUD::GetAlignPos: this on the stack, return slot=EAX, anchor=EDX (ret 4)
//      0x1C15A0 CSpriteLayer::CreateNode: this=EDX, pos=EDI, scale=ESI, colour on the stack (ret 4)

int g_hudMaxPools, g_hudMaxSprites, g_hudMaxNodes;

#ifndef HUD_REAL_HUD_010         // hud_010.cpp holds the real Register and GetAlignPos
void CB3HUDComponent::Register(int player, CB3HUDManager *owner, int nPools, int nSprites, int nNodes)
{
    char *v = (char *)&owner->players[player];
    m_poolId = *(short *)(v + 0x58);
    *(int *)(v + 0x58) += nPools;
    *(int *)(v + 0x5C) += nSprites;
    *(int *)(v + 0x60) += nNodes;
    m_next = *(CB3HUDComponent **)(v + 0x68);
    *(CB3HUDComponent **)(v + 0x68) = this;
    g_hudMaxNodes = Max(*(int *)(v + 0x60), g_hudMaxNodes);
    g_hudMaxSprites = Max(*(int *)(v + 0x5C), g_hudMaxSprites);
    g_hudMaxPools = Max(*(int *)(v + 0x58), g_hudMaxPools);
}

CVec2 CB3HUD::GetAlignPos(int anchor)
{
    if (anchor == 8)
        return CVec2(0.0f, 0.0f);
#ifdef HUD_ANCHORPOS_SRC_SHAPE  // hud_010.cpp's body: clobbers only XMM0 like the game's 0x53BE0
    CVec2 size = rectMax - rectMin;
    CVec2 offset = g_hudAnchors[anchor] * size;
    return rectMin + offset;
#else
    float *r = (float *)((char *)this + 0x48);
    CVec2 size(r[2] - r[0], r[3] - r[1]);
    CVec2 off(g_hudAnchors[anchor].x * size.x, g_hudAnchors[anchor].y * size.y);
    return CVec2(r[0] + off.x, r[1] + off.y);
#endif
}
#endif

// esc230: CSpriteLayer::CreateNode is a __forceinline view of CGt2dFrame::AddChildAt 0x1C15A0 (hud/hudwidget.h).
CGt2dFrame *CGt2dFrame::AddChildAt(const CVec2 *posP, const CVec2 *scaleP, const CVec4 *colourP)
{
    const CVec2 &pos = *posP;
    const CVec2 &scale = *scaleP;
    const CVec4 &colour = *colourP;
    CSpriteLayer *self = (CSpriteLayer *)this;
    // Shaped like the game's 0x1C15A0 (this=EDX): the node's sprite is at +8.
    CPoolHeader *p = self->pool;
    CPoolNode *n = p->freeList;
    if (n) {
        p->freeList = n->next;
        if (n->next)
            n->next->prev = 0;
        CPoolNode *u = self->used;
        if (u) {
            n->next = u;
            u->prev = n;
        } else {
            n->next = u;
        }
        self->used = n;
    }
    CHudSprite *s = (CHudSprite *)((char *)n + 8);
    *(CSpriteLayer **)((char *)s + 0x48) = self;
    s->pos = pos;
    s->size = scale;
    s->colour = colour;
    return (CGt2dFrame *)s;
}

#ifndef HUD_REAL_WIDGET_BASE    // hudcomponent.cpp holds the real base-class methods
// esc44: Register (this=ECX, player=EAX, owner=EDX) is called through a wrapper with no aligned
// object, else Init's CVec4 (R11) sends owner to the stack.
static __forceinline void HudRegisterWidget(CB3HUDComponent *w, int player, int nPools, int nSprites,
                                            int nNodes)
{
    w->Register(player, w->m_owner, nPools, nSprites, nNodes);
}

bool CB3HUDComponent::Init(int nPools, int player, int nSprites, int nNodes, int anchor, int flags)
{
    CONV_STACK_THIS();
    CONV_STACK(nSprites);
    CONV_STACK(nNodes);
    CONV_STACK(anchor);
    CONV_STACK(flags);
    m_flags = flags;
    m_anchor = anchor;
    m_nPools = nPools;
    m_player = player;
    HudRegisterWidget(this, player, nPools, nSprites, nNodes + 1);
    CVec2 pos = m_owner->players[m_player].GetAlignPos(m_anchor);
    CVec4 white;
    white.x = white.y = white.z = white.w = 1.0f;
    CVec2 scale(1.0f, 1.0f);
    m_root = m_owner->players[m_player].view.root->CreateNode(pos, scale, white);
    return true;
}

// ---- 0x4E1B0 slot 1 (virtual, so thiscall)
void CB3HUDComponent::UpdateTransition(float t, bool fadeIn, int a, int b)
{
    if (fadeIn)
        t = 1.0f - t * t;
    m_root->colour.w = t;
}

// ---- 0x4E2F0 slot 2 (empty, ret 0xC)
void CB3HUDComponent::StartTransition(bool on, int state, int prevState) {}
#endif

#ifndef HUD_OWN_LAPDISTANCE     // the unit's harness has its own LapDistance (hud/escapedistance)
// ---- 0x194380 CRaceProgress::LapDistance (this=ECX, ret XMM0)
float CRaceProgress::LapDistance()
{
    int n = g_raceState.numSplits;
    if (n == 0)
        return 0.0f;
    CSplit *splits = g_raceState.splits;
    float start = 0.0f;
    if (split)
        start = splits[split - 1].distance;
    float len = splits[split].distance - start;
    if (g_raceState.pointToPoint)
        return splitFrac * len + start;
    return (float)lap * splits[n - 1].distance + splitFrac * len + start;
}
#endif

// ---- 0x1B2EF0 IntToWStr (out=EAX, value=ECX, minDigits and separator on the stack, cdecl)
// Convention-shaped stand-in (ltcg-conventions.md recipe): out=EAX, value=ECX (first uses, in
// declaration order), minDigits/separator pinned to the stack, an opaque call to clobber EAX/ECX/EDX.
wchar_t *volatile g_fmtOut;
volatile unsigned g_fmtVal;
volatile int g_fmtMin;
volatile wchar_t g_fmtSep;
void (*volatile g_fmtClobber)();
// esc186: a leaf in the game, so no opaque call; the clobbers must be the FULL set (XMM0-7 + ECX/EDX, score-
// neutral against g_fmtClobber()): ECX/EDX only cost 0x4FA10 20->80, the real body (cg1/string/inttowstr_real.h)
// took dst on the stack in this harness and lost 0x4F630 MATCH (0->54).
wchar_t *IntToWStr(wchar_t *out, unsigned value, int minDigits, wchar_t separator)
{
    CONV_STACK(minDigits);
    CONV_STACK(separator);
    g_fmtOut = out;
    g_fmtVal = value;
    __asm { xorps xmm0, xmm0 }  // esc186: no call (the game's 0x1B2EF0 is a leaf), the full XMM0-7/ECX/EDX clobber
    __asm { xorps xmm1, xmm1 }
    __asm { xorps xmm2, xmm2 }
    __asm { xorps xmm3, xmm3 }
    __asm { xorps xmm4, xmm4 }
    __asm { xorps xmm5, xmm5 }
    __asm { xorps xmm6, xmm6 }
    __asm { xorps xmm7, xmm7 }
    __asm { xor ecx, ecx }
    __asm { xor edx, edx }
    g_fmtMin = minDigits;
    g_fmtSep = separator;
    return g_fmtOut;
}

// ---- 0x1C19A0 CHudSprite::SetImage (this on the stack, ret 0x18; size=ECX, pivot=EDI, uv1=EDX)
//      The body of the matched front-end copy (harness/frontend/widgets/fe_setimage.h): dword copies of
//      the UVs, which give the game's registers (pivot=EDI; the earlier stand-in got ESI).
void HudDrawImage(CHudSprite *spr, void *ctx) { spr->v = 3.0f; }

// esc230: CHudSprite::SetImage is a __forceinline view of CFeSprite::SetImage (hud/hudwidget.h).
void CFeSprite::SetImage(const CVec2 *pos, const CVec2 *pivot, const CVec2 *size,
                         const CVec4 *colour, CGtTexture *texture, const CVec2 *uv0,
                         const CVec2 *uv1, int flags)
{
    CONV_STACK_THIS();
    CONV_STACK(pos);
    CONV_STACK(colour);
    CONV_STACK(texture);
    CONV_STACK(uv0);
    CONV_STACK(flags);
    CHudSprite *self = (CHudSprite *)this;
    int *raw = (int *)this;
    raw[0xC] = (int)texture;
    raw[0xD] = flags;
    raw[8] = ((const int *)uv0)[0];
    raw[9] = ((const int *)uv0)[1];
    raw[0xA] = ((const int *)uv1)[0];
    raw[0xB] = ((const int *)uv1)[1];
    CVec2 off = *size * *pivot;
    self->pos = *pos - off;
    self->size = *size;
    self->colour = *colour;
    self->draw = HudDrawImage;
}

// ---- 0x2DDF0 CTexDict::Find (this=ESI, name on the stack, ret 4)
extern "C" int __cdecl _stricmp(const char *a, const char *b);
CGtTexture *CTexDict::Find(const char *name)
{
    for (int i = 0; i < count; i++) {
        CGtTexture *t = entries[i].tex;
        if (_stricmp(t->name, name) == 0)
            return t;
    }
    return 0;
}
// The CRT's _stricmp (0x244C51) is outside LTCG, so it gets a standard cdecl stand-in: naked,
// so LTCG cannot see which registers it leaves alone.
// esc539: HUD_STRICMP_NOGL leaves it to a .nogl.cpp file (the naked /GL body reads as memory-clean, so callers of
// Find kept g_hudTextures in a register across it; the game reloads it: 0x4F020).
#ifndef HUD_STRICMP_NOGL
extern "C" __declspec(naked) int __cdecl _stricmp(const char *a, const char *b)
{
    __asm
    {
        mov     ecx, [esp + 4]
        mov     edx, [esp + 8]
    again:
        mov     al, [ecx]
        cmp     al, [edx]
        jne     done
        inc     ecx
        inc     edx
        test    al, al
        jne     again
    done:
        movsx   eax, al
        // esc496: the CRT's _stricmp is outside LTCG, so its callers keep no XMM value across it (esc494)
        xorps   xmm0, xmm0
        xorps   xmm1, xmm1
        xorps   xmm2, xmm2
        xorps   xmm3, xmm3
        xorps   xmm4, xmm4
        xorps   xmm5, xmm5
        xorps   xmm6, xmm6
        xorps   xmm7, xmm7
        ret
    }
}
#endif

// ---- 0x1585A0 IsBeginnerEvent (cdecl)
static const unsigned __int64 s_bonusEvents[] = { 0x135D8070768040D4ui64, 0 };
bool IsBeginnerEvent(unsigned __int64 id)
{
    for (const unsigned __int64 *p = s_bonusEvents; *p; p++)
        if (*p == id)
            return true;
    return false;
}

// ---- 0x17310 CB3Game::IsCrashMode (this=EAX, ret AL). Shaped like the original: the mode is
//      kept in ESI across its virtual calls (slots 36/37), which clobber EAX/ECX/EDX.
int (*volatile g_replayModeSlot)(void *mode);
bool CB3Game::IsCrashMode()
{
    CStageBase *cur = current;
    if (!cur)
        return false;
    CB3StageLogic *m = cur->mode;
    if (!m)
        return false;
    if (g_replayModeSlot(m) == 6)
        return true;
    if (g_replayModeSlot(m) == 3)
        return true;
    if (g_replayModeSlot(m) == 4)
        return true;
    if (g_replayModeSlot(m) == 5)
        return true;
    return false;
}

// ---- 0x4D990 CUVRect::CUVRect
CUVRect::CUVRect(const CVec2 &texSize, const CVec2 &topLeft, const CVec2 &size)
{
    float sx = 1.0f / texSize.x;
    float sy = 1.0f / texSize.y;
    uv0 = CVec2(topLeft.x * sx, topLeft.y * sy);
    uv1 = CVec2(uv0.x + size.x * sx, uv0.y + size.y * sy);
    uv2 = CVec2(uv1.x, uv0.y);
    uv3 = CVec2(uv0.x, uv1.y);
}


// ---- Extra callers of shared callees. Under LTCG a callee's convention depends on all of its
// callers; the game calls CB3HUDComponent::Init from 19 places, so a TU's single call site is not
// representative. These exported callers stand in for the rest of the HUD.
struct CStandinWidget : CB3HUDComponent
{
    int extra[16];
};
CStandinWidget g_standinWidgets[4];

extern "C" __declspec(dllexport) void StandinHudCallers(CStandinWidget *a, CStandinWidget *b,
                                                      int player, int anchor)
{
    a->Init(1, player, 2, 1, anchor, 1);
    b->Init(2, 0, 4, 0, 7, 2);
    a[1].Init(1, player, 3, 1, anchor, player);
    b[2].Init(3, 1, 1, 2, 5, anchor);
    g_standinWidgets[0].Init(1, player, 3, 1, 7, 1);
}

// ---- HUD batch rendering (0x1C69C0 flush, 0x1C7710 polygon: pos=EAX colour=ECX, 0x1C82E0 mode=ESI)
CVec2 g_polyPos[8];
CVec4 g_polyColour;
int   g_polyMode;
// esc455: the faithful pair (esc451 hud/aftertouchicon, esc453 C_vt_003AB32C) is now the shared one. 0x1C69C0 Flush2D calls
// D3D/RW: an opaque call, so EAX/ECX/EDX do not survive it (the old leaf kept a Set2DTexture pointer in EAX across
// it; the game keeps it in ESI). Only hud/aftertouchicon and C_vt_003AB32C reach Set2DMode/Flush2D among the includers.
static void (*volatile g_hud2dClob)();
static volatile int g_hud2dModeSink;
#ifndef HUD_REAL_RENDER2D006
void Flush2D()
{
    g_hud2dClob();
    g_2dBatchCount = 0;
}
#endif
// The polygon 0x1C7710 (was HudDrawPoly here) is Draw2DTexturedStrip; esc100 moved its stand-in to the one
// caller's harness (harness/hud/aftertouchicon.standins.cpp), in the game's declaration order.
// esc230: HudFlush is a __forceinline view of Set2DMode 0x1C82E0. esc451: the game's mode=ESI, live across an
// opaque call (as awardmessage.drv.cpp).
#ifndef HUD_REAL_RENDER2D006
void Set2DMode(int mode)
{
    g_hud2dModeSink = mode;
    g_hud2dClob();
    g_hud2dModeSink += mode;
}
#endif
#ifndef HUD_REAL_RENDER2D006            // a call-free body: the real 2D draws would seem to keep the XMM registers
extern "C" __declspec(naked) void __stdcall D3DDevice_SetPalette(unsigned long stage, D3DPalette *palette)
{
    __asm ret 8
}
#endif
