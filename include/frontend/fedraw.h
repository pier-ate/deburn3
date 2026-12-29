// Front-end draw callbacks for icon rows (DrawFeIconRow is in src/frontend/widgets/table.cpp).
#ifndef FRONTEND_FEDRAW_H
#define FRONTEND_FEDRAW_H

#include "core/vec2.h"

// Parameters of a row of icons (passed to the draw callbacks as their last argument).
struct CFeIconRow
{
    char  m_pad00[0x10];
    float iconWidth;                      // +0x10 of one icon; the gap between two is krRowIconGap
    char  m_pad14[0x40 - 0x14];
    CVec2 scale;                        // +0x40
    int   count;                        // +0x48
};

// The draw functions below have the parameters of a table's cell: the cell's place and size, `a` (not used), `b`, really the
// address of the CFeIconXform (cg1/fenode.h) that moves, scales and tints the whole table, and the cell's own data.
// 0x1C4320: draws one icon at pos (cdecl; called through pointers too). Its last argument is a CFeIconData (cg1/fenode.h), whatever
// the type here says; a CFeIconRow begins with one.
void DrawFeIcon(CVec2 *pos, const CVec2 *size, int a, int b, CFeIconRow *row);

// 0xED530: a row of `count` icons drawn right to left (called through a pointer).
void DrawFeIconRow(const CVec2 *pos, const CVec2 *size, int a, int b, CFeIconRow *row);

// The picture of a car in a table (SOnlineCarIcon in frontend/online/onlinetable.h has all fields).
struct CFeIconBox
{
    char  m_pad00[0x18];
    CVec2 size;                         // +0x18
};

// 0xED280: draws the picture of a car (the same five stack arguments as 0x1C4320).
void DrawFeIconBox(const CVec2 *pos, const CVec2 *size, int a, int b, CFeIconBox *box);

// Size callbacks paired with the draw callbacks above (widgets/table; cdecl, called through
// pointers by the 2D text layout at 0x1C4C07 with a hidden result slot).
CVec2 SizeFeIconRow(void *text, CFeIconRow *row);       // 0xED680: always (18, 12), the size of the whole row
CVec2 SizeFeIconBox(void *text, CFeIconBox *box);       // 0xED6A0: box->size

#endif
