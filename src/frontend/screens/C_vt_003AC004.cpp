// C_vt_003AC004: the game's source file of row 226 of config/xcu/header_profiles.csv. Part of screens_021.cpp until q2x (tools/filesplit.py; the evidence is in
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
#include "core/consts/oldnames.h"
#include "core/inobject.h"
#include "gamemodes/racestats.h"
#include "render/graphicsmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "frontend/flowscreens.h"       // CExtrasSlide
#include "cg1/wstring.h"
#include "score/scoremessage.h"
#include "frontend/fescreen.h"
#include "audio/sfxplayer.h"
#include "game/raceobj.h"
#include "core/conv.h"
#include "game/savegame.h"
#include "profile/calculateddata.h"
#include "camera/cartables.h"
#include "camera/tracktables.h"
#include "frontend/C_vt_003ABEE4.h"
#include "core/assign.h"

// The file's own constants, in the game's order (row 226 of config/xcu/header_profiles.csv). The names of the derived ones decide the .bss order (tools/ownconsts.py fit).
const float krPortraitWidthPixels  = 256.0f;
const float krPortraitHeightPixels = 128.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants226(float r) { return r * krPortraitWidthPixels + r * krPortraitHeightPixels + r * krPopupTop + r * krPopupWidth; }

// The group select screen's fields (the class declares only m_data[0xc] after the vtable).
struct SGroupScreen : CScreen
{
    int  m_group;                       // +0x04 selected goal group 0..3
    int  m_phase;                       // +0x08 0 = choosing, 1 = viewing
    bool m_allMet;                      // +0x0C every goal of the selected group is done
};

// Whether every goal of goal group `group` (five per group) has been met.
static __forceinline bool GroupGoalsMet(int group)
{
    for (int i = 0; i < 5; i++) {
        if (!g_calculatedData.m_targetMet[group * 5 + i])
            return false;
    }
    return true;
}

// FUNCTION: 0x000826f0 ?Slot0@C_vt_003AC004@@UAEXXZ
// (esc242: matches with decompdecomp's body.)
// Goal group chooser's per-frame input (only while the front end is in phase 5): up/down
// changes the group, accept/back leaves the screen, back in phase 1 returns to phase 0.
void C_vt_003AC004::Slot0()
{
    CONV_ALIGN_NEED();
    SGroupScreen *screen = static_cast<SGroupScreen *>(static_cast<CScreen *>(this));
    if (g_feFade.m_phase != 5)
        return;
    int zero = 0;
    switch (screen->m_phase) {
    case 1:
        if (g_game.input.MenuBack(0)) {
            if (screen->m_allMet) {
                screen->m_phase = zero;
                g_widgetMgr.m_w5D20.Release();
            } else {
                screen->m_phase = zero;
            }
        }
        break;
    case 0:
        if (g_game.input.MenuAccept(0)) {
            if (!screen->m_allMet)
                return;
            int acceptedValue = g_game.input.m_b38;
            g_feFade.m_result = 2;
            g_feFade.m_phase = 3;
            g_feFade.m_pad = acceptedValue;
        } else if (g_game.input.MenuBack(0)) {
            g_feFade.m_result = 3;
            g_feFade.m_phase = 3;
        } else {
            if (g_game.input.MenuUp(0)) {
                g_widgetMgr.m_w5B58.SelectPrev();
                if (--screen->m_group < 0)
                    screen->m_group = zero;
                else
                    g_sfx.Func_141400();
            } else if (g_game.input.MenuDown(0)) {
                g_widgetMgr.m_w5B58.SelectNext();
                if (++screen->m_group > 3)
                    screen->m_group = 3;
                else
                    g_sfx.Func_141400();
            }
            screen->m_allMet = AllGoalsMet();
            int promptIcon = 0x101;
            if (AllGoalsMet())
                promptIcon = 0x111;
            g_widgetMgr.m_w0D80.Func_D5DA0(PromptMask(promptIcon, 0), 3);
            return;
        }
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        if (!g_sfx.m_started) {
            g_sfx.m_started = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
        }
        break;
    }
}

// FUNCTION: 0x000828c0
bool C_vt_003AC004::AllGoalsMet()
{
    return GroupGoalsMet(*(int *)&m_data[0]);
}
#include "core/startvalue.h"
