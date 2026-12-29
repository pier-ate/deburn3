// The screen of the records (CB3MyBurnoutRecordsPage), RACE RECORDS, CRASH RECORDS or TEAM CRUSH: a < name > selector
// (g_widgetMgr.m_hSelect) steps through the tracks or crash junctions, and a list (m_tabbedDisplay) shows the records of the
// chosen one. Also the opening of the REWARDS menu's garage (CB3MyBurnoutRewardsCarPage; the rest of it is in rewardscarpage.cpp).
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
inline float UnplacedConstants221(float r) { return r * krPopupWidth; }
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "frontend/flowscreens.h"       // CB3MyBurnoutRewardsCarPage
#include "frontend/carpictures.h"       // g_carousel
#include "frontend/feicons.h"           // FEICONKIND_CAR
#include "game/b3game.h"
#include "audio/sfxplayer.h"
#include "frontend/online/boardinput.h"                 // RawAt
#include "core/inobject.h"
#include "core/conv.h"
#include "frontend/trackselector.h"
#include "gamemodes/onlinemodeglobals.h"
#include "core/textbank.h"

// Fills the list of records (`list`: CB3TabbedDisplayComponent::LIST_) for the entry the selector is on (a track, a crash
// junction or nothing).
static __forceinline void PickSetup(int list)
{
    int idLow, idHigh;                  // the two halves of the track's or crash event's CgsID
    switch (g_widgetMgr.m_hSelect.m_mode) {
    case CB3RecordsSelectPage::KIND_CRASH:
    case CB3RecordsSelectPage::KIND_TEAM_CRUSH: {
        int index = g_widgetMgr.m_hSelect.m_index;
        idLow = ((int *)g_widgetMgr.m_hSelect.m_crashEvents)[index * 2];
        idHigh = ((int *)g_widgetMgr.m_hSelect.m_crashEvents)[index * 2 + 1];
        break;
    }
    default:
        idLow = 0;
        idHigh = 0;
        break;
    case CB3RecordsSelectPage::KIND_RACING: {
        int index = g_widgetMgr.m_hSelect.m_index;
        idLow = ((int *)g_widgetMgr.m_hSelect.m_tracks)[index * 2];
        idHigh = ((int *)g_widgetMgr.m_hSelect.m_tracks)[index * 2 + 1];
        break;
    }
    }
    g_widgetMgr.m_tabbedDisplay.Setup(list, idLow, idHigh, 0, 1, 0);
}

// FUNCTION: 0x00080730 ?OpenDetail@@YG_NPAVCB3MyBurnoutRecordsPage@@HH@Z
// Opens the screen: `kind` is CB3RecordsSelectPage::KIND_ (race records of the tracks, crash records or team crush of the
// crash junctions), `region` whose tracks or junctions are listed.
bool __stdcall OpenDetail(CB3MyBurnoutRecordsPage *screen, int kind, int region)
{
    SetCurrentScreen(screen);
    int arrows = PADARROW_LEFT_RIGHT;
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_DARK_MOVIE);
    g_widgetMgr.m_promptBar.Refresh();
    g_widgetMgr.m_hSelect.Init(kind, region, 0);
    screen->m_kind = kind;
    screen->m_region = region;
    switch (kind) {
    case CB3RecordsSelectPage::KIND_CRASH:
        g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_CRASH_RECORDS]);
        break;
    case CB3RecordsSelectPage::KIND_TEAM_CRUSH:
        g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_RANKING_TEAM_CRUSH]);
        break;
    case CB3RecordsSelectPage::KIND_RACING:
        g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_RACE_RECORDS]);
        arrows = PADARROW_ALL;
        break;
    }
    g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_CHANGE, arrows);
    // ONLY-MATCHING: the flag must be read from a copy of the widget. A copy of the class itself stays in the code
    // (too many members), one of its base with the rest as bytes does not.
    struct SWidgetCopy : CFeWidget
    {
        void UpdateFrame(int) {}
        void Release() {}
        char m_rest[sizeof(CB3TabbedDisplayComponent) - sizeof(CFeWidget)];
    };
    SWidgetCopy pick = *(SWidgetCopy *)&g_widgetMgr.m_tabbedDisplay;
    if (pick.m_active)
        g_widgetMgr.m_tabbedDisplay.Release();
    switch (screen->m_kind) {
    case CB3RecordsSelectPage::KIND_TEAM_CRUSH:
        PickSetup(CB3TabbedDisplayComponent::LIST_TEAM_RECORDS);
        return true;
    case CB3RecordsSelectPage::KIND_CRASH:
        PickSetup(CB3TabbedDisplayComponent::LIST_CRASH_RECORDS);
        return true;
    case CB3RecordsSelectPage::KIND_RACING:
        PickSetup(CB3TabbedDisplayComponent::LIST_TRACK_RECORDS);
        break;
    }
    return true;
}

