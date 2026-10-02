// Menu-flow state C_vt_003AC1B8 (g_menuFlow+0x120) (config/tu_split.csv tu 126, 0x66490-0x66B6D,
// .CRT$XCU segment 119: headers H1 H2 H3 H5 H4 H6 H7). Only the small helper is decompiled so far;
// the OnMessage handler at 0x66490 is 0x607 bytes (deferred).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/flow.h"
#include "frontend/flowscreens.h"

// FUNCTION: 0x00066ac0  (NONMATCHING: allocation. The game keeps the mode in ESI, the owner id in ECX:EDX and the flag byte in a stack slot (read back as a dword); here the owner takes ESI:EDX and the flag CL. tried: switch, if-chain, int flag, mode local)
// Shows the car chosen for the current slot on the car-selection screen. `this` is unused (the
// original is a member; LTCG dropped it and the callee keeps the member's `ret 0xC`).
void C_vt_003AC1B8::ShowCar(CgsID car, int colour)
{
    CEventView &ev = EventView();
    int slot = ev.m_slot;

    CarShow().m_phase = 0;
    CgsID owner = 0;
    bool flag;
    switch (ev.m_mode) {
    case 0: {
        CLobbySlot *lobby = g_fe_463C08;
        if (lobby && lobby->type == 2)
            owner = lobby->id;
        flag = true;
        break;
    }
    case 2:
        if (ev.m_rules[1] != 4 || g_fe_463C64)
            CarShow().m_phase = slot % 2;
        flag = true;
        break;
    case 3:
        flag = false;
        if (ev.m_rules[2] != 1)
            flag = true;
        break;
    default:
        flag = true;
        break;
    }
    OpenCarShow(&CarShow(), ev.m_shade[slot], owner, IsTeamEvent(), flag, 1, car, colour);
}
