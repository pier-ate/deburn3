// The records of the online screens' tables (lobby, join game, player list, rankings, ..). A screen fills one STable with
// its cells and hands it to the table widget (CB3TableComponent::PrepareSplitBackground or Prepare; the result boards:
// PrepareRowBackgrounds). Each cell names
// two callbacks of the 2D library and the record they draw: a text (CFeStyledCell), an icon (SOnlineIconCtx), ..
#ifndef FRONTEND_ONLINE_ONLINETABLE_H
#define FRONTEND_ONLINE_ONLINETABLE_H

#include "core/defs.h"                  // CgsID
#include "core/vec2.h"
#include "core/vec4.h"
#include "cg1/unicode.h"                // UTF16
#include "frontend/fegrid.h"            // CFeStyledCell

struct CFont;
class CGtTexture;

// The callbacks have several types (cdecl, called through the pointer); the screens cast them.
typedef void (*PTableCellCb)(void *, void *);

// One cell; the same layout as CFeGridCell (frontend/fegrid.h).
struct STableCell                       // 0xC bytes
{
    PTableCellCb draw;                  // +0x00 DrawFeCellFitB, DrawFeIcon, .. (0 = empty cell)
    PTableCellCb measure;               // +0x04 FeGetCellTextSize, FeGetIconSize, .. (the size of the content)
    void        *record;                // +0x08 what they draw
};

struct STableTrack                      // 0xC bytes: one row or one column
{
    float gap;                          // +0x00 in front of it
    float size;                         // +0x04 its height or width
    // +0x08 it takes the size of its largest cell (MeasureSpriteGrid 0x1C4A60 writes `size`). Used for the rows of the result
    // boards and the captions of the leaderboards; everything else has a fixed size.
    bool  flexible;
};

struct STable                           // 0x20 bytes
{
    CVec2        maxSize;                  // +0x00 (-1, -1), no limit, in every table that uses this record
    int          numRows;               // +0x08
    int          numCols;               // +0x0C
    STableTrack *rows;                  // +0x10
    STableTrack *cols;                  // +0x14
    STableCell  *cells;                 // +0x18 numRows * numCols, row by row
    UTF16       *workText;              // +0x1C buffer in which a text is cut to the width of its column
};

// The text cells are CFeStyledCell (frontend/fegrid.h).
typedef char CheckSize_CFeStyledCell[sizeof(CFeStyledCell) == 0x50 ? 1 : -1];

// An icon cell of DrawFeIcon / FeGetIconSize (CFeIconData, cg1/feicondata.h): a colour, then the size, pivot and UV
// rectangle of the image, and its texture.
struct SOnlineIconCtx                   // 0x40 bytes with the padding of its CVec4
{
    CVec4 colour;                       // +0x00
    CVec2 size;                         // +0x10
    CVec2 pivot;                        // +0x18
    CVec2 uv0;                          // +0x20
    CVec2 uv1;                          // +0x28
    class CGtTexture *texture;           // +0x30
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
    int   m_pad0C;
    CVec2 pivot;                        // +0x10
    CVec2 size;                         // +0x18
};
typedef char CheckSize_SOnlineCarIcon[sizeof(SOnlineCarIcon) == 0x20 ? 1 : -1];

#endif
