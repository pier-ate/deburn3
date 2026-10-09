// Menu-flow state C_vt_003AC1E0 (g_menuFlow+0x508) (config/tu_split.csv tu 133, 0x67880-0x67A90,
// .CRT$XCU segment 126: headers H1 H2 H3 H5 H4 H6 H7). The legal/language notice before the intro movies.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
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

// FUNCTION: 0x00067880 (NONMATCHING the build hoists the constant 3 into a callee-saved register (push esi; mov esi,3 at entry, used by the msg switch `sub eax,esi` and the five inline StopTrack `cmp [m_mode],esi`), so esi/ebp are pushed at entry where the game uses immediates and pushes esi late; every other instruction (both switches, jump tables, SetMode(0) body, Show/SetState calls) is equal; 0x6C280 (same SetMode(0), msg switch without a 3) matches; tried: if/else msg chain, RESULT-first / ENTER-first case order, return-per-arm, the language switch inline vs a forceinline helper; without the language switch or the msg 3 the hoist remains)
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
