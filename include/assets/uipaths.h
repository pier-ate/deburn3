// The paths the marker of the satellite navigation screen follows: one per crash junction (g_fe_419B90, assets/vehiclelist.cpp) and one per
// event (g_fe_41A360, assets/assets_011.cpp). The arrays themselves are in assets/assets_011.cpp (core/uipaths*.inc). The structs are the ones of
// frontend/C_vt_003AB4D0.h under the same names, for the files that define the tables; do not include both headers.
#ifndef ASSETS_UIPATHS_H
#define ASSETS_UIPATHS_H

struct SUiItem { float x0, y0, x1, y1, x2, y2, x3, y3, t0, t1; };       // a Bezier segment and its part of the path's time
struct SPickList5 { short x, y; int m_04, m_08; SUiItem *items; int count; };
struct SPickList2 { SUiItem *items; int count; };

#include "../../src/core/uipathdecls.inc"

// The number of segments of a path. A function, not a constant expression: the game fills the tables in start-up code from the first count on,
// only what stands in front of it is in the file (0x419A24, 0x419BA0, 0x41A364 are the first addresses the start-up functions write).
template <int N> inline int PathLength(SUiItem (&)[N]) { return N; }
#define UI_PATH(path) path, PathLength(path)

#endif
