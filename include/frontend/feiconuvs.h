// The front-end icon sheet: UV rectangles of the icons (0x5576B0, 16 bytes each; 15/16 = the scroll arrows).
// Defined in src/frontend/carslots.cpp (row 124 of config/xcu/header_profiles.csv), between two constant headers.
#ifndef FRONTEND_FEICONUVS_H
#define FRONTEND_FEICONUVS_H
#include "core/vec2.h"

struct CFeUVRect { CVec2 uv0, uv1; };
extern CFeUVRect       g_feIconUVs[];           // 0x005576B0

#endif
