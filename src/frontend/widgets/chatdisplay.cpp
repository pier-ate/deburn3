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
#include "core/rdataconst.h"            // g_k3A7F34 g_k3B168C
#include "cg1/fenode.h"
#include "cg1/unicode.h"
#include <string.h>
#include <stdio.h>
#include "net/fesprites.h"
#include "frontend/screenmgr.h"         // g_feFade
#include "frontend/fecommon.h"          // g_feTextureId
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order. The names of the derived ones must stay: they decide the order in memory.
const float krAnchorLift     = 1.0f;
const float krRowHeight      = 23.0f;
const float krHelpTextSize   = 16.0f;
const float krPromptTextSize = 9.0f;

extern const CVec2 kHelpBoxPosition(48.0f, 192.0f);                     // 0x00406C60
extern const CVec2 kHelpBoxPivot(0.0f, 1.0f);                           // 0x00406C68
extern const CVec2 kHelpBoxSize(560.0f, 96.0f);                         // 0x00406C70
extern const CVec2 kHelpTextSize(560.0f, 240.0f);                       // 0x00406C78
extern const CVec2 kPromptBoxPosition(304.0f, 128.0f);                  // 0x00406C80
extern const CVec2 kPromptBoxPivot(0.0f, 0.0f);                         // 0x004A3270
extern const CVec2 kPromptBoxSize(305.0f, 241.0f);                      // 0x00406C88
const CVec2 kChatBoxPosition(0.0f, 158.0f);                             // 0x00406C90
const CVec2 kChatBoxPivot(0.0f, 1.0f);                                  // 0x00406C98
const CVec2 kChatBoxSize(krMenuTotalWidth, 80.0f);                      // 0x00406CA0 640
const float krWrapFontScale = krTilePixels * 5.0f;                      // 0x005701F0 80
const CVec2 kChatTextSize(krWrapFontScale + 448.0f, 240.0f);            // 0x00406CA8 528
const CVec2 kTallChatBoxPosition(0.0f, 174.0f);                         // 0x00406CB0
const CVec2 kTallChatBoxPivot(0.0f, 1.0f);                              // 0x00406CB8
const CVec2 kTallChatBoxSize(krMenuTotalWidth, 96.0f);                  // 0x00406CC0 640
const float krLargeBoxFontScale = krTilePixels * 5.0f;                  // 0x005701FC 80
const CVec2 kTallChatTextSize(krLargeBoxFontScale + 448.0f, 240.0f);    // 0x00406CC8 528
void FeSpriteFunc_1C4A60(CFeSpriteDef *spr);    // 0x1C4A60

struct CFont;
// 0x001C1060: finds the part of `text` that fits into a row of width `scale`: from *cursor to *next.
float __stdcall FeWrapLine(CFont *font, const unsigned short *text, const unsigned short **cursor, float scale, const unsigned short **next, bool flag);

#include "core/vec2init.h"

