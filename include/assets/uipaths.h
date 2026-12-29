// The curves that the World Tour map (CB3SatNavComponent, frontend/widgets/satnav.cpp) draws over the city as the glowing line of a road: one
// drawing per crash junction (g_crashEventPaths, assets/vehiclelist.cpp) and one per location of the map (g_eventPaths, assets/events.cpp:
// not per event, whatever its name says). The arrays themselves are in assets/events.cpp (core/uipaths*.inc). The structs are the ones of frontend/satnav.h under the same names, for the files that define the tables; do not
// include both headers.
#ifndef ASSETS_UIPATHS_H
#define ASSETS_UIPATHS_H

// A Bezier curve: four points in pixels of the map, and which part of the whole line it is (0 to 1), for the texture along it.
struct SUiItem { float x0, y0, x1, y1, x2, y2, x3, y3, t0, t1; };
// A crash junction: its place on the map, where its film stands (index into g_satNavPanelOffsets, assets/vehiclelist.cpp) and which
// film it is (EFeMovie), and its line.
struct SCrashEventPath { short x, y; int moviePlace, movie; SUiItem *items; int count; };
// The line of a location: first the locations with races, then those with crash junctions, region by region.
struct SEventPath { SUiItem *items; int count; };

#include "../../src/core/uipathdecls.inc"

// The number of segments of a path. A function, not a constant expression: the game fills the tables in start-up code from the first count on,
// only what stands in front of it is in the file (0x419A24, 0x419BA0, 0x41A364 are the first addresses the start-up functions write).
template <int N> inline int PathLength(SUiItem (&)[N]) { return N; }
#define UI_PATH(path) path, PathLength(path)

#endif
