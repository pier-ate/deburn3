// The car select screen (class CB3CarSelectPage): a carousel of the cars of one class or of all, the car on its stage and
// its stats.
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
inline float UnplacedConstants190(float r) { return r * krPopupWidth; }
#include "core/inobject.h"
#include "cg1/wstring.h"
#include "core/textbank.h"
#include "frontend/widgetmgr.h"
#include "frontend/carousel.h"           // FeLobbyPageTextId (0xBCEF0)
#include "frontend/carpictures.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/helpbar.h"
#include "camera/cartables.h"
#include "game/b3game.h"
#include "core/conv.h"
#include "audio/sfxplayer.h"

// A UTF-16 argument for WStrFormat: a short inline buffer and an optional string that replaces it.
struct SWStrArg
{
    UTF16        buf[30];
    const UTF16 *text;
};

// g_carousel 0x5560F0 is g_widgetMgr.m_carousel (0x54FF30 + 0x61C0), the carousel, under another type. It must be reached
// through the widget manager here.
#define g_carousel (*(CCarouselView *)&g_widgetMgr.m_carousel)

#define g_gameMode IN_OBJECT(g_eventRequest, 0x4, int *)  // 0x00463AF4
#define g_twoPlayerMode IN_OBJECT(g_eventRequest, 0xc, int *)  // 0x00463AFC
extern class CEventRequest g_eventRequest;  // 0x00463AF0
#define g_playerNames IN_OBJECT(g_game, 0x28934, UTF16 (*)[][18])  // 0x004CFAD4 (g_game+0x28934), 0x24 bytes per player
void FormatOneString(UTF16 *dst, const UTF16 *fmt, const UTF16 *const *arg);   // 0x72290 (below)
// Update 0x71AF0 and OpenCarShow 0x717B0 must make their calls through these helpers: called directly, functions
// further down take their parameters in other registers. The id must come in by const reference.
static __forceinline int CarShowIndexInClass(const CgsID &id)
{
    return FeVehicleIndexInClass(id, false);
}
// The same for the car of a carousel slot; the SlotCar call must stand in here.
static __forceinline int CarShowSlotIndexInClass(int slot)
{
    return FeVehicleIndexInClass(g_carousel.SlotCar(slot), false);
}
static __forceinline void CarShowFillList(int cls, int mode, int sel, int n, bool f264, bool f265, int extra)
{
    g_widgetMgr.m_carousel.PrepareCarSelect(cls, mode, sel, n, f264, f265, extra);
}
static __forceinline void CarShowPageForward() { g_widgetMgr.m_carousel.BeginPageForward(); }
static __forceinline void CarShowPageBack() { g_widgetMgr.m_carousel.BeginPageBack(); }

#include "frontend/carstatbars.h"

#include "frontend/flowscreens.h"
#include "assets/idlist.h"
#include "frontend/feheap.h"
#include "audio/soundmgr.h"             // g_soundMgr.m_musicMode 0x00411BE4 (set to 4 when a car screen opens)
void __fastcall FeSetScreenHeader(int mode, CgsID id);

// The same for FeSetScreenHeader 0x71F30.
static __forceinline void CallSetScreenHeader(int mode, CgsID id)
{
    FeSetScreenHeader(mode, id);
}

// The backdrop colour copy: CVec4::operator= (0x116A0) must be called, not inlined, and from this helper, not from
// OpenCarShow itself.
#pragma inline_depth(0)
static inline void CarShowCopyVec4(CVec4 &dst, const CVec4 &src) { dst = src; }
#pragma inline_depth()

// The number of entries in the carousel's page.
static __forceinline int CarShowNumCars()
{
    if (g_carousel.m_kind == 4 && (g_carousel.m_state == 3 || g_carousel.m_state == 4))
        return g_widgetMgr.m_carousel.m_countB;                    // 0x55633C
    return g_widgetMgr.m_carousel.m_count;                         // 0x556338
}

