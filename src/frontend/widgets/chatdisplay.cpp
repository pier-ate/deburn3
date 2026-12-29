// CB3ChatDisplayComponent: the messages in the online lobby and in a room: ten rows with a name and a text. A new message
// comes in at the bottom and pushes the others up; a long one takes several rows.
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
#include "frontend/chatdisplay.h"
#include "frontend/fesprite.h"
#include "core/conv.h"
#include "core/rdataconst.h"
#include "cg1/fenode.h"
#include "cg1/unicode.h"
#include <string.h>
#include <stdio.h>
#include "frontend/barsprites.h"
#include "frontend/screenmgr.h"         // g_frontEndShared
#include "frontend/fecommon.h"          // g_feTextureId
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order. The names of the derived ones must stay: they decide the order in memory.
const float krAnchorLift     = 1.0f;
const float krRowHeight      = 23.0f;
const float krStyle0Margin   = 16.0f;
const float krRoomChatMargin = 9.0f;

extern const CVec2 kTypingBoxPosition(48.0f, 192.0f);                     // 0x00406C60
extern const CVec2 kTypingBoxPivot(0.0f, 1.0f);                           // 0x00406C68
extern const CVec2 kTypingBoxSize(560.0f, 96.0f);                         // 0x00406C70
extern const CVec2 kTypingTextSize(560.0f, 240.0f);                       // 0x00406C78
extern const CVec2 kRoomBoxPosition(304.0f, 128.0f);                  // 0x00406C80
extern const CVec2 kRoomBoxPivot(0.0f, 0.0f);                         // 0x004A3270
extern const CVec2 kRoomBoxSize(305.0f, 241.0f);                      // 0x00406C88
const CVec2 kChatBoxPosition(0.0f, 158.0f);                             // 0x00406C90
const CVec2 kChatBoxPivot(0.0f, 1.0f);                                  // 0x00406C98
const CVec2 kChatBoxSize(krMenuTotalWidth, 80.0f);                      // 0x00406CA0 640
const float krChatTextMargin = krTilePixels * 5.0f;                      // 0x005701F0 80: left margin of the texts
const CVec2 kChatTextSize(krChatTextMargin + 448.0f, 240.0f);            // 0x00406CA8 528
const CVec2 kTallChatBoxPosition(0.0f, 174.0f);                         // 0x00406CB0
const CVec2 kTallChatBoxPivot(0.0f, 1.0f);                              // 0x00406CB8
const CVec2 kTallChatBoxSize(krMenuTotalWidth, 96.0f);                  // 0x00406CC0 640
const float krTallChatTextMargin = krTilePixels * 5.0f;                  // 0x005701FC 80: the same for the taller box
const CVec2 kTallChatTextSize(krTallChatTextMargin + 448.0f, 240.0f);    // 0x00406CC8 528
void MeasureSpriteGrid(CFeSpriteDef *spr);    // 0x1C4A60

struct CFont;
// 0x001C1060: finds the part of `text` that fits into a row of width `width`: from *cursor to *next.
float __stdcall FeWrapLine(CFont *font, const unsigned short *text, const unsigned short **cursor, float width, const unsigned short **next, bool flag);

#include "core/vec2init.h"

