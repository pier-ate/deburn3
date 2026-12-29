// PC port partial override of src/fx/crashrecorder.cpp (docs/research/pc-port.md "Port build"; "Metric units"): the
// score messages' distances (GetScoreMessageText 0x17A720) in feet (x 3.28084) or metres follow the language;
// UNITS = Metric shows metres (port/hud/units.cpp).
#define g_language (PortUnitsLanguage())
#include PORT_ORIGINAL_TU
#undef g_language
