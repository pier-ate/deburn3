// Boost visual effects (config/tu_split.csv tu 474, 0x1797F0-0x17A0F0). Despite the tu_split
// subsystem ("AI drivers") these work on the racer's boost bar (include/score/boostbar.h) and
// sit directly before the Boost Bar module (boostbar.cpp, 0x17A0F0).
#include "score/boostbar.h"

// Flame colours, normal and strong (.data 0x00415CC0).
static __m128 s_flameColour[2] = {
    { 0.7f, 0.72f, 0.75f, 0.0f },
    { 0.8f, 0.8f, 0.8f, 0.0f },
};

// FUNCTION: 0x00179f30
// Caller 0x18720A (the car renderer): ecx = racer+0x119C, out in EAX, the racer's +0x1901 pushed.
void CBoostBar::GetFlame(CBoostFlame *out, bool strong) const
{
    if (m_flame > 0.0f) {
        CVec4 colour;
        float scale;
        if (strong) {
            colour.v = s_flameColour[1];
            scale = 0.72f;
            out->type = 2;
        } else {
            colour.v = s_flameColour[0];
            scale = 0.6f;
            out->type = 1;
        }
        if (m_flame >= 1.0f) {
            out->intensity = scale * m_flame;
            out->colour = colour;
        } else {
            out->intensity = scale;
            out->colour = colour * m_flame;
        }
    } else {
        out->intensity = 0.0f;
    }
}
