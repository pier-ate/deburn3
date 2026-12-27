// A screen of the driver details that shows one of three collections as a row of pictures with a text
// (CB3MyBurnoutRewardsHeadlinesPage, g_screenMgr+0x1090). m_mode (+4) says which. g_carousel is that row, not a lobby.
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
#include "frontend/felobby.h"
#include "core/textbank.h"
#include "core/conv.h"
#include "frontend/carousel.h"
#include "frontend/fecommon.h"
#include "audio/sfxplayer.h"
#include "game/raceobj.h"

// This screen's member at +4 (the class has only m_data there).
static inline int &Mode(CB3MyBurnoutRewardsHeadlinesPage *s) { return *(int *)((char *)s + 4); }

// 0xD6160 / 0xD61E0 (rewardimage.cpp): the text for entry `index` in `mode`, when it is won / not won yet.
const unsigned short *ModeTextOn(int index, int mode);
const unsigned short * __stdcall ModeTextOff(int index, int mode, CB3RewardImageComponent *widget);

// FUNCTION: 0x00081090
// Becomes the current screen and shows the first entry of the collection `mode`.
bool CB3MyBurnoutRewardsHeadlinesPage::Show(int mode)
{
    CONV_STACK_THIS();      // ONLY-MATCHING, both
    CONV_STACK(mode);
    if (g_feFade.m_screen == &g_screenMgr.m_loadingScreen) {
        g_feFade.Reset();
        g_feFade.m_loading = false;
    }
    g_feFade.m_screen = this;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 2;
    SetCollection(mode);
    g_widgetMgr.m_background.Open(0);
    g_widgetMgr.m_prompts.Prepare(0x103, 3);
    g_widgetMgr.m_promptBar.Refresh();
    g_widgetMgr.m_helpBar.Prepare();
    g_widgetMgr.m_carousel.Prepare(0, 1, Mode(this), 1);
    ShowEntry(0);
    return true;
}

// FUNCTION: 0x00081140 ?Update@CB3MyBurnoutRewardsHeadlinesPage@@UAEXXZ
// Per-frame update (phase 5 only): back leaves, up/down step the row by one entry.
void CB3MyBurnoutRewardsHeadlinesPage::Update()
{
    if (g_feFade.m_phase != 5)
        return;
    if (g_game.input.MenuBack(0)) {
        g_feFade.m_result = 3;
        g_feFade.m_phase = 3;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        if (!g_sfx.m_started) {
            g_sfx.m_started = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
        }
        return;
    }
    if (g_game.input.MenuUp(0)) {
        if (g_carousel.m_state == 0 && g_carousel.m_selected > 0) {
            g_sfx.PlayVertical();
            int index = g_carousel.m_selected - 1;
            ((CB3CarouselComponent *)&g_carousel)->BeginStepBack();
            g_widgetMgr.m_rewardImage.Release();
            ShowEntry(index);
        }
    } else if (g_game.input.MenuDown(0)) {
        if (((CB3CarouselComponent *)&g_carousel)->CanStepForward()) {
            g_sfx.PlayVertical();
            int index = g_carousel.m_selected + 1;
            ((CB3CarouselComponent *)&g_carousel)->BeginStepForward();
            g_widgetMgr.m_rewardImage.Release();
            ShowEntry(index);
        }
    }
}

// FUNCTION: 0x00081290
// Slot 1: clears the word at g_widgetMgr+0x5D38 (inside m_rewardImage, 0x18 past its start).
void CB3MyBurnoutRewardsHeadlinesPage::Release()
{
    *(int *)((char *)&g_widgetMgr + 0x5D38) = 0;
}

// FUNCTION: 0x000812a0
// Sets the collection and its title.
void CB3MyBurnoutRewardsHeadlinesPage::SetCollection(int mode)
{
    Mode(this) = mode;
    switch (mode) {
    case 2:
        g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[1753]);    // +0x1B64
        break;
    case 1:
        g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[1752]);    // +0x1B60
        break;
    case 0:
        g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[1751]);    // +0x1B5C
        break;
    }
}

// FUNCTION: 0x00081320
// Shows the picture and the text of entry `index`; both depend on the entry's flag (probably: already won).
void CB3MyBurnoutRewardsHeadlinesPage::ShowEntry(int index)
{
    unsigned char flag;
    if (g_carousel.m_234 == 4 && (g_carousel.m_state == 3 || g_carousel.m_state == 4))
        flag = g_carousel.m_entries[index + 20].flag;
    else
        flag = g_carousel.m_entries[index].flag;
    const unsigned short *text;
    if (flag) {
        g_widgetMgr.m_rewardImage.ShowReward(0, index, 0, Mode(this));
        text = ModeTextOn(index, Mode(this));
    } else {
        g_widgetMgr.m_rewardImage.ShowReward(0, index, 1, Mode(this));
        text = ModeTextOff(index, Mode(this), &g_widgetMgr.m_rewardImage);
    }
    g_widgetMgr.m_helpBar.SetText(text, 1, 0, krPopupTop);
}
