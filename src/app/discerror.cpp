// Disc error screen and its game state (provisional; config/tu_split.csv tu 28,
// 0x214B0-0x21920 . 0x218A0 is not part of the screen itself: it resets the input object when
// the state is entered.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "game/input.h"

extern "C" long __stdcall XInitDevices(unsigned long dwPreallocTypeCount, void *pPreallocTypes);
                                        // 0x00363D8A (XAPI)

// FUNCTION: 0x000218a0
void CInput::InitDevices()
{
    numActive = 0;
    rumbleEnabled = false;
    active[0] = 0;
    active[1] = 0;
    active[2] = 0;
    active[3] = 0;
    for (int i = 0; i < kNumPads; i++) {
        ports[i].state = 0;
        *(int *)ports[i].pad04 = 0;
    }
    XInitDevices(0, 0);
    devices[0].Reset();
    devices[1].Reset();
    devices[2].Reset();
    devices[3].Reset();
    Init();
}