// FUNCTION: 0x000c1630 ?SetOrientation@CB3ChatDisplayComponent@@QAEXH@Z
// Gives the box its place and size: 1 = the right half of the screen (in a room), 2 = the lobby for the host, 3 = the same,
// a little taller, for the guests; who uses 0 is not known. +0x840 place, +0x848 pivot, +0x850 size, +0x858 size of the
// text, +0xA8 width of the left margin.
void CB3ChatDisplayComponent::SetOrientation(int style)
{
    CVec2 p;        // must be declared first
    int mode = 0;
    float h;
    switch (style) {
    case 0:
        Raw<CVec2>(0x840) = kHelpBoxPosition;
        Raw<CVec2>(0x848) = kHelpBoxPivot;
        Raw<CVec2>(0x850) = kHelpBoxSize;
        Raw<CVec2>(0x858) = kHelpTextSize;
        Raw<CVec2>(0x10) = kHelpTextSize;
        mode = 0x1d;
        Raw<float>(0xA8) = krHelpTextSize;
        break;
    case 1:
        Raw<CVec2>(0x840) = kPromptBoxPosition;
        Raw<CVec2>(0x848) = kPromptBoxPivot;
        Raw<CVec2>(0x850) = kPromptBoxSize;
        Raw<CVec2>(0x858) = kPromptBoxSize;
        Raw<CVec2>(0x10) = kPromptBoxSize;
        mode = 0x1e;
        Raw<float>(0xA8) = krPromptTextSize;
        break;
    case 2:
        Raw<CVec2>(0x840) = kChatBoxPosition;
        h = krWrapFontScale;
        Raw<CVec2>(0x848) = kChatBoxPivot;
        Raw<CVec2>(0x850) = kChatBoxSize;
        Raw<CVec2>(0x858) = kChatTextSize;
        Raw<CVec2>(0x10) = kChatTextSize;
        Raw<float>(0xA8) = h;
        break;
    case 3:
        Raw<CVec2>(0x840) = kTallChatBoxPosition;
        h = krLargeBoxFontScale;
        Raw<CVec2>(0x848) = kTallChatBoxPivot;
        Raw<CVec2>(0x850) = kTallChatBoxSize;
        Raw<CVec2>(0x858) = kTallChatTextSize;
        Raw<CVec2>(0x10) = kTallChatTextSize;
        Raw<float>(0xA8) = h;
        break;
    }
    {
        CVec2 anchor(Raw<CVec2>(0x840).x, Raw<CVec2>(0x840).y - krAnchorLift);
        m_tableSprite->SetupAnchoredRect(&Raw<CVec2>(0x10), &anchor, &g_feFade.m_black, &Raw<CVec2>(0x848), &Raw<CVec2>(0x858));
    }
    const CVec2 &size = Raw<CVec2>(0x850);
    p = Raw<CVec2>(0x840) - Raw<CVec2>(0x848) * size;     // pivot * size
    p.y += 2.0f;
    m_root->pos = p;
    m_root->size = CVec2(Raw<float>(0x850), Raw<float>(0x854));
    ((CFeSpriteSetup *)m_panel)->SetupPanelEx(&Raw<CVec2>(0x840), &Raw<CVec2>(0x848), &Raw<CVec2>(0x850), mode, 0);
    CheckTextLengths(9);
}

// FUNCTION: 0x000c1970
// Opens the box. Each of the ten rows gets memory for a name (+0x7F0, 17 characters) and for a text (+0x818, 64).
void CB3ChatDisplayComponent::Prepare(int mode)
{
    for (int i = 0; i < 10; i++) {
        unsigned short *s = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x11;
        Raw<unsigned short *>(0x7F0 + i * 4) = s;
        *s = 0;
        unsigned short *l = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 0x40;
        Raw<unsigned short *>(0x818 + i * 4) = l;
        *l = 0;
    }
    PrepareWithoutStrings(mode);
}

// A cell of the table: ten for the names from +0x1B0 on, ten for the texts from +0x4D0 on.
struct SLogCell
{
    char           m_00[0x20];
    CVec4          colour;              // +0x20
    char           m_30[0x10];
    float          height;              // +0x40
    CFont         *font;                // +0x44
    unsigned short *text;               // +0x48
    int            style;                // +0x4C
};
typedef char CheckSize_SLogCell[sizeof(SLogCell) == 0x50 ? 1 : -1];
// How a cell is drawn (two per row, from +0xC0 on).
struct SLogCellCb
{
    void     *draw;                     // +0x00 DrawFeCellFitB
    void     *text;                     // +0x04 FeDrawCellText
    SLogCell *cell;                     // +0x08
};

struct CFeIconXform; struct CFeStyledCell; struct CFeTextCell;      // cell callback argument types (cg1/fenode.h)
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);                  // 0x001C3750
void FeDrawCellText(CVec2 *out, int unused, CFeStyledCell *cell);                  // 0x001C4750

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

// The table at +0x10, as the 2D library wants it (see also SOnlineTable3AC0F0 in playerlist.cpp).
struct SLogAxis                         // a row or a column
{
    float      gap;                     // +0x00 (SetOrientation sets that of the first column, +0xA8)
    float      size;                    // +0x04
    bool       flag;                    // +0x08
};
struct SLogTable
{
    CVec2       extent;                 // +0x10
    int         rows, cols;             // +0x18, +0x1C
    SLogAxis   *rowAxis;                // +0x20
    SLogAxis   *colAxis;                // +0x24
    SLogCellCb *cells;                  // +0x28
    void       *text;                   // +0x2C
    SLogAxis    rowData[10];            // +0x30
    SLogAxis    colData[2];             // +0xA8
    SLogCellCb  cellData[20];           // +0xC0 two per row
};
typedef char CheckSize_SLogTable[sizeof(SLogTable) == 0x1A0 ? 1 : -1];
#define CELL_CB(n) (Raw<SLogTable>(0x10).cellData[n])

