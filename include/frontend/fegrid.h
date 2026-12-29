// CFeGrid: a table of texts and pictures. A sprite set up with CFeSpriteDef::SetupAnchoredRect draws one (0x1C35B0) and
// MeasureSpriteGrid (0x1C4A60) works out its size.
#ifndef FRONTEND_FEGRID_H
#define FRONTEND_FEGRID_H

#include "core/vec2.h"
#include "core/vec4.h"
#include "cg1/feicondata.h"             // CFeIconData, the picture in a cell
#include "frontend/textboxparams.h"     // CFeTextBoxParams

struct CFont;

struct CFeGridMetric                    // a row or a column
{
    float gap;                          // +0x00 room before it
    float size;                         // +0x04 its height or width
    bool  flexible;                     // +0x08 takes the size of its largest cell
};

// One cell: the kind of content is given by its two callbacks (a CFeStyledCell, a CFeTextCell, a CFeIconData ..).
struct CFeGridCell
{
    void *draw;                         // +0x00 draw callback, 0 = an empty cell
    void *measure;                      // +0x04 callback that gives the size of the cell
    void *data;                         // +0x08 what both are given
};

struct CFeGrid
{
    CVec2          maxSize;             // +0x00 the last column and row are cut to it; x = -1: no limit for both
    int            rows;                // +0x08
    int            cols;                // +0x0C
    CFeGridMetric *rowMetrics;          // +0x10
    CFeGridMetric *colMetrics;          // +0x14
    CFeGridCell   *cells;               // +0x18 (rows * cols)
    void          *textBuffer;          // +0x1C where the cells shorten texts that are too long, or 0
};

// CFeStyledCell::style: what stands around the letters.
enum EFeCellStyle
{
    CELLSTYLE_PLAIN   = 0,
    CELLSTYLE_SHADOW  = 1,
    CELLSTYLE_OUTLINE = 2,
    CELLSTYLE_CAPTION = 3               // a coloured shadow and an outline
};
// The text of a cell: what DrawFeCellFitB (0x1C3750) and FeGetCellTextSize (0x1C4750) are given.
struct CFeStyledCell
{
    char                  m_pad[0x20];
    CVec4                 colour;       // +0x20
    CVec2                 pivot;        // +0x30
    CVec2                 scale;        // +0x38
    float                 height;       // +0x40
    CFont                *font;         // +0x44
    const unsigned short *text;         // +0x48
    unsigned int          style;        // +0x4C CELLSTYLE_
};

// A text of several lines in a cell: what DrawFeCellTextFit (0x1C4030) and FeTextCellSize (0x1C4950) are given.
struct CFeTextCell
{
    CVec4                 colour;       // +0x00
    CVec2                 pivot;        // +0x10
    float                 width;        // +0x18 of the box (-1: from the place of the cell to `right`)
    float                 right;        // +0x1C
    const unsigned short *text;         // +0x20
    const CFeTextBoxParams *params;     // +0x24 how it is set
    int                   flags;        // +0x28
    int                   drawKind;     // +0x2C
};

#endif
