// PC port partial override of src/frontend/screens/driverdetails.cpp (docs/research/pc-port.md "Port build"; "Metric
// units"): FormatDistanceText 0x81800 (the goal lists) shows feet (x 3.28084, text 0x7D7) or metres (0x7D6) by the
// language; UNITS = Metric shows metres (port/hud/units.cpp). The TU's own `extern int g_language;` becomes a
// declaration of the function.
#define g_language (PortUnitsLanguage())
#include PORT_ORIGINAL_TU
#undef g_language
