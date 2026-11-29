// PC port override of src/frontend/flow/C_vt_003AC12C.cpp (docs/research/pc-port.md "MULTIPLAYER: LOCAL / ONLINE (the
// merged main menu)"): the main menu's flow state opens the menu through PortMainMenuOpen (the original Func_77DC0
// with `[gameplay] classic_menu = 1`; else the four-row menu, or the LOCAL / ONLINE choice when coming back from one of
// those flows) and hands each screen result to PortMainMenuResult first (the choice opened / left, the merged row
// mapped back to the original one). Everything else is the src/ code as it is.
//
// Menu-flow state C_vt_003AC12C (g_menuFlow+0xC0) (config/tu_split.csv tu 134, 0x67A90-0x67D10,
// .CRT$XCU segment 127: headers H1 H2 H3 H5 H4 H6 H7). p20_fe: the state's message handler
// (the helper at 0x67B40 and the rest of the TU are not decompiled yet).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/flow.h"
#include "frontend/online/onlinefe.h"
#include "audio/soundmgr.h"
#include "game/gameobj.h"
#include "game/teamcrashtally.h"
#include "game/savegame.h"
#include "core/textbank.h"
#include "net/netvoice.h"
#include "vehicle/netsnapshot.h"
#include "app/racetask.h"
#include "frontend/online/screens_C_vt_003ABF34.h"

#include <port/mpmenu.h>

void Func_67B40(int c);                                 // 0x00067B40 (c in EAX; same TU)

// FUNCTION: 0x00067a90
// Slot 0: on enter, stamps the time and either goes on to state +0x4F0 (g_game+0x2D09C set) or
// releases the pads and clears the screen manager's flags.
void C_vt_003AC12C::OnMessage(int msg, int a, int b, int c)
{
    switch (msg) {
    case FLOW_MSG_RESULT:
        if (PortMainMenuResult(b))      // the merged menu's LOCAL / ONLINE choice opened or left with Back
            break;
        if (b == 0)
            Func_67B40(c);
        break;

    case FLOW_MSG_ENTER:
        *(float *)m_data = g_audioTime;
        g_game.input.MarkActive(-1);
        if (*(bool *)((char *)&g_game + 0x2D09C)) {
            g_menuFlow.SetState(kState_4F0, 0);
        } else {
            g_game.input.ReleasePlayers();
            g_fe_5A375A = false;
            *((bool *)&g_screenMgr + 8) = false;
            *((bool *)&g_screenMgr + 9) = false;
            *((bool *)&g_screenMgr + 10) = false;
            *((bool *)&g_screenMgr + 11) = false;
            *((bool *)&g_screenMgr + 12) = false;
            PortMainMenuOpen(&g_screenMgr);     // the original: Func_77DC0(&g_screenMgr)
        }
        break;

    case FLOW_MSG_INIT:
        *(int *)((char *)&g_screenMgr + 4) = 0;
        break;
    }
}

// FUNCTION: 0x00067b40
// The result handler: a screen's result code picks the player (c = the active online player),
// names the two view slots from the profile (or the default text) and starts the matching flow
// state for the game mode (g_screenMgr+4 = the screen the result came from).
void Func_67B40(int c)
{
    CViewSlot *slot0 = (CViewSlot *)& g_racePad;
    *((bool *)& g_game + 0x7BA7) = true;
    g_onlineActivePlayer = (signed char) c;
    if (g_netComms.m_voip != 0)
        VoipControl(g_netComms.m_voip, 0x706F7274, c);
    switch (*(int *)((char *)& g_screenMgr + 4)) {
    case 0 :
        if (g_profile != 0)
            slot0->SetName(g_profile->name);
        else
            slot0->SetName(g_textBank->strings[0x690 / 4]);
        g_gameMode = 0;
        g_menuFlow.SetState(kState_1A8, 0);
        break;
    case 1 :
        if (g_profile != 0)
            slot0->SetName(g_profile->name);
        else
            slot0->SetName(g_textBank->strings[0x690 / 4]);
        g_gameMode = 1;
        g_menuFlow.SetState(kState_0E0, 0);
        break;
    case 2 :
        {
            const UTF16 *name2;
            if (g_profile != 0) {
                SProfileRecord *c0 = g_profile;
                slot0->SetName((const UTF16 *)((char *)c0 + 0x1A));
                name2 = (const UTF16 *)((char *)c0 + 0x2C);
            } else {
                slot0->SetName(g_textBank->strings[0x690 / 4]);
                name2 = g_textBank->strings[0x694 / 4];
            }
            ((CViewSlot *)& g_racePad2)->SetName(name2);
            // esc62: the two tally numbers cleared, 0x4D4960 first (f42h: through game/teamcrashtally.h's view,
            // was `*(int *)((char *)&g_game + 0x2D7C4) = *(int *)((char *)&g_game + 0x2D7C0) = 0`)
            TeamCrashTally().m_numbers[1] = TeamCrashTally().m_numbers[0] = 0;
            g_gameMode = 2;
            g_menuFlow.SetState(kState_100, 0);
            break;
        }
    case 3 :
        if (g_profile != 0)
            slot0->SetName(g_profile->name);
        else
            slot0->SetName(g_textBank->strings[0x690 / 4]);
        g_fe_5A375A = true;
        g_gameMode = 3;
        g_menuFlow.SetState(kState_610, 0);
        break;
    case 4 :
        g_menuFlow.SetState(kState_138, 2);
        break;
    }
}
