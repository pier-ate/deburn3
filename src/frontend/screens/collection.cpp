// A screen of the REWARDS menu that shows one of three collections as a row of pictures with a text
// (CB3MyBurnoutRewardsHeadlinesPage, g_screenMgr+0x1090): the signature takedowns, the postcards of the special events or the
// crash headlines; m_collection (FEICONKIND_) says which. g_carousel is the row.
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

// The file's own constants, in the game's order: none.

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants223(float r) { return r * krPopupWidth; }
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/carpictures.h"
#include "core/textbank.h"
#include "core/conv.h"
#include "frontend/carousel.h"
#include "frontend/fecommon.h"
#include "audio/sfxplayer.h"
#include "game/b3game.h"

// 0xD6160 / 0xD61E0 (rewardimage.cpp): the text for entry `index` in `mode`, when it is won / not won yet.
const unsigned short *RewardTextWon(int index, int mode);
const unsigned short * __stdcall RewardTextNotWon(int index, int mode, CB3RewardImageComponent *widget);

// FUNCTION: 0x00081090
// Becomes the current screen and shows the first entry of the collection `mode`.
bool CB3MyBurnoutRewardsHeadlinesPage::Show(int mode)
{
    CONV_STACK_THIS();      // ONLY-MATCHING, both
    CONV_STACK(mode);
    if (g_frontEndShared.m_screen == &g_screenMgr.m_loadingScreen) {
        g_frontEndShared.Reset();
        g_frontEndShared.m_loading = false;
    }
    g_frontEndShared.m_screen = this;
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = 0.0f;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_FADE_IN;
    SetCollection(mode);
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_DARK_MOVIE);
    g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_CANCEL | HINT_CHANGE, PADARROW_UP_DOWN);
    g_widgetMgr.m_promptBar.Refresh();
    g_widgetMgr.m_helpBar.Prepare();
    g_widgetMgr.m_carousel.Prepare(0, 1, m_collection, 1);
    ShowEntry(0);
    return true;
}

// FUNCTION: 0x00081140 ?Update@CB3MyBurnoutRewardsHeadlinesPage@@UAEXXZ
// Per-frame update: back leaves, up/down step the row by one entry.
void CB3MyBurnoutRewardsHeadlinesPage::Update()
{
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return;
    if (g_game.input.MenuBack(0)) {
        g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_timer = g_feFadeDuration;
        if (!g_sfx.m_selectStarted) {
            g_sfx.m_selectStarted = true;
            if (g_sfx.m_inGame)
                g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, false, 0.0f);
        }
        return;
    }
    if (g_game.input.MenuUp(0)) {
        if (g_carousel.m_state == CB3CarouselComponent::STATE_IDLE && g_carousel.m_pos > 0) {
            g_sfx.PlayVertical();
            int index = g_carousel.m_pos - 1;
            g_carousel.BeginStepBack();
            g_widgetMgr.m_rewardImage.Release();
            ShowEntry(index);
        }
    } else if (g_game.input.MenuDown(0)) {
        if (g_carousel.CanStepForward()) {
            g_sfx.PlayVertical();
            int index = g_carousel.m_pos + 1;
            g_carousel.BeginStepForward();
            g_widgetMgr.m_rewardImage.Release();
            ShowEntry(index);
        }
    }
}

// FUNCTION: 0x00081290
// Slot 1: the reward image must build its texts again.
void CB3MyBurnoutRewardsHeadlinesPage::Release()
{
    g_widgetMgr.m_rewardImage.m_milestoneTexts[0] = 0;
}

// FUNCTION: 0x000812a0
// Sets the collection (FEICONKIND_) and its title.
void CB3MyBurnoutRewardsHeadlinesPage::SetCollection(int mode)
{
    m_collection = mode;
    switch (mode) {
    case FEICONKIND_SIGNATURE:
        g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_SIGNATURE_TAKEDOWNS]);    // +0x1B64
        break;
    case FEICONKIND_POSTCARD:
        g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_SPECIAL_EVENT_POSTCARD]);    // +0x1B60
        break;
    case FEICONKIND_HEADLINE:
        g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_NEW_CRASH_HEADLINE]);    // +0x1B5C
        break;
    }
}

// FUNCTION: 0x00081320
// Shows the picture and the text of entry `index`; both depend on whether it is won already.
void CB3MyBurnoutRewardsHeadlinesPage::ShowEntry(int index)
{
    // Cars have a second list while the class changes.
    unsigned char unlocked;
    if (g_carousel.m_kind == FEICONKIND_CAR &&
        (g_carousel.m_state == CB3CarouselComponent::STATE_PAGE_FORWARD || g_carousel.m_state == CB3CarouselComponent::STATE_PAGE_BACK))
        unlocked = g_carousel.m_entriesB[index].unlocked;
    else
        unlocked = g_carousel.m_entriesA[index].unlocked;
    const unsigned short *text;
    if (unlocked) {
        g_widgetMgr.m_rewardImage.ShowReward(0, index, 0, m_collection);
        text = RewardTextWon(index, m_collection);
    } else {
        g_widgetMgr.m_rewardImage.ShowReward(0, index, 1, m_collection);
        text = RewardTextNotWon(index, m_collection, &g_widgetMgr.m_rewardImage);
    }
    g_widgetMgr.m_helpBar.SetText(text, 1, 0, krPopupTop);
}
