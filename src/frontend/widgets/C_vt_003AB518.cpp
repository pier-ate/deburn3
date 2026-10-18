// Front-end widget C_vt_003AB518 (config/tu_split.csv, 0xC3370-0xC4170, g_widgetMgr+0x7580): a
// pool of 32 cached sprites (+0x0C), the current one (+0x8C), the root node (+0x90) and an
// animated value (+0xA4 moving towards +0xA8). (p7_fe)
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/maths.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "cg1/fenode.h"
// 0xC3E90's callees
#include <float.h>
#include "frontend/feicons.h"
#include "frontend/C_vt_003AB5D8.h"       // CFeSprite::SetImage, g_feIconUVs
#include "frontend/screenmgr.h"           // g_feFade
#include "hud/hudwidget.h"                // CHudSprite::SetPromptText
#include "core/textbank.h"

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
        list->used = block->next;
    }
    block->next = list->heap->freeList;
    if (block->next)
        block->next->prev = block;
    list->heap->freeList = block;
}

#include "frontend/C_vt_003AB5D8.h"       // CFeSprite
extern unsigned int g_c518Clock;        // 0x004D4234 (a millisecond counter inside g_game's input block)
extern float g_fe_570418;               // 0x00570418
extern float g_fe_570410;               // 0x00570410
extern float g_fe_570414;               // 0x00570414
extern float g_fe_406EC0;               // 0x00406EC0
extern float g_fe_406EC4;               // 0x00406EC4

// 0x3EB150: {id, style} per entry; 0x396384 / 0x3963B4: per-kind height and bank, indexed by style & 0xFF.
struct SC518Entry { unsigned short id, style; };
extern SC518Entry g_c518Table[];        // 0x003EB150
extern float g_c518Heights[];           // 0x00396384

void FeCentreNodes(CGt2dFrame *a, CGt2dFrame *b);

