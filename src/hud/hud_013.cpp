// HUD TU 107 (provisional; config/tu_split.csv, 0x58AD0-0x59850, .CRT$XCU seg 101). Only the
// speed accessor at its end is decompiled; the widget at 0x58AD0-0x59837 (Init, Update, a 2.2 KB
// Refresh) is not attempted yet.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "hud/racestate.h"

// FUNCTION: 0x00059840
float CPlayerCar::GetSpeed() const
{
    return speed;
}
