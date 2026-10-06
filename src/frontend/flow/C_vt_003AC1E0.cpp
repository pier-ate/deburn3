// Menu-flow state C_vt_003AC1E0 (g_menuFlow+0x508) (config/tu_split.csv tu 133, 0x67880-0x67A90,
// .CRT$XCU segment 126: headers H1 H2 H3 H5 H4 H6 H7). The legal/language notice before the intro movies.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/flow.h"
#include "frontend/screenmgr.h"
#include "audio/musicplayer.h"

#ifdef B3_MVP
// FUNCTION: 0x00067880 (NONMATCHING MVP draft from the disassembly; no harness driver yet)
// Enter: stops the front-end music (the inlined CMusicPlayer::SetMode(0)) and shows the notice screen
// (g_screenMgr+0x37F8, text 0xF90) in the style of the current language. A screen result of 0 or 2 shows
// the notice's second page once (style 9), then moves on to state +0x568.
void C_vt_003AC1E0::OnMessage(int msg, int a, int b, int c)
{
    bool &secondPage = *(bool *)(m_data + 4);   // +0x1C
    if (msg == FLOW_MSG_ENTER) {
        secondPage = true;
        g_musicPlayer.SetMode(0);
        int style;
        switch (g_language) {
        case 2:  style = 6; break;
        case 3:  style = 4; break;
        case 4:  style = 3; break;
        case 5:  style = 7; break;
        case 6:  style = 5; break;
        case 10: style = 1; break;
        case 11: style = 8; break;
        default: style = 2; break;
        }
        g_screenMgr.m_s37F8.Show(0xF90, style, false, 1000.0f);
    } else if (msg == FLOW_MSG_RESULT && (b == 0 || b == 2)) {
        if (secondPage) {
            secondPage = false;
            g_screenMgr.m_s37F8.Show(0xF90, 9, true, 1000.0f);
            return;
        }
        g_menuFlow.SetState(kState_568, 0);
    }
}
#endif  // B3_MVP
