// The REWARDS menu's garage, all cars in a row, g_carousel (CB3MyBurnoutRewardsCarPage). Not the developers' car viewer, which is
// app/carviewer.cpp.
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
inline float UnplacedConstants222(float r) { return r * krPopupWidth; }
#include "core/inobject.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/carpictures.h"
#include "frontend/helpbar.h"
#include "camera/cartables.h"
#include "core/textbank.h"
#include "core/conv.h"
#include "frontend/carousel.h"
#include "frontend/carview.h"
#include "frontend/fecommon.h"
#include "frontend/fescreen.h"
#include "audio/sfxplayer.h"
#include "game/b3game.h"

extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_singleHelp IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C


// FUNCTION: 0x00080de0
// The per-frame update: back leaves, the pad moves the selection (step / page) and the
// selected car, when it is unlocked, is shown in the showroom view.
void CB3MyBurnoutRewardsCarPage::Update()
{
    if (g_feFade.m_phase != CFeFade::PHASE_SHOWN)
        return;
    if (g_game.input.MenuBack(0)) {
        g_feFade.m_result = CFeFade::RESULT_BACK;
        g_feFade.m_phase = CFeFade::PHASE_FORWARD;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        PlayFeStartSound();
        return;
    }
    if (m_numCars <= 0)
        return;
    ShowHowEarned();
    // Up and down go to the next car, left and right to the next class of cars.
    int sel = -1;
    if (g_game.input.MenuUp(0) && g_carousel.m_state == CB3CarouselComponent::STATE_IDLE && g_carousel.m_selected > 0) {
        ((CB3CarouselComponent *)&g_carousel)->BeginStepBack();
        sel = g_carousel.m_selected;
        g_sfx.PlayVertical();
    }
    if (g_game.input.MenuDown(0) && ((CB3CarouselComponent *)&g_carousel)->CanStepForward()) {
        ((CB3CarouselComponent *)&g_carousel)->BeginStepForward();
        sel = g_carousel.m_selected;
        g_sfx.PlayVertical();
    }
    if (g_game.input.MenuLeft(0) && ((CB3CarouselComponent *)&g_carousel)->CanPageBack()) {
        ((CB3CarouselComponent *)&g_carousel)->BeginPageBack();
        sel = g_carousel.m_selected;
        g_sfx.PlayVertical();
    }
    if (g_game.input.MenuRight(0) && ((CB3CarouselComponent *)&g_carousel)->CanPageForward()) {
        ((CB3CarouselComponent *)&g_carousel)->BeginPageForward();
        sel = g_carousel.m_selected;
        g_sfx.PlayVertical();
    }
    if (sel < 0)
        return;
    unsigned __int64 car = g_carousel.SlotCar(sel);
    if (car != 0 && ((CB3CarouselComponent *)&g_carousel)->IsUnlocked(sel))
        g_widgetMgr.m_carView.SetSelection(car, g_carousel.SlotColour(sel));
    else
        g_widgetMgr.m_carView.SetSelection(0, 0);
}

// FUNCTION: 0x00080ff0
// While the row stands still, the help text says how the selected car is earned ("AWARDED AT START OF COMPACT SERIES"; once
// per change).
void CB3MyBurnoutRewardsCarPage::ShowHowEarned()
{
    if (g_carousel.m_state != CB3CarouselComponent::STATE_IDLE) {
        m_showHowEarned = true;
        return;
    }
    if (m_showHowEarned) {
        g_widgetMgr.m_helpBar.Release();
        int car = FindCarIndex(g_carousel.SlotCar(g_carousel.m_selected));
        int textId = car > -1 ? g_carEarnedTextIds[car] : TEXT_UNKNOWN_TRACK_CAPITALS;
        g_singleHelp.text = g_textBank->strings[textId];
        g_singleHelp.list.pos = 0;
        g_singleHelp.list.count = 1;
        g_widgetMgr.m_helpBar.SetHelp(&g_singleHelp, krPopupTop, &g_singleHelp.list, 0);
        m_showHowEarned = false;
    }
}
