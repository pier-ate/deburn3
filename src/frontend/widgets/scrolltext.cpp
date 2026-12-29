// A box with a long text that scrolls, for example the terms of use of the online game. A bar, a frame that
// is not filled, can mark one line. Its functions 0xD06B0 and 0xD06D0 are in passcode.cpp.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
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
#include "frontend/scrolltext.h"
#include "frontend/fesprite.h"
#include "frontend/fecommon.h"
#include "cg1/fenode.h"
#include "frontend/barsprites.h"
#include "core/conv.h"
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order. The names of the derived ones must stay: they decide the order in memory.
const float krTextSize = 26.0f;
const float krLineGap  = 1.0f;

const float krWindowRowTotalHeight = krTextSize + krLineGap;            // 0x00570FA0 27


CVec2 s_border(16.0f, 16.0f);                   // 0x407B00 the margin; must not be static

// How the 2D library shall set the text (0x570F10): the same layout as CFeTextBoxParams (frontend/textboxparams.h).
struct CFeTextWindow
{
    CVec2          origin;              // +0x00
    float          height;              // +0x08 (26)
    float          scale;               // +0x0C the gap between two lines (1)
    void          *font;                // +0x10
    short          firstLine;           // +0x14 the first line that is drawn
    short          numLines;            // +0x16 how many are drawn
};
static CFeTextWindow s_window;

struct CFont;
struct CFrontEndShared;

// CGt2dFrame::AddChild (0x1C1530), inline: a new node under `parent`.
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
    CVec2 *sz = &n->size;                       // must go through a pointer
    sz->x = 1.0f;
    sz->y = 1.0f;
    n->colour.x = 1.0f;
    n->colour.y = 1.0f;
    n->colour.z = 1.0f;
    n->colour.w = 1.0f;
    block++;                                    // must stand behind the stores
    n = (CGt2dFrame *)block;
    return n;
}
static __forceinline void FeResetRect(CFeSpriteDef *n)
{
    n->pos.x = 0.0f;
    n->pos.y = 0.0f;
    CVec2 *sz = &n->size;
    sz->x = 1.0f;
    sz->y = 1.0f;
    n->colour.x = 1.0f;
    n->colour.y = 1.0f;
    n->colour.z = 1.0f;
    n->colour.w = 1.0f;
}

// FUNCTION: 0x000d0150 ?Setup@CB3PageTextComponent@@QAE_NPBUCVec2f@@0PBGH@Z
// Opens the box at `pos`, `size` large, with `text`. The text stands under a node that cuts it off at the edges; there is no
// bar yet. `pivot` must be declared before `anchor`.
bool CB3PageTextComponent::Setup(const CVec2f *pos, const CVec2f *size, const unsigned short *text, int mode)
{
    CONV_STACK(size);
    CONV_STACK(text);
    CONV_STACK(mode);
    m_active = true;
    m_0B = false;
    CGt2dFrame *root = (CGt2dFrame *)g_frontEndShared.m_spritePool.m_rootNode;
    CGt2dFrame *clip = FeAddChildInline(root);
    m_clip = (CFeSpriteDef *)clip;
    FeResetRect(m_clip);
    {
        CVec2 p(s_border.x * 0.5f + pos->x, pos->y + s_border.y);
        m_clip->pos = p;
    }
    {
        CVec2 sz(size->x - s_border.x, size->y - (s_border.y + 2.0f));
        m_clip->size = sz;
    }
    g_frontEndShared.m_spritePool.m_layers[m_layer + 1].m_clipNode = (CGt2dFrame *)m_clip;
    s_window.scale = 1.0f;
    s_window.height = krTextSize;
    {
        CVec2 o(0.0f, 0.0f);
        s_window.origin = o;
    }
    s_window.font = g_graphicsManager.m_fontSmall;
    s_window.firstLine = 0;
    s_window.numLines = (short)(int)(size->y / krWindowRowTotalHeight + 2.0f);
    m_text = g_frontEndShared.m_spritePool.Alloc((int)root, m_layer + 1);
    CVec2 pivot(0.0f, 0.0f);
    CVec2 anchor(pos->x + s_border.x, pos->y + s_border.y);
    m_text->SetupTextBox(size->x - s_border.x * 2.0f, &anchor, &pivot, &g_frontEndShared, text, &s_window, mode, 0);
    m_frame = (CFeSpriteDef *)g_frontEndShared.m_spritePool.Alloc((int)root, m_layer);
    CVec2 zero(0.0f, 0.0f);
    ((CFeSpriteSetup *)m_frame)->SetupPanelEx((const CVec2 *)pos, &zero, (const CVec2 *)size, FEPANEL_BOX, 0);
    m_cursor = 0;
    m_cursorY = pos->y + s_border.y;
    m_origin = m_text->pos;
    return true;
}

