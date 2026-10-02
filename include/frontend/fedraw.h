// Front-end draw callbacks for icon rows (widgets_008 and friends). Names are placeholders.
#ifndef FRONTEND_FEDRAW_H
#define FRONTEND_FEDRAW_H

#include "core/vec2.h"

// Parameters of a row of icons (passed to the draw callbacks as their last argument).
struct CFeIconRow
{
    char  m_00[0x10];
    float spacing;                      // +0x10 gap between icons
    char  m_14[0x40 - 0x14];
    CVec2 scale;                        // +0x40
    int   count;                        // +0x48
};

// 0x1C4320: draws one icon at pos (cdecl; called through pointers too).
void DrawFeIcon(CVec2 *pos, const CVec2 *size, int a, int b, CFeIconRow *row);

// 0xED530 (widgets_008): a row of `count` icons drawn right to left (called through a pointer).
void DrawFeIconRow(const CVec2 *pos, const CVec2 *size, int a, int b, CFeIconRow *row);

#endif
