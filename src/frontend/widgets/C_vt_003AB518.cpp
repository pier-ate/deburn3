// Front-end widget C_vt_003AB518 (config/tu_split.csv, 0xC3370-0xC4170, g_widgetMgr+0x7580): a
// pool of 32 cached sprites (+0x0C), the current one (+0x8C), the root node (+0x90) and an
// animated value (+0xA4 moving towards +0xA8). (p7_fe)
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include "core/inobject.h"
#include "core/maths.h"
#include "core/conv.h"                  // CONV_STACK_ASM
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "cg1/fenode.h"
// 0xC3E90's callees
#include <float.h>
#include "frontend/feicons.h"
#include "frontend/C_vt_003AB5D8.h"       // CFeSprite::SetImage, g_iconRects
#include "frontend/screenmgr.h"           // g_feFade
#include "hud/hudwidget.h"                // CHudSprite::SetPromptText
#include "core/textbank.h"
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order (row 293 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krPromptBarHeight = 64.0f;
const float krLongestText     = 600.0f;
const float krTextHeightShare = 0.9f;
const float krTextGap         = 10.0f;
const float krButtonGap       = 16.0f;
const float krPairGap         = 20.0f;
const float krShortTime       = 60.0f;
const float krLongTime        = 120.0f;
const float krSlideDistance   = 320.0f;
const float krFadeDistance    = 160.0f;
const float krLowTarget       = 70.0f;
const float krHighTarget      = 90.0f;
const float krFadeInTime      = 1.0f;
const float krShowTime        = 3.0f;
const float krFullFade        = 1.0f;
const float krFadeOutTime     = 0.1f;
extern const float g_k395D78  = 57.29578f;                              // 0x00395D78 degrees per radian (q34x: LTCG keeps this one copy for the program)
extern const float krHintTextHeights[12] = { 28.0f, 28.0f, 36.0f, 48.0f, 25.0f, 25.0f, 22.0f, 22.0f, 40.0f, 28.0f, 120.0f, 24.0f }; // 0x00396384, by kind
extern const int knHintColours[12] = { 1, 3, 3, 3, 1, 3, 1, 3, 17, 17, 17, 0 }; // 0x003963B4: g_feFade colour index per kind

const CVec2 kViewportOrigin(0.0f, 71.0f);                               // 0x00406EC0
const CVec2 kViewEnd(krMenuTotalWidth, krLayoutSizeY - krPromptBarHeight); // 0x00570410 640 416

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants293(float r) { return r * krLongestText + r * krFullFade; }

// The layout of m_data (the object starts at +0x0C).
struct C518Data
{
    CFeSpriteDef *sprites[32];          // +0x0C
    CFeSpriteDef *current;              // +0x8C
    CGt2dFrame      *root;                 // +0x90
    int           m_94;
    unsigned int  counter;              // +0x98
    float         m_9C;
    float         m_A0;                 // +0xA0
    float         value;                // +0xA4
    float         target;               // +0xA8
    int           state;                // +0xAC
};

// Frees a node's children, then the node itself from its parent's list (FeFreeRootSprite's body).
static __forceinline void FeFreeNodeInline(CGt2dFrame *node)
{
    node->FreeChildren();
    CFeBlock *block = (CFeBlock *)node - 1;
    CFeBlockList *list = &node->parent->kids;
    if (block->next)
        block->next->prev = block->prev;
    if (block->prev) {
        block->prev->next = block->next;
        block->prev = 0;
    } else {
        list->used = block->next ? block->next : 0;     // i4w: the null test sets the ECX / EDX order of the push
    }
    block->next = list->heap->freeList;
    if (block->next)
        block->next->prev = block;
    list->heap->freeList = block;
}

#include "frontend/C_vt_003AB5D8.h"       // CFeSprite
#define g_c518Clock IN_OBJECT(g_game, 0x2d094, unsigned int *)  // 0x004D4234 (a millisecond counter inside g_game's input block)

// 0x3EB150: {id, style} per entry; 0x396384 / 0x3963B4: per-kind height and bank, indexed by style & 0xFF.
struct SC518Entry { unsigned short id, style; };
extern SC518Entry g_c518Table[];        // 0x003EB150

void FeCentreNodes(CGt2dFrame *a, CGt2dFrame *b);

// 0x1C1530 CGt2dFrame::AddChild inlined into the widget.
static __forceinline CFeBlock *FeTakeBlock(CGt2dFrame *parent)
{
    CFeHeap *heap = parent->kids.heap;
    CFeBlock *block = heap->freeList;
    if (!block) {
        block = 0;
    } else {
        heap->freeList = block->next;
        if (block->next)
            block->next->prev = 0;
        CFeBlock *u = parent->kids.used;
        if (!u)
            block->next = u;
        else {
            block->next = u;
            u->prev = block;
        }
        parent->kids.used = block;
    }
    return block;
}
// The game's form (as 0xCA3A0's, ddc): the early-out null arm, the parent stored first, then the
// block-relative pos/size and the colour past the 8-byte header.
static __forceinline CGt2dFrame *FeAddChildInline(CGt2dFrame *parent)
{
    CFeBlock *block = FeTakeBlock(parent);
    CGt2dFrame *f = (CGt2dFrame *)(block + 1);
    f->parent = parent;
    f->pos.x = 0.0f;
    f->pos.y = 0.0f;
    f->size.x = 1.0f;
    f->size.y = 1.0f;
    block++;
    CGt2dFrame *n = (CGt2dFrame *)block;
    n->colour.x = 1.0f;
    n->colour.y = 1.0f;
    n->colour.z = 1.0f;
    n->colour.w = 1.0f;
    return n;
}

// FUNCTION: 0x000c3370
// (esc244, ddc body: the aligned entry comes from the named `size` local: a CVec2 temporary gave `and esp,-8`;
// the driver calls it from an aligned helper as the game's FlowStepA/B/C do)
// Resets the widget (state 3 when `startInState3`), clears its sprite cache and builds the root node: the
// viewport rectangle (0x406EC0 .. 0x570410), registered as the widget layer's root.
bool C_vt_003AB518::Func_C3370(bool startInState3)
{
    // Raw this-relative offsets (C518Data's fields; m_data is this+0x0C): a `C518Data &d` view biases the
    // pointer by 0x0C, the game addresses everything from `this` (ECX).
    m_active = true;
    m_0B = false;
    CGt2dFrame *parent = (CGt2dFrame *)g_feFade.m_texDict.m_textureId;
    *(float *)((char *)this + 0xA0) = -1.0f;    // m_A0
    *(float *)((char *)this + 0x9C) = 0.0f;     // m_9C
    *(int *)((char *)this + 0x94) = 0;          // m_94
    *(int *)((char *)this + 0x98) = 0;          // counter
    *(int *)((char *)this + 0x8C) = 0;          // current
    *(int *)((char *)this + 0xAC) = 0;          // state
    *(float *)((char *)this + 0xA4) = krLowTarget;    // value
    *(float *)((char *)this + 0xA8) = krLowTarget;    // target
    if (startInState3)
        *(int *)((char *)this + 0x94) = 3;
    for (int i = 0; i < 32; i++)
        ((CFeSpriteDef **)((char *)this + 0x0C))[i] = 0;
    CGt2dFrame *&rootRef = *(CGt2dFrame **)((char *)this + 0x90);
    rootRef = FeAddChildInline(parent);
    CGt2dFrame *node = rootRef;
    node->pos.x = 0.0f;
    node->pos.y = 0.0f;
    node->size.x = 1.0f;
    node->size.y = 1.0f;
    node->colour.x = 1.0f;
    node->colour.y = 1.0f;
    node->colour.z = 1.0f;
    node->colour.w = 1.0f;
    rootRef->pos = kViewportOrigin;     // 0x406EC0/4: the viewport origin, copied whole
    CVec2 size(kViewEnd.x - kViewportOrigin.x, kViewEnd.y - kViewportOrigin.y);
    rootRef->size = size;
    g_feFade.m_texDict.m_layers[m_layer].m_0C = (int)rootRef;
    return true;
}

// FUNCTION: 0x000c3550
void C_vt_003AB518::Slot0(int arg)
{
    float dt = *(float *)& arg;
    Func_C36F0(arg);
    if ((*(C518Data *)m_data).value != (*(C518Data *)m_data).target) {
        union { float f; unsigned int u; } s;
        s.f = (*(C518Data *)m_data).target - (*(C518Data *)m_data).value;
        s.u = (s.u & 0xbf800000) | 0x3f800000;
        dt = s.f * dt;
        if (Abs(dt) > Abs((*(C518Data *)m_data).target - (*(C518Data *)m_data).value))
            (*(C518Data *)m_data).value = (*(C518Data *)m_data).target;
        else
            (*(C518Data *)m_data).value = dt + (*(C518Data *)m_data).value;
    }
}

// FUNCTION: 0x000c3620 (i4w 4 -> MATCH: the null test in FeFreeNodeInline's unlink. Older: two register choices in the inlined root-block unlink: ecx reused for heap->freeList, mine edx then ecx; tried: loop forms, helper inline, heap local, freeList local, session hk1_18: inline unlink with node/parent re-reads (42), fl temp before/after unlink (4 / 38), else-arm first (15), slot pointer &heap->freeList (14), CFeBlockList reference (25) - the same ECX/EDX tie remains (best 4), FeFreeNodeInline helper as in C_vt_003AB488 with FreeChildren inside, list-before-block order = 24, d.root member access = 84; sv64_07 all 4: list-less node->parent->kids (21), next/prev/heap/freeList-slot locals, assignment-in-if, separate (list,mem) helper, node local, else-arm first (7); esc149: the real FreeChildren 0x1C1740 body in the driver instead of the stand-in: still 4 (reverted); the same ECX/EDX tie sits in 0xEA640, 0xB5AE0 and 0x1C9DE0 (one free-list push shape, robust to every local/order form); suspect: allocator tie in the join after the prev/next arms; esc318 class: scratch-register tie only (4 regalloc rows); esc563 (still 4): the game ALWAYS loads list->heap into the register of the else arm's `block->next` temp (201 free-list pushes scanned); ours picks EDX whenever the list sits in a callee-saved register, so the 10 game sites with else=ECX (0xB5AE0, 0xBF860 x2, 0xC3620, 0xC5670, 0xD9860, 0xE99A0, 0xEA640, 0xF0910, 0xF1DB0) all differ and no MATCH has that shape; tried: the real FeFreeRootSprite body inlined cross-module from the driver (list-first 24, block-first 4), bool-valued prev/next/fl tests, `&list` always-true tests, one shared void * for the else-arm next and heap (VC splits the webs: 4), heap local re-read; 600 s permuter --gen mix 4; esc640: ~110 probe variants (build/agent_esc640) prove the
// choice source-invariant: VC rotates block-local scratch temps and the fall-through else arm's temp is the last
// one before the push; only a different block order or an extra live temp flips it, both change the bytes
// (ltcg-matching.md "esc640"); best score 4)
// w20c (still 4): the twins 0xB8360/0xB8410 (CFeTallyObj::FreeSprites/FreeAll) have only the sprite FreeInline loop,
// not the root-node unlink, so no new shape to port. The diff is the same two rows: the game keeps list->heap in the
// register that then holds heap->freeList (ecx, the else arm's block->next temp), ours puts heap in edx.
void C_vt_003AB518::Release()
{
    C518Data &d = *(C518Data *)m_data;
    m_active = false;
    CFeSpriteDef **p = d.sprites;
    int n = 32;
    do {
        if (*p) {
            g_feFade.m_texDict.FreeInline(*p, m_layer);
            *p = 0;
        }
        p++;
    } while (--n);
    CGt2dFrame *&rootRef = *(CGt2dFrame **)((char *)this + 0x90);
    FeFreeNodeInline(rootRef);
    rootRef = 0;
}

static __forceinline void C518ScrollSprite(CFeSprite *s, float step)
{
    if (s) {
        CVec2 p = s->pos - CVec2(0.0f, step);
        if (-128.0f > p.y)
            p.y = -128.0f;
        s->pos = p;
    }
}

// esc44 wrapper: 0xC36F0 is a 16-class body (CVec4 copies); called straight from it, 0xC3D00's callee
// 0xC3E90 lost its EBX `this` to the stack (two levels down).
static __forceinline void C518UpdateTarget(C_vt_003AB518 *w)
{
    Func_C3D00(w);
}

// FUNCTION: 0x000c36f0 ?Func_C36F0@C_vt_003AB518@@QAEXH@Z
// (esc244, ddc body: both 32-sprite loops are plain loops VC unrolls by 8; the sprites are read through
// this+0x0C, not m_data, for the game's pointer bias)
// Per-frame update (dt is a float passed as int, this=EAX): state 0 scrolls the cached sprites up while
// the next entry's height is worked out, 1 starts the fade, 2 fades the sprites' alpha out, 3 waits.
void C_vt_003AB518::Func_C36F0(int arg)
{
    C518Data &d = *(C518Data *)m_data;
    float dt = *(float *)&arg;
    switch ((unsigned int)d.state) {
    case 0:
        if (d.m_A0 != -1.0f) {
            d.m_A0 -= dt;
            if (d.m_A0 < 0.0f) {
                d.state = 1;
                d.m_A0 = krShowTime;
            }
        }
        if (d.m_9C > 0.0f) {
            d.m_9C -= dt;
            if (d.m_9C <= 0.0f)
                d.m_9C = 0.0f;
        } else {
            C518UpdateTarget(this);
        }
        {
            float step = d.value * dt;
            for (int i = 0; i < 32; i++)
                C518ScrollSprite(((CFeSprite **)((char *)this + 0x0C))[i], step);
        }
        break;
    case 1:
        d.m_A0 -= dt;
        if (d.m_A0 <= 0.0f) {
            d.state = 2;
            d.m_A0 = krFadeInTime;
            g_widgetMgr.m_w0000.m_fadeTime = (float)g_c518Clock * 0.001f + krFadeInTime;
        }
        break;
    case 2: {
        d.m_A0 -= dt;
        float alpha = d.m_A0;
        if (alpha <= 0.0f) {
            d.m_A0 = krFadeOutTime;
            d.state = 3;
            alpha = 0.0f;
        }
        for (int i = 0; i < 32; i++) {
            CFeSprite *s = ((CFeSprite **)((char *)this + 0x0C))[i];
            if (s) {
                CVec4 c = s->colour;
                c.w = alpha;
                s->colour = c;
            }
        }
        break;
    }
    case 3:
        d.m_A0 -= dt;
        if (d.m_A0 < 0.0f)
            d.m_A0 = 0.0f;
        break;
    }
}

// FUNCTION: 0x000c3c70
bool C_vt_003AB518::IsDone()
{
    C518Data &d = *(C518Data *)m_data;
    return d.state == 3 && d.m_A0 == 0.0f;
}

// FUNCTION: 0x000c3ca0
void C_vt_003AB518::NextSprite()
{
    C518Data &d = *(C518Data *)m_data;
    int tex = g_feFade.m_texDict.m_textureId;  // esc70: the member keeps this load above the counter store
    int slot = (int)d.counter % 32;
    d.counter++;
    if (!d.sprites[slot])
        d.sprites[slot] = g_feFade.m_texDict.Alloc(tex, m_layer);
    d.current = d.sprites[slot];
}

// FUNCTION: 0x000c3d00
// (esc244, ddc body.) Convention (as the game): w on the stack, kept in EBX, so 0xC3E90 gets this=EBX. Two
// harness/caller pieces give it: 0xC36F0 calls it through the esc44 wrapper C518UpdateTarget, and the driver
// takes its address from an aligned helper.
// Works out the animated value's target from the current entry of the text table: moves its nodes,
// the pixel height it needs (per kind, plus extras for some styles) and the rate to get there.
void __stdcall Func_C3D00(C_vt_003AB518 *w)
{
    CONV_STACK_ASM(w);      // esc692: w on the stack in the whole-program link too (it took EAX there, caller-pop)
    C518Data &d = *(C518Data *)((char *)w + 0xC);
    int i = d.m_94;
    if (i != -1) {
        unsigned short style = g_c518Table[i].style;
        unsigned kind = style & 0xFF;
        CGt2dFrame *a = w->Func_C3E90(style, g_c518Table[i].id);
        float h = krHintTextHeights[kind] * krTextHeightShare;
        i = d.m_94;
        if (i != -1) {
            if (style & 0x8000) {
                d.target = krHighTarget;
            } else if (style & 0x1000) {
                d.target = krLowTarget;
            }
            if (style & 0x400) {
                style = g_c518Table[i].style;
                int id = g_c518Table[i].id;
                FeCentreNodes(a, w->Func_C3E90(style, id));
            }
            i = d.m_94;
            if (i != -1) {
                unsigned short next = g_c518Table[i].style;
                unsigned long k = next & 0xFF;
                if (k == 2) {
                    h += krShortTime;
                } else if (1 == k) {
                    h += krPairGap;
                } else if (k == 3) {
                    h += krLongTime;
                } else if (k == 7) {
                    h += krTextGap;
                } else if (k == 5) {
                    h += krButtonGap;
                }
                if (next & 0x100) {
                    h += krSlideDistance;
                }
            }
        }
        if (style & 0x200) {
            h += krSlideDistance;
        }
        if (style & 0x2000) {
            h = krHintTextHeights[kind] * krTextHeightShare + h;
        }
        d.m_9C = h / d.value;
    }
}


// A CVec2 temporary built in a call's argument list.
static __forceinline const CVec2 *TempVec2(const CVec2 &v) { return &v; }

// FUNCTION: 0x000c3e90 ?Func_C3E90@C_vt_003AB518@@ (NONMATCHING h5w: MATCH once SetPromptText takes (font, pos, pivot, colour, a, b, c, height, text, d, maxWidth) and both vectors are argument temporaries, as below (with the text second: 57, or 32 with the pivot as a local); earlier: 39 -> 32: the prompt's position as an argument temporary (both as temporaries 57, only the pivot 42); tried: 9 SetPromptText parameter orders x 3 forms (39-90), an inlined prompt helper with 10 parameter lists (66), string slot pointer (51-59); left: strings[id] is read before the pivot stores in the game and h / strings take EAX / EDX (ours EDX / EAX); esc344 66 -> 39: the kind 8/9 arm reads the height
// and the g_textBank->strings base into locals first (the game loads both before the pivot/pos floats); left: the
// game loads strings[id] right after pushing &pivot, before the pivot/pos stores (a text local before/after
// pivot/pos: 54-56), and h/strings registers swapped (EAX/EDX); see below; esc228: not a declaration order case, this=EBX follows the caller 0xC3D00's stack param; best score 107)
// f9d: no change (39) from strings declared before h, h inline in the call, a `bank` local, a `spr` local before or
// after the vectors; no h/strings locals at all 66.
// esc76: promoted out of B3_MVP. It used to cost FeCentreNodes 0xC40C0 its match: its CVec2 locals make
// 0xC3D00 aligned (W) at the FeCentreNodes call, and FeCentreNodes, holding named CVec2 locals, then lost
// its own `and esp,-8`. FeCentreNodes now stores temporaries into the members (esc75 rule) and keeps MATCH.
// NONMATCHING: convention (this=EBX, style=EAX, id on the stack), block order, the font-text arm and the
// tail match; the prompt arm and the banner arm schedule their loads differently (game: g_c518Heights[kind]
// then g_textBank->strings before the two vectors are built and the text index after the pushes; ours
// loads the strings base after the pushes; banner: g_fe_46465C / this->current loaded earlier in the game).
// Tried: if/else order (id != 0xF90 first matches the game's layout), vector declaration order (pivot
// before anchor matched the font arm; size, pivot, pos for the banner).
// esc228 (mixconv "short": the game's extra register is `this`=EBX, ours pushes it): not a declaration-order
// case (style is the only scratch param and already EAX). The caller is the cause: the game's 0xC3D00 keeps
// its stdcall stack param (the game pushes w at 0xC3781), ours gets w=EDI/EAX. PIN_FUNC(Func_C3D00) in the
// driver reproduces that (0xC36F0 450 -> 415, 0xC3D00 125 -> 115) but this function then realigns
// (`and esp,-8`) and still takes this on the stack (107 -> 151): reverted; next step is R7d on the pinned
// build (why our C3E90 is not entered aligned from C3D00).
// Lays the next cached sprite out for text id `id` (style's low byte = kind): a banner icon (id
// 0xF90, kind 10), a prompt text (kinds 8 and 9) or a font text in a g_feFade colour. Returns the
// sprite, or 0 when nothing was laid out. this=EBX, style=EAX, id on the stack.
// esc244: `style` is an unsigned short (0xC3D00 passes its table word unwidened, ddc's finding).
CGt2dFrame *C_vt_003AB518::Func_C3E90(unsigned short style, int id)
{
    C518Data &d = *(C518Data *)m_data;
    CGt2dFrame *ret = 0;
    int kind = style & 0xFF;
    if (id != 0xF90) {
        NextSprite();
        if (kind == 8 || kind == 9) {
            float h = krHintTextHeights[kind];
            void **strings = (void **)g_textBank->strings;
            ((CHudSprite *)d.current)->SetPromptText(g_graphicsManager.m_font, TempVec2(CVec2(krMenuTotalWidth * 0.5f, kViewEnd.y)), TempVec2(CVec2(0.5f, 0.0f)), &g_feFade.m_white, 1, 1, 0, h, (const wchar_t *)strings[id], 0, FLT_MAX);
        } else {
            CFeSpriteDef *spr = d.current;
            CVec2 pivot(0.5f, 0.0f);
            CVec2 anchor(krMenuTotalWidth * 0.5f, kViewEnd.y);
            spr->SetupFontText(krHintTextHeights[kind], g_graphicsManager.m_font, &anchor, &pivot, &((CVec4 *)&g_feFade)[knHintColours[kind]], g_textBank->strings[id], g_2dTextDraw[2]);
            CVec2 ts(2.0f / spr->size.x, 2.0f / spr->size.y);
            spr->textScale = *(CFeTextScale *)&ts;
        }
        ret = (CGt2dFrame *)d.current;
    } else if (kind == 10) {
        NextSprite();
        CVec2 size(400.0f, 100.0f);
        CVec2 pivot(0.5f, 0.0f);
        CVec2 pos(krMenuTotalWidth * 0.5f, kViewEnd.y);
        ((CFeSprite *)d.current)->SetImage(&pos, &pivot, &size, &g_feFade.m_white,
                                           g_fe_46465C, &g_iconRects[0].uv0, &g_iconRects[0].uv1, 0);
        ret = (CGt2dFrame *)d.current;
    }
    if (++d.m_94 >= 0x2C2) {
        d.m_94 = -1;
        d.m_A0 = krFadeDistance / d.value;
    }
    return ret;
}

// FUNCTION: 0x000c40c0
// Centres two nodes' x around half the screen width (a static computed on first use): a is placed
// to end 16 before it, b 16 after.
void FeCentreNodes(CGt2dFrame *a, CGt2dFrame *b)
{
    static float half = krMenuTotalWidth * 0.5f;
    // Temporaries stored into the members, not named CVec2 locals: the game realigns here (and esp,-8)
    // although 0xC3D00 calls it aligned; named locals make it W and the realign goes (esc75/esc76).
    a->pos = CVec2(half - 16.0f - a->size.x, a->pos.y);
    b->pos = CVec2(half + 16.0f, b->pos.y);
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
SC518Entry g_c518Table[706] = {                          // 0x003EB150 (q31x: from core/gamedata.cpp)
#include "menutextids.inc"
};
#include "core/startvalue.h"
// ==== end of data ====
