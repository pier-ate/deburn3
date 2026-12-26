// Menu-flow state C_vt_003AC1E0 (g_menuFlow+0x508) (config/tu_split.csv tu 133, 0x67880-0x67A90,
// .CRT$XCU segment 126: headers H1 H2 H3 H5 H4 H6 H7). The legal/language notice before the intro movies.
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
#include "audio/musicplayer.h"

// The notice's screen style for a language (inlined).
static __forceinline int NoticeStyle(int language)
{
    switch (language) {                // case bodies in the game's code order
    case 10: return 1;
    case 11: return 8;
    case 5:  return 7;
    case 3:  return 4;
    case 4:  return 3;
    case 6:  return 5;
    case 2:  return 6;
    default: return 2;
    }
}

// FUNCTION: 0x00067880
// (matched in m18 by the general SetMode body in audio/musicplayer.h; the old 5-copy SetMode hoisted the 3 into ESI)
// Enter: stops the front-end music (the inlined CMusicPlayer::SetMode(0)) and shows the notice screen
// (g_screenMgr+0x37F8, text 0xF90) in the style of the current language. A screen result of 0 or 2 shows
// the notice's second page once (style 9), then moves on to state +0x568.
void C_vt_003AC1E0::OnMessage(int msg, int a, int b, int c)
{
    bool &secondPage = *(bool *)(m_data + 4);   // +0x1C
    switch (msg) {
    case FLOW_MSG_ENTER: {
        secondPage = true;
        g_musicPlayer.SetMode(0);
        g_screenMgr.m_s37F8.Show(0xF90, NoticeStyle(g_language), false, 1000.0f);
        break;
    }
    case FLOW_MSG_RESULT:
        switch (b) {
        case 0:
        case 2:
            if (secondPage) {
                secondPage = false;
                g_screenMgr.m_s37F8.Show(0xF90, 9, true, 1000.0f);
                return;
            }
            g_menuFlow.SetState(kState_568, 0);
            break;
        }
        break;
    }
}
