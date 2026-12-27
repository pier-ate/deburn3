// The credits at the end of the game (g_widgetMgr+0x7580): 706 lines of text scroll up over the last movie. A table gives
// for each line its text and its kind (size, colour, gaps); at most 32 lines are on the screen, and their sprites are
// used again in turn.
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
#include <float.h>
#include "frontend/feicons.h"
#include "frontend/scrollbar.h"           // CFeSprite::SetImage, g_iconRects
#include "frontend/screenmgr.h"           // g_feFade
#include "hud/hudwidget.h"                // CHudSprite::SetPromptText
#include "core/textbank.h"
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order. The names of the derived ones must stay: they decide the order in memory.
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
extern const float krHintTextHeights[12] = { 28.0f, 28.0f, 36.0f, 48.0f, 25.0f, 25.0f, 22.0f, 22.0f, 40.0f, 28.0f, 120.0f, 24.0f }; // 0x00396384, by kind
extern const int knHintColours[12] = { 1, 3, 3, 3, 1, 3, 1, 3, 17, 17, 17, 0 }; // 0x003963B4: g_feFade colour index per kind

const CVec2 kViewportOrigin(0.0f, 71.0f);                               // 0x00406EC0
const CVec2 kViewEnd(krMenuTotalWidth, krLayoutSizeY - krPromptBarHeight); // 0x00570410 640 416

// Never called: it only keeps constants in the file that the game's file has too.
inline float UnplacedConstants293(float r) { return r * krLongestText + r * krFullFade; }

// The layout of m_data (the object starts at +0x0C).
struct C518Data
{
    CFeSpriteDef *sprites[32];          // +0x0C
    CFeSpriteDef *current;              // +0x8C
    CGt2dFrame      *root;                 // +0x90
    int           nextLine;                 // the next line of the table, -1 = no more
    unsigned int  counter;              // +0x98 lines so far
    float         timeToNextLine;                 // seconds until the next line
    float         endTimer;                 // +0xA0 the clock of the end, -1 = not running
    float         value;                // +0xA4 speed in pixels per second
    float         target;               // +0xA8 the speed it changes to
    int           state;                // +0xAC 0 scrolling, 1 waiting, 2 fading out, 3 done
};

// FeFreeRootSprite (0x1C1610), inline: frees a node's children, then the node itself from its parent's list.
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
        list->used = block->next ? block->next : 0;     // ONLY-MATCHING: the test changes nothing
    }
    block->next = list->heap->freeList;
    if (block->next)
        block->next->prev = block;
    list->heap->freeList = block;
}

#include "frontend/scrollbar.h"           // CFeSprite
#define g_creditsMovieTime IN_OBJECT(g_game, 0x2d094, unsigned int *)  // 0x004D4234 the time of the movie in milliseconds

// The lines: number of the text, and in `style` the kind (low byte: krHintTextHeights 0x396384, knHintColours 0x3963B4) and
// flags: 0x100 / 0x200 a wide gap before / after the line, 0x400 two texts side by side, 0x1000 / 0x8000 slower / faster
// from here on, 0x2000 an empty line after it.
struct SC518Entry { unsigned short id, style; };
extern SC518Entry g_c518Table[];        // 0x003EB150

void FeCentreNodes(CGt2dFrame *a, CGt2dFrame *b);

// CGt2dFrame::AddChild (0x1C1530), inline: a new node under `parent`.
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
// Opens the credits at their first line, or at the fourth when `startInState3` is set (the name is wrong: it sets nextLine,
// not the state). They are cut off by a node over the movie's picture (0x406EC0 to 0x570410).
bool CB3CreditsComponent::Prepare(bool startInState3)
{
    // C518Data's members, but they must be reached from `this`, not through a C518Data reference.
    m_active = true;
    m_0B = false;
    CGt2dFrame *parent = (CGt2dFrame *)g_feFade.m_texDict.m_textureId;
    *(float *)((char *)this + 0xA0) = -1.0f;    // endTimer
    *(float *)((char *)this + 0x9C) = 0.0f;     // timeToNextLine
    *(int *)((char *)this + 0x94) = 0;          // nextLine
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
    rootRef->pos = kViewportOrigin;
    // must be a local
    CVec2 size(kViewEnd.x - kViewportOrigin.x, kViewEnd.y - kViewportOrigin.y);
    rootRef->size = size;
    g_feFade.m_texDict.m_layers[m_layer].m_clipNode = (int)rootRef;
    return true;
}

