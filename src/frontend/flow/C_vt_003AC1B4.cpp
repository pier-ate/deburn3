// C_vt_003AC1B4: the game's source file of row 140 of config/xcu/header_profiles.csv. Part of flow_005.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
#include "core/consts/smallranges.h"
#include "core/consts/irradiance.h"
#include "core/consts/halves.h"
#include "core/consts/heightrange.h"
#include "core/consts/twentyfive.h"
#include "core/consts/fadelevel.h"
#include "core/consts/fifty.h"
#include "core/consts/screen.h"
#include "core/consts/movetime.h"
#include "core/consts/fardistance.h"
#include "core/consts/distances.h"
#include "core/consts/layout.h"
#include "core/consts/highlightfade.h"
#include "core/consts/oldnames.h"
#include "core/rdataconst.h"
#include "frontend/flow.h"

// The file's own constants, in the game's order (row 140 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krLanguageScreenIdleSeconds = 10.0f;

// FUNCTION: 0x000677b0
// The language screen (C_vt_003AC034, g_screenMgr+0x3200). Leaves for +0xC0 when a language is
// picked or after ten idle seconds.
void C_vt_003AC1B4::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_ENTER:
        m_shownTime = g_timeNow;
        g_screenMgr.m_s3200.Activate();
        g_game.input.MarkActive(-1);
        break;

    case STATEMSG_UPDATE:
        if (g_game.input.IdleTime(-1) > krLanguageScreenIdleSeconds) {
            if (g_feFade.m_screen)
                g_feFade.Reset();
            g_menuFlow.SetState(kState_0C0, 0);
        }
        break;

    case FLOW_MSG_RESULT:
        switch (b) {
        case 1:
            if (g_feFade.m_screen)
                g_feFade.Reset();
            g_menuFlow.SetState(kState_0C0, 0);
            break;
        }
        break;
    }
}