// The car the view shows (0 = none) and its colour (`slot`).
static __forceinline void CarShowSetCar(CgsID id, int slot)
{
    g_widgetMgr.m_carView.m_vehicle = id;
    g_widgetMgr.m_carView.m_colour = (char)slot;
    g_widgetMgr.m_carView.m_shot = 0;
}

// FUNCTION: 0x000717b0 OpenCarShow
// Opens the car select screen (g_screenMgr+0x2B8): becomes the current screen, sets up the backdrop fader, the
// header, the carousel (CB3CarouselComponent::PrepareCarSelect) and the car stats. With `owner` only that car is shown;
// otherwise `shade` is the class to choose from (9 = all; it then starts at `car`).
// Prepare must be called in each arm. The result is not used by any caller.
bool __stdcall OpenCarShow(CB3CarSelectPage *s, int shade, CgsID owner, bool isTeam, bool flag, bool one,
                           CgsID car, int colour)
{
    SetCurrentScreen(s);
    s->m_class = shade;
    s->m_onlyCar = owner;
    int helpMode = 0;
    s->m_helpStale = true;
    s->m_canGoBack = one;
    CallSetScreenHeader(shade, owner);
    CB3BackgroundComponent &fader = g_widgetMgr.m_background;
    int lo = g_widgetMgr.m_background.m_layer + 1;
    int hi = g_widgetMgr.m_background.m_layer + 2;
    fader.m_loadingShown = g_feFade.m_loading;
    fader.m_active = true;
    fader.m_0B = false;
    fader.m_style = 0xB;
    fader.m_fade = -1.0f;               // must be stored before m_fadeTime
    fader.m_fadeTime = -1.0f;
    fader.m_68 = false;
    g_feFade.m_texDict.m_layers[hi].mode = 0x10;
    g_feFade.m_texDict.m_layers[lo].mode = 8;
    g_widgetMgr.m_background.m_picture = 0;
    CarShowCopyVec4(g_widgetMgr.m_background.m_movieColour, g_feFade.m_white);
    g_widgetMgr.m_background.FadeTo(-1.0f);
    g_widgetMgr.m_background.FadePatternTo(-1.0f);
    g_widgetMgr.m_promptBar.Refresh();
    g_widgetMgr.m_helpBar.Prepare();
    if (s->m_onlyCar != 0) {
        s->m_shownClass = s->m_class = GetVehicleClass(s->m_onlyCar);
        s->m_shownIndex = CarShowIndexInClass(s->m_onlyCar);
        CarShowFillList(s->m_shownClass, s->m_class, s->m_shownIndex, s->m_shownIndex, isTeam, flag, colour);
        g_widgetMgr.m_carView.Prepare(false, false);
    } else if (s->m_class != CB3CarSelectPage::CLASS_ALL) {
        helpMode = 3;
        if (s->m_shownClass != s->m_class) {
            s->m_shownClass = s->m_class;
            s->m_shownIndex = 0;
        }
        CarShowFillList(s->m_shownClass, s->m_class, -1, s->m_shownIndex, isTeam, flag, colour);
        g_widgetMgr.m_carView.Prepare(false, true);
    } else {
        helpMode = 0xF;
        if (car != 0) {
            s->m_shownClass = GetVehicleClass(car);
            s->m_shownIndex = CarShowIndexInClass(car);
        }
        CarShowFillList(s->m_shownClass, CB3CarSelectPage::CLASS_ALL, -1, s->m_shownIndex, isTeam, flag, colour);
        g_widgetMgr.m_carView.Prepare(false, true);
    }
    g_widgetMgr.m_carStats.Open(s->m_onlyCar != 0);
    s->m_numCars = CarShowNumCars();
    int sel = g_carousel.m_selected;
    CgsID slotCar = g_carousel.SlotCar(sel);
    if (slotCar != 0) {
        CarShowSetCar(slotCar, g_carousel.SlotIndex(sel));
    } else {
        CarShowSetCar(0, 0);
    }
    g_widgetMgr.m_carView.m_shotTime = 0.0f;
    s->m_car = 0;
    s->m_colour = 0;
    if (s->m_canGoBack)
        s->m_prompts = 0x4000001;
    else
        s->m_prompts = 0x4000000;
    if (s->m_onlyCar != 0)
        s->m_prompts |= 0x10;
    else
        s->m_prompts |= 4;
    if (shade == CB3CarSelectPage::CLASS_ALL || owner == 0)
        s->m_prompts |= 0x100;
    g_widgetMgr.m_prompts.Prepare(PromptMask(s->m_prompts, 0), helpMode);
    if (g_soundMgr.m_musicMode != 4)
        g_soundMgr.m_musicMode = 4;
    return true;
}

