// What the options-style menu widget CB3VOptionsSelectComponent is set up from (0xEF170): this header and an array of
// COption rows, both kept by the owning screen.
#ifndef FRONTEND_MENUDESC_H
#define FRONTEND_MENUDESC_H

#include "frontend/menuoption.h"

struct SMenuHeader                      // 4 bytes
{
    unsigned short row;                 // +0x00 the selected row (OpenList keeps the header as a CFeListPos)
    unsigned short numRows;             // +0x02 (1 for the 0x8D590 screen)
};

#endif
