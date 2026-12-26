// Front-end screen C_vt_003AC054 (g_screenMgr+0xC0C): opening the pause menu (config/tu_split.csv
// tu 178, 0x722C0-0x72447 plus its jump table, .CRT$XCU segment 171: headers H1 H2 H3 H5 H4 H6).
// The screen's update (0x72500) is in C_vt_003AC054.cpp.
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
#include "core/consts/oldnames.h"

// The file's own constants, in the game's order: the tables and texts further down, or none (row 191 of config/xcu/header_profiles.csv).

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants191(float r) { return r * krPopupWidth; }
#include "core/inobject.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "frontend/femode.h"
#include "assets/vehicledb.h"
#include "frontend/menuflow.h"

extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_fe_46889C IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C

// FUNCTION: 0x000722c0 Open@C_vt_003AC054  (esc674 MATCH 13 -> 0, harness only: the real FindVehicleIndex 0x157720 loop in the driver instead of the SS_FINDVEHICLE leaf model; history: game takes this=ECX and canRestart=AL (copied to BL); harness this=EAX, canRestart direct; remaining: vehicle pair loaded into EAX/ESI vs game EAX=[+0x74], ECX=[+0x70], and the text/help register order; tried: case 4/5 labels swapped (0xFD/0xFC, from the jump table), if/else for index<0 (score 43), CgsID local (worse), ternary on the mask vs if/else on m_04 (0x10 vs 0: score 20, kept); suspect: convention/register homes; esc297 20 -> 19: the Show 0xC4AC0 stand-in (SS_C4AC0) read `this` after its clobber call, so it took this=ESI; with this dead before the call it takes EAX as the game; left: the CgsID pair (ours reuses ESI=link for the high half, which forces the low half to load first; the game keeps ESI and loads high, low into EAX, ECX) and the text-bank load registers; best score 19)
// The title shown depends on the game mode (slot 13 of the mode object).
bool C_vt_003AC054::Open(bool canRestart, bool b)
{
    CLink *link = g_game.current;
    int mode = link->mode->Slot13();
    SetCurrentScreen(this);
    m_04 = b;
    m_05 = canRestart;
    if (canRestart)
        m_04 = false;

    int text;
    switch (mode) {
    case 1:
        text = 0xF9;
        break;
    case 2:
    case 9:
    case 0xC:
    case 0x11:
        text = 0x14B;
        break;
    case 3:
        text = 0xFB;
        break;
    case 5:                 // the byte table 0x72468[5 - 1] = 4 -> 0x72360 (0xFD); case 4 -> 0x72367 (0xFC):
        text = 0xFD;        // switchcheck.py (the harness masks the tables: 4 -> 0xFD / 5 -> 0xFC matched too)
        break;
    case 4:
        text = 0xFC;
        break;
    case 6:
    case 10:
    case 0xD:
    case 0xE:
    case 0xF:
    case 0x12:
    case 0x13:
    case 0x14: {
        int index = FindVehicleIndex(link->VehicleId());
        if (index >= 0)
            text = index + 0x549;
        else
            text = 0x47B;
        break;
    }
    case 8:
        text = 0x14C;
        break;
    default:
        text = 0x14A;
        break;
    }
    g_widgetMgr.m_w0A98.SetText(5, g_textBank->strings[text]);
    if (m_04)
        g_widgetMgr.m_w0D80.Func_D4700(PromptMask(0x10, 0), 3);
    else
        g_widgetMgr.m_w0D80.Func_D4700(PromptMask(0, 0), 3);
    g_widgetMgr.m_w0A7C.Refresh();
    g_widgetMgr.m_w5AD0.Show(mode);
    if (g_fe_5A3759) {
        const unsigned short *help = g_textBank->strings[0x546];
        g_fe_46889C.list.pos = 0;
        g_fe_46889C.text = help;
        g_fe_46889C.list.count = 1;
        g_widgetMgr.m_w0D08.SetHelp(&g_fe_46889C, krPopupTop, &g_fe_46889C.list, 0);
    }
    return true;
}

// ---- screens_003.cpp until q2x (tools/filemerge.py) ----
// FUNCTION: 0x00072480
// Called from the game-mode code at 0x2A5C2: leave once the current screen is idle (phase 5).
void FeExitScreenWhenIdle()
{
    if (g_feFade.m_phase == 5)
        BeginScreenExit(true);
}

// ---- C_vt_003AC054.cpp until q2x (tools/filemerge.py) ----
// FUNCTION: 0x00072500
// While idle: after three seconds in the menu state, a restartable menu resets the front end;
// a closable one leaves on pad 0's confirm, or pad 1's while the special mode is running.
void C_vt_003AC054::Slot0()
{
    if (g_feFade.m_phase == 5) {
        if (m_05 && g_timeNow - g_menuFlow.m_enterTime >= 3.0f && g_feFade.m_screen)
            g_feFade.Reset();
        if (m_04 && (g_game.input.MenuAccept(0) ||
                     (g_game.input.MenuAccept(1) && g_game.current && g_game.current == &g_special)))
            BeginScreenExit(true);
    }
}