// FUNCTION: 0x00071af0 ?Update@CB3CarSelectPage@@UAEXXZ
// The screen's per-frame step: back leaves (remembering the class and car), accept picks the selected car, up/down go to
// the next car, left/right to the next class, X changes the car's colour.
void CB3CarSelectPage::Update()
{
    CONV_ALIGN_NEED();
    int player = 0;
    if (g_feFade.m_phase != CFeFade::PHASE_SHOWN)
        return;
    if (!g_game.input.ActivePadsConnected())
        return;
    if (m_player != 0)
        player = -1;
    if (m_canGoBack && g_game.input.MenuBack((char)player)) {
        if (g_widgetMgr.m_carousel.IsUnlocked(g_carousel.m_selected)) {
            m_shownClass = g_widgetMgr.m_carousel.m_page;
            m_shownIndex = CarShowSlotIndexInClass(g_carousel.m_selected);
        }
        g_feFade.m_result = 3;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = CFeFade::PHASE_BACK;
        if (!g_sfx.m_backStarted) {
            bool enabled = g_sfx.m_enabled;
            g_sfx.m_backStarted = true;
            if (enabled)
                g_sfx.Play(g_sfx.m_gameBank, SOUND_BACK, 0.2f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_frontEndBank, SOUND_BACK, 0.2f, 1.0f, false, 0.0f);
        }
        return;
    }
    if (m_numCars <= 0)                 // no cars: only back works
        return;
    {
        RefreshPrompts();
        if (g_game.input.MenuAccept((char)m_player)) {
            m_car = g_carousel.SlotCar(g_carousel.m_selected);
            m_colour = g_carousel.SlotIndex(g_carousel.m_selected);
            if (m_car != 0) {
                int sel = g_carousel.m_selected;
                if (m_onlyCar != 0 || g_widgetMgr.m_carousel.IsUnlocked(sel)) {
                    if (g_widgetMgr.m_carousel.IsUnlocked(sel)) {
                        m_shownClass = g_widgetMgr.m_carousel.m_page;
                        m_shownIndex = CarShowSlotIndexInClass(g_carousel.m_selected);
                    }
                    g_feFade.m_result = 0;
                    g_feFade.m_startFlag = false;
                    g_feFade.m_timer = g_feFadeDuration;
                    g_feFade.m_phase = CFeFade::PHASE_FORWARD;
                    g_feFade.m_pad = g_game.input.acceptPad;
                    if (!g_sfx.m_started) {
                        bool enabled = g_sfx.m_enabled;
                        g_sfx.m_started = true;
                        if (enabled)
                            g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, true, 0.0f);
                        else
                            g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, false, 0.0f);
                    }
                    return;
                }
            }
        }
    }
    int moved = -1;
    if (g_game.input.MenuUp((char)m_player) && g_widgetMgr.m_carousel.CanStepBack()) {
        g_widgetMgr.m_carousel.BeginStepBack();
        moved = g_carousel.m_selected;
        g_sfx.PlayVertical();
    }
    if (g_game.input.MenuDown((char)m_player) && g_widgetMgr.m_carousel.CanStepForward()) {
        g_widgetMgr.m_carousel.BeginStepForward();
        moved = g_carousel.m_selected;
        g_sfx.PlayVertical();
    }
    if (g_game.input.MenuLeft((char)m_player) && g_widgetMgr.m_carousel.CanPageBack()) {
        CarShowPageBack();
        moved = g_carousel.m_selected;
        g_sfx.PlayVertical();
    }
    if (g_game.input.MenuRight((char)m_player) && g_widgetMgr.m_carousel.CanPageForward()) {
        CarShowPageForward();
        moved = g_carousel.m_selected;
        g_sfx.PlayVertical();
    }
    if (g_game.input.MenuPressedX((char)m_player) && CarouselCarHasColours()) {
        int sel = g_carousel.m_selected;
        g_carousel.NextColour();
        g_widgetMgr.m_carView.SetCarColour(g_carousel.SlotIndex(sel));
        g_sfx.PlayPaint();
    }
    if (moved >= 0) {
        unsigned __int64 car = g_carousel.SlotCar(moved);
        if (car != 0 && g_widgetMgr.m_carousel.IsUnlocked(moved))
            g_widgetMgr.m_carView.SetSelection(car, g_carousel.SlotIndex(moved));
        else
            g_widgetMgr.m_carView.SetSelection(0, 0);
    }
}

