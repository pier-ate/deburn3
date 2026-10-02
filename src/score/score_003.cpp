// Takedown/score messages (config/tu_split.csv tu 478, 0x17A6B0-0x17A8B0). Placeholder names.
// Decompiled so far: CarNameText. Not yet: 0x17A720 (builds the message text).
#include "core/defs.h"
#include "vehicle/carentity.h"
#include "camera/cartables.h"

// Traffic vehicles' ids, by traffic index (CCarEntity +0x242A). TODO(merge): CCarEntity field.
extern CgsID g_trafficCarIds[];         // 0x00647B70
extern const int g_trafficNameText[];   // 0x003A08D0 text ids of the traffic models

enum { TEXT_RACER_CAR = 0x8C5, TEXT_UNKNOWN_CAR = 0x797 };

// FUNCTION: 0x0017a6b0
// Caller 0x17A738. The text id naming a car: racers' cars share one, traffic by model.
int CarNameText(const CCarEntity *car)
{
    if (car) {
        switch (car->m_control) {
        case 1:
        case 2:
        case 3:
            return TEXT_RACER_CAR;
        case 4:
        case 5: {
            int i = FindTrafficIndex(g_trafficCarIds[*((const unsigned char *)car + 0x242A)]);
            if (i > -1)
                return g_trafficNameText[i];
            break;
        }
        }
    }
    return TEXT_UNKNOWN_CAR;
}
