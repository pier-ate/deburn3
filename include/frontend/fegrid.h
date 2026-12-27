// CFeGrid: a table of texts and pictures. A sprite set up with CFeSpriteDef::SetupAnchoredRect draws one (0x1C35B0) and
// MeasureSpriteGrid (0x1C4A60) works out its size.
#ifndef FRONTEND_FEGRID_H
#define FRONTEND_FEGRID_H

#include "core/vec2.h"
#include "core/vec4.h"

struct CFont;

struct CFeGridMetric                    // a row or a column
{
    float gap;                          // +0x00 room before it
    float size;                         // +0x04 its height or width
    bool  flexible;                     // +0x08 takes the size of its largest cell
};

struct CFeGridCell
{
    void *draw;                         // +0x00 draw callback, 0 = an empty cell
    void *measure;                      // +0x04 callback that gives the size of the cell
    void *data;                         // +0x08 what both are given
};

struct CFeGrid
{
    CVec2          maxSize;             // +0x00 (-1 = unlimited)
    int            rows;                // +0x08
    int            cols;                // +0x0C
    CFeGridMetric *rowMetrics;          // +0x10
    CFeGridMetric *colMetrics;          // +0x14
    CFeGridCell   *cells;               // +0x18 (rows * cols)
    void          *textBuffer;          // +0x1C where the cells shorten texts that are too long, or 0
};

// The text of a cell: what DrawFeCellFitB (0x1C3750) and FeDrawCellText (0x1C4750) are given.
struct CFeStyledCell
{
    char                  m_pad[0x20];
    CVec4                 colour;       // +0x20
    CVec2                 pivot;        // +0x30
    CVec2                 scale;        // +0x38
    float                 height;       // +0x40
    CFont                *font;         // +0x44
    const unsigned short *text;         // +0x48
    unsigned int          style;        // +0x4C (0: plain font text, 1/2: styled text, 3: caption)
};

#endif
