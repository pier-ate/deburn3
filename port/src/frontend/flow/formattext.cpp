// PC port partial override of src/frontend/flow/formattext.cpp (docs/research/pc-port.md "Port build"; "Metric units"):
// FormatDistance 0x640B0 shows feet (x 3.28084) or metres by the language; UNITS = Metric shows metres
// (port/hud/units.cpp). FormatMoney 0x63F50 reads the language too: the metric stand-in language 2 lays money out
// as English does ('$' first).
#define g_language (PortUnitsLanguage())
#include PORT_ORIGINAL_TU
#undef g_language
