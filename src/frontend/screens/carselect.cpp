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
#include "frontend/felobby.h"
#include "frontend/screenmgr.h"
#include "frontend/fecommon.h"
#include "frontend/helpbar.h"
#include "camera/cartables.h"
#include "game/raceobj.h"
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
#define g_fe_463C63 IN_OBJECT(g_eventRequest, 0x173, unsigned char *)  // 0x00463C63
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

// The car-show screen's fields OpenCarShow writes (CB3CarSelectPage in screenmgr.h names only +0x10 and +0x35).
struct CCarShowState
{
    void *vptr;                         // +0x00
    int m_04;
    int m_08;
    int m_0C;
    CgsID m_owner;                     // +0x10 the lobby car shown (0 = none)
    int m_18;
    int m_class;                        // +0x1C car class (9 = the event's car)
    int m_shownClass;                   // +0x20
    int m_shownIndex;                   // +0x24 index in the class
    int m_28;
    int m_flags;                        // +0x2C prompt flags
    int m_pageBase;                     // +0x30
    bool m_one;                         // +0x34
    bool m_helpStale;                          // +0x35 the help text is stale
    char m_36[2];
};

// The first entry of the list's shown page.
static __forceinline int CarShowPageBase()
{
    if (g_carousel.m_234 == 4 && (g_carousel.m_state == 3 || g_carousel.m_state == 4))
        return *(int *)((char *)&g_widgetMgr.m_carousel + 0x24C);   // 0x55633C
    return g_widgetMgr.m_carousel.m_count;                         // 0x556338
}

// The car the view shows (0 = none) and its lobby slot.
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
bool __stdcall OpenCarShow(CCarShowView *screen, int shade, CgsID owner, bool isTeam, bool flag, bool one,
                           CgsID car, int colour)
{
    SetCurrentScreen(screen);
    CCarShowState *s = (CCarShowState *)screen;
    s->m_class = shade;
    s->m_owner = owner;
    int helpMode = 0;
    s->m_helpStale = true;
    s->m_one = one;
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
    g_widgetMgr.m_background.m_handle = 0;
    CarShowCopyVec4(*(CVec4 *)((char *)&g_widgetMgr.m_background + 0x10), ((const CVec4 *)&g_feFade)[0x11]);   // 0x557990
    g_widgetMgr.m_background.FadeTo(-1.0f);
    g_widgetMgr.m_background.FadePatternTo(-1.0f);
    g_widgetMgr.m_promptBar.Refresh();
    g_widgetMgr.m_helpBar.Prepare();
    if (s->m_owner != 0) {
        s->m_shownClass = s->m_class = GetVehicleClass(s->m_owner);
        s->m_shownIndex = CarShowIndexInClass(s->m_owner);
        CarShowFillList(s->m_shownClass, s->m_class, s->m_shownIndex, s->m_shownIndex, isTeam, flag, colour);
        g_widgetMgr.m_carView.Prepare(false, false);
    } else if (s->m_class != 9) {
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
        CarShowFillList(s->m_shownClass, 9, -1, s->m_shownIndex, isTeam, flag, colour);
        g_widgetMgr.m_carView.Prepare(false, true);
    }
    g_widgetMgr.m_carStats.Open(s->m_owner != 0);
    s->m_pageBase = CarShowPageBase();
    int sel = g_carousel.m_selected;
    CgsID slotCar = g_carousel.SlotCar(sel);
    if (slotCar != 0) {
        CarShowSetCar(slotCar, g_carousel.SlotIndex(sel));
    } else {
        CarShowSetCar(0, 0);
    }
    g_widgetMgr.m_carView.m_shotTime = 0.0f;
    s->m_08 = 0;
    s->m_0C = 0;
    s->m_28 = 0;
    if (s->m_one)
        s->m_flags = 0x4000001;
    else
        s->m_flags = 0x4000000;
    if (s->m_owner != 0)
        s->m_flags |= 0x10;
    else
        s->m_flags |= 4;
    if (shade == 9 || owner == 0)
        s->m_flags |= 0x100;
    g_widgetMgr.m_prompts.Prepare(PromptMask(s->m_flags, 0), helpMode);
    if (g_soundMgr.m_musicMode != 4)
        g_soundMgr.m_musicMode = 4;
    return true;
}