// FUNCTION: 0x000c3550
// Slot 0: moves the credits on and changes the speed towards its target by one pixel per second each second. `arg` holds a
// float.
void CB3CreditsComponent::UpdateFrame(int arg)
{
    float dt = *(float *)& arg;
    UpdateScroll(arg);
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

// FUNCTION: 0x000c3620
// Slot 1: closes the credits.
void CB3CreditsComponent::Release()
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

// Moves a line up by `step` pixels, until it is out of sight.
static __forceinline void C518ScrollSprite(CFeSprite *s, float step)
{
    if (s) {
        CVec2 p = s->pos - CVec2(0.0f, step);
        if (-128.0f > p.y)
            p.y = -128.0f;
        s->pos = p;
    }
}

// Must stay a wrapper: a direct call from 0xC36F0 changes the registers of Func_C3E90 (0xC3E90), which 0xC3D00 calls.
static __forceinline void C518UpdateTarget(CB3CreditsComponent *w)
{
    AddNextCreditsLine(w);
}

// FUNCTION: 0x000c36f0 ?UpdateScroll@CB3CreditsComponent@@QAEXH@Z
// The credits' frame. State 0 scrolls the lines up and adds the next one when it is due; after the last line has had time
// to come up, state 1 holds the picture for 3 s, state 2 fades the lines (and has the movie darkened: m_fadeTime of the
// background) and state 3 is the end. `arg` holds a float. The sprites must be read from `this` + 0x0C, not m_data.
void CB3CreditsComponent::UpdateScroll(int arg)
{
    C518Data &d = *(C518Data *)m_data;
    float dt = *(float *)&arg;
    switch ((unsigned int)d.state) {
    case 0:
        if (d.endTimer != -1.0f) {
            d.endTimer -= dt;
            if (d.endTimer < 0.0f) {
                d.state = 1;
                d.endTimer = krShowTime;
            }
        }
        if (d.timeToNextLine > 0.0f) {
            d.timeToNextLine -= dt;
            if (d.timeToNextLine <= 0.0f)
                d.timeToNextLine = 0.0f;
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
        d.endTimer -= dt;
        if (d.endTimer <= 0.0f) {
            d.state = 2;
            d.endTimer = krFadeInTime;
            g_widgetMgr.m_background.m_fadeTime = (float)g_creditsMovieTime * 0.001f + krFadeInTime;
        }
        break;
    case 2: {
        d.endTimer -= dt;
        float alpha = d.endTimer;
        if (alpha <= 0.0f) {
            d.endTimer = krFadeOutTime;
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
        d.endTimer -= dt;
        if (d.endTimer < 0.0f)
            d.endTimer = 0.0f;
        break;
    }
}

// FUNCTION: 0x000c3c70
bool CB3CreditsComponent::IsDone()
{
    C518Data &d = *(C518Data *)m_data;
    return d.state == 3 && d.endTimer == 0.0f;
}

// FUNCTION: 0x000c3ca0
// Takes the next of the 32 sprites for a new line; the line it showed is long out of sight.
void CB3CreditsComponent::NextSprite()
{
    C518Data &d = *(C518Data *)m_data;
    int tex = g_feFade.m_texDict.m_textureId;  // must be read here
    int slot = (int)d.counter % 32;
    d.counter++;
    if (!d.sprites[slot])
        d.sprites[slot] = g_feFade.m_texDict.Alloc(tex, m_layer);
    d.current = d.sprites[slot];
}

// FUNCTION: 0x000c3d00
// Adds the next line at the bottom (with flag 0x400 two texts beside each other) and works out the wait until the one
// after it: the height of this line plus the gaps that its flags and the kind of the next line ask for, over the speed.
void __stdcall AddNextCreditsLine(CB3CreditsComponent *w)
{
    CONV_STACK_ASM(w);      // ONLY-MATCHING: passes w on the stack
    C518Data &d = *(C518Data *)((char *)w + 0xC);
    int i = d.nextLine;
    if (i != -1) {
        unsigned short style = g_c518Table[i].style;
        unsigned kind = style & 0xFF;
        CGt2dFrame *a = w->Func_C3E90(style, g_c518Table[i].id);
        float h = krHintTextHeights[kind] * krTextHeightShare;
        i = d.nextLine;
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
            i = d.nextLine;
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
        d.timeToNextLine = h / d.value;
    }
}


// A CVec2 temporary built in a call's argument list.
static __forceinline const CVec2 *TempVec2(const CVec2 &v) { return &v; }

// FUNCTION: 0x000c3e90 ?Func_C3E90@CB3CreditsComponent@@
// Lays one text of the credits out at the lower edge of the picture and goes on to the next line of the table. Text 0xF90
// stands for something else: a logo (kind 10) or, with any other kind, an empty line, for which it returns 0. Kinds 8 and 9
// are texts with effects. After the last line it sets the clock that ends the credits.
CGt2dFrame *CB3CreditsComponent::Func_C3E90(unsigned short style, int id)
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
    if (++d.nextLine >= 0x2C2) {
        d.nextLine = -1;
        d.endTimer = krFadeDistance / d.value;
    }
    return ret;
}

// FUNCTION: 0x000c40c0
// Puts two texts side by side: a ends 16 pixels left of the middle of the screen, b begins 16 pixels right of it.
void FeCentreNodes(CGt2dFrame *a, CGt2dFrame *b)
{
    static float half = krMenuTotalWidth * 0.5f;
    // The vectors must not get names: that would change the stack frame.
    a->pos = CVec2(half - 16.0f - a->size.x, a->pos.y);
    b->pos = CVec2(half + 16.0f, b->pos.y);
}

SC518Entry g_c518Table[706] = {                          // 0x003EB150
#include "menutextids.inc"
};
#include "core/startvalue.h"
