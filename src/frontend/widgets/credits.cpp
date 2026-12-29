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
#include "frontend/screenmgr.h"           // g_frontEndShared
#include "hud/hudwidget.h"                // CHudSprite::SetPromptText
#include "core/textbank.h"
#include "core/textids.h"
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order. The names of the derived ones must stay: they decide the order in memory.
const float krPromptBarHeight = 64.0f;
const float krLongestText     = 600.0f;
const float krTextHeightShare = 0.9f;
const float krKind7Gap         = 10.0f;
const float krKind5Gap       = 16.0f;
const float krKind1Gap         = 20.0f;
const float krKind2Gap       = 60.0f;
const float krKind3Gap        = 120.0f;
const float krFlagGap   = 320.0f;
const float krLastLineDistance    = 160.0f;
const float krSlowSpeed       = 70.0f;
const float krFastSpeed      = 90.0f;
const float krLinesFadeTime      = 1.0f;
const float krShowTime        = 3.0f;
const float krFullFade        = 1.0f;
const float krEndWaitTime     = 0.1f;
extern const float krCreditTextHeights[12] = { 28.0f, 28.0f, 36.0f, 48.0f, 25.0f, 25.0f, 22.0f, 22.0f, 40.0f, 28.0f, 120.0f, 24.0f }; // 0x00396384, by kind
extern const int knCreditColours[12] = { 1, 3, 3, 3, 1, 3, 1, 3, 17, 17, 17, 0 }; // 0x003963B4: g_frontEndShared colour index per kind

const CVec2 kViewportOrigin(0.0f, 71.0f);                               // 0x00406EC0
const CVec2 kViewEnd(krMenuTotalWidth, krLayoutSizeY - krPromptBarHeight); // 0x00570410 640 416

// Never called: it only keeps constants in the file that the game's file has too.
inline float UnplacedConstants293(float r) { return r * krLongestText + r * krFullFade; }

// FeFreeNode (0x1C1610), inline: frees a node's children, then the node itself from its parent's list.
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

// The lines: the number of the text, and in `style` CREDIT_ flags and in the low byte the kind of line (krCreditTextHeights
// 0x396384, knCreditColours 0x3963B4).
struct SCreditLine { unsigned short id, style; };
enum
{
    CREDIT_KIND         = 0xFF,
    CREDIT_GAP_BEFORE   = 0x100,
    CREDIT_GAP_AFTER    = 0x200,
    CREDIT_PAIR         = 0x400,        // stands beside the text of the next line
    CREDIT_SLOW         = 0x1000,       // the credits slow down
    CREDIT_DOUBLE_SPACE = 0x2000,       // one empty line after it
    CREDIT_FAST         = 0x8000        // they speed up
};
enum                                    // the lower byte: the kind of line, which gives it its height and colour
{
    CREDITKIND_NAME            = 0,
    CREDITKIND_JOB             = 1,     // "Producers", above their names
    CREDITKIND_TEAM            = 2,     // "EA STUDIO TEAM"
    CREDITKIND_COMPANY         = 3,     // "Criterion Games"
    CREDITKIND_SMALL_NAME      = 4,     // the many names of the testers and the like, mostly two beside each other
    CREDITKIND_SECTION         = 5,     // "QUALITY ASSURANCE TESTERS", "Music"
    CREDITKIND_SONG_DETAIL     = 6,     // who plays and wrote it
    CREDITKIND_SONG            = 7,
    CREDITKIND_CONGRATULATIONS = 8,     // the first line, and the two under it: texts with effects
    CREDITKIND_COMPLETED       = 9,
    CREDITKIND_LOGO            = 10,    // with TEXT_NONE a picture
    CREDITKIND_LAST_LINE       = 11
};
extern SCreditLine g_creditLines[];        // 0x003EB150

void FePlaceSideBySide(CGt2dFrame *a, CGt2dFrame *b);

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
// Opens the credits at their first line, or at the fourth when `atFourthLine` is set. They are cut off by a node over the
// movie's picture (0x406EC0 to 0x570410).
bool CB3CreditsComponent::Prepare(bool atFourthLine)
{
    m_active = true;
    m_0B = false;
    CGt2dFrame *parent = (CGt2dFrame *)g_frontEndShared.m_spritePool.m_rootNode;
    m_endTime = -1.0f;
    m_lineTime = 0.0f;
    m_nextLine = 0;
    m_counter = 0;
    m_current = 0;
    m_state = STATE_SCROLL;
    m_speed = krSlowSpeed;
    m_targetSpeed = krSlowSpeed;
    if (atFourthLine)
        m_nextLine = 3;
    for (int i = 0; i < 32; i++)
        m_sprites[i] = 0;
    CGt2dFrame *&rootRef = m_root;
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
    g_frontEndShared.m_spritePool.m_layers[m_layer].m_clipNode = rootRef;
    return true;
}