// FUNCTION: 0x000c1bd0 ?PrepareWithoutStrings@CB3ChatDisplayComponent@@
// Makes the box and the table of ten rows (all empty: a space) and two columns. 1.0f and 10.0f must be read from memory
// (g_k3B168C, g_k3A7F34), and the arrays of cells must be reached from `this`.
bool CB3ChatDisplayComponent::PrepareWithoutStrings(int mode)
{
    CONV_STACK(mode);
    int tex = g_feFade.m_texDict.m_textureId;  // must be a local
    m_active = true;
    m_0B = false;
    m_panel = g_feFade.m_texDict.Alloc(tex, m_layer);
    m_tableSprite = g_feFade.m_texDict.Alloc(tex, m_layer + 1);
    CFeBlock *block = TakeBlockInline((CGt2dFrame *)tex);
    float unit = g_k3B168C[0];          // 1.0f
    m_root = (CFeSpriteDef *)InitNodeInline(block, (CGt2dFrame *)tex, unit);
    ResetRectInline(m_root, unit);
    g_feFade.m_texDict.m_layers[m_layer + 1].m_clipNode = (int)m_root;
    SetOrientation(mode);
    SLogTable *table = &Raw<SLogTable>(0x10);
    // ONLY-MATCHING: equal arms, BLOCK_BORDER, and the order of all statements down to the loop
    SLogAxis *colAxis = tex ? table->colData : table->colData;
    SLogCellCb *cellCbs = tex ? table->cellData : table->cellData;
    SLogAxis *rowAxis = table->rowData;
    float ten = g_k3A7F34;              // 10.0f
    float one = g_k3B168C[0];
    BLOCK_BORDER(c1bd0)
    table->colAxis = colAxis;
    int extentX = Raw<int>(0x858);      // must be copied as integers
    table->cells = cellCbs;
    int extentY = Raw<int>(0x85C);
    table->colData[0].size = ten;
    table->colData[1].gap = ten;
    table->colData[1].size = ten;
    table->rowAxis = rowAxis;
    *(int *)&table->extent.x = extentX;
    rowAxis->gap = one;
    table->rows = 10;
    table->cols = 2;
    table->text = 0;
    *(int *)&table->extent.y = extentY;
    table->colData[0].flag = true;
    table->colData[1].flag = true;
    table->rowData[0].size = krRowHeight;
    Raw<SLogTable>(0x10).rowData[0].flag = false;   // must not go through `table`
    for (int i = 1; i < 10; i++) {
        table->rowData[i].gap = one;
        table->rowData[i].size = krRowHeight;
        table->rowData[i].flag = false;
    }
#define bufs(c, i) Raw<unsigned short *>(0x7F0 + (c) * 0x28 + (i) * 4)
#define cells (*(SLogCell (*)[2][10])((char *)this + 0x1B0))     // [column][row]
    for (int i = 0; i < 10; i++) {
        cells[0][i].colour = g_feFade.colour;
        cells[0][i].height = krRowHeight;
        cells[0][i].font = g_graphicsManager.m_fontSmall;
        cells[0][i].text = bufs(0, i);
        cells[0][i].style = 0;
        cells[1][i].colour = g_feFade.colour;
        cells[1][i].height = krRowHeight;
        cells[1][i].font = g_graphicsManager.m_fontSmall;
        cells[1][i].text = bufs(1, i);
        cells[1][i].style = 0;
        for (int k = 0; k < 2; k++) {
            if (k == 0) {
                // must be written i * 2 + k
                CELL_CB(i * 2 + k).draw = (void *)DrawFeCellFitB;
                CELL_CB(i * 2 + k).text = (void *)FeDrawCellText;
                CELL_CB(i * 2 + k).cell = &cells[0][i];
            } else if (k == 1) {
                CELL_CB(i * 2 + k).draw = (void *)DrawFeCellFitB;
                CELL_CB(i * 2 + k).text = (void *)FeDrawCellText;
                CELL_CB(i * 2 + k).cell = &cells[1][i];
            }
        }
        *bufs(0, i) = 0x20;
        *bufs(1, i) = 0x20;
    }
    FeSpriteFunc_1C4A60(m_tableSprite);
    return true;
}