// 0x1C1530 CGt2dFrame::AddChild inlined into the widget.
static __forceinline CGt2dFrame *FeAddChildInline(CGt2dFrame *parent)
{
    CFeBlock *block = parent->kids.heap->freeList;
    if (block) {
        parent->kids.heap->freeList = block->next;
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
    CGt2dFrame *n = (CGt2dFrame *)(block + 1);
    n->parent = parent;
    n->pos.x = 0.0f;
    n->pos.y = 0.0f;
    n->size.x = 1.0f;
    n->size.y = 1.0f;
    n->colour.x = 1.0f;
    n->colour.y = 1.0f;
    n->colour.z = 1.0f;
    n->colour.w = 1.0f;
    return n;
}

// FUNCTION: 0x000c3370 (NONMATCHING harness: the game keeps this=ECX, flag=AL in an entry-aligned EBP frame; ours re-homes this on the stack and realigns (`and esp`) because no driver caller reaches it aligned; body not compared; tried: ALIGN_PROVIDER in HarnessEntry, in a noinline helper)
// Resets the widget (state 3 when `flag`), clears its sprite cache and builds the root node: the
// viewport rectangle (0x406EC0 .. 0x570410), registered as the widget layer's root.
bool C_vt_003AB518::Func_C3370(bool flag)
{
    C518Data &d = *(C518Data *)m_data;
    m_active = true;
    m_0B = false;
    CGt2dFrame *root = (CGt2dFrame *)g_feTexDict.m_textureId;
    d.m_A0 = -1.0f;
    d.m_9C = 0.0f;
    d.m_94 = 0;
    d.counter = 0;
    d.current = 0;
    d.state = 0;
    d.value = 70.0f;
    d.target = 70.0f;
    if (flag)
        d.m_94 = 3;
    for (int i = 0; i < 32; i++)
        d.sprites[i] = 0;
    d.root = FeAddChildInline(root);
    d.root->pos = CVec2(0.0f, 0.0f);
    d.root->size = CVec2(1.0f, 1.0f);
    d.root->pos = CVec2(g_fe_406EC0, g_fe_406EC4);
    d.root->size = CVec2(g_fe_570410 - g_fe_406EC0, g_fe_570414 - g_fe_406EC4);
    g_feTexDict.m_layers[m_layer].m_0C = (int)d.root;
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

// FUNCTION: 0x000c3620 (NONMATCHING two register choices in the inlined root-block unlink: ecx reused for heap->freeList, mine edx then ecx; tried: loop forms, helper inline, heap local, freeList local, session hk1_18: inline unlink with node/parent re-reads (42), fl temp before/after unlink (4 / 38), else-arm first (15), slot pointer &heap->freeList (14), CFeBlockList reference (25) - the same ECX/EDX tie remains (best 4), FeFreeNodeInline helper as in C_vt_003AB488 with FreeChildren inside, list-before-block order = 24, d.root member access = 84; sv64_07 all 4: list-less node->parent->kids (21), next/prev/heap/freeList-slot locals, assignment-in-if, separate (list,mem) helper, node local, else-arm first (7); esc149: the real FreeChildren 0x1C1740 body in the driver instead of the stand-in: still 4 (reverted); the same ECX/EDX tie sits in 0xEA640, 0xB5AE0 and 0x1C9DE0 (one free-list push shape, robust to every local/order form); suspect: allocator tie in the join after the prev/next arms; best score 4)
void C_vt_003AB518::Release()
{
    C518Data &d = *(C518Data *)m_data;
    m_active = false;
    CFeSpriteDef **p = d.sprites;
    int n = 32;
    do {
        if (*p) {
            g_feTexDict.FreeInline(*p, m_layer);
            *p = 0;
        }
        p++;
    } while (--n);
    CGt2dFrame *&rootRef = *(CGt2dFrame **)((char *)this + 0x90);
    FeFreeNodeInline(rootRef);
    rootRef = 0;
}

// FUNCTION: 0x000c36f0 ?Func_C36F0@C_vt_003AB518@@QAEXH@Z (NONMATCHING state switch, jump table and states 1-3 agree; state 0: Func_C3D00 is called with this in EAX (the game pushes it: ret 4 stdcall), and the sprite scroll loop is scalar in ours but in the game goes through stack temporaries: x copied via [esp+8], y via [esp+0xc]/[esp+0x14] with the -128 clamp compared in memory, pointer walked in EDX with ESI as counter)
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
                d.m_A0 = 3.0f;
            }
        }
        if (d.m_9C > 0.0f) {
            d.m_9C -= dt;
            if (d.m_9C <= 0.0f)
                d.m_9C = 0.0f;
        } else {
            Func_C3D00(this);
        }
        {
            float step = d.value * dt;
            for (int i = 0; i < 32; i++) {
                CFeSprite *s = (CFeSprite *)d.sprites[i];
                if (s) {
                    CVec2 t(s->pos.x, s->pos.y - step);
                    float y = t.y;
                    if (-128.0f > y)
                        y = -128.0f;
                    s->pos.x = t.x;
                    s->pos.y = y;
                }
            }
        }
        break;
    case 1:
        d.m_A0 -= dt;
        if (d.m_A0 <= 0.0f) {
            d.state = 2;
            d.m_A0 = 1.0f;
            g_widgetMgr.m_w0000.m_fadeTime = (float)g_c518Clock * 0.001f + 1.0f;
        }
        break;
    case 2: {
        d.m_A0 -= dt;
        float alpha = d.m_A0;
        if (alpha <= 0.0f) {
            d.m_A0 = 0.1f;
            d.state = 3;
            alpha = 0.0f;
        }
        for (int i = 0; i < 32; i++) {
            CFeSprite *s = (CFeSprite *)d.sprites[i];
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
    int tex = g_feTexDict.m_textureId;  // esc70: the member keeps this load above the counter store
    int slot = (int)d.counter % 32;
    d.counter++;
    if (!d.sprites[slot])
        d.sprites[slot] = g_feTexDict.Alloc(tex, m_layer);
    d.current = d.sprites[slot];
}

// FUNCTION: 0x000c3d00 (NONMATCHING the game loads the table words with `xor esi,esi; mov si,[..]` and takes the callee 0xC3E90 with this=EBX; ours movzx and this in ESI (stand-in convention for 0xC3E90 not reproduced); tried: unsigned int/unsigned short style, two-use stand-in this)
// Works out the animated value's target from the current entry of the text table: moves its nodes,
// the pixel height it needs (per kind, plus extras for some styles) and the rate to get there.
void __stdcall Func_C3D00(C_vt_003AB518 *w)
{
    C518Data &d = *(C518Data *)((char *)w + 0xC);
    int i = d.m_94;
    if (i == -1)
        return;
    unsigned short style = g_c518Table[i].style;
    CGt2dFrame *a = w->Func_C3E90(style, g_c518Table[i].id);
    float h = g_c518Heights[style & 0xFF] * 0.9f;
    i = d.m_94;
    if (i != -1) {
        if (style & 0x8000)
            d.target = 90.0f;
        else if (style & 0x1000)
            d.target = 70.0f;
        if (style & 0x400) {
            unsigned int s2 = g_c518Table[i].style;
            CGt2dFrame *b = w->Func_C3E90(s2, g_c518Table[i].id);
            FeCentreNodes(a, b);
        }
        i = d.m_94;
        if (i != -1) {
            unsigned int s3 = g_c518Table[i].style;
            int kind = s3 & 0xFF;
            if (kind == 2)
                h += 60.0f;
            else if (kind == 1)
                h += 20.0f;
            else if (kind == 3)
                h += 120.0f;
            else if (kind == 7)
                h += 10.0f;
            else if (kind == 5)
                h += 16.0f;
            if (s3 & 0x100)
                h += 320.0f;
        }
    }
    if (style & 0x200)
        h += 320.0f;
    if (style & 0x2000)
        h = g_c518Heights[style & 0xFF] * 0.9f + h;
    d.m_9C = h / d.value;
}

extern int g_c518Colours[];           // 0x003963B4: g_feFade colour index per kind
extern struct CTexture *g_fe_46465C;    // 0x0046465C: the banner icon texture

// FUNCTION: 0x000c3e90 ?Func_C3E90@C_vt_003AB518@@QAEPAUCGt2dFrame@@HH@Z (NONMATCHING see below; esc228: not a declaration order case, this=EBX follows the caller 0xC3D00's stack param; best score 107)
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
CGt2dFrame *C_vt_003AB518::Func_C3E90(int style, int id)
{
    C518Data &d = *(C518Data *)m_data;
    CGt2dFrame *ret = 0;
    int kind = style & 0xFF;
    if (id != 0xF90) {
        NextSprite();
        if (kind == 8 || kind == 9) {
            CVec2 pivot(0.5f, 0.0f);
            CVec2 pos(g_fe_570418 * 0.5f, g_fe_570414);
            ((CHudSprite *)d.current)->SetPromptText(g_font, (const wchar_t *)g_textBank->strings[id], &pos,
                                                     &pivot, (const CVec4 *)g_feCameraTarget, 1, 1, 0,
                                                     g_c518Heights[kind], 0, FLT_MAX);
        } else {
            CFeSpriteDef *spr = d.current;
            CVec2 pivot(0.5f, 0.0f);
            CVec2 anchor(g_fe_570418 * 0.5f, g_fe_570414);
            spr->SetupFontText(g_font, &anchor, &pivot, &((CVec4 *)&g_feFade)[g_c518Colours[kind]],
                               g_textBank->strings[id], g_2dTextDraw[2], g_c518Heights[kind]);
            CVec2 ts(2.0f / spr->size.x, 2.0f / spr->size.y);
            spr->textScale = *(CFeTextScale *)&ts;
        }
        ret = (CGt2dFrame *)d.current;
    } else if (kind == 10) {
        NextSprite();
        CVec2 size(400.0f, 100.0f);
        CVec2 pivot(0.5f, 0.0f);
        CVec2 pos(g_fe_570418 * 0.5f, g_fe_570414);
        ((CFeSprite *)d.current)->SetImage(&pos, &pivot, &size, (const CVec4 *)g_feCameraTarget,
                                           g_fe_46465C, &g_feIconUVs[0].uv0, &g_feIconUVs[0].uv1, 0);
        ret = (CGt2dFrame *)d.current;
    }
    if (++d.m_94 >= 0x2C2) {
        d.m_94 = -1;
        d.m_A0 = 160.0f / d.value;
    }
    return ret;
}

// FUNCTION: 0x000c40c0
// Centres two nodes' x around half the screen width (a static computed on first use): a is placed
// to end 16 before it, b 16 after.
void FeCentreNodes(CGt2dFrame *a, CGt2dFrame *b)
{
    static float half = g_fe_570418 * 0.5f;
    // Temporaries stored into the members, not named CVec2 locals: the game realigns here (and esp,-8)
    // although 0xC3D00 calls it aligned; named locals make it W and the realign goes (esc75/esc76).
    a->pos = CVec2(half - 16.0f - a->size.x, a->pos.y);
    b->pos = CVec2(half + 16.0f, b->pos.y);
}
