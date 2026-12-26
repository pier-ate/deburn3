// Menu-flow state C_vt_003AC174 (g_menuFlow+0x400) (config/tu_split.csv tu 146, 0x69460-0x69660,
// .CRT$XCU segment 139: headers H1 H2 H3 H5 H4 H6 H7). The options screen flow: on entry it
// takes a working copy of g_options (+0x18, 0x40 bytes); the screens edit it live and the
// result codes either keep it (3, 0x4A: copy back into g_options, then apply) or only re-apply
// the stored options (0x4B). +0x58 says whether the options were entered from the main menu
// (state +0x90) or from the pause menu.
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
#include "frontend/flow.h"
#include "frontend/screenmgr.h"
#include "game/savegame.h"
#include "input/options.h"

struct SFlowState174 : CState
{
    SGameOptions m_options;             // +0x18
    bool         m_fromMain;            // +0x58
};

static inline SFlowState174 *View(C_vt_003AC174 *s)
{
    return static_cast<SFlowState174 *>(static_cast<CState *>(s));
}

// FUNCTION: 0x00069460
void C_vt_003AC174::OnMessage(int msg, int a, int b, int c)
{
    SFlowState174 *s = View(this);
    switch (msg) {
    case FLOW_MSG_RESULT:
        switch (b) {
        case 1:
            if (s->m_fromMain)
                g_menuFlow.SetState(kState_090, 0);
            else
                g_menuFlow.SetState(kState_3C8, 0);
            break;
        case 6:
            g_menuFlow.SetState(kState_030, 0);
            if (g_game.feLocalPlayer >= 0)
                g_game.fe2E1E4 = g_game.feLocalPlayer;
            break;
        case 3:
            if (s->m_fromMain)
                g_menuFlow.SetState(kState_090, 0);
            else
                g_menuFlow.SetState(kState_3C8, 0);
            // fall through
        case 0x4A:
            g_options = s->m_options;
            // fall through
        case 0x4B:
            if (s->m_fromMain)
                ((CGameOptions *)&g_options)->ApplySound();
            else
                ((CGameOptions *)&g_options)->Apply();
            break;
        }
        break;

    case FLOW_MSG_ENTER: {
        bool fromMain = (b == (int)&g_menuFlow + 0x90);
        s->m_fromMain = fromMain;
        if (fromMain)
            g_feFade.m_19fe = true;
        s->m_options = g_options;
        switch (c) {
        case 3:
            g_screenMgr.m_s22C0.Func_82FC0(s->m_fromMain);
            break;
        case 1:
            g_screenMgr.m_s185C.Func_828F0(s->m_fromMain);
            break;
        case 0:
            g_screenMgr.m_s18B4.Func_84E20();
            break;
        }
        break;
    }
    }
}