// FUNCTION: 0x00071f10
// Closing the screen (vtable slot 1): releases the car view and the car stats.
void CB3CarSelectPage::Release()
{
    g_widgetMgr.m_carView.Release();
    g_widgetMgr.m_carStats.Release();
}

// FUNCTION: 0x00071f30 ?FeSetScreenHeader@@YIXH_K@Z
// Sets the page header text (widget g_widgetMgr+0xA98, style 0xE) for the screen opened with `mode`
// (a car class) and `id` (OpenCarShow 0x717B0 stores both): FeLobbyPageTextId's title when a car is given, else the
// class's; in a two-player event the name of the player who chooses.
void __fastcall FeSetScreenHeader(int mode, CgsID id)
{
    switch (g_gameMode) {
    case GAMEMODE_WORLD_TOUR:
    {
        int textId = TEXT_SELECT_CAR;
        if (id != 0)
            textId = FeLobbyPageTextId(mode);
        else if (mode != 9) {
            switch (mode) {
            case 0: textId = TEXT_SELECT_COMPACT; break;
            case 1: textId = TEXT_SELECT_MUSCLE; break;
            case 2: textId = TEXT_SELECT_COUPE; break;
            case 3: textId = TEXT_SELECT_SPORTS; break;
            case 4: textId = TEXT_SELECT_SUPER; break;
            case 5: textId = TEXT_SELECT_SPECIAL; break;
            case 6: textId = TEXT_SELECT_HEAVYWEIGHT; break;
            }
        }
        g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[textId]);
        break;
    }
    case GAMEMODE_MULTIPLAYER:
        if (g_twoPlayerMode == MULTI_PARTY_CRASH) {
            if (g_eventRequest.m_sameCar) {
                g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[TEXT_SELECT_CAR]);    // "SELECT CAR"
            } else {
                const UTF16 *arg = g_textBank->strings[TEXT_PLAYER1 + g_eventRequest.m_slot];
                const UTF16 *fmt = g_textBank->strings[TEXT_PLAYER_SELECT_CAR];
                UTF16 *dst = g_feFade.m_strings.m_next;
                g_feFade.m_strings.m_next += 0x29;
                FormatOneString(dst, fmt, &arg);
                g_widgetMgr.m_heading.SetText(0xE, dst);
            }
        } else {
            const UTF16 *fmt = g_textBank->strings[TEXT_PLAYER_SELECT_CAR];
            UTF16 *dst = g_feFade.m_strings.m_next;
            g_feFade.m_strings.m_next += 0x29;
            SWStrArg a;
            a.buf[0] = 0;
            a.text = g_playerNames[g_eventRequest.m_slot % 2];
            WStrFormat(dst, fmt, a.text ? a.text : a.buf, 0, 0, 0);
            g_widgetMgr.m_heading.SetText(0xE, dst);
        }
        break;
    default:
        g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[TEXT_SELECT_CAR]);    // "SELECT CAR"
        break;
    }
}

