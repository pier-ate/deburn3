// Status table setter (config/tu_split.csv tu 15, 0x19460-0x196F0). See include/game/statustable.h.
#include "game/statustable.h"

// FUNCTION: 0x00019460
void CStatusTable::SetDone(int type, int index)
{
    switch (type) {
    case 0:
        r050.state = kStatusDone;
        break;
    case 1:
        if (mode == 0)
            r8e0[index].state = kStatusDone;
        else if (mode == 2)
            r420[index].state = kStatusDone;
        else
            r100[index].state = kStatusDone;
        break;
    case 2:
        if (mode == 2)
            r820[index].state = kStatusDone;
        else
            r360[index].state = kStatusDone;
        break;
    case 3:
        if (mode == 0)
            r910.state = kStatusDone;
        else if (mode == 2)
            r480.state = kStatusDone;
        else
            r160.state = kStatusDone;
        break;
    case 5:
        if (mode == 0)
            r930.state = kStatusDone;
        else if (mode == 2)
            r490.state = kStatusDone;
        else
            r170.state = kStatusDone;
        break;
    case 6:
        if (mode == 2)
            r4a0[index].state = kStatusDone;
        else
            r180[index].state = kStatusDone;
        break;
    case 7:
        if (mode == 2)
            r5d0[index].state = kStatusDone;
        else
            r220[index].state = kStatusDone;
        break;
    case 8:
        r060.state = kStatusDone;
        break;
    case 9:
        if (mode == 2)
            r800.state = kStatusDone;
        else
            r340.state = kStatusDone;
        break;
    case 10:
        r010.state = kStatusDone;
        break;
    case 11:
        r020.state = kStatusDone;
        break;
    case 13:
        if (mode == 2)
            r810.state = kStatusDone;
        else
            r350.state = kStatusDone;
        break;
    case 12:
        r030.state = kStatusDone;
        break;
    case 14:
        state004 = kStatusDone;
        break;
    case 15:
        r040.state = kStatusDone;
        break;
    case 16:
        r940.state = kStatusDone;
        break;
    case 17:
        r960.state = kStatusDone;
        break;
    case 20:
        r950.state = kStatusDone;
        break;
    case 18:
        r970.state = kStatusDone;
        break;
    case 19:
        r900.state = kStatusDone;
        break;
    case 21:
        r070[index].state = kStatusDone;
        break;
    case 22:
        r0f0.state = kStatusDone;
        break;
    }
}