// g_carousel (0x5560F0) is g_widgetMgr.m_carousel, the row of cars. Must not be a second extern name here.
#define g_carousel g_widgetMgr.m_carousel

// FUNCTION: 0x000809d0 ?Update@CB3MyBurnoutRecordsPage@@UAEXXZ
// Per-frame update while the screen is shown: back leaves, left/right step the selector and rebuild the list
// for the screen's kind, up/down move the list's highlight. Back has the fade and the sound of "accept", as on the pages of the
// REWARDS menu.
void CB3MyBurnoutRecordsPage::Update()
{
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return;
    CgsID id;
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
    if (g_game.input.MenuLeft(0)) {
        if (g_widgetMgr.m_tabbedDisplay.m_active)
            g_widgetMgr.m_tabbedDisplay.Release();
        if (--g_widgetMgr.m_hSelect.m_index < 0)
            g_widgetMgr.m_hSelect.m_index = g_widgetMgr.m_hSelect.m_count - 1;
        id = g_widgetMgr.m_hSelect.Refresh();
    } else if (g_game.input.MenuRight(0)) {
        if (g_widgetMgr.m_tabbedDisplay.m_active)
            g_widgetMgr.m_tabbedDisplay.Release();
        id = g_widgetMgr.m_hSelect.Next();
    } else {
        if (g_game.input.MenuUp(0)) {
            g_widgetMgr.m_tabbedDisplay.SelectPrev();
            return;
        }
        if (g_game.input.MenuDown(0))
            g_widgetMgr.m_tabbedDisplay.SelectNext();
        return;
    }
    switch (m_kind) {
    case CB3RecordsSelectPage::KIND_TEAM_CRUSH:
        g_widgetMgr.m_tabbedDisplay.Setup(CB3TabbedDisplayComponent::LIST_TEAM_RECORDS, (int)id, (int)(id >> 32), g_widgetMgr.m_tabbedDisplay.m_selected, 0, 0);
        break;
    case CB3RecordsSelectPage::KIND_CRASH:
        g_widgetMgr.m_tabbedDisplay.Setup(CB3TabbedDisplayComponent::LIST_CRASH_RECORDS, (int)id, (int)(id >> 32), g_widgetMgr.m_tabbedDisplay.m_selected, 0, 0);
        break;
    case CB3RecordsSelectPage::KIND_RACING:
        g_widgetMgr.m_tabbedDisplay.Setup(CB3TabbedDisplayComponent::LIST_TRACK_RECORDS, (int)id, (int)(id >> 32), g_widgetMgr.m_tabbedDisplay.m_selected, 0, 0);
        break;
    }
}

// FUNCTION: 0x00080BB0 ?Release@CB3MyBurnoutRecordsPage@@UAEXXZ
// Releases the list widget if it is still active.
void CB3MyBurnoutRecordsPage::Release()
{
    if (g_widgetMgr.m_tabbedDisplay.m_active)
        g_widgetMgr.m_tabbedDisplay.Release();
}

// Show must call PrepareCarSelect (0xBD5E0) through this helper: called directly, CIdList::CountOfClass (0x1574A0) below it
// takes its parameters in other registers.
static __forceinline void CarViewerFillList()
{
    g_widgetMgr.m_carousel.PrepareCarSelect(0, CB3CarSelectPage::CLASS_ALL, -1, 0, true, true, 0);
}

