// PC port partial override of src/hud/hud_014.cpp (docs/research/pc-port.md "Port build"; "Metric units"; "PC SETTINGS
// in the pause menu"): the speedometer's unit text (CB3HUDSpeedo::Init 0x59850) and its m/s factor (Update 0x59BD0:
// x 2.2369363 mph, x 3.6 km/h) follow the language; UNITS = Metric shows km/h (port/hud/units.cpp).
//
// Both reads go through PortSpeedoLanguage(this), which also keeps the unit text in step with the setting: Init picks
// the text once, so a change made in the pause menu would otherwise show only from the next race. Update reads the
// language whenever the shown speed changes (every frame of a moving car); when the unit class (imperial / metric)
// differs from the one this speedometer last showed, the unit sprite gets the other text with Init's own SetText
// arguments. The TU's headers are included first (their `extern int g_language;` declarations stay declarations of
// the variable), so the macro reaches only the two function bodies, where `this` is the speedometer.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "hud/speedwidget.h"
#include "core/rdataconst.h"
#include "render/graphicsmgr.h"

int PortUnitsLanguage();                // port/hud/units.cpp
static int PortSpeedoLanguage(CB3HUDSpeedo *speedo);

#define g_language (PortSpeedoLanguage(this))
#include PORT_ORIGINAL_TU
#undef g_language

namespace {

struct SSpeedoUnit { CB3HUDSpeedo *speedo; bool metric; };
SSpeedoUnit s_shown[4];                 // the static speedometers (0x3FDD48 player 0, 0x3FEE98 player 1) and spares

} // namespace

static int PortSpeedoLanguage(CB3HUDSpeedo *speedo)
{
    int lang = PortUnitsLanguage();
    bool metric = !(lang == 0 || lang == 1);
    SSpeedoUnit *slot = 0;
    for (int i = 0; i < 4 && !slot; i++)
        if (s_shown[i].speedo == speedo)
            slot = &s_shown[i];
    if (!slot) {                        // the first read (Init's, before it sets the text): remember only
        for (int i = 0; i < 4 && !slot; i++)
            if (!s_shown[i].speedo)
                slot = &s_shown[i];
        if (slot) {
            slot->speedo = speedo;
            slot->metric = metric;
        }
        return lang;
    }
    if (slot->metric != metric) {
        slot->metric = metric;
        // Init's unit text (an Init read is followed by Init's own SetText, so this is only seen in Update)
        CHudSprite *unit = speedo->m_sprites[CB3HUDSpeedo::UNIT];
        if (unit) {
            const wchar_t *text = g_textBank->strings[metric ? TEXT_UNIT_KMH : TEXT_UNIT_MPH];
            CVec4 colour = Lerp(g_hudManager.colourLo, g_hudManager.colourHi, 0.25f);
            CVec2 pivot(1.0f, g_graphicsManager.m_font->baseline);
            CVec2 pos(-krSpeedUnitInset, krSpeedoBarSizeY * -0.3f);
            unit->SetText(&pos, &pivot, &colour, &g_hudManager.colourHi, krSpeedUnitHeight, krSpeedUnitScale, text, 0x11, FLT_MAX);
        }
    }
    return lang;
}
