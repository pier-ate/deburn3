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
#include "score/crashmessage.h"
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
// The per-frame input: up/down changes the group, accept leaves for the film of a
// won trophy, back leaves. PHASE_VIEWING, in which back only returns to PHASE_CHOOSING, is set nowhere.
// The local `zero` must stay.
void CB3MyBurnoutRewardsTrophiesPage::Update()
{
    CONV_ALIGN_NEED();      // ONLY-MATCHING
    CB3MyBurnoutRewardsTrophiesPage *screen = this;
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return;
    int zero = 0;
    switch (screen->m_phase) {
    case PHASE_VIEWING:
        if (g_game.input.MenuBack(0)) {
            if (screen->m_allMet) {
                screen->m_phase = zero;
                g_widgetMgr.m_rewardImage.Release();
            } else {
                screen->m_phase = zero;
            }
        }
        break;
    case PHASE_CHOOSING:
        if (g_game.input.MenuAccept(0)) {
            if (!screen->m_allMet)
                return;
            int pad = g_game.input.acceptPad;
            g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE_2;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
            g_frontEndShared.m_pad = pad;
        } else if (g_game.input.MenuBack(0)) {
            g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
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
            // "Continue" only when there is a film to see.
            int hints = HINT_BACK | HINT_CHANGE;
            if (AllGoalsMet())
                hints = HINT_BACK | HINT_CONTINUE | HINT_CHANGE;
            g_widgetMgr.m_prompts.SetPrompts(PromptMask(hints, 0), PADARROW_UP_DOWN);
            return;
        }
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_timer = g_feFadeDuration;
        if (!g_sfx.m_selectStarted) {
            g_sfx.m_selectStarted = true;
            if (g_sfx.m_inGame)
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