// FUNCTION: 0x000d03d0
// Slot 1: closes the box.
void CB3PageTextComponent::Release()
{
    m_active = false;
    g_frontEndShared.m_spritePool.Free(m_layer + 1, m_text);
    if (m_cursor)
        g_frontEndShared.m_spritePool.Free(m_layer + 1, m_cursor);
    g_frontEndShared.m_spritePool.Free(m_layer, m_frame);
    g_frontEndShared.m_spritePool.m_layers[m_layer + 1].m_clipNode = 0;
    m_text = 0;
    m_cursor = 0;
    m_frame = 0;
    FeFreeRootSprite(m_clip);
    m_clip = 0;
}

// FUNCTION: 0x000d0440
// Moves the bar down by a line, or the text up once the bar is at the bottom. Returns false at the end of the text. The goto
// must stay.
bool CB3PageTextComponent::ScrollDown()
{
    CFeSpriteDef *text = m_text;
    CFeSpriteDef *frame = m_frame;
    if (frame->size.y - s_border.y > text->size.y) {
        float y = m_cursorY + krWindowRowTotalHeight;
        if (text->pos.y + text->size.y > y) {
            m_cursorY = y;
            CVec2 p(m_cursor->pos.x, y);
            m_cursor->pos = p;
            return true;
        }
        goto fail;
    } else {
        CFeSpriteDef *cursor = m_cursor;
        if (cursor->size.y + m_cursorY + krWindowRowTotalHeight < frame->pos.y + frame->size.y) {
            m_cursorY = m_cursorY + krWindowRowTotalHeight;
            CVec2 p(cursor->pos.x, m_cursorY);
            cursor->pos = p;
            return true;
        }
        CVec2 p = text->pos;
        if (m_clip->pos.y - (text->size.y - m_clip->size.y) >= p.y) {
        fail:
            return false;
        }
        p.y = p.y - krWindowRowTotalHeight;
        text->pos = p;
        s_window.firstLine = (short)((int)((m_origin.y - p.y) / krWindowRowTotalHeight) - 1);
        return true;
    }
}

// FUNCTION: 0x000d0560
// Moves the bar up by a line, or the text down once the bar is at the top. Returns false at the beginning of the text.
bool CB3PageTextComponent::ScrollUp()
{
    float step = krWindowRowTotalHeight;
    float y = m_cursorY - step;
    if (y >= m_origin.y) {
        m_cursorY = y;
        CVec2 p(m_cursor->pos.x, y);
        m_cursor->pos = p;
        return true;
    }
    CFeSpriteDef *text = m_text;
    CVec2 p = text->pos;
    if (p.y >= m_origin.y) {
        p.y = m_origin.y;
        text->pos = p;
        return false;
    }
    p.y = step + p.y;
    text->pos = p;
    s_window.firstLine = (short)((int)((m_origin.y - p.y) / step) - 1);
    return true;
}

// FUNCTION: 0x000d0610
// Puts the bar on the current line; makes it first if there is none.
void CB3PageTextComponent::PlaceCursor()
{
    int root = g_frontEndShared.m_spritePool.m_rootNode;
    if (!m_cursor)
        m_cursor = g_frontEndShared.m_spritePool.Alloc(root, m_layer + 1);
    CFeSpriteDef *frame = m_frame;
    CVec2 size(frame->size.x - s_border.x, krTextSize + krLineGap);     // must not be krWindowRowTotalHeight: the game reads the number 27 at 0x3897A8 (0xD0667)
    CVec2 pivot(0.0f, 0.0f);
    CVec2 anchor(frame->pos.x + s_border.x * 0.5f, m_cursorY);
    m_cursor->SetupText(&anchor, &pivot, &size, FEBOX_FLAT_EDGES, 0.0f);
}