// FUNCTION: 0x000c3550
// Slot 0: moves the credits on and changes the speed towards its target by one pixel per second each second. `arg` holds a
// float.
void CB3CreditsComponent::UpdateFrame(int arg)
{
    float dt = *(float *)& arg;
    UpdateScroll(arg);
    if (m_speed != m_targetSpeed) {
        union { float f; unsigned int u; } s;
        s.f = m_targetSpeed - m_speed;
        s.u = (s.u & 0xbf800000) | 0x3f800000;
        dt = s.f * dt;
        if (Abs(dt) > Abs(m_targetSpeed - m_speed))
            m_speed = m_targetSpeed;
        else
            m_speed = dt + m_speed;
    }
}

// FUNCTION: 0x000c3620
// Slot 1: closes the credits.
void CB3CreditsComponent::Release()
{
    m_active = false;
    CFeSpriteDef **p = m_sprites;
    int n = 32;
    do {
        if (*p) {
            g_frontEndShared.m_spritePool.FreeInline(*p, m_layer);
            *p = 0;
        }
        p++;
    } while (--n);
    CGt2dFrame *&rootRef = m_root;
    FeFreeNodeInline(rootRef);
    rootRef = 0;
}

// Moves a line up by `step` pixels, until it is out of sight.
static __forceinline void CreditsScrollSprite(CFeSprite *s, float step)
{
    if (s) {
        CVec2 p = s->pos - CVec2(0.0f, step);
        if (-128.0f > p.y)
            p.y = -128.0f;
        s->pos = p;
    }
}

// Must stay a wrapper: a direct call from 0xC36F0 changes the registers of AddLine (0xC3E90), which 0xC3D00 calls.
static __forceinline void CreditsAddNextLine(CB3CreditsComponent *w)
{
    AddNextCreditsLine(w);
}

// FUNCTION: 0x000c36f0 ?UpdateScroll@CB3CreditsComponent@@QAEXH@Z
// The credits' frame (m_state). They scroll up and the next line is added when it is due; after the last line has had time
// to come up, the picture is held for 3 s, then the lines fade (and the movie is darkened: m_fadeTime of the background).
// `arg` holds a float.
void CB3CreditsComponent::UpdateScroll(int arg)
{
    float dt = *(float *)&arg;
    switch ((unsigned int)m_state) {
    case STATE_SCROLL:
        if (m_endTime != -1.0f) {
            m_endTime -= dt;
            if (m_endTime < 0.0f) {
                m_state = STATE_HOLD;
                m_endTime = krShowTime;
            }
        }
        if (m_lineTime > 0.0f) {
            m_lineTime -= dt;
            if (m_lineTime <= 0.0f)
                m_lineTime = 0.0f;
        } else {
            CreditsAddNextLine(this);
        }
        {
            float step = m_speed * dt;
            for (int i = 0; i < 32; i++)
                CreditsScrollSprite((CFeSprite *)m_sprites[i], step);
        }
        break;
    case STATE_HOLD:
        m_endTime -= dt;
        if (m_endTime <= 0.0f) {
            m_state = STATE_FADE;
            m_endTime = krLinesFadeTime;
            g_widgetMgr.m_background.m_fadeTime = (float)g_creditsMovieTime * 0.001f + krLinesFadeTime;
        }
        break;
    case STATE_FADE: {
        m_endTime -= dt;
        float alpha = m_endTime;
        if (alpha <= 0.0f) {
            m_endTime = krEndWaitTime;
            m_state = STATE_END;
            alpha = 0.0f;
        }
        for (int i = 0; i < 32; i++) {
            CFeSpriteDef *line = m_sprites[i];
            if (line) {
                CVec4 colour = line->colour;
                colour.w = alpha;
                line->colour = colour;
            }
        }
        break;
    }
    case STATE_END:
        m_endTime -= dt;
        if (m_endTime < 0.0f)
            m_endTime = 0.0f;
        break;
    }
}

// FUNCTION: 0x000c3c70
bool CB3CreditsComponent::IsDone()
{
    return m_state == STATE_END && m_endTime == 0.0f;
}

// FUNCTION: 0x000c3ca0
// Takes the next of the 32 sprites for a new line; the line it showed is long out of sight.
void CB3CreditsComponent::NextSprite()
{
    int tex = g_frontEndShared.m_spritePool.m_rootNode;  // the sprite's parent (no texture); must be read here
    int slot = (int)m_counter % 32;
    m_counter++;
    if (!m_sprites[slot])
        m_sprites[slot] = g_frontEndShared.m_spritePool.Alloc(tex, m_layer);
    m_current = m_sprites[slot];
}

