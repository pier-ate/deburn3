// Menu-flow state C_vt_003AC200 (g_menuFlow+0x350) (config/tu_split.csv tu 138, 0x68980-0x68C50): the
// save-delete prompt (g_screenMgr.m_s17D8, C_vt_003AC0B0) that SELECT OPTION leads to when a profile is
// already on the disk.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/flow.h"
#include "frontend/widgetmgr.h"
#include "frontend/screens_017.h"
#include "game/savegame.h"
#include "gamemodes/savestate.h"        // g_saveFlow
#include "core/textbank.h"
#include "core/conv.h"

extern bool g_race_2D09C;               // 0x004D423C (g_race+0x2D09C: profile reset pending)

#ifdef B3_MVP   // MVP draft: no harness driver yet
struct SScreenState;
void SaveMenuKey(SScreenState *s, int key);     // 0x7E660 (s=ESI, key=ECX; screens_019.cpp)

// FUNCTION: 0x00068980 ?OnMessage@C_vt_003AC200@@UAEXHHHH@Z (NONMATCHING MVP draft from the disassembly (mvploop14b))
// Enter: starts the delete prompt. Update: runs the save flow's current state. Results: 3 = back (to state
// 0x338, or 0x4F0 after a profile reset), 4 = on to state 0xC0 (clears the reset flag) and key 0x31,
// 0x2E..0x3A = prompt keys (SaveMenuKey), 0x30 in prompt state 2 closes the message box and starts the
// delete (StartDelete 0x18790).
void C_vt_003AC200::OnMessage(int msg, int a, int b, int c)
{
    SScreenState *screen = (SScreenState *)&g_screenMgr.m_s17D8;
    if (msg == FLOW_MSG_ENTER) {
        FeDeleteScreenStart(&g_screenMgr.m_s17D8);
    } else if (msg == STATEMSG_UPDATE) {
        if (g_saveFlow.m_current)
            g_saveFlow.m_current->OnMessage(STATEMSG_UPDATE, g_saveFlow.m_context, 0, 0);
    } else if (msg == FLOW_MSG_RESULT) {
        switch (b) {
        case 3:
            if (!g_race_2D09C)
                g_menuFlow.SetState(kState_338, 0);
            else
                g_menuFlow.SetState(kState_4F0, 0);
            return;
        case 4:
            g_race_2D09C = false;
            g_menuFlow.SetState(kState_0C0, 0);
            SaveMenuKey(screen, 0x31);
            return;
        case 0x30: {
            int state = *(int *)((char *)&g_screenMgr.m_s17D8 + 4);
            // byte table 0x68C44 (states 1..8: 0 1 2 0 0 2 2 0) -> jump table 0x68C38 {none, delete, none}:
            // only state 2 restarts. mvploop15: 14b read states 3/6/7 (index 2 = none) as the delete arm,
            // and the device-poll state's per-frame NOTIFY 0 (-> 0x30) restarted the load after LoadGame.
            if (state == 2) {
                if (g_widgetMgr.m_w68F0.m_active)
                    g_widgetMgr.m_w68F0.Release();
                const unsigned short *text =
                    *(const unsigned short **)(*(char **)((char *)g_textBank + 0xC) + 0x2304);
                g_widgetMgr.m_w68F0.Func_D0890(false, 0, text, 0, 0);
                if (*((char *)&g_widgetMgr.m_w0D80 + 0xA))
                    g_widgetMgr.m_w0D80.Release();
                *(int *)((char *)&g_screenMgr.m_s17D8 + 4) = 1;
                StartDelete();
            }
            return;
        }
        case 0x2E: case 0x2F: case 0x31: case 0x32: case 0x33: case 0x36:
        case 0x37: case 0x38: case 0x39: case 0x3A:
            SaveMenuKey(screen, b);
            return;
        }
    }
}
#endif // B3_MVP
