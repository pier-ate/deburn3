// PC port partial override of src/hud/hudscore.cpp (docs/research/pc-port.md "Port build"; "Metric units"): the
// race bar's distance left (UpdateSmallMessage 0x57040: miles x 0.000621371 or km x 0.001, and the unit text) follows the
// language; UNITS = Metric shows km (port/hud/units.cpp).
#define g_language (PortUnitsLanguage())
#include PORT_ORIGINAL_TU
#undef g_language