// FUNCTION: 0x000c3d00
// Adds the next line at the bottom (with CREDIT_PAIR two texts beside each other) and works out the wait until the one
// after it: the height of this line plus the gaps that its flags and the kind of the next line ask for, over the speed.
void __stdcall AddNextCreditsLine(CB3CreditsComponent *w)
{
    CONV_STACK_ASM(w);      // ONLY-MATCHING: passes w on the stack
    int i = w->m_nextLine;
    if (i != -1) {
        unsigned short style = g_creditLines[i].style;
        unsigned kind = style & CREDIT_KIND;
        CGt2dFrame *line = w->AddLine(style, g_creditLines[i].id);
        float height = krCreditTextHeights[kind] * krTextHeightShare;
        i = w->m_nextLine;
        if (i != -1) {
            if (style & CREDIT_FAST) {
                w->m_targetSpeed = krFastSpeed;
            } else if (style & CREDIT_SLOW) {
                w->m_targetSpeed = krSlowSpeed;
            }
            if (style & CREDIT_PAIR) {
                style = g_creditLines[i].style;
                int id = g_creditLines[i].id;
                FePlaceSideBySide(line, w->AddLine(style, id));
            }
            // the gap above the line after it
            i = w->m_nextLine;
            if (i != -1) {
                unsigned short next = g_creditLines[i].style;
                unsigned long nextKind = next & CREDIT_KIND;
                if (nextKind == CREDITKIND_TEAM) {
                    height += krKind2Gap;
                } else if (CREDITKIND_JOB == nextKind) {
                    height += krKind1Gap;
                } else if (nextKind == CREDITKIND_COMPANY) {
                    height += krKind3Gap;
                } else if (nextKind == CREDITKIND_SONG) {
                    height += krKind7Gap;
                } else if (nextKind == CREDITKIND_SECTION) {
                    height += krKind5Gap;
                }
                if (next & CREDIT_GAP_BEFORE) {
                    height += krFlagGap;
                }
            }
        }
        if (style & CREDIT_GAP_AFTER) {
            height += krFlagGap;
        }
        if (style & CREDIT_DOUBLE_SPACE) {
            height = krCreditTextHeights[kind] * krTextHeightShare + height;
        }
        w->m_lineTime = height / w->m_speed;
    }
}


// A CVec2 temporary built in a call's argument list.
static __forceinline const CVec2 *TempVec2(const CVec2 &v) { return &v; }

// FUNCTION: 0x000c3e90 ?AddLine@CB3CreditsComponent@@
// Lays one text of the credits out at the lower edge of the picture and goes on to the next line of the table. TEXT_NONE
// stands for something else: the logo (CREDITKIND_LOGO) or, with any other kind, an empty line, for which it returns 0.
// After the last line it sets the clock that ends the credits.
CGt2dFrame *CB3CreditsComponent::AddLine(unsigned short style, int id)
{
    CGt2dFrame *ret = 0;
    int kind = style & CREDIT_KIND;
    if (id != TEXT_NONE) {
        NextSprite();
        if (kind == CREDITKIND_CONGRATULATIONS || kind == CREDITKIND_COMPLETED) {
            float height = krCreditTextHeights[kind];
            void **strings = (void **)g_textBank->strings;
            ((CHudSprite *)m_current)->SetPromptText(g_graphicsManager.m_font, TempVec2(CVec2(krMenuTotalWidth * 0.5f, kViewEnd.y)), TempVec2(CVec2(0.5f, 0.0f)), &g_frontEndShared.m_white, 1, 1, 0, height, (const wchar_t *)strings[id], 0, FLT_MAX);
        } else {
            CFeSpriteDef *spr = m_current;
            CVec2 pivot(0.5f, 0.0f);
            CVec2 anchor(krMenuTotalWidth * 0.5f, kViewEnd.y);
            spr->SetupFontText(krCreditTextHeights[kind], g_graphicsManager.m_font, &anchor, &pivot, &((CVec4 *)&g_frontEndShared)[knCreditColours[kind]], g_textBank->strings[id], g_2dTextDraw[2]);
            CVec2 pixel(2.0f / spr->size.x, 2.0f / spr->size.y);
            spr->textScale = *(CFeTextScale *)&pixel;
        }
        ret = (CGt2dFrame *)m_current;
    } else if (kind == CREDITKIND_LOGO) {
        NextSprite();
        CVec2 size(400.0f, 100.0f);
        CVec2 pivot(0.5f, 0.0f);
        CVec2 pos(krMenuTotalWidth * 0.5f, kViewEnd.y);
        ((CFeSprite *)m_current)->SetImage(&pos, &pivot, &size, &g_frontEndShared.m_white,
                                           g_feLogoTexture, &g_iconRects[0].uv0, &g_iconRects[0].uv1, 0);
        ret = (CGt2dFrame *)m_current;
    }
    if (++m_nextLine >= 0x2C2) {
        m_nextLine = -1;
        m_endTime = krLastLineDistance / m_speed;
    }
    return ret;
}

// FUNCTION: 0x000c40c0
// Puts two texts side by side: a ends 16 pixels left of the middle of the screen, b begins 16 pixels right of it.
void FePlaceSideBySide(CGt2dFrame *a, CGt2dFrame *b)
{
    static float half = krMenuTotalWidth * 0.5f;
    // The vectors must not get names: that would change the stack frame.
    a->pos = CVec2(half - 16.0f - a->size.x, a->pos.y);
    b->pos = CVec2(half + 16.0f, b->pos.y);
}

SCreditLine g_creditLines[706] = {                          // 0x003EB150
#include "menutextids.inc"
};
#include "core/startvalue.h"