// The number of cars in the row: of the second list (+0x24C) while the row turns to it, else of the first (+0x248).
static __forceinline int CarViewerNumCars()
{
    if (g_carousel.m_kind == FEICONKIND_CAR && (g_carousel.m_state == CB3CarouselComponent::STATE_PAGE_FORWARD || g_carousel.m_state == CB3CarouselComponent::STATE_PAGE_BACK))
        return g_carousel.m_countB;
    return g_carousel.m_count;
}

// ONLY-MATCHING: CVec4::operator= (0x116A0) must stay a call here.
#pragma inline_depth(0)
static __forceinline void CarViewerCopyTint(CVec4 &dst, const CVec4 &src) { dst = src; }
#pragma inline_depth()

// The car the view shows.
static __forceinline void CarViewerSetCar(CgsID car, int colour)
{
    g_widgetMgr.m_carView.m_vehicle = car;
    g_widgetMgr.m_carView.m_colour = (char)colour;
    g_widgetMgr.m_carView.m_shot = 0;
}

// FUNCTION: 0x00080BD0 ?Show@CB3MyBurnoutRewardsCarPage@@
// Opens YOUR GARAGE (g_screenMgr+0x1078, 0x55A408):
// becomes the current screen, shows the title and the row of cars and puts the selected one on show.
bool CB3MyBurnoutRewardsCarPage::Show()
{
    CB3MyBurnoutRewardsCarPage *s = this;
    // SetCurrentScreen(this), written out: the backdrop's layer must be read in the middle of it.
    if (g_frontEndShared.m_screen == &g_screenMgr.m_loadingScreen) {
        g_frontEndShared.Reset();
        g_frontEndShared.m_loading = false;
    }
    g_frontEndShared.m_screen = this;
    int layer = g_widgetMgr.m_background.m_layer;
    int lowerLayer = layer + 1;
    int upperLayer = lowerLayer ? layer + 2 : layer + 2;        // ONLY-MATCHING: the equal arms
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = 0.0f;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_FADE_IN;
    // CB3BackgroundComponent::Open (0xB9620), mode 11, expanded.
    g_widgetMgr.m_background.m_loadingShown = g_frontEndShared.m_loading;
    g_widgetMgr.m_background.m_active = true;
    g_widgetMgr.m_background.m_0B = false;
    g_widgetMgr.m_background.m_style = CB3BackgroundComponent::STYLE_BARS;
    g_widgetMgr.m_background.m_fade = -1.0f;
    g_widgetMgr.m_background.m_fadeTime = -1.0f;
    g_widgetMgr.m_background.m_68 = false;
    g_frontEndShared.m_spritePool.m_layers[upperLayer].mode = 0x10;
    g_frontEndShared.m_spritePool.m_layers[lowerLayer].mode = 8;
    BLOCK_BORDER(b80bd0)        // ONLY-MATCHING: keeps the screen's stores above in front of the backdrop's
    g_widgetMgr.m_background.m_picture = 0;
    CarViewerCopyTint(g_widgetMgr.m_background.m_movieColour, g_frontEndShared.m_white);
    g_widgetMgr.m_background.FadeTo(-1.0f);
    g_widgetMgr.m_background.FadePatternTo(-1.0f);
    // The prompts, the title, the row of cars, the car itself.
    g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_CHANGE, PADARROW_ALL);
    g_widgetMgr.m_promptBar.Refresh();
    g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_YOUR_GARAGE]);
    CarViewerFillList();
    g_widgetMgr.m_carView.Prepare(false, true);     // 0xBFCB0: opens the showroom view
    g_widgetMgr.m_helpBar.Prepare();
    s->m_showHowEarned = true;
    s->m_numCars = CarViewerNumCars();
    int sel = g_carousel.m_pos;
    CgsID car = g_carousel.SlotCar(sel);
    if (car != 0)
        CarViewerSetCar(car, g_carousel.SlotColour(sel));
    else
        CarViewerSetCar(0, 0);
    g_widgetMgr.m_carView.m_shotTime = 0.0f;
    s->m_08 = 0;
    s->m_0C = 0;
    return true;
}
