// PC port partial override of src/hud/hud_014.cpp (docs/research/pc-port.md "Port build"; "Metric units"): the
// speedometer's unit text (CB3HUDSpeedo::Init 0x59850) and its m/s factor (Update 0x59BD0: x 2.2369363 mph, x 3.6
// km/h) follow the language; UNITS = Metric shows km/h (port/hud/units.cpp). The macro also turns the headers'
// `extern int g_language;` into a declaration of the function.
#define g_language (PortUnitsLanguage())
#include PORT_ORIGINAL_TU
#undef g_language
