// The records of the online screens' tables (lobby, join game, player list, rankings, ..). A screen fills one STable with
// its cells and hands it to the table widget (CB3TableComponent::PrepareSplitBackground and Prepare). Each cell names
// two callbacks of the 2D library and the record they draw: a text (CFeStyledCell), an icon (SOnlineIconCtx), ..
#ifndef FRONTEND_ONLINE_ONLINETABLE_H
#define FRONTEND_ONLINE_ONLINETABLE_H

#include "core/defs.h"                  // CgsID
#include "core/vec2.h"
#include "core/vec4.h"
#include "cg1/unicode.h"                // UTF16

struct CFont;
struct CTexture;

// The callbacks have several types (cdecl, called through the pointer); the screens cast them.
typedef void (*PTableCellCb)(void *, void *);

struct STableCell                       // 0xC bytes
{
    PTableCellCb draw;                  // +0x00 DrawFeCellFitB, DrawFeIcon, .. (0 = empty cell)
    PTableCellCb measure;               // +0x04 FeDrawCellText, FeDrawIconTextAt, .. (the size of the content)
    void        *record;                // +0x08 what they draw
};

struct STableTrack                      // 0xC bytes: one row or one column
{
    float gap;                          // +0x00 in front of it
    float size;                         // +0x04 its height or width
    bool  m_08;                         // +0x08 true for the rows of the result boards and the captions of the leaderboards
};

struct STable                           // 0x20 bytes
{
    CVec2        m_00;                  // +0x00 always (-1, -1) here
    int          numRows;               // +0x08
    int          numCols;               // +0x0C
    STableTrack *rows;                  // +0x10
    STableTrack *cols;                  // +0x14
    STableCell  *cells;                 // +0x18 numRows * numCols, row by row
    UTF16       *workText;              // +0x1C buffer in which a text is cut to the width of its column
};

// A text cell of DrawFeCellFitB / FeDrawCellText (src/cg1/render2d/sprites.cpp has the same definition).
struct CFeStyledCell                    // 0x50 bytes
{
    char                  m_pad[0x20];
    CVec4                 colour;       // +0x20
    CVec2                 pivot;        // +0x30 (0, 0) left aligned, (1, 0) right aligned
    CVec2                 scale;        // +0x38
    float                 height;       // +0x40
    CFont                *font;         // +0x44
    const unsigned short *text;         // +0x48
    unsigned int          style;        // +0x4C 0 = plain
};
typedef char CheckSize_CFeStyledCell[sizeof(CFeStyledCell) == 0x50 ? 1 : -1];

// An icon cell of DrawFeIcon / FeDrawIconTextAt (cg1/fenode.h's CFeIconData): a colour, then the size, pivot and UV
// rectangle of the image, and its texture.
struct SOnlineIconCtx                   // 0x40 bytes with the padding of its CVec4
{
    CVec4 colour;                       // +0x00
    CVec2 size;                         // +0x10
    CVec2 pivot;                        // +0x18
    CVec2 uv0;                          // +0x20
    CVec2 uv1;                          // +0x28
    struct CTexture *texture;           // +0x30
};
typedef char CheckSize_SOnlineIconCtx[sizeof(SOnlineIconCtx) == 0x40 ? 1 : -1];

// The signal bars of a player: `count` copies of the icon (DrawFeIconRow; frontend/fedraw.h's CFeIconRow).
struct SOnlineIconRow                   // 0x50 bytes
{
    SOnlineIconCtx icon;                // +0x00
    CVec2          scale;               // +0x40
    int            count;               // +0x48 -1 = none
};
typedef char CheckSize_SOnlineIconRow[sizeof(SOnlineIconRow) == 0x50 ? 1 : -1];

// The picture of a car (DrawFeIconBox; CFeIconBoxData in src/frontend/widgets/table.cpp).
struct SOnlineCarIcon                   // 0x20 bytes
{
    CgsID id;                           // +0x00
    int   colour;                       // +0x08 which frame of the picture: the car's colour
    int   m_0c;
    CVec2 pivot;                        // +0x10
    CVec2 size;                         // +0x18
};
typedef char CheckSize_SOnlineCarIcon[sizeof(SOnlineCarIcon) == 0x20 ? 1 : -1];

#endif
