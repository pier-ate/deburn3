// Front-end screen C_vt_003ABF5C (config/tu_split.csv tu 220, 0x80DE0-0x81090, .CRT$XCU segment 209:
// headers H1 H2 H3 H5 H4 H6). Not yet decompiled here: Slot0/Slot1 (0x80DE0...).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/felobby.h"
#include "frontend/C_vt_003AB4C0.h"
#include "camera/cartables.h"
#include "core/textbank.h"

extern CFeHelpText g_fe_46889C;         // 0x0046889C

// This screen's +0x10 member (the private m_data of C_vt_003ABF5C starts at +4).
// MERGE ITEM: name it in the class (bool m_shown).
static inline bool &Shown(C_vt_003ABF5C *s) { return *(bool *)((char *)s + 0x10); }

// FUNCTION: 0x00080ff0
// While the lobby is idle, shows the selected car's name as the help text (once per change).
void C_vt_003ABF5C::Func_80FF0()
{
    if (g_feLobby.m_state != 0) {
        Shown(this) = true;
        return;
    }
    if (Shown(this)) {
        g_widgetMgr.m_w0D08.Release();
        int car = FindCarIndex(g_feLobby.SlotCar(g_feLobby.m_selected));
        int textId = car > -1 ? g_carNameIds[car] : 0x4EA;
        g_fe_46889C.text = g_textBank->strings[textId];
        g_fe_46889C.list.pos = 0;
        g_fe_46889C.list.count = 1;
        g_widgetMgr.m_w0D08.SetHelp(&g_fe_46889C, 80.0f, &g_fe_46889C.list, 0);
        Shown(this) = false;
    }
}
