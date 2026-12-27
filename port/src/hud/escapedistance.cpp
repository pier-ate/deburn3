// PC port partial override of src/hud/escapedistance.cpp (docs/research/pc-port.md "Port build"; "Metric units"): the
// escape distance readout's (CB3HUDEscapeDistance 0x503E0) miles (x 0.000621371) or km follow the language; UNITS =
// Metric shows km (port/hud/units.cpp).
#define g_language (PortUnitsLanguage())
#include PORT_ORIGINAL_TU
#undef g_language
