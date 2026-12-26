// Front-end widget CB3ChatDisplayComponent (config/tu_split.csv tu 291, 0xC1630-0xC2360, .CRT$XCU segment
// 276: headers H1 H2 H3 H5 H4 H6). Only Release is decompiled so far; 0xC1630 (a 6-way style
// switch, this=EDI, style=EAX), 0xC1970, 0xC1BD0 (set-up), 0xC1ED0 and 0xC21F0 are not.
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
#include "core/consts/oldnames.h"
#include "frontend/C_vt_003AB540.h"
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

// The file's own constants, in the game's order (row 290 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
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
void FeSpriteFunc_1C4A60(CFeSpriteDef *spr);    // 0x1C4A60 (sprite=ESI)

struct CFont;
// 0x001C1060 (render2d_005; cursor=ECX, text=EDX, font=EDI, scale=XMM3, next and flag on the stack, ret 8)
float __stdcall FeWrapLine(CFont *font, const unsigned short *text, const unsigned short **cursor, float scale, const unsigned short **next, bool flag);

#include "core/vec2init.h"

// FUNCTION: 0x000c1630 ?Func_C1630@CB3ChatDisplayComponent@@QAEXH@Z
// Lays the log box out for one of four styles (this=EDI, style=EAX): copies the style's four
// rectangles to +0x840, then sets up the clip node and the two sprites from them and re-wraps.
void CB3ChatDisplayComponent::Func_C1630(int style)
{
    CVec2 p;        // matching: declared first (declared at its use, `CVec2 p = ...`, scores 20)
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
        m_860->SetupAnchoredRect(&Raw<CVec2>(0x10), &anchor, &g_feFade.m_black, &Raw<CVec2>(0x848), &Raw<CVec2>(0x858));
    }
    const CVec2 &size = Raw<CVec2>(0x850);
    p = Raw<CVec2>(0x840) - Raw<CVec2>(0x848) * size;     // pivot * size
    p.y += 2.0f;
    m_root->pos = p;
    m_root->size = CVec2(Raw<float>(0x850), Raw<float>(0x854));
    ((CFeSpriteSetup *)m_864)->SetupPanelEx(&Raw<CVec2>(0x840), &Raw<CVec2>(0x848), &Raw<CVec2>(0x850), mode, 0);
    Func_C21F0(9);
}

// FUNCTION: 0x000c1970
// Gives the ten text rows their buffers from the screen-text heap (a short one, 0x22 bytes, and a
// long one, 0x80 bytes, each) and goes on to the set-up (0xC1BD0, a tail call).
void CB3ChatDisplayComponent::Func_C1970(int mode)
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
    Func_C1BD0(mode);
}

// The two text cells of a log row (0x50 bytes; rows at +0x1B0 and +0x4D0, 0x50 apart).
struct SLogCell
{
    char           m_00[0x20];
    CVec4          colour;              // +0x20
    char           m_30[0x10];
    float          height;              // +0x40
    CFont         *font;                // +0x44
    unsigned short *text;               // +0x48
    int            m_4C;                // +0x4C
};
typedef char CheckSize_SLogCell[sizeof(SLogCell) == 0x50 ? 1 : -1];
// A text cell's draw callbacks (12 bytes; two per row from +0xC0, 0x18 apart).
struct SLogCellCb
{
    void     *draw;                     // +0x00 DrawFeCellFitB
    void     *text;                     // +0x04 FeDrawCellText
    SLogCell *cell;                     // +0x08
};

struct CFeIconXform; struct CFeStyledCell; struct CFeTextCell;      // cell callback argument types (cg1/fenode.h)
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);                  // 0x001C3750 (a draw callback; only its address is stored)
void FeDrawCellText(CVec2 *out, int unused, CFeStyledCell *cell);                  // 0x001C4750 (a draw callback)

// CGt2dFrame::AddChild (0x1C1530) expanded: the game inlines it here.
// esc473: the block pop is an early-return helper (game `cmp eax,ebx; jne; xor eax,eax; jmp`, as
// C_vt_003AB4C0's FeTakeBlock).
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
// The node's set-up; `one` (1.0f) is read by the caller between the block pop and this (m8w).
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
// The root's rectangle reset again through m_root, read once (C_vt_003AB4C0's FeResetRect).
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

