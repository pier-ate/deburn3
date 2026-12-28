// The trophies screen (CB3MyBurnoutRewardsTrophiesPage): four groups of five takedown targets. When all five of a group are
// met, accept plays the film of its trophy.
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
#include "core/inobject.h"
#include "gamemodes/racestats.h"
#include "render/graphicsmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "frontend/flowscreens.h"       // CB3MyBurnoutRewardsTrophiesPage
#include "cg1/wstring.h"
#include "score/scoremessage.h"
#include "frontend/fescreen.h"
#include "audio/sfxplayer.h"
#include "game/b3game.h"
#include "core/conv.h"
#include "game/savegame.h"
#include "profile/calculateddata.h"
#include "camera/cartables.h"
#include "camera/tracktables.h"
#include "frontend/drivermenu.h"
#include "core/assign.h"

// The file's own constants, in the game's order.
const float krPortraitWidthPixels  = 256.0f;
const float krPortraitHeightPixels = 128.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants226(float r) { return r * krPortraitWidthPixels + r * krPortraitHeightPixels + r * krPopupTop + r * krPopupWidth; }

// Whether every goal of goal group `group` (five per group) has been met.
static __forceinline bool GroupGoalsMet(int group)
{
    for (int i = 0; i < 5; i++) {
        if (!g_calculatedData.m_targetMet[group * 5 + i])
            return false;
    }
    return true;
}

// FUNCTION: 0x000826f0 ?Update@CB3MyBurnoutRewardsTrophiesPage@@UAEXXZ
// The per-frame input (only while the front end is in phase 5): up/down changes the group, accept leaves for the film of a
// won trophy (result 2), back leaves (3); back in phase 1 returns to phase 0.
// The local `zero` must stay.
void CB3MyBurnoutRewardsTrophiesPage::Update()
{
    CONV_ALIGN_NEED();      // ONLY-MATCHING
    CB3MyBurnoutRewardsTrophiesPage *screen = this;
    if (g_feFade.m_phase != CFeFade::PHASE_SHOWN)
        return;
    int zero = 0;
    switch (screen->m_phase) {
    case 1:
        if (g_game.input.MenuBack(0)) {
            if (screen->m_allMet) {
                screen->m_phase = zero;
                g_widgetMgr.m_rewardImage.Release();
            } else {
                screen->m_phase = zero;
            }
        }
        break;
    case 0:
        if (g_game.input.MenuAccept(0)) {
            if (!screen->m_allMet)
                return;
            int acceptedValue = g_game.input.acceptPad;
            g_feFade.m_result = 2;
            g_feFade.m_phase = CFeFade::PHASE_FORWARD;
            g_feFade.m_pad = acceptedValue;
        } else if (g_game.input.MenuBack(0)) {
            g_feFade.m_result = 3;
            g_feFade.m_phase = CFeFade::PHASE_FORWARD;
        } else {
            if (g_game.input.MenuUp(0)) {
                g_widgetMgr.m_tabbedDisplay.SelectPrev();
                if (--screen->m_group < 0)
                    screen->m_group = zero;
                else
                    g_sfx.PlayVertical();
            } else if (g_game.input.MenuDown(0)) {
                g_widgetMgr.m_tabbedDisplay.SelectNext();
                if (++screen->m_group > 3)
                    screen->m_group = 3;
                else
                    g_sfx.PlayVertical();
            }
            screen->m_allMet = AllGoalsMet();
            int promptIcon = 0x101;
            if (AllGoalsMet())
                promptIcon = 0x111;
            g_widgetMgr.m_prompts.SetPrompts(PromptMask(promptIcon, 0), 3);
            return;
        }
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        if (!g_sfx.m_started) {
            g_sfx.m_started = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, false, 0.0f);
        }
        break;
    }
}

// FUNCTION: 0x000828c0
bool CB3MyBurnoutRewardsTrophiesPage::AllGoalsMet()
{
    return GroupGoalsMet(m_group);
}
#include "core/startvalue.h"
