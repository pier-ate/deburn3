// The screen of the records (CB3MyBurnoutRecordsPage), RACE RECORDS, CRASH RECORDS or TEAM CRUSH: a < name > selector
// (g_widgetMgr.m_hSelect) steps through the tracks or crash junctions, and a list (m_tabbedDisplay) shows the records of the
// chosen one. Also the opening of the REWARDS menu's car viewer (CB3MyBurnoutRewardsCarPage).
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
#include "game/b3game.h"
#include "audio/sfxplayer.h"
#include "frontend/online/boardinput.h"                 // RawAt
#include "core/inobject.h"
#include "core/conv.h"
#include "frontend/trackselector.h"
#include "gamemodes/modec.h"
#include "core/textbank.h"

// Fills the list of records for the entry the selector is on (a track, a crash junction or nothing).
static __forceinline void PickSetup(int first)
{
    int lo, hi;
    switch (g_widgetMgr.m_hSelect.m_mode) {
    case 1:
    case 2: {
        int idx = g_widgetMgr.m_hSelect.m_index;
        lo = ((int *)g_widgetMgr.m_hSelect.m_crashEvents)[idx * 2];
        hi = ((int *)g_widgetMgr.m_hSelect.m_crashEvents)[idx * 2 + 1];
        break;
    }
    default:
        lo = 0;
        hi = 0;
        break;
    case 0: {
        int idx = g_widgetMgr.m_hSelect.m_index;
        lo = ((int *)g_widgetMgr.m_hSelect.m_tracks)[idx * 2];
        hi = ((int *)g_widgetMgr.m_hSelect.m_tracks)[idx * 2 + 1];
        break;
    }
    }
    g_widgetMgr.m_tabbedDisplay.Setup(first, lo, hi, 0, 1, 0);
}

// FUNCTION: 0x00080730 ?OpenDetail@@YG_NPAVCB3MyBurnoutRecordsPage@@HH@Z
// Opens the screen: `a` 0 = race records (tracks), 1 = crash records, 2 = team crush (both crash junctions, which the code
// calls vehicles), `b` = the entry to start on.
bool __stdcall OpenDetail(CB3MyBurnoutRecordsPage *screen, int a, int b)
{
    SetCurrentScreen(screen);
    int style = 12;
    g_widgetMgr.m_background.Open(0);
    g_widgetMgr.m_promptBar.Refresh();
    g_widgetMgr.m_hSelect.Init(a, b, 0);
    screen->m_kind = a;
    screen->m_index = b;
    switch (a) {
    case 1:
        g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[TEXT_CRASH_RECORDS]);
        break;
    case 2:
        g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[TEXT_RANKING_TEAM_CRUSH]);
        break;
    case 0:
        g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[TEXT_RACE_RECORDS]);
        style = 15;
        break;
    }
    g_widgetMgr.m_prompts.Prepare(0x101, style);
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
    case 2:
        PickSetup(2);
        return true;
    case 1:
        PickSetup(1);
        return true;
    case 0:
        PickSetup(0);
        break;
    }
    return true;
}

// g_carousel (0x5560F0) is g_widgetMgr.m_carousel, the row of cars. Must not be a second extern name here.
#define g_carousel (*(CCarouselView *)&g_widgetMgr.m_carousel)

