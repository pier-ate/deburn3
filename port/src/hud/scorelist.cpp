// PC port partial override of src/hud/scorelist.cpp (docs/research/pc-port.md "Port build"; "Metric units"): the
// score list's distance (RefreshScoreList 0x58F80) in miles (x 0.000621371) or km follows the language; UNITS = Metric
// shows km (port/hud/units.cpp).
#define g_language (PortUnitsLanguage())
#include PORT_ORIGINAL_TU
#undef g_language