// FUNCTION: 0x000c1630 ?SetOrientation@CB3ChatDisplayComponent@@QAEXH@Z
// Gives the box its place and size, `style` = STYLE_; nobody passes 0. The gap of the first column is the left
// margin.
void CB3ChatDisplayComponent::SetOrientation(int style)
{
    CVec2 corner;   // must be declared first
    int panelFlags = 0;
    float margin;
    switch (style) {
    case 0:
        m_position = kTypingBoxPosition;
        m_pivot = kTypingBoxPivot;
        m_boxSize = kTypingBoxSize;
        m_textSize = kTypingTextSize;
        m_table.maxSize = kTypingTextSize;
        panelFlags = FEPANEL_LINES | FEPANEL_SMALL | FEPANEL_OPEN_START;
        m_columns[0].gap = krStyle0Margin;
        break;
    case STYLE_ROOM:
        m_position = kRoomBoxPosition;
        m_pivot = kRoomBoxPivot;
        m_boxSize = kRoomBoxSize;
        m_textSize = kRoomBoxSize;
        m_table.maxSize = kRoomBoxSize;
        panelFlags = FEPANEL_LINES | FEPANEL_SMALL | FEPANEL_OPEN_END;
        m_columns[0].gap = krRoomChatMargin;
        break;
    case STYLE_LOBBY_HOST:
        m_position = kChatBoxPosition;
        margin = krChatTextMargin;
        m_pivot = kChatBoxPivot;
        m_boxSize = kChatBoxSize;
        m_textSize = kChatTextSize;
        m_table.maxSize = kChatTextSize;
        m_columns[0].gap = margin;
        break;
    case STYLE_LOBBY_GUEST:
        m_position = kTallChatBoxPosition;
        margin = krTallChatTextMargin;
        m_pivot = kTallChatBoxPivot;
        m_boxSize = kTallChatBoxSize;
        m_textSize = kTallChatTextSize;
        m_table.maxSize = kTallChatTextSize;
        m_columns[0].gap = margin;
        break;
    }
    {
        CVec2 anchor(m_position.x, m_position.y - krAnchorLift);
        m_tableSprite->SetupGrid(&m_table.maxSize, &anchor, &g_frontEndShared.m_black, &m_pivot, &m_textSize);
    }
    const CVec2 &size = m_boxSize;
    corner = m_position - m_pivot * size;
    corner.y += 2.0f;
    m_root->pos = corner;
    m_root->size = CVec2(m_boxSize.x, m_boxSize.y);
    ((CFeSpriteSetup *)m_panel)->SetupPanelEx(&m_position, &m_pivot, &m_boxSize, panelFlags, 0);
    CheckTextLengths(9);
}

// FUNCTION: 0x000c1970
// Opens the box. Each of the ten rows gets memory for a name (17 characters) and for a text (64).
void CB3ChatDisplayComponent::Prepare(int mode)
{
    for (int i = 0; i < 10; i++) {
        unsigned short *s = g_frontEndShared.m_strings.m_next;
        g_frontEndShared.m_strings.m_next += 0x11;
        m_names[i] = s;
        *s = 0;
        unsigned short *l = g_frontEndShared.m_strings.m_next;
        g_frontEndShared.m_strings.m_next += 0x40;
        m_texts[i] = l;
        *l = 0;
    }
    PrepareWithoutStrings(mode);
}

struct CFeIconXform; struct CFeStyledCell; struct CFeTextCell;    // cell callback argument types (cg1/fenode.h)
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);                  // 0x001C3750
void FeGetCellTextSize(CVec2 *out, int unused, CFeStyledCell *cell);                  // 0x001C4750

// CGt2dFrame::AddChild (0x1C1530), inline, in two parts: this one takes the memory for a new node under `parent`.
static __forceinline CFeBlock *TakeBlockInline(CGt2dFrame *parent)
{
    CFeBlock *block = parent->kids.heap->freeList;
    if (!block)
        return 0;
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
    return block;
}
// The second part sets the node up. `one` is 1.0f; the caller must read it between the two parts.
static __forceinline CGt2dFrame *InitNodeInline(CFeBlock *block, CGt2dFrame *parent, float one)
{
    block++;
    CGt2dFrame *n = (CGt2dFrame *)block;
    n->parent = parent;
    n->pos.x = 0.0f;
    n->pos.y = 0.0f;
    n->size.x = one;
    n->size.y = one;
    n->colour.x = one;
    n->colour.y = one;
    n->colour.z = one;
    n->colour.w = one;
    return n;
}
// Sets a node back to the origin, size 1, white.
static __forceinline void ResetRectInline(CFeSpriteDef *n, float one)
{
    n->pos.x = 0.0f;
    n->pos.y = 0.0f;
    n->size.x = one;
    n->size.y = one;
    n->colour.x = one;
    n->colour.y = one;
    n->colour.z = one;
    n->colour.w = one;
}

