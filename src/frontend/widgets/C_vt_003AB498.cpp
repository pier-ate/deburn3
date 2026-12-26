// Front-end widget C_vt_003AB498, the scrolling text box (config/tu_split.csv tu 308,
// 0xD0150-0xD06B0, .CRT$XCU segment 293: headers H1 H2 H3 H5 H4 H6). The set-up function
// 0xD0150 (this=EDI, position=EBX, 3 stack arguments) is not decompiled yet.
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
#include "frontend/C_vt_003AB498.h"
#include "frontend/fesprite.h"
#include "frontend/fecommon.h"
#include "cg1/fenode.h"
#include "net/fesprites.h"
#include "core/conv.h"
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order (row 307 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krTextSize = 26.0f;
const float krLineGap  = 1.0f;

const float krWindowRowTotalHeight = krTextSize + krLineGap;            // 0x00570FA0 27


CVec2 s_border(16.0f, 16.0f);                   // 0x407B00 (esc399: external linkage; q33x: constructed, as its place in .data says)

// 0x570F10: the text layout the box passes to the 2D library; +0x14 is the first visible line.
struct CFeTextWindow
{
    CVec2          origin;              // +0x00
    float          height;              // +0x08 (26)
    float          scale;               // +0x0C (1)
    void          *font;                // +0x10
    short          firstLine;           // +0x14
    short          numLines;            // +0x16
};
static CFeTextWindow s_window;

struct CFont;
struct CFeFade;

// 0x1C1530 CGt2dFrame::AddChild inlined into the widget (as in C_vt_003AB4A0.cpp).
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
    CVec2 *sz = &n->size;                       // esc613: esc612's size pointer keeps the pos zeros first
    sz->x = 1.0f;
    sz->y = 1.0f;
    n->colour.x = 1.0f;
    n->colour.y = 1.0f;
    n->colour.z = 1.0f;
    n->colour.w = 1.0f;
    block++;                                    // the game stores everything block-relative, then `add eax,8`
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

// FUNCTION: 0x000d0150 ?Setup@C_vt_003AB498@@QAE_NPBUCVec2f@@0PBGH@Z (esc677 MATCH 64 -> 0: harness with the REAL
// SetupTextBox (C_vt_003AB498.r2d5.cpp: it writes XMM0-5 only, so the zero stays in XMM7 and the frame is 0x20)
// 64 -> 36 = the ltcgfull score; `pivot` declared before `anchor` (the game stores the pivot right after Alloc
// returns, between the two anchor loads) 36 -> 0. History: esc613 90 -> 64: the AddChild and
// FeResetRect stores in the game's order (esc612: size through CVec2*, the block advance after all the block-relative
// stores); left: the zero lives in XMM7 for the whole body (ours XMM1, so the later XMM numbers shift) and the
// frame is 0x28 (game 0x20); one shared CVec2 zero for pivot/panel 65, s_window.origin memberwise 133; esc567 92 -> 90: the setup stand-in file no longer escapes &g_graphicsManager.m_fontSmall (tools/escprune.py);esc399 138 -> 92: the game re-reads s_border (0x407B00) after every store through m_clip (4 loads), ours kept both floats in XMM2/XMM3: s_border has external linkage and the driver escapes its address (g_w498BorderEscape), so the sprite stores may alias it; making it non-static alone was neutral. Left: the AddChild stores (below) and the zero in XMM7 (ours XMM1) for the whole body. Earlier: convention (this=EDI, pos=EBX direct, size/text/mode stack, ret 0xC), frame and call set-up match; the inlined AddChild stores the parent, then pos/size/colour ascending with xmm7=0 and xmm0=1.0, ours hoists the size/colour stores above the parent store and pos last (same unsolved issue as 0xC4170/0xC9F50); sub esp 0x28 vs 0x20; tried: float zero/one locals, pos/size via CVec2 locals, driver caller with/without aligned frame)
// Lays `text` out in a clipped box at `pos` (size `size`): a clip node, the text sprite (scrolled
// by the cursor functions below) and a panel frame. this=EDI, pos=EBX, ret 0xC.
bool C_vt_003AB498::Setup(const CVec2f *pos, const CVec2f *size, const unsigned short *text, int mode)
{
    CONV_STACK(size);
    CONV_STACK(text);
    CONV_STACK(mode);
    m_active = true;
    m_0B = false;
    CGt2dFrame *root = (CGt2dFrame *)g_feFade.m_texDict.m_textureId;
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
    g_feFade.m_texDict.m_layers[m_layer + 1].m_0C = (int)m_clip;
    s_window.scale = 1.0f;
    s_window.height = krTextSize;
    {
        CVec2 o(0.0f, 0.0f);
        s_window.origin = o;
    }
    s_window.font = g_graphicsManager.m_fontSmall;
    s_window.firstLine = 0;
    s_window.numLines = (short)(int)(size->y / krWindowRowTotalHeight + 2.0f);
    m_text = g_feFade.m_texDict.Alloc((int)root, m_layer + 1);
    CVec2 pivot(0.0f, 0.0f);
    CVec2 anchor(pos->x + s_border.x, pos->y + s_border.y);
    m_text->SetupTextBox(size->x - s_border.x * 2.0f, &anchor, &pivot, &g_feFade, text, &s_window, mode, 0);
    m_frame = (CFeSpriteDef *)g_feFade.m_texDict.Alloc((int)root, m_layer);
    CVec2 zero(0.0f, 0.0f);
    ((CFeSpriteSetup *)m_frame)->SetupPanelEx((const CVec2 *)pos, &zero, (const CVec2 *)size, 0x1b, 0);
    m_cursor = 0;
    m_cursorY = pos->y + s_border.y;
    m_origin = m_text->pos;
    return true;
}

// FUNCTION: 0x000d03d0
// Slot 1: free the sprites and the clip node.
void C_vt_003AB498::Release()
{
    m_active = false;
    g_feFade.m_texDict.Free(m_layer + 1, m_text);
    if (m_cursor)
        g_feFade.m_texDict.Free(m_layer + 1, m_cursor);
    g_feFade.m_texDict.Free(m_layer, m_frame);
    g_feFade.m_texDict.m_layers[m_layer + 1].m_0C = 0;
    m_text = 0;
    m_cursor = 0;
    m_frame = 0;
    FeFreeRootSprite(m_clip);
    m_clip = 0;
}

// FUNCTION: 0x000d0440
// The shared `return false` sits after the last test: one `fail:` label reached by goto from the first arm.
// Moves the highlight down a line, scrolling the text once the highlight reaches the bottom.
bool C_vt_003AB498::ScrollDown()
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
// Moves the highlight up a line, scrolling the text back once it reaches the top.
bool C_vt_003AB498::ScrollUp()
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
// (formerly not matching: : annotated as matching but the harness differs (drift check 2026-10-04; never matched at its last edit, tools/driftbisect.py)
// NONMATCHING: the game loads g_feTextureId (the parent node) into ECX at entry, before `this` is copied and the cursor tested; here it is loaded inside the branch. The rest matches.
// Creates the highlight bar on first use and lays it over the current line.
void C_vt_003AB498::PlaceCursor()
{
    int root = g_feFade.m_texDict.m_textureId;
    if (!m_cursor)
        m_cursor = g_feFade.m_texDict.Alloc(root, m_layer + 1);
    CFeSpriteDef *frame = m_frame;
    CVec2 size(frame->size.x - s_border.x, krTextSize + krLineGap);     // q28x: the number (0x3897A8), not the start-up constant 0x570FA0 (0xD0667)
    CVec2 pivot(0.0f, 0.0f);
    CVec2 anchor(frame->pos.x + s_border.x * 0.5f, m_cursorY);
    m_cursor->SetupText(&anchor, &pivot, &size, 0x20, 0.0f);
}
