// The detail screen (g_screenMgr+0xFF8): a < name > selector (the CB3HSelectComponent widget at g_widgetMgr+0x6EF0) that steps
// through tracks or crash events, and a list widget (+0x5B58) that is rebuilt for the shown entry. Also the opening of
// the extras menu's car viewer (CRewardsCarView).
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
#include "frontend/flowscreens.h"       // CRewardsCarView
#include "frontend/felobby.h"           // g_carousel
#include "game/raceobj.h"
#include "audio/sfxplayer.h"
#include "frontend/online/boardinput.h"                 // RawAt
#include "core/inobject.h"
#include "core/conv.h"
#include "frontend/trackselector.h"
#include "gamemodes/modec.h"
#include "core/textbank.h"

#define g_fe_559F8C IN_OBJECT(g_screenMgr, 0xbfc, char (*)[])  // 0x00559F8C

// The detail screen's two stored choices (+0x04 mode, +0x08 index into the list).
static inline int &DetailMode(CDetailView *s) { return ((int *)s)[1]; }
static inline int &DetailIndex(CDetailView *s) { return ((int *)s)[2]; }

// Sets the preview widget up for the id the list widget has selected (tracks, vehicles or nothing).
static __forceinline void PickSetup(int first)
{
    int lo, hi;
    switch (g_widgetMgr.m_hSelect.m_mode) {
    case 1:
    case 2: {
        int idx = g_widgetMgr.m_hSelect.m_index;
        lo = ((int *)g_widgetMgr.m_hSelect.m_vehicles)[idx * 2];
        hi = ((int *)g_widgetMgr.m_hSelect.m_vehicles)[idx * 2 + 1];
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

// FUNCTION: 0x00080730 OpenDetail
// Opens the detail screen for a choice: mode 0 = tracks, 1 and 2 = vehicles. Fills the list widget
// with the id picked in the list widget (tracks, vehicles or nothing) and shows its caption.
bool __stdcall OpenDetail(CDetailView *screen, int a, int b)
{
    SetCurrentScreen(screen);
    int style = 12;
    g_widgetMgr.m_background.Open(0);
    g_widgetMgr.m_promptBar.Refresh();
    g_widgetMgr.m_hSelect.Init(a, b, 0);
    DetailMode(screen) = a;
    DetailIndex(screen) = b;
    switch (a) {
    case 1:
        g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[0xA40 / 4]);
        break;
    case 2:
        g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[0xA74 / 4]);
        break;
    case 0:
        g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[0x3278 / 4]);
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
    switch (DetailMode(screen)) {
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
// for the screen's mode (+0x04), up/down move the list's highlight.
void CB3MyBurnoutRecordsPage::Update()
{
    if (g_feFade.m_phase != 5)
        return;
    CgsID id;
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
    switch (RawAt<int>(this, 4)) {
    case 2:
        g_widgetMgr.m_tabbedDisplay.Setup(2, (int)id, (int)(id >> 32), RawAt<int>(&g_widgetMgr.m_tabbedDisplay, 0x64), 0, 0);
        break;
    case 1:
        g_widgetMgr.m_tabbedDisplay.Setup(1, (int)id, (int)(id >> 32), RawAt<int>(&g_widgetMgr.m_tabbedDisplay, 0x64), 0, 0);
        break;
    case 0:
        g_widgetMgr.m_tabbedDisplay.Setup(0, (int)id, (int)(id >> 32), RawAt<int>(&g_widgetMgr.m_tabbedDisplay, 0x64), 0, 0);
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
static __forceinline void CreditsFillList()
{
    g_widgetMgr.m_carousel.PrepareCarSelect(0, 9, -1, 0, true, true, 0);
}

// The fields of CB3MyBurnoutRewardsCarPage that Show writes.
struct CExtrasCreditsState
{
    void *vptr;                         // +0x00
    int   m_pageBase;                   // +0x04 first entry of the shown page
    int   m_08, m_0C;
    bool  m_10;                         // +0x10
};

// The first entry of the lobby list's shown page: +0x24C in the in-race states, +0x248 (the count) otherwise.
static __forceinline int CreditsPageBase()
{
    if (g_carousel.m_234 == 4 && (g_carousel.m_state == 3 || g_carousel.m_state == 4))
        return RawAt<int>(&g_carousel, 0x24C);
    return RawAt<int>(&g_carousel, 0x248);
}

// ONLY-MATCHING: CVec4::operator= (0x116A0) must stay a call here.
#pragma inline_depth(0)
static __forceinline void CreditsCopyTint(CVec4 &dst, const CVec4 &src) { dst = src; }
#pragma inline_depth()

// The car the view shows.
static __forceinline void CreditsSetCar(CgsID car, int index)
{
    g_widgetMgr.m_carView.m_vehicle = car;
    g_widgetMgr.m_carView.m_colour = (char)index;
    g_widgetMgr.m_carView.m_shot = 0;
}

// FUNCTION: 0x00080BD0 ?Show@CRewardsCarView@@
// Opens the extras menu's car viewer (g_screenMgr+0x1078, 0x55A408; not the credits, as the name says):
// becomes the current screen, shows the title and the row of cars and puts the selected one on show.
bool CRewardsCarView::Show()
{
    CExtrasCreditsState *s = (CExtrasCreditsState *)this;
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
    g_feFade.m_phase = 2;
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
    g_widgetMgr.m_background.m_handle = 0;
    CreditsCopyTint(RawAt<CVec4>(&g_widgetMgr.m_background, 0x10), g_feFade.m_white);
    g_widgetMgr.m_background.FadeTo(-1.0f);
    g_widgetMgr.m_background.FadePatternTo(-1.0f);
    g_widgetMgr.m_prompts.Prepare(0x101, 0xF);
    g_widgetMgr.m_promptBar.Refresh();
    g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[0x1B3]);
    CreditsFillList();
    g_widgetMgr.m_carView.Prepare(false, true);     // 0xBFCB0: opens the showroom view
    g_widgetMgr.m_helpBar.Prepare();
    s->m_10 = true;
    s->m_pageBase = CreditsPageBase();
    int sel = g_carousel.m_selected;
    CgsID car = g_carousel.SlotCar(sel);
    if (car != 0)
        CreditsSetCar(car, g_carousel.SlotIndex(sel));
    else
        CreditsSetCar(0, 0);
    g_widgetMgr.m_carView.m_shotTime = 0.0f;
    s->m_08 = 0;
    s->m_0C = 0;
    return true;
}