// FUNCTION: 0x000c1bd0 ?PrepareWithoutStrings@CB3ChatDisplayComponent@@
// Makes the box and the table of ten rows (all empty: a space) and two columns. 1.0f and 10.0f must be read from memory
// (kUnity, kTen), and the arrays of cells must be reached from `this`.
bool CB3ChatDisplayComponent::PrepareWithoutStrings(int mode)
{
    CONV_STACK(mode);
    int tex = g_frontEndShared.m_spritePool.m_rootNode;  // the parent of the sprites (no texture); must be a local
    m_active = true;
    m_0B = false;
    m_panel = g_frontEndShared.m_spritePool.Alloc(tex, m_layer);
    m_tableSprite = g_frontEndShared.m_spritePool.Alloc(tex, m_layer + 1);
    CFeBlock *block = TakeBlockInline((CGt2dFrame *)tex);
    float unit = kUnity;                // 1.0f
    m_root = (CFeSpriteDef *)InitNodeInline(block, (CGt2dFrame *)tex, unit);
    ResetRectInline(m_root, unit);
    g_frontEndShared.m_spritePool.m_layers[m_layer + 1].m_clipNode = (CGt2dFrame *)m_root;
    SetOrientation(mode);
    CB3ChatDisplayComponent *d = this;  // the table must be filled in through a pointer
    // ONLY-MATCHING: equal arms, BLOCK_BORDER, and the order of all statements down to the loop
    CFeGridMetric *colAxis = tex ? d->m_columns : d->m_columns;
    CFeGridCell *cellCbs = tex ? d->m_cells : d->m_cells;
    CFeGridMetric *rowAxis = d->m_rows;
    float ten = kTen;                   // 10.0f
    float one = kUnity;
    BLOCK_BORDER(c1bd0)
    const int *extent = (const int *)&m_textSize;       // must be copied as integers
    d->m_table.colMetrics = colAxis;
    int extentX = extent[0];
    d->m_table.cells = cellCbs;
    int extentY = extent[1];
    d->m_columns[0].size = ten;
    d->m_columns[1].gap = ten;
    d->m_columns[1].size = ten;
    d->m_table.rowMetrics = rowAxis;
    *(int *)&d->m_table.maxSize.x = extentX;
    rowAxis->gap = one;
    d->m_table.rows = ROWS;
    d->m_table.cols = COLUMNS;
    d->m_table.textBuffer = 0;
    *(int *)&d->m_table.maxSize.y = extentY;
    d->m_columns[0].flexible = true;
    d->m_columns[1].flexible = true;
    d->m_rows[0].size = krRowHeight;
    m_rows[0].flexible = false;         // must not go through `d`
    for (int i = 1; i < ROWS; i++) {
        d->m_rows[i].gap = one;
        d->m_rows[i].size = krRowHeight;
        d->m_rows[i].flexible = false;
    }
    for (int i = 0; i < ROWS; i++) {
        m_cellTexts[0][i].colour = g_frontEndShared.colour;
        m_cellTexts[0][i].height = krRowHeight;
        m_cellTexts[0][i].font = g_graphicsManager.m_fontSmall;
        m_cellTexts[0][i].text = m_names[i];
        m_cellTexts[0][i].style = 0;
        m_cellTexts[1][i].colour = g_frontEndShared.colour;
        m_cellTexts[1][i].height = krRowHeight;
        m_cellTexts[1][i].font = g_graphicsManager.m_fontSmall;
        m_cellTexts[1][i].text = m_texts[i];
        m_cellTexts[1][i].style = 0;
        for (int k = 0; k < COLUMNS; k++) {
            if (k == 0) {
                // must be written i * COLUMNS + k
                m_cells[i * COLUMNS + k].draw = (void *)DrawFeCellFitB;
                m_cells[i * COLUMNS + k].measure = (void *)FeGetCellTextSize;
                m_cells[i * COLUMNS + k].data = &m_cellTexts[0][i];
            } else if (k == 1) {
                m_cells[i * COLUMNS + k].draw = (void *)DrawFeCellFitB;
                m_cells[i * COLUMNS + k].measure = (void *)FeGetCellTextSize;
                m_cells[i * COLUMNS + k].data = &m_cellTexts[1][i];
            }
        }
        *m_names[i] = 0x20;
        *m_texts[i] = 0x20;
    }
    MeasureSpriteGrid(m_tableSprite);
    return true;
}

// FUNCTION: 0x000c1e60
// Slot 1: closes the box.
void CB3ChatDisplayComponent::Release()
{
    m_active = false;
    g_frontEndShared.m_spritePool.Free(m_layer + 1, m_tableSprite);
    g_frontEndShared.m_spritePool.Free(m_layer, m_panel);
    g_frontEndShared.m_spritePool.m_layers[m_layer + 1].m_clipNode = 0;
    m_tableSprite = 0;
    m_panel = 0;
    FeFreeNode(m_root);
    m_root = 0;
}