// FUNCTION: 0x000809d0 ?Update@CB3MyBurnoutRecordsPage@@UAEXXZ
// Per-frame update (phase 5 only): back leaves, left/right step the selector and rebuild the list
// for the screen's kind, up/down move the list's highlight.
void CB3MyBurnoutRecordsPage::Update()
{
    if (g_feFade.m_phase != CFeFade::PHASE_SHOWN)
        return;
    CgsID id;
    if (g_game.input.MenuBack(0)) {
        g_feFade.m_result = 3;
        g_feFade.m_phase = CFeFade::PHASE_FORWARD;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        if (!g_sfx.m_started) {
            g_sfx.m_started = true;
            if (g_sfx.m_enabled)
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
    case 2:
        g_widgetMgr.m_tabbedDisplay.Setup(2, (int)id, (int)(id >> 32), g_widgetMgr.m_tabbedDisplay.m_selected, 0, 0);
        break;
    case 1:
        g_widgetMgr.m_tabbedDisplay.Setup(1, (int)id, (int)(id >> 32), g_widgetMgr.m_tabbedDisplay.m_selected, 0, 0);
        break;
    case 0:
        g_widgetMgr.m_tabbedDisplay.Setup(0, (int)id, (int)(id >> 32), g_widgetMgr.m_tabbedDisplay.m_selected, 0, 0);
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
    g_widgetMgr.m_carousel.PrepareCarSelect(0, 9, -1, 0, true, true, 0);
}

// The number of cars in the row: of the second list (+0x24C) while the row turns to it, else of the first (+0x248).
static __forceinline int CarViewerNumCars()
{
    if (g_carousel.m_kind == 4 && (g_carousel.m_state == 3 || g_carousel.m_state == 4))
        return g_carousel.m_countB;
    return g_carousel.m_count;
}

// ONLY-MATCHING: CVec4::operator= (0x116A0) must stay a call here.
#pragma inline_depth(0)
static __forceinline void CarViewerCopyTint(CVec4 &dst, const CVec4 &src) { dst = src; }
#pragma inline_depth()

// The car the view shows.
static __forceinline void CarViewerSetCar(CgsID car, int index)
{
    g_widgetMgr.m_carView.m_vehicle = car;
    g_widgetMgr.m_carView.m_colour = (char)index;
    g_widgetMgr.m_carView.m_shot = 0;
}

// FUNCTION: 0x00080BD0 ?Show@CB3MyBurnoutRewardsCarPage@@
// Opens the car viewer YOUR GARAGE (g_screenMgr+0x1078, 0x55A408; not the credits, as the helpers' names say):
// becomes the current screen, shows the title and the row of cars and puts the selected one on show.
bool CB3MyBurnoutRewardsCarPage::Show()
{
    CB3MyBurnoutRewardsCarPage *s = this;
    // SetCurrentScreen(this), written out: the backdrop's layer must be read in the middle of it.
    if (g_feFade.m_screen == &g_screenMgr.m_loadingScreen) {
        g_feFade.Reset();
        g_feFade.m_loading = false;
    }
    g_feFade.m_screen = this;
    int layer = g_widgetMgr.m_background.m_layer;
    int lo = layer + 1;
    int hi = lo ? layer + 2 : layer + 2;        // ONLY-MATCHING: the equal arms
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = CFeFade::PHASE_FADE_IN;
    // CB3BackgroundComponent::Open (0xB9620), mode 11, expanded.
    g_widgetMgr.m_background.m_loadingShown = g_feFade.m_loading;
    g_widgetMgr.m_background.m_active = true;
    g_widgetMgr.m_background.m_0B = false;
    g_widgetMgr.m_background.m_style = 0xB;
    g_widgetMgr.m_background.m_fade = -1.0f;
    g_widgetMgr.m_background.m_fadeTime = -1.0f;
    g_widgetMgr.m_background.m_68 = false;
    g_feFade.m_texDict.m_layers[hi].mode = 0x10;
    g_feFade.m_texDict.m_layers[lo].mode = 8;
    BLOCK_BORDER(b80bd0)        // ONLY-MATCHING: keeps the screen's stores above in front of the backdrop's
    g_widgetMgr.m_background.m_picture = 0;
    CarViewerCopyTint(g_widgetMgr.m_background.m_movieColour, g_feFade.m_white);
    g_widgetMgr.m_background.FadeTo(-1.0f);
    g_widgetMgr.m_background.FadePatternTo(-1.0f);
    g_widgetMgr.m_prompts.Prepare(0x101, 0xF);
    g_widgetMgr.m_promptBar.Refresh();
    g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[TEXT_YOUR_GARAGE]);
    CarViewerFillList();
    g_widgetMgr.m_carView.Prepare(false, true);     // 0xBFCB0: opens the showroom view
    g_widgetMgr.m_helpBar.Prepare();
    s->m_showName = true;
    s->m_numCars = CarViewerNumCars();
    int sel = g_carousel.m_selected;
    CgsID car = g_carousel.SlotCar(sel);
    if (car != 0)
        CarViewerSetCar(car, g_carousel.SlotIndex(sel));
    else
        CarViewerSetCar(0, 0);
    g_widgetMgr.m_carView.m_shotTime = 0.0f;
    s->m_08 = 0;
    s->m_0C = 0;
    return true;
}