// The table header at +0x10 with its row / column records and cell callbacks (the layout the online screens'
// tables use too, e.g. SOnlineTable3AC0F0 in C_vt_003AC0F0.cpp).
struct SLogAxis                         // 12 bytes
{
    float      gap;                     // +0x00 (columns: +0xA8 is set by 0xC1630)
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

// m8w 17 -> MATCH (57 builds): the header's stores in the game's order with the extent copied as two integers (12), the
// three addresses and the constants 10.0f / 1.0f as locals in front of a BLOCK_BORDER, the first two addresses with equal
// arms (15; without the arms 16-29), and both constants read from memory (g_k3A7F34 / g_k3B168C[0], defined without /GL
// in the harness: a folded literal is loaded behind the border, 15) and 1.0f read between the block pop and the node
// set-up. The game's 0xC1C75 and 0xC1CD1 read the same 0x3B168C, so all the 1.0f of the function go through it.
// FUNCTION: 0x000c1bd0 ?Func_C1BD0@CB3ChatDisplayComponent@@
// History before the match (i8x 20 -> 17:the first row's flag written off `this` (i8a found it with a `table ? table : 0` base: the same code); 96 forms with the extent copy's place and form: none better; h14w 22 -> 20, the link's score: the driver's two draw callbacks no longer fold; 577 store orders: one point better at most, not kept; h6w: 16 store orders, 26-58, none better)
// h5w 38 -> 22: the cell callbacks indexed as cellData[i * 2 + k] (26: the row loop matches), the table header as one
// typed struct (22 in this store order; a 420 s hill-climb over 14 store positions: 21, not kept). Left: the header
// block only: the game computes &colData, &cellData, &rowData in ECX / EDX / EAX first and loads extent between the
// pointer stores. An inlined Set() with 3 or 7 parameters: 37-39 before the callback change.
// esc473 284 -> 38: (1) the inlined AddChild's block pop is an early-return helper (TakeBlockInline: the
// game's `cmp eax,ebx; jne; xor eax,eax; jmp`), the node set-up with `block++` first and the parent store
// first, and the caller's second rectangle reset goes through m_root read once (ResetRectInline(m_root):
// two reset blocks with the m_root store between, as the game); (2) the row arrays are this-relative
// MEMBER arrays indexed by the loop counter (cells[2][10] at +0x1B0, callbacks[10][2] at +0xC0, buffers
// [2][10] at +0x7F0, as macros over `this`), not local base pointers: the compiler then builds the game's
// three walked pointers and spilled countdown itself, and keeps 0 in EBX (local base pointers: 143/146);
// (3) tex read before the flag stores. Left: scheduling of the +0x24/+0x28/+0x20 lea/stores around the
// +0x858 copy, and the callback IV base (game edi+0xD0 = [i][1].text, ours edi+0xC4 = [i][0].text; a
// switch gives 0xD0 but switch code, 121; arms setting only `cell` + common stores: 126). Tried also:
// int-split copy of +0x10 (same), +0x20 store next to +0x30 (40).
// f9d: the stores in the game's literal order (+0x24, +0x28, three 10.0f, +0x20, +0x10, [+0x30], 0x18, 0x1C, 0x2C,
// +0x14 as two int copies) 40; with the +0x30 store through a `widths` pointer 47; the pointer form alone 42.
// esc197 304 -> 284: g_feFade.m_texDict.m_textureId read once into a `tex` local (the game keeps it in ESI
// across both Allocs; ours reloaded it). Its 9-entry column loop already matches the game's shape.
// Left: the game keeps the constant 0 in EBX (`xor ebx,ebx` at entry, bl stores, `cmp eax,ebx` in the
// expanded AddChild) and stores the 1s as immediates; ours puts 1 in BL and tests with `test`
// (tried: `block->next = 0` in the !u arm, no change); the game's row loop is a countdown with three walked pointers
// (long buffer, cell, callback; the short buffer read at [long-0x28]) and one counter spilled at
// [esp+0xC], ours indexes (133 diff lines). Tried: switch vs if/else-if for the cell arms,
// array-indexed rows, five walked pointers (worse), peeled first entry of the 12-byte table.
// Set-up of the log widget: allocates the two sprites and the clip node, lays the box out
// (0xC1630), and gives the ten rows their two text cells (colour, height 23, the small font, the
// row's short/long buffer holding a space) with the cell draw callbacks.
bool CB3ChatDisplayComponent::Func_C1BD0(int mode)
{
    CONV_STACK(mode);
    int tex = g_feFade.m_texDict.m_textureId;  // read once (the game keeps it in ESI across both Allocs)
    m_active = true;
    m_0B = false;
    m_864 = g_feFade.m_texDict.Alloc(tex, m_layer);
    m_860 = g_feFade.m_texDict.Alloc(tex, m_layer + 1);
    CFeBlock *block = TakeBlockInline((CGt2dFrame *)tex);
    float unit = g_k3B168C[0];          // 1.0f
    m_root = (CFeSpriteDef *)InitNodeInline(block, (CGt2dFrame *)tex, unit);
    ResetRectInline(m_root, unit);
    g_feFade.m_texDict.m_layers[m_layer + 1].m_0C = (int)m_root;
    Func_C1630(mode);
    SLogTable *table = &Raw<SLogTable>(0x10);
    // The table header. Matching: the three addresses and the two constants are values of their own in front of a block
    // border; the equal arms (both sides the same) keep the first two addresses from being computed at their stores.
    SLogAxis *colAxis = tex ? table->colData : table->colData;
    SLogCellCb *cellCbs = tex ? table->cellData : table->cellData;
    SLogAxis *rowAxis = table->rowData;
    float ten = g_k3A7F34;              // 10.0f
    float one = g_k3B168C[0];
    BLOCK_BORDER(c1bd0)
    table->colAxis = colAxis;
    int extentX = Raw<int>(0x858);      // the extent's two floats, copied as integers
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
    Raw<SLogTable>(0x10).rowData[0].flag = false;   // i8x: off this, not `table` (20 -> 17)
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
        cells[0][i].m_4C = 0;
        cells[1][i].colour = g_feFade.colour;
        cells[1][i].height = krRowHeight;
        cells[1][i].font = g_graphicsManager.m_fontSmall;
        cells[1][i].text = bufs(1, i);
        cells[1][i].m_4C = 0;
        for (int k = 0; k < 2; k++) {
            if (k == 0) {
                // i * 2 + k, not [i][k]: the walked pointer then starts at the second column (h5w: 38 -> 26)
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
    FeSpriteFunc_1C4A60(m_860);
    return true;
}

// FUNCTION: 0x000c1e60
// Slot 1: free the two sprites and the clip node.
void CB3ChatDisplayComponent::Release()
{
    m_active = false;
    g_feFade.m_texDict.Free(m_layer + 1, m_860);
    g_feFade.m_texDict.Free(m_layer, m_864);
    g_feFade.m_texDict.m_layers[m_layer + 1].m_0C = 0;
    m_860 = 0;
    m_864 = 0;
    FeFreeRootSprite(m_root);
    m_root = 0;
}

void FeSpriteFunc_1C4A60(CFeSpriteDef *spr);    // 0x1C4A60 (sprite=ESI)

// FUNCTION: 0x000c1ed0 ?Func_C1ED0@CB3ChatDisplayComponent@@QAEXPBGPBD@Z
// Appends a line of text at the bottom of the ten-row log: every row moves up one (nine short and nine
// long copies), the new line is wrapped to the box width, and the first row of the entry carries `tag`
// followed by a colon in the short column (later rows get a blank).
void CB3ChatDisplayComponent::Func_C1ED0(const unsigned short *text, const char *tag)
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
                FeSpriteFunc_1C4A60(m_860);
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
        Func_C21F0(rowsLeft - 1);
        FeSpriteFunc_1C4A60(m_860);
    }
}

// FUNCTION: 0x000c21f0 ?Func_C21F0@CB3ChatDisplayComponent@@QAEXH@Z (h15w MATCH 6 -> 0: FeWrapLine takes the font first; esc573 tried: cursor declared at the
// top, `while (true)` (113), the text through a `**pc` pointer, text+font locals (6); permuter 600 s mix: 6;
// convverdict's FeWrapLine DIFF (ours lacks ECX) is a probe artefact: the call set-up rows agree; esc252 124 -> 6 (ddc's form): next/buf declared at the top, guarded do-while over a row pointer walking down from +0x818 + n*4 (name row = row[-10]), `from` copy of cursor after FeWrapLine; left: the game loads cursor before g_graphicsManager.m_fontSmall for FeWrapLine (a font local: no change); before: frame 0x88 vs 0x8c: the game spills the row counter i and keeps `next` in EDX across the memcpy (len in EBX), mine keeps i in EBX and reloads next from the stack after the stores; the rest of the shape and XMM4 limit match; tried: i>=1, i outside for, split condition, end local, cursor assigned before the copy; esc322: the game's other FeWrapLine site 0xC2162 loads the font first, this one the cursor first (loop head); `line = cursor` local, font local, `CFont *&` font reference, `cursor` through a pointer or a reference local, text+font locals: all score 6; class: argument load order at a loop head, best score 6)
// f3b (still 6, 11 variants): the tail of the inner loop as an `if (*next != 0) { .. }` block, a forceinline
// WrapSmall(cursor, text, limit, next) wrapper, text/font locals assigned at the loop head, `&cursor` in a pointer
// declared outside the loop, no `from` copy (cursor read directly), `rest = next` local, `*cursor` in the first
// break test, the result kept in a float: all 6; a loop-carried `text` local 32, a by-value wrapper 51.
// The widget keeps two parallel tables of text rows: short strings (+0x7F0, 0x22 bytes each) and
// long ones (+0x818, 0x80 bytes each, one-based from this side). Every long row wider than the box
// is cut to its first wrapped line; the remainder moves down one row at a time through the rows
// above it, the short rows alongside.
void CB3ChatDisplayComponent::Func_C21F0(int rows)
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

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
CVec2 g_fe_4A3270;                                       // 0x004A3270   // q6x: until online_004.cpp read kPromptBoxPivot
// ==== end of data ====