void MeasureSpriteGrid(CFeSpriteDef *spr);    // 0x1C4A60

// FUNCTION: 0x000c1ed0 ?AddNewMessage@CB3ChatDisplayComponent@@QAEXPBGPBD@Z
// Adds a message at the bottom: `tag` (the name, with a colon behind it) and `text`. For each row that the text takes, all
// rows move up by one; only the first has the name. 0.04347826 = 1/23, one part in the height of a row.
void CB3ChatDisplayComponent::AddNewMessage(const unsigned short *text, const char *tag)
{
    int rowsLeft = 10;
    bool tagWritten = false;
    if (m_active) {
        float wrapWidth = (m_textSize.x - (m_columns[1].gap + m_columns[0].size + m_columns[0].gap)) * 0.04347826f;
        const unsigned short *lineStart = text;
        const unsigned short *lineEnd;
        FeWrapLine(g_graphicsManager.m_fontSmall, text, &lineStart, wrapWidth, &lineEnd, true);
        if (lineStart == lineEnd)
            return;
        for (;;) {
            rowsLeft--;
            for (int row = 0; row < 9; row++) {
                memcpy(m_names[row], m_names[row + 1], 0x20);
                memcpy(m_texts[row], m_texts[row + 1], 0x80);
            }
            if (!tagWritten && strlen(tag) != 0) {
                char tagText[0x11];
                _snprintf(tagText, 0x11, "%s:", tag);
                Utf8ToUnicode(tagText, m_names[ROWS - 1], 0x11);
                tagWritten = true;
                MeasureSpriteGrid(m_tableSprite);
                wrapWidth = (m_textSize.x - (m_columns[1].gap + m_columns[0].size + m_columns[0].gap)) * 0.04347826f;
                rowsLeft = 9;
            } else {
                m_names[ROWS - 1][0] = 0x20;
                m_names[ROWS - 1][1] = 0;
            }
            FeWrapLine(g_graphicsManager.m_fontSmall, lineStart, &lineStart, wrapWidth, &lineEnd, true);
            if (lineStart == lineEnd)
                break;
            int byteCount = (int)(lineEnd - lineStart) * 2;
            memcpy(m_texts[ROWS - 1], lineStart, byteCount);
            *(unsigned short *)((char *)m_texts[ROWS - 1] + byteCount) = 0;
            lineStart = lineEnd;
            if (*lineEnd == 0)
                break;
        }
        CheckTextLengths(rowsLeft - 1);
        MeasureSpriteGrid(m_tableSprite);
    }
}

// FUNCTION: 0x000c21f0 ?CheckTextLengths@CB3ChatDisplayComponent@@QAEXH@Z
// Breaks the texts anew after the width of the box has changed, from row `rows` upwards (row 0 stays as it is). A row that
// is too wide keeps what fits; for the rest the rows up to this one move up by one.
void CB3ChatDisplayComponent::CheckTextLengths(int rows)
{
    CONV_STACK_THIS();
    const unsigned short *next;
    unsigned short buf[64];
    if (!m_active)
        return;
    float limit = (m_textSize.x - (m_columns[1].gap + m_columns[0].size + m_columns[0].gap)) * 0.04347826f;
    int n = rows;
    if (n <= 0)
        return;
    unsigned short **row = m_texts + n;        // row[-10] is the row's name
    do {
        if (**row != 0 && HudFontTextWidth(g_graphicsManager.m_fontSmall, *row) > limit) {
            memcpy(buf, *row, sizeof(buf));
            const unsigned short *cursor = buf;
            do {
                FeWrapLine(g_graphicsManager.m_fontSmall, cursor, &cursor, limit, &next, true);
                const unsigned short *from = cursor;
                if (from == next)
                    break;
                int len = (int)(next - from) * 2;
                memcpy(*row, from, len);
                *(unsigned short *)((char *)*row + len) = 0;
                cursor = next;
                if (*next == 0)
                    break;
                if (n >= 1) {
                    unsigned short **s = m_names;       // s[10] is the row's text
                    int k = n;
                    do {
                        memcpy(s[0], s[1], 0x20);
                        memcpy(s[10], s[11], 0x80);
                        s++;
                        k--;
                    } while (k != 0);
                }
                row[-10][0] = 0x20;
                row[-10][1] = 0;
            } while (*next != 0);
        }
        n--;
        row--;
    } while (n > 0);
}

#include "core/startvalue.h"
