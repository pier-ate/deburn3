// C_vt_003AC144: the game's source file of row 176 of config/xcu/header_profiles.csv. Part of flow_019.cpp until q2x (tools/filesplit.py; the evidence is in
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
#include "core/inobject.h"
#include "frontend/toursetup.h"
#include "net/sessionhost.h"         // IsSessionHost (esc41)
#include "frontend/online/lobbyflow.h"
#include "core/conv.h"
#include <string.h>
#include "frontend/flowscreens.h"
#include "frontend/online/screens_C_vt_003ABECC.h"
#include "assets/idlist.h"
#include "camera/cartables.h"
#include "frontend/online/screens_C_vt_003ABE54.h"
#include "cg1/xnetlink.h"               // SetTitleKey
#include "game/eventrequest.h"
#include "frontend/flow_p15.h"             // OnlineListOpenOn
#include "frontend/online/screens_C_vt_003ABE04.h"
#include "gamemodes/modetext.h"             // FormatWithText (0x6D4C0)
#include "gamemodes/modec.h"                // g_feFade
#include "cg1/unicode.h"
#include "cg1/buddyclient.h"
#include "core/textbank.h"
#include "audio/sfxplayer.h"
#include "assets/events.h"                  // GetEventTrack, FindTrackIndex
#include "camera/tracktables.h"             // GetTrackRegion
#include "frontend/randomunlock.h"          // PickRandomUnlocked

template <class T> static inline T &FieldAt(void *p, int off) { return *(T *)((char *)p + off); }

struct SFlowState144 : CState
{
    int m_mode;                         // +0x18
};
static inline SFlowState144 *View144(C_vt_003AC144 *s)
{
    return static_cast<SFlowState144 *>(static_cast<CState *>(s));
}

// FUNCTION: 0x0006d360 ?OnMessage@C_vt_003AC144@@
// Message handler of the lobby-result state: msg 3 resets the sub-state and the lobby screen's dialog,
// msg 5 maps a result code (a) to the next state or a dialog action.
void C_vt_003AC144::OnMessage(int msg, int context, int a, int b)
{
    CONV_ALIGN_NEED();      // the original holds an 8-aligned temporary here (deleted)
    COnlineScreen3ABE7C *scr = (COnlineScreen3ABE7C *)&g_screenMgr.m_s4D20;
    switch (msg) {
    case 3:
        View144(this)->m_mode = 0;
        g_fe_463B70 = 0;
        g_fe_463B74 = 0;
        ((COnlineScreen3ABE7C *)&g_screenMgr.m_s4D20)->Func_9C360(0, 0, 0, -1);
        break;
    case 5:
        switch (a) {
        case 1:
            if (View144(this)->m_mode == 0) {
                ((unsigned *)&g_tourTrack)[0] = FieldAt<unsigned>(scr, 8);
                ((unsigned *)&g_tourTrack)[1] = FieldAt<unsigned>(scr, 0xC);
                g_fe_463B00 = FieldAt<int>(scr, 0x34);
                g_menuFlow.SetState(kState_590, 0);
            }
            break;
        case 3:
            if (View144(this)->m_mode != 0)
                break;
            // fall through
        case 0x18:
            g_menuFlow.SetState(kState_928, 0);
            break;
        case 0x1B:
            scr->Func_9E880();
            break;
        case 0x1A:
            scr->HideDialog();
            break;
        case 0x24:
            g_menuFlow.SetState(kState_6F8, 1);
            break;
        case 0x19:
            return;
        }
        break;
    }
}
