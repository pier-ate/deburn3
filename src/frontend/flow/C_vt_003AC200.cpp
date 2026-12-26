// Menu-flow state C_vt_003AC200 (g_menuFlow+0x350) (config/tu_split.csv tu 138, 0x68980-0x68C50): the
// save-delete prompt (g_screenMgr.m_s17D8, C_vt_003AC0B0) that SELECT OPTION leads to when a profile is
// already on the disk.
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
#include "frontend/flow.h"
#include "frontend/widgetmgr.h"
#include "frontend/screens_017.h"
#include "game/savegame.h"
#include "gamemodes/savestate.h"        // g_saveFlow
#include "core/textbank.h"
#include "core/conv.h"

#define g_race_2D09C IN_OBJECT(g_game, 0x2d09c, bool *)  // 0x004D423C (g_game+0x2D09C: profile reset pending)

struct SScreenState;
void SaveMenuKey(SScreenState *s, int key);     // 0x7E660 (s=ESI, key=ECX; screens_019.cpp)

// FUNCTION: 0x00068980 ?OnMessage@C_vt_003AC200@@UAEXHHHH@Z
// p605_like: the prompt-state switch (byte table over states 1..8, {end, delete, end}) needs three distinct
// arms: states 1/4/5/8 `return`, 3/6/7 a dead store then `break` (1/4/5/8 `break` collapsed the table to
// 2..7); the D0890 stand-in must read its flag first so CL carries it (it had gone to the stack).
// Enter: starts the delete prompt. Update: runs the save flow's current state. Results: 3 = back (to state
// 0x338, or 0x4F0 after a profile reset), 4 = on to state 0xC0 (clears the reset flag) and key 0x31,
// 0x2E..0x3A = prompt keys (SaveMenuKey), 0x30 in prompt state 2 closes the message box and starts the
// delete (StartDelete 0x18790). Case bodies are in the game's code order.
void C_vt_003AC200::OnMessage(int msg, int a, int b, int c)
{
    SScreenState *screen = (SScreenState *)&g_screenMgr.m_s17D8;
    switch (msg) {
    case FLOW_MSG_RESULT:
        switch (b) {
        case 3:
            if (!g_race_2D09C)
                g_menuFlow.SetState(kState_338, 0);
            else
                g_menuFlow.SetState(kState_4F0, 0);
            break;
        case 4:
            g_race_2D09C = false;
            g_menuFlow.SetState(kState_0C0, 0);
        case 0x31:
            SaveMenuKey(screen, 0x31);
            break;
        case 0x30:
            // byte table 0x68C44 (states 1..8: 0 1 2 0 0 2 2 0) -> jump table 0x68C38: only state 2 acts.
            switch (*(int *)((char *)&g_screenMgr.m_s17D8 + 4)) {
            case 1: case 4: case 5: case 8:
                return;
            case 2: {
                if (g_widgetMgr.m_w68F0.m_active)
                    g_widgetMgr.m_w68F0.Release();
                g_widgetMgr.m_w68F0.Func_D0890(false, 0, g_textBank->strings[0x2304 / 4], 0, 0);
                if (*((char *)&g_widgetMgr.m_w0D80 + 0xA))
                    g_widgetMgr.m_w0D80.Release();
                *(int *)((char *)&g_screenMgr.m_s17D8 + 4) = 1;
                StartDelete();
                break;
            }
            case 3: case 6: case 7:
                a = 0;
                break;
            }
            break;
        case 0x32: SaveMenuKey(screen, 0x32); break;
        case 0x2E: SaveMenuKey(screen, 0x2E); break;
        case 0x2F: SaveMenuKey(screen, 0x2F); break;
        case 0x36: SaveMenuKey(screen, 0x36); break;
        case 0x37: SaveMenuKey(screen, 0x37); break;
        case 0x38: SaveMenuKey(screen, 0x38); break;
        case 0x39: SaveMenuKey(screen, 0x39); break;
        case 0x3A: SaveMenuKey(screen, 0x3A); break;
        case 0x33: SaveMenuKey(screen, 0x33); break;
        }
        break;
    case STATEMSG_UPDATE:
        UpdateStateMachine(&g_saveFlow);
        break;
    case FLOW_MSG_ENTER:
        FeDeleteScreenStart(&g_screenMgr.m_s17D8);
        break;
    }
}
