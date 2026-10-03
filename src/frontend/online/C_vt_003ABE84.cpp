// Online screen C_vt_003ABE84 (config/tu_split.csv tu 273, 0xB2520-0xB2FB0, .CRT$XCU segment 258:
// headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/online/screens_C_vt_003ABE84.h"

// FUNCTION: 0x000b2820 ?Slot0@COnlineScreen3ABE84@@ (NONMATCHING the game keeps push ebp/and esp,-8 (alignment mode) in Slot0; our LTCG build gives no frame although callees hold aligned CVec2 locals and the driver calls Slot0 through CScreen*; the switch/branches otherwise match; tried: aligned frames in both callees, CScreen* virtual call, this EDI stand-in)
void COnlineScreen3ABE84::Slot0()
{
    if (g_feScreenPhase == 5) {
        switch (m_650) {
        case 0:
            Func_B2860();
            break;
        case 1:
            Func_B2B90();
            break;
        }
    }
}