// Layout of the screen (CB3CarSelectPage) as 0x71AF0 uses it.
struct SCarouselScreenView
{
    char             m_00[8];
    unsigned __int64 slotCar;           // +0x08 the car at the cursor
    unsigned __int64 id;                // +0x10
    int              player;            // +0x18 (0 or -1: any pad; the low byte is the pad index)
    char             m_1c[4];
    int              page;              // +0x20
    int              vehicleIndex;      // +0x24
    int              slotIndex;         // +0x28
    char             m_2c[4];
    int              count;             // +0x30
    bool             canBack;           // +0x34
};

// FUNCTION: 0x00071af0 ?Update@CB3CarSelectPage@@UAEXXZ
// The screen's per-frame step: back leaves (remembering the page and vehicle), accept picks the
// car under the cursor, the d-pad moves the cursor, steps or pages the list.
void CB3CarSelectPage::Update()
{
    CONV_ALIGN_NEED();
    SCarouselScreenView *s = (SCarouselScreenView *)this;
    int player = 0;
    if (g_feFade.m_phase != 5)
        return;
    if (!g_game.input.ActivePadsConnected())
        return;
    if (s->player != 0)
        player = -1;
    if (s->canBack && g_game.input.MenuBack((char)player)) {
        if (g_widgetMgr.m_carousel.IsUnlocked(g_carousel.m_selected)) {
            s->page = g_widgetMgr.m_carousel.m_page;
            s->vehicleIndex = CarShowSlotIndexInClass(g_carousel.m_selected);
        }
        g_feFade.m_result = 3;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 4;
        if (!g_sfx.m_backStarted) {
            bool enabled = g_sfx.m_enabled;
            g_sfx.m_backStarted = true;
            if (enabled)
                g_sfx.Play(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
        }
        return;
    }
    if (s->count <= 0)                  // no cars: only back works
        return;
    {
        RefreshPrompts();
        if (g_game.input.MenuAccept((char)s->player)) {
            s->slotCar = g_carousel.SlotCar(g_carousel.m_selected);
            s->slotIndex = g_carousel.SlotIndex(g_carousel.m_selected);
            if (s->slotCar != 0) {
                int sel = g_carousel.m_selected;
                if (s->id != 0 || g_widgetMgr.m_carousel.IsUnlocked(sel)) {
                    if (g_widgetMgr.m_carousel.IsUnlocked(sel)) {
                        s->page = g_widgetMgr.m_carousel.m_page;
                        s->vehicleIndex = CarShowSlotIndexInClass(g_carousel.m_selected);
                    }
                    g_feFade.m_result = 0;
                    g_feFade.m_startFlag = false;
                    g_feFade.m_timer = g_feFadeDuration;
                    g_feFade.m_phase = 3;
                    g_feFade.m_pad = g_game.input.m_b38;
                    if (!g_sfx.m_started) {
                        bool enabled = g_sfx.m_enabled;
                        g_sfx.m_started = true;
                        if (enabled)
                            g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
                        else
                            g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
                    }
                    return;
                }
            }
        }
    }
    int moved = -1;
    if (g_game.input.MenuUp((char)s->player) && g_widgetMgr.m_carousel.CanStepBack()) {
        g_widgetMgr.m_carousel.BeginStepBack();
        moved = g_carousel.m_selected;
        g_sfx.PlayVertical();
    }
    if (g_game.input.MenuDown((char)s->player) && g_widgetMgr.m_carousel.CanStepForward()) {
        g_widgetMgr.m_carousel.BeginStepForward();
        moved = g_carousel.m_selected;
        g_sfx.PlayVertical();
    }
    if (g_game.input.MenuLeft((char)s->player) && g_widgetMgr.m_carousel.CanPageBack()) {
        CarShowPageBack();
        moved = g_carousel.m_selected;
        g_sfx.PlayVertical();
    }
    if (g_game.input.MenuRight((char)s->player) && g_widgetMgr.m_carousel.CanPageForward()) {
        CarShowPageForward();
        moved = g_carousel.m_selected;
        g_sfx.PlayVertical();
    }
    if (g_game.input.MenuPressed19((char)s->player) && CarouselCarHasColours()) {
        int sel = g_carousel.m_selected;
        g_carousel.NextColour();
        g_widgetMgr.m_carView.SetSlotFlag(g_carousel.SlotIndex(sel));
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
    case 0:
    {
        int textId = 0x16A;
        if (id != 0)
            textId = FeLobbyPageTextId(mode);
        else if (mode != 9) {
            switch (mode) {
            case 0: textId = 0xA7F; break;
            case 1: textId = 0xA80; break;
            case 2: textId = 0xA81; break;
            case 3: textId = 0xA82; break;
            case 4: textId = 0xA83; break;
            case 5: textId = 0xA84; break;
            case 6: textId = 0xA85; break;
            }
        }
        g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[textId]);
        break;
    }
    case 2:
        if (g_twoPlayerMode == 4) {
            if (g_fe_463C63) {
                g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[0x16A]);    // "SELECT CAR"
            } else {
                const UTF16 *arg = g_textBank->strings[0x2F4 + g_eventRequest.m_30];
                const UTF16 *fmt = g_textBank->strings[0x9CE];
                UTF16 *dst = g_feFade.m_strings.m_next;
                g_feFade.m_strings.m_next += 0x29;
                FormatOneString(dst, fmt, &arg);
                g_widgetMgr.m_heading.SetText(0xE, dst);
            }
        } else {
            const UTF16 *fmt = g_textBank->strings[0x9CE];
            UTF16 *dst = g_feFade.m_strings.m_next;
            g_feFade.m_strings.m_next += 0x29;
            SWStrArg a;
            a.buf[0] = 0;
            a.text = g_playerNames[g_eventRequest.m_30 % 2];
            WStrFormat(dst, fmt, a.text ? a.text : a.buf, 0, 0, 0);
            g_widgetMgr.m_heading.SetText(0xE, dst);
        }
        break;
    default:
        g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[0x16A]);    // "SELECT CAR"
        break;
    }
}