// FUNCTION: 0x000720b0
// Refreshes the button hints (g_widgetMgr+0xD80) for the car under the cursor: the arrow, page and
// accept bits of its flag mask, and the help text of a locked car; nothing while the carousel moves.
void CB3CarSelectPage::RefreshPrompts()
{
    if (g_widgetMgr.m_carousel.m_state != 0) {
        m_helpStale = true;
        return;
    }
    if (m_helpStale) {
        if (m_onlyCar == 0) {
            g_widgetMgr.m_helpBar.Release();
            int sel = g_widgetMgr.m_carousel.m_pos;
            if (!g_widgetMgr.m_carousel.IsUnlocked(sel)) {
                int car = FindCarIndex(((CCarouselView *)&g_widgetMgr.m_carousel)->SlotCar(sel));
                int textId = car > -1 ? g_carNameIds[car] : TEXT_UNKNOWN_TRACK_CAPITALS;
                g_widgetMgr.m_helpBar.SetHelpOne(g_textBank->strings[textId], 0, krPopupTop);
            } else {
                g_widgetMgr.m_helpBar.Prepare();
            }
        }
        m_helpStale = false;
    }
    CB3PromptsComponent &w = g_widgetMgr.m_prompts;
    unsigned __int64 mask = w.m_prompts;
    int old = w.m_flagBoxFlags;
    int flags = 0;
    if (g_widgetMgr.m_carousel.m_state == 0) {
        if (g_widgetMgr.m_carousel.m_pos < g_widgetMgr.m_carousel.m_count - 1)
            flags = 2;
        if (g_widgetMgr.m_carousel.m_pos > 0)
            flags |= 1;
    }
    if (g_widgetMgr.m_carousel.CanPageForward())
        flags |= 8;
    if (g_widgetMgr.m_carousel.m_mode == 9 && g_widgetMgr.m_carousel.m_state == 0 && g_widgetMgr.m_carousel.m_page > 0)
        flags |= 4;
    unsigned __int64 next = mask;
    if (CarouselCarHasColours())
        next |= 0x4000000;
    else
        next &= ~0x4000000ui64;
    if (m_onlyCar == 0) {
        // IsUnlocked(m_pos) written out; m_pos must be read in each arm.
        unsigned char flag;
        if (g_widgetMgr.m_carousel.m_kind == 4 && (g_widgetMgr.m_carousel.m_state == 3 || g_widgetMgr.m_carousel.m_state == 4))
            flag = g_widgetMgr.m_carousel.m_entriesB[g_widgetMgr.m_carousel.m_pos].unlocked;
        else
            flag = g_widgetMgr.m_carousel.m_entriesA[g_widgetMgr.m_carousel.m_pos].unlocked;
        if (!flag) {
            next &= ~0x14ui64;
            goto flagsDone;
        }
    }
    if (m_onlyCar != 0)
        next |= 0x10;
    else
        next |= 4;
flagsDone:
    if (flags == 0)
        next &= ~0x100ui64;
    else
        next |= 0x100;
    if (mask == next && old == flags)
        return;
    if (w.m_active)
        w.Release();
    w.Prepare(next, flags);
}

// FUNCTION: 0x00072290
// Formats `fmt` with one string argument (*arg, or an empty string when it is null) into dst.
void FormatOneString(UTF16 *dst, const UTF16 *fmt, const UTF16 *const *arg)
{
    SWStrArg a;
    a.buf[0] = 0;
    a.text = *arg;
    WStrFormat(dst, fmt, a.text ? a.text : a.buf, 0, 0, 0);
}