// FUNCTION: 0x000c1e60
// Slot 1: closes the box.
void CB3ChatDisplayComponent::Release()
{
    m_active = false;
    g_feFade.m_texDict.Free(m_layer + 1, m_tableSprite);
    g_feFade.m_texDict.Free(m_layer, m_panel);
    g_feFade.m_texDict.m_layers[m_layer + 1].m_clipNode = 0;
    m_tableSprite = 0;
    m_panel = 0;
    FeFreeRootSprite(m_root);
    m_root = 0;
}

void FeSpriteFunc_1C4A60(CFeSpriteDef *spr);    // 0x1C4A60

// FUNCTION: 0x000c1ed0 ?AddNewMessage@CB3ChatDisplayComponent@@QAEXPBGPBD@Z
// Adds a message at the bottom: `tag` (the name, with a colon behind it) and `text`. For each row that the text takes, all
// rows move up by one; only the first has the name. 0.04347826 = 1/23, one part in the height of a row.
void CB3ChatDisplayComponent::AddNewMessage(const unsigned short *text, const char *tag)
{
    int rowsLeft = 10;
    bool tagWritten = false;
    if (m_active) {
        float wrapWidth = (Raw<float>(0x858) - (Raw<float>(0xB4) + Raw<float>(0xAC) + Raw<float>(0xA8))) * 0.04347826f;
        const unsigned short *lineStart = text;
        const unsigned short *lineEnd;
        FeWrapLine(g_graphicsManager.m_fontSmall, text, &lineStart, wrapWidth, &lineEnd, true);
        if (lineStart == lineEnd)
            return;
        for (;;) {
            rowsLeft--;
            for (int row = 0; row < 9; row++) {
                memcpy(Raw<unsigned short *>(0x7F0 + row * 4), Raw<unsigned short *>(0x7F4 + row * 4), 0x20);
                memcpy(Raw<unsigned short *>(0x818 + row * 4), Raw<unsigned short *>(0x81C + row * 4), 0x80);
            }
            if (!tagWritten && strlen(tag) != 0) {
                char tagText[0x11];
                _snprintf(tagText, 0x11, "%s:", tag);
                Utf8ToUnicode(tagText, Raw<unsigned short *>(0x814), 0x11);
                tagWritten = true;
                FeSpriteFunc_1C4A60(m_tableSprite);
                wrapWidth = (Raw<float>(0x858) - (Raw<float>(0xB4) + Raw<float>(0xAC) + Raw<float>(0xA8))) * 0.04347826f;
                rowsLeft = 9;
            } else {
                Raw<unsigned short *>(0x814)[0] = 0x20;
                Raw<unsigned short *>(0x814)[1] = 0;
            }
            FeWrapLine(g_graphicsManager.m_fontSmall, lineStart, &lineStart, wrapWidth, &lineEnd, true);
            if (lineStart == lineEnd)
                break;
            int byteCount = (int)(lineEnd - lineStart) * 2;
            memcpy(Raw<unsigned short *>(0x83C), lineStart, byteCount);
            *(unsigned short *)((char *)Raw<unsigned short *>(0x83C) + byteCount) = 0;
            lineStart = lineEnd;
            if (*lineEnd == 0)
                break;
        }
        CheckTextLengths(rowsLeft - 1);
        FeSpriteFunc_1C4A60(m_tableSprite);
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
    float limit = (Raw<float>(0x858) - (Raw<float>(0xB4) + Raw<float>(0xAC) + Raw<float>(0xA8))) * 0.04347826f;
    int n = rows;
    if (n <= 0)
        return;
    unsigned short **row = &Raw<unsigned short *>(0x818) + n;   // the text rows; row[-10] is the name row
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
                    unsigned short **s = &Raw<unsigned short *>(0x7F0);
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
