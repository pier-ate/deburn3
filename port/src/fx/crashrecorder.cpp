// PC port partial override of src/fx/crashrecorder.cpp (docs/research/pc-port.md "Port build"; "Metric units"): the
// score messages' distances (GetScoreMessageText 0x17A720) in feet (x 3.28084) or metres follow the language;
// UNITS = Metric shows metres (port/hud/units.cpp).
//
// The PAL release writes the number with one decimal (a time in seconds; this file's only sprintf) with the language's decimal
// point, and cuts it off where "%.1f" rounds (PAL 0x17AB14).
#include <stdio.h>
#include "cg1/wstring.h"
#include <port/region.h>

static void OneDecimal(char *out, const char *format, float value)
{
    if (!PortIsPal()) {
        sprintf(out, format, value);
        return;
    }
    const char *sign = value < 0.0f ? "-" : "";
    if (value < 0.0f)
        value = -value;
    int whole = (int)value;
    sprintf(out, "%s%d%c%d", sign, whole, (char)g_decimalPoint, (int)((value - (float)whole) * 10.0f));
}

#define g_language (PortUnitsLanguage())
#define sprintf OneDecimal
#include PORT_ORIGINAL_TU
#undef sprintf
#undef g_language
