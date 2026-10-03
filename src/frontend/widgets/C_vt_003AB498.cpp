// Front-end widget C_vt_003AB498, the scrolling text box (config/tu_split.csv tu 308,
// 0xD0150-0xD06B0, .CRT$XCU segment 293: headers H1 H2 H3 H5 H4 H6). The set-up function
// 0xD0150 (this=EDI, position=EBX, 3 stack arguments) is not decompiled yet.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/C_vt_003AB498.h"
#include "frontend/fesprite.h"
#include "frontend/fecommon.h"

const float kTextLineHeight = 27.0f;

static CVec2f s_border = { 16.0f, 16.0f };      // 0x407B00
static float  s_lineHeight = kTextLineHeight;   // 0x570FA0 (dynamic initialiser)

// 0x570F10: the text layout the box passes to the 2D library; +0x14 is the first visible line.
struct CFeTextWindow
{
    CVec2f         origin;              // +0x00
    float          height;              // +0x08 (26)
    float          scale;               // +0x0C (1)
    void          *font;                // +0x10
    short          firstLine;           // +0x14
    short          numLines;            // +0x16
};
static CFeTextWindow s_window;

// FUNCTION: 0x000d03d0
// Slot 1: free the sprites and the clip node.
void C_vt_003AB498::Release()
{
    m_active = false;
    g_feTexDict.Free(m_text, m_layer + 1);
    if (m_cursor)
        g_feTexDict.Free(m_cursor, m_layer + 1);
    g_feTexDict.Free(m_frame, m_layer);
    g_feHeapLayers[m_layer + 1].m_0C = 0;
    m_text = 0;
    m_cursor = 0;
    m_frame = 0;
    FeFreeRootSprite(m_clip);
    m_clip = 0;
}

// FUNCTION: 0x000d0440 (NONMATCHING: annotated as matching but the harness differs (drift check 2026-10-04; never matched at its last edit, tools/driftbisect.py))
// NONMATCHING: block layout only; the game places the shared `return false` between the last test and the text scroll (jb to the scroll), here the scroll falls through. Every instruction otherwise matches.
// Moves the highlight down a line, scrolling the text once the highlight reaches the bottom.
bool C_vt_003AB498::ScrollDown()
{
    CFeSpriteDef *text = m_text;
    CFeSpriteDef *frame = m_frame;
    if (frame->size.y - s_border.y > text->size.y) {
        float y = m_cursorY + s_lineHeight;
        if (text->pos.y + text->size.y > y) {
            m_cursorY = y;
            CVec2 p(m_cursor->pos.x, y);
            m_cursor->pos = p;
            return true;
        }
    } else {
        CFeSpriteDef *cursor = m_cursor;
        if (cursor->size.y + m_cursorY + s_lineHeight < frame->pos.y + frame->size.y) {
            m_cursorY = m_cursorY + s_lineHeight;
            CVec2 p(cursor->pos.x, m_cursorY);
            cursor->pos = p;
            return true;
        }
        CVec2 p = text->pos;
        if (m_clip->pos.y - (text->size.y - m_clip->size.y) < p.y) {
            p.y = p.y - s_lineHeight;
            text->pos = p;
            s_window.firstLine = (short)((int)((m_origin.y - p.y) / s_lineHeight) - 1);
            return true;
        }
    }
    return false;
}

// FUNCTION: 0x000d0560
// Moves the highlight up a line, scrolling the text back once it reaches the top.
bool C_vt_003AB498::ScrollUp()
{
    float step = s_lineHeight;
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

// FUNCTION: 0x000d0610 (NONMATCHING: annotated as matching but the harness differs (drift check 2026-10-04; never matched at its last edit, tools/driftbisect.py))
// NONMATCHING: the game loads g_feTextureId (the parent node) into ECX at entry, before `this` is copied and the cursor tested; here it is loaded inside the branch. The rest matches.
// Creates the highlight bar on first use and lays it over the current line.
void C_vt_003AB498::PlaceCursor()
{
    int root = g_feTextureId;
    if (!m_cursor)
        m_cursor = g_feTexDict.Alloc(m_layer + 1, root);
    CFeSpriteDef *frame = m_frame;
    CVec2 size(frame->size.x - s_border.x, kTextLineHeight);
    CVec2 pivot(0.0f, 0.0f);
    CVec2 anchor(frame->pos.x + s_border.x * 0.5f, m_cursorY);
    m_cursor->SetupText(&anchor, &pivot, &size, 0x20, 0.0f);
}
