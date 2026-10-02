// Online menu screen C_vt_003AC084 (g_screenMgr+0x6E20 and +0x9500) (config/tu_split.csv tu 250,
// 0x968F0-0x96A8B; no .CRT$XCU segment). 0x96A90 is not part of this TU: it is slot 0 of
// C_vt_003ABF84 and heads C_vt_003ABF84.cpp (split correction).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/online/onlinescreens.h"

// FUNCTION: 0x000968f0 ?Slot0@COnlineScreen3AC084@@
// Accept fades to the next screen; back, or the online home button (MenuPressed10), backs out.
void COnlineScreen3AC084::Slot0()
{
    if (g_feScreenPhase == 5) {
        if (g_race.input.MenuAccept(0)) {
            OnlineScreenAccept();
            return;
        }
        if (g_race.input.MenuBack(0)) {
            OnlineScreenBack(3);
            return;
        }
        if (g_race.input.MenuUp(0) && m_list.pos != 0) {
            m_list.pos--;
            return;
        }
        if (g_race.input.MenuDown(0) && m_list.Next())
            return;
        if (g_race.input.MenuPressed10(0))
            OnlineScreenBack(0x24);
    }
}
