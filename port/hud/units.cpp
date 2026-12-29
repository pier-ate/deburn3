// PC port: the speed and distance units the game shows (docs/research/pc-port.md "Metric units").
//
// The game already has both systems: every place that shows a speed or a distance tests the language
// (g_language 0x45B9BC, from the dashboard) and shows mph / feet / miles for languages 0 and 1 (English) and km/h /
// metres / kilometres for the others, with the text bank's own unit strings (0x7C2 KM/H, 0x7C3 MPH, 0x7C4 metres,
// 0x7C5 feet, 0x7C7 km, 0x7C8 miles; 0x7D6 / 0x7D7 metres / feet in the goal lists). The internal speeds in mph (the
// AI, the cameras, the audio, the scoring thresholds: m/s x 2.2369363) do not depend on it and are left alone.
//
// UNITS = Metric makes exactly those tests see a metric language: the TUs that hold them read g_language through
// PortUnitsLanguage (partial overrides under port/src/ with `#define g_language (PortUnitsLanguage())`):
//   hud/speedo.cpp        CB3HUDSpeedo::Init 0x59850 (the unit text) / Update 0x59BD0 (m/s x 2.2369 or x 3.6)
//   hud/escapedistance.cpp        CB3HUDEscapeDistance 0x503E0 (the leader's distance to go: x 0.000621 miles, else km)
//   hud/hudscore.cpp        UpdateSmallMessage 0x57040 (distance left: miles or km) and its bar text 0x7DA / km
//   hud/scorelist.cpp        RefreshScoreList 0x58F80 (the score list's distance: miles or km)
//   fx/crashrecorder.cpp   GetScoreMessageText 0x17A720 (score messages with a distance: feet x 3.28084, else metres)
//   frontend/flow/formattext.cpp      FormatDistance 0x640B0 (feet or metres); FormatMoney there reads it too
//   frontend/screens/driverdetails.cpp FormatDistanceText 0x81800 (goal lists: feet or metres)
// A metric language here is 2: in every one of those TUs language 2 takes the same arms as 0 / 1 apart from the
// unit tests (FormatMoney puts '$' first, the unit follows the number without a space), so English stays English.
#include <port/settings.h>

extern int g_language;   // 0x0045B9BC

int PortUnitsLanguage()
{
    if (PortSettingsGet().units == UNITS_METRIC && (g_language == 0 || g_language == 1))
        return 2;
    return g_language;
}
