// Status table getter (config/tu_split.csv tu 16, 0x196F0-0x198E0). See include/game/statustable.h.
#include "game/statustable.h"

// FUNCTION: 0x000196f0
int CStatusTable::GetValue(int type)
{
    switch (type) {
    case 0:
        return r050.value;
    case 1:
        if (mode == 0)
            return r8e0[0].value;
        if (mode == 2)
            return r420[0].value;
        return r100[0].value;
    case 2:
        if (mode == 2)
            return r820[0].value;
        return r360[0].value;
    case 3:
        if (mode == 0)
            return r910.value;
        if (mode == 2)
            return r480.value;
        return r160.value;
    case 5:
        if (mode == 0)
            return r930.value;
        if (mode == 2)
            return r490.value;
        return r170.value;
    case 6:
        if (mode == 2)
            return r4a0[0].value;
        return r180[0].value;
    case 7:
        if (mode == 2)
            return r5d0[0].value;
        return r220[0].value;
    case 8:
        return r060.value;
    case 9:
        if (mode == 2)
            return r800.value;
        return r340.value;
    case 10:
        return r010.value;
    case 11:
        return r020.value;
    case 13:
        if (mode == 2)
            return r810.value;
        return r350.value;
    case 12:
        return r030.value;
    case 14:
        return value00C;
    case 15:
        return r040.value;
    case 16:
        return r940.value;
    case 17:
        return r960.value;
    case 20:
        return r950.value;
    case 18:
        return r970.value;
    case 19:
        return r900.value;
    case 21:
        return r070[0].value;
    case 22:
        return r0f0.value;
    }
    return -1;
}