// FUNCTION: 0x000720b0
// Refreshes the button hints (g_widgetMgr+0xD80) for the car under the cursor: the arrow, page and
// accept bits of its flag mask, and the help text of a locked car; nothing while the carousel moves.
void CB3CarSelectPage::RefreshPrompts()
{
    if (g_widgetMgr.m_carousel.m_state != 0) {
        m_35 = true;
        return;
    }
    if (m_35) {
        if (m_id == 0) {
            g_widgetMgr.m_helpBar.Release();
            int sel = g_widgetMgr.m_carousel.m_pos;
            if (!g_widgetMgr.m_carousel.IsUnlocked(sel)) {
                int car = FindCarIndex(((CCarouselView *)&g_widgetMgr.m_carousel)->SlotCar(sel));
                int textId = car > -1 ? g_carNameIds[car] : 0x4EA;
                g_widgetMgr.m_helpBar.SetHelpOne(g_textBank->strings[textId], 0, krPopupTop);
            } else {
                g_widgetMgr.m_helpBar.Prepare();
            }
        }
        m_35 = false;
    }
    CB3PromptsComponent &w = g_widgetMgr.m_prompts;
    unsigned __int64 mask = w.Raw<unsigned __int64>(0x10);
    int old = w.Raw<int>(0x18);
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
    if (m_id == 0) {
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
    if (m_id != 0)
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
