// Empty storage for the path arrays of core/gamedata.cpp and core/uipaths.inc, which the tables of assets/vehiclelist.cpp and
// assets/assets_011.cpp point to (q7x). Include it in one file of a harness.
#include "assets/uipaths.h"
#define extern
#include "../../src/core/uipathdecls.inc"
#undef extern
