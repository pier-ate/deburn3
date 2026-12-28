// The world tour map (CB3CrashNavPage, g_screenMgr+0xCE0): the globe with the three regions, then a region's places, then
// the events of a place.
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

// The file's own constants, in the game's order: the blank text further down.

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants196(float r) { return r * krPopupWidth; }
#include "core/inobject.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "frontend/helpbar.h"
#include "frontend/satnav.h"
#include "core/textbank.h"
#include "assets/events.h"
#include "camera/tracktables.h"

#include "frontend/screenmgr.h"
#include "audio/sfxplayer.h"
#include "audio/musicplayer.h"
#include "audio/soundmgr.h"
#include "game/savegame.h"
#include "frontend/flow.h"
#include "frontend/menuflow.h"
#include "core/conv.h"

extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_singleHelp IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C
extern bool g_mapBackgroundPending;                // 0x004A1D46
extern const unsigned short g_feBlankText[];    // 0x0038F358  L" "; must be an array, not a literal
// 0x1E3D0: whether `region` has a crash event (flag) or a race that is new for the player; defined in src/profile/profile.cpp.
bool __stdcall RegionHasNewEvent(bool flag, SProfileRecord *record, int region);

// FUNCTION: 0x00074750
// Sets the header (g_widgetMgr+0xA98, with `title`) and the help text (+0xD08) for the page: `state` set shows blanks, while
// the picture moves to the next page.
void CB3CrashNavPage::ShowTexts(bool state, bool title)
{
    m_textBlank = state;
    int idA, idB;
    const unsigned short *a, *b;
    if (!state) {
        switch (m_page) {
        case 0 :
            idA = 0xE3;
            idB = 0xE4;
            break;
        case 1 :
            idA = 0xE8;
            switch (m_region) {
            case 2 :
                idB = 0xEC;
                break;
            case 1 :
                idB = 0xEB;
                break;
            case 0 :
                idB = 0xEA;
                break;
            }
            break;
        case 2 :
            {
                int index = g_widgetMgr.m_satNav.m_entries[g_widgetMgr.m_satNav.m_sel].index;
                idA = 0xF5;
                if (g_widgetMgr.m_satNav.IsSelectedLocked()) {
                    idB = (0xA15 + index);
                } else {
                    idB = EventText(index);
                }
                break;
            }
        case 4 :
            idA = 0xF5;
            idB = GetEventTextId(g_widgetMgr.m_satNav.m_entries[g_widgetMgr.m_satNav.m_sel].index, g_widgetMgr.m_satNav.IsSelectedLocked());
            break;
        }
        a = g_textBank->strings[idA];
        b = g_textBank->strings[idB];
    } else {
        b = a = g_feBlankText;
    }
    if (title) {
        if (g_widgetMgr.m_heading.m_active) {
            g_widgetMgr.m_heading.m_newText = a;
        } else {
            g_widgetMgr.m_heading.SetText(0xE, a);
        }
    }
    if (g_widgetMgr.m_helpBar.m_active) {
        g_widgetMgr.m_helpBar.SetText(b, true, false, krPopupTop);
    } else {
        g_singleHelp.list.pos = 0;
        g_singleHelp.list.count = 1;
        g_singleHelp.text = b;
        g_widgetMgr.m_helpBar.SetHelp(&g_singleHelp, 80.0f, &g_singleHelp.list, 0);
    }
}

// FUNCTION: 0x00074940
// Must use SetModeForwarded and write the item through a reference.
// Makes this the current screen: starts the menu music, lists the three regions (name, locked, whether something in it is
// new), then opens the page `mode` (see Update) with region `a` selected: the globe or the map of the region, with its place
// `b`.
bool CB3CrashNavPage::Prepare(int a, int mode, int b)
{
    CONV_STACK_THIS();
    SProfileRecord *profile = g_profile;
    SetCurrentScreen(this);
    g_sfx.Play(g_sfx.m_frontEndBank, SOUND_GSWEEP, 0.24f, 1.0f, false, 0.0f);
    g_musicPlayer.SetModeForwarded(1);
    m_region = a;
    m_mapPrepared = false;
    m_regionMenuShown = false;
    m_textBlank = false;
    g_mapBackgroundPending = false;
    g_widgetMgr.m_background.Open(0);
    for (int i = 0; i < 3; i++) {
        bool locked = !IsRegionAvailable(i);
        bool hasContent = RegionHasNewEvent(true, profile, i) || RegionHasNewEvent(false, profile, i);
        SItem &item = m_items[i];
        item.text = g_textBank->strings[TEXT_REGION_USA + i];
        item.locked = locked;
        item.hasContent = hasContent;
        if (m_region == i && locked)
            m_region = 0;
    }
    m_listPos = (short)m_region;
    m_listCount = 3;
    int c;
    if (mode == 0) {
        m_page = mode;
        ShowTexts(true, true);
        g_widgetMgr.m_globe.Prepare(m_region);
        c = 0;
    } else if (mode == 1) {
        m_page = 1;
        ShowTexts(true, true);
        g_widgetMgr.m_satNav.Prepare(0, m_region, b);
        c = 12;
        m_mapPrepared = true;
    } else if (mode == 4) {
        m_page = 4;
        ShowTexts(true, true);
        g_widgetMgr.m_satNav.Prepare(1, m_region, b);
        c = 3;
        m_mapPrepared = true;
    } else {
        m_page = 2;
        ShowTexts(true, true);
        g_widgetMgr.m_satNav.Prepare(1, m_region, b);
        c = 3;
        m_mapPrepared = true;
    }
    g_widgetMgr.m_prompts.Prepare(0x800000105ULL, c);
    g_widgetMgr.m_promptBar.Refresh();
    m_mapState = *(signed char *)&g_widgetMgr.m_satNav.m_viewState;
    return true;
}

// g_soundMgr.m_musicMode is 0x411BE4, g_soundMgr.m_songChosen 0x411C15.

// Starts the fade-out to the next screen: `code` goes to g_feFade.m_result, the confirming pad is remembered
// when `pad` is set (Update's exits).
static __forceinline void LeaveScreen(int code, bool pad)
{
    if (pad)
        g_feFade.m_pad = g_game.input.acceptPad;
    g_feFade.m_result = code;
    g_feFade.m_timer = g_feFadeDuration;
    g_feFade.m_phase = CFeFade::PHASE_FORWARD;
}

// Restarts the full-screen fader (g_widgetMgr.m_background) in `style` on its two heap layers: the block every
// movie/notice screen opens with (see playvideo.cpp). The two layers must be read from g_widgetMgr.m_background, not
// through `fader`.
static __forceinline void FeFaderBegin(CB3BackgroundComponent *w, char style)
{
    CONV_ALIGN16_OBJ();
    CB3BackgroundComponent &fader = *w;
    int l1 = g_widgetMgr.m_background.m_layer + 1;
    int l2 = g_widgetMgr.m_background.m_layer + 2;
    fader.m_loadingShown = g_feFade.m_loading;
    fader.m_active = true;
    fader.m_0B = false;
    fader.m_style = style;
    fader.m_fade = -1.0f;
    fader.m_fadeTime = -1.0f;
    fader.m_68 = false;
    g_feFade.m_texDict.m_layers[l2].mode = 16;
    g_feFade.m_texDict.m_layers[l1].mode = 8;
}

// FUNCTION: 0x00074c60 ?Update@CB3CrashNavPage@@UAEXXZ
// The screen's per-frame update. m_page: 0 the globe with the list of regions, 1 the map of a region with its places
// (g_widgetMgr.m_satNav), 2 and 4 the events of the chosen place, 2 for a crash junction and 4 for a race track.
// Each page answers accept, back, the directions and Y, which leaves the map for another screen (m_result 0x49).
void CB3CrashNavPage::Update()
{
    // ONLY-MATCHING: the game stores g_profile here and never reads it; without volatile the store goes away.
    SProfileRecord *MATCH_VOLATILE profile = g_profile;
    if (g_feFade.m_phase != CFeFade::PHASE_SHOWN)
        return;
    m_region = g_widgetMgr.m_globe.m_region;
    switch (m_page) {
    case 0:
        if (g_mapBackgroundPending && g_widgetMgr.m_background.Open(0))
            g_mapBackgroundPending = false;
        if (g_soundMgr.m_musicMode != 1) {
            g_soundMgr.m_songChosen = 0;
            g_soundMgr.m_musicMode = 1;
        }
        switch (g_widgetMgr.m_globe.m_state) {      // input counts in state 2 only; from 6 on the map takes over
        case 1:
            if (g_widgetMgr.m_vSelect.m_active)
                g_widgetMgr.m_vSelect.DoRelease();
            g_widgetMgr.m_vSelect.Setup(440.0f, 150.0f, krMenuGapX, krMenuGapY, (CFeListPos *)&m_listPos, (CMenuItem *)m_items, false, 136.0f, true);
            g_widgetMgr.m_prompts.SetPrompts(0x800000105ULL, 0xF);
            m_regionMenuShown = true;
            return;
        case 2:
            break;
        case 6:
            if (m_mapPrepared)
                return;
            g_widgetMgr.m_satNav.Prepare(0, m_region, 0);
            m_mapPrepared = true;
            return;
        case 7:
            m_page = 1;
            ShowTexts(true, true);
            g_widgetMgr.m_globe.CB3GlobeComponent::Release();
            return;
        default:
            return;
        }
        if (m_textBlank)
            ShowTexts(false, true);
        if (g_game.input.MenuBack(0)) {
            g_sfx.PlayBack();
            g_feFade.m_result = 3;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = CFeFade::PHASE_BACK;
            PlayFeBackSound();
            return;
        }
        if (g_game.input.MenuPressedY(0)) {
            g_sfx.PlayBack();
            g_feFade.m_result = 0x49;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = CFeFade::PHASE_BACK;
            PlayFeBackSound();
            return;
        }
        if (g_game.input.MenuAccept(0)) {
            g_sfx.PlayRoadshow();
            g_sfx.PlaySelect();
            g_widgetMgr.m_globe.m_stateTime = 0.0f;
            g_widgetMgr.m_globe.m_state = 5;
            if (g_widgetMgr.m_vSelect.m_slideTime < 0.0f)
                g_widgetMgr.m_vSelect.m_slideTime = 0.0f;
            g_widgetMgr.m_vSelect.m_slidingOut = true;
            g_widgetMgr.m_vSelect.m_keepSelected = true;
            g_widgetMgr.m_prompts.SetPrompts(0x800000105ULL, 0);
            g_widgetMgr.m_background.m_active = false;
            g_widgetMgr.m_background.Close();
            g_mapBackgroundPending = true;
            ShowTexts(true, true);
            return;
        }
        {
            int pick;
            if (g_game.input.MenuLeft(0) || g_game.input.MenuUp(0)) {
                pick = m_region;
                do {
                    if (--pick < 0)
                        pick = 2;
                } while (!IsRegionAvailable(pick));
            } else if (g_game.input.MenuRight(0) || g_game.input.MenuDown(0)) {
                pick = m_region;
                do {
                    pick = pick + 1 < 3 ? pick + 1 : 0;
                } while (!IsRegionAvailable(pick));
            } else {
                return;
            }
            if (pick == m_region)
                return;
            m_region = pick;
            m_listPos = (short)pick;
            g_sfx.PlayGTurn();
            g_widgetMgr.m_globe.TurnTo(m_region);
            return;
        }
    case 1:
        if (g_mapBackgroundPending) {
            FeFaderBegin(&g_widgetMgr.m_background, 4);
            g_widgetMgr.m_background.Start(0);
            g_widgetMgr.m_background.LayPattern();
            g_mapBackgroundPending = false;
        }
        if (g_soundMgr.m_musicMode != 2) {
            g_soundMgr.m_songChosen = 0;
            g_soundMgr.m_musicMode = 2;
        }
        {
            int picker = *(signed char *)&g_widgetMgr.m_satNav.m_viewState;
            if (picker == 2 && m_mapState != 2 && m_mapState != 1)
                g_widgetMgr.m_prompts.SetPrompts(0x800000105ULL, 0xC);
            m_mapState = picker;
            if (picker != 2)
                return;
        }
        if (m_textBlank)
            ShowTexts(false, true);
        if (g_game.input.MenuAccept(0)) {
            if ((CurrentStateId(&g_menuFlow) == kMenuStateMyBurnoutRecords || CurrentStateId(&g_menuFlow) == kMenuStateOnlineRankings) &&
                !g_widgetMgr.m_satNav.m_isCrashJunction) {
                g_frontEnd.m_movie.m_worldMapMoving = false;       // 0x004D423A
                g_feFade.m_result = 0;
                g_feFade.m_startFlag = false;
                g_feFade.m_timer = g_feFadeDuration;
                g_feFade.m_phase = CFeFade::PHASE_FORWARD;
                g_feFade.m_pad = g_game.input.acceptPad;
                PlayFeStartSound();
                return;
            }
            g_widgetMgr.m_satNav.OpenLocation();
            g_widgetMgr.m_prompts.SetPrompts(0x800000105ULL, 0);
            if (g_widgetMgr.m_satNav.m_isCrashJunction) {
                m_page = 2;
                ShowTexts(true, true);
                return;
            }
            m_page = 4;
            ShowTexts(true, true);
            return;
        }
        if (g_game.input.MenuBack(0)) {
            if (m_mapPrepared)
                g_widgetMgr.m_satNav.Release();
            if (!m_regionMenuShown) {
                if (g_widgetMgr.m_vSelect.m_active)
                    g_widgetMgr.m_vSelect.DoRelease();
                g_widgetMgr.m_vSelect.Setup(440.0f, 150.0f, 30.0f, 40.0f, (CFeListPos *)&m_listPos, (CMenuItem *)m_items, false, 136.0f, true);
                m_regionMenuShown = true;
            } else {
                g_widgetMgr.m_vSelect.StartSlide(false, true);
            }
            m_mapPrepared = false;
            g_widgetMgr.m_globe.Prepare(m_region);
            m_page = 0;
            ShowTexts(true, true);
            g_widgetMgr.m_background.m_active = false;
            g_widgetMgr.m_background.Close();
            g_frontEnd.CloseMovie();
            g_frontEnd.StopMovie();
            g_mapBackgroundPending = true;
            g_sfx.PlayGSweep();
            g_sfx.PlayBack();
            return;
        }
        if (g_game.input.MenuLeft(0)) {
            if (g_widgetMgr.m_satNav.PrevEntry())
                g_sfx.PlayIconHilite();
            return;
        }
        if (g_game.input.MenuRight(0)) {
            if (g_widgetMgr.m_satNav.NextEntry())
                g_sfx.PlayIconHilite();
            return;
        }
        if (g_game.input.MenuPressedY(0)) {
            g_sfx.PlayBack();
            g_feFade.m_result = 0x49;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = CFeFade::PHASE_BACK;
            PlayFeBackSound();
        }
        return;
    case 2:
    case 4:
        {
            int picker = *(signed char *)&g_widgetMgr.m_satNav.m_viewState;
            if (picker == 3 && m_mapState != 3) {
                if (g_widgetMgr.m_satNav.IsSelectedLocked())
                    g_widgetMgr.m_prompts.SetPrompts(0x800000101ULL, picker);
                else
                    g_widgetMgr.m_prompts.SetPrompts(0x800000105ULL, picker);
            }
            m_mapState = picker;
            if (g_soundMgr.m_musicMode != 3)
                g_soundMgr.m_musicMode = 3;
            if (*(signed char *)&g_widgetMgr.m_satNav.m_viewState != 3)
                return;
        }
        if (m_textBlank)
            ShowTexts(false, true);
        if (g_game.input.MenuAccept(0) && !g_widgetMgr.m_satNav.IsSelectedLocked()) {
            g_feFade.m_result = 0;
            g_feFade.m_startFlag = false;
            g_feFade.m_pad = g_game.input.acceptPad;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = CFeFade::PHASE_FORWARD;
            PlayFeStartSound();
            return;
        }
        if (g_game.input.MenuBack(0)) {
            g_sfx.PlayBack();
            g_widgetMgr.m_satNav.LeaveLocation();
            m_page = 1;
            ShowTexts(true, true);
            g_widgetMgr.m_prompts.SetPrompts(0x800000105ULL, 0);
            return;
        }
        if ((g_game.input.MenuUp(0) && g_widgetMgr.m_satNav.MovePrev()) ||
            (g_game.input.MenuDown(0) && g_widgetMgr.m_satNav.MoveNext())) {
            ShowTexts(false, false);
            if (g_widgetMgr.m_satNav.IsSelectedLocked()) {
                g_widgetMgr.m_prompts.SetPrompts(0x800000101ULL, 3);
                return;
            }
            g_widgetMgr.m_prompts.SetPrompts(0x800000105ULL, 3);
            return;
        }
        if (g_game.input.MenuPressedY(0)) {
            g_sfx.PlayBack();
            g_feFade.m_result = 0x49;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = CFeFade::PHASE_BACK;
            PlayFeBackSound();
        }
        return;
    default:
        return;
    }
}

#if 0   // an earlier, wrong version of Update (ShowTexts's first argument the other way round); not compiled
void CB3CrashNavPage::Update()
{
    if (g_feFade.m_phase != CFeFade::PHASE_SHOWN)
        return;
    m_region = g_widgetMgr.m_globe.m_region;
    switch (m_page) {
    case 0:
        if (g_mapBackgroundPending && g_widgetMgr.m_background.Open(0))
            g_mapBackgroundPending = false;
        if (g_soundMgr.m_musicMode != 1) {
            g_soundMgr.m_songChosen = 0;
            g_soundMgr.m_musicMode = 1;
        }
        switch (g_widgetMgr.m_globe.m_state) {
        case 1:
            if (g_widgetMgr.m_vSelect.m_active)
                g_widgetMgr.m_vSelect.DoRelease();
            g_widgetMgr.m_vSelect.Setup(440.0f, 150.0f, 30.0f, 40.0f, &m_listPos, (CMenuItem *)m_items, false, 136.0f);
            g_widgetMgr.m_prompts.SetPrompts(0x800000105ULL, 0xF);
            m_regionMenuShown = true;
            return;
        case 2:
            break;
        case 6:
            if (m_mapPrepared)
                return;
            g_widgetMgr.m_satNav.Prepare(0, m_region, 0);
            m_mapPrepared = true;
            return;
        case 7:
            m_page = 1;
            ShowTexts(false, true);
            g_widgetMgr.m_globe.CB3GlobeComponent::Release();
            return;
        default:
            return;
        }
        if (m_textBlank)
            ShowTexts(true, true);
        if (g_game.input.MenuBack(0)) {
            g_sfx.PlayBack();
            g_feFade.m_result = 3;
            goto backTail;
        }
        if (g_game.input.MenuPressedY(0)) {
            g_sfx.PlayBack();
            goto backCode49;
        }
        if (g_game.input.MenuAccept(0)) {
            g_sfx.PlayRoadshow();
            g_sfx.PlaySelect();
            g_widgetMgr.m_globe.m_stateTime = 0.0f;
            g_widgetMgr.m_globe.m_state = 5;
            if (g_widgetMgr.m_vSelect.m_slideTime < 0.0f)
                g_widgetMgr.m_vSelect.m_slideTime = 0.0f;
            g_widgetMgr.m_vSelect.m_slidingOut = true;
            g_widgetMgr.m_vSelect.m_keepSelected = true;
            g_widgetMgr.m_prompts.SetPrompts(0x800000105ULL, 0);
            g_widgetMgr.m_background.m_active = false;
            g_widgetMgr.m_background.Close();
            g_mapBackgroundPending = true;
            ShowTexts(false, true);
            return;
        }
        {
            unsigned pick = m_region;
            if (g_game.input.MenuLeft(0) || g_game.input.MenuUp(0)) {
                do {
                    pick--;
                    if ((int)pick < 0)
                        pick = 2;
                } while (!IsRegionAvailable(pick));
            } else if (g_game.input.MenuRight(0) || g_game.input.MenuDown(0)) {
                do {
                    pick = ((int)(pick + 1) > 2 ? 0 : (int)(pick + 1));
                } while (!IsRegionAvailable(pick));
            } else {
                return;
            }
            if (pick == (unsigned)m_region)
                return;
            m_region = pick;
            m_listPos = (short)pick;
            g_sfx.PlayGTurn();
            g_widgetMgr.m_globe.TurnTo(pick);
            return;
        }
    case 1:
        if (g_mapBackgroundPending) {
            int lo = g_widgetMgr.m_background.m_layer + 1;
            int hi = g_widgetMgr.m_background.m_layer + 2;
            g_widgetMgr.m_background.m_loadingShown = g_feFade.m_loading;
            g_widgetMgr.m_background.m_active = true;
            g_widgetMgr.m_background.m_0B = false;
            g_widgetMgr.m_background.m_style = 4;
            g_widgetMgr.m_background.m_fade = -1.0f;
            g_widgetMgr.m_background.m_fadeTime = -1.0f;
            g_widgetMgr.m_background.m_68 = false;
            g_feFade.m_texDict.m_layers[hi].mode = 0x10;
            g_feFade.m_texDict.m_layers[lo].mode = 8;
            g_widgetMgr.m_background.Start(0);
            g_widgetMgr.m_background.LayPattern();
            g_mapBackgroundPending = false;
        }
        if (g_soundMgr.m_musicMode != 2) {
            g_soundMgr.m_songChosen = 0;
            g_soundMgr.m_musicMode = 2;
        }
        {
            int picker = *(signed char *)&g_widgetMgr.m_satNav.m_viewState;
            if (picker == 2 && m_mapState != 2 && m_mapState != 1)
                g_widgetMgr.m_prompts.SetPrompts(0x800000105ULL, 0xC);
            m_mapState = picker;
            if (picker != 2)
                return;
        }
        if (m_textBlank)
            ShowTexts(true, true);
        if (g_game.input.MenuAccept(0)) {
            if ((CurrentStateId(&g_menuFlow) == kMenuStateMyBurnoutRecords || CurrentStateId(&g_menuFlow) == kMenuStateOnlineRankings) &&
                !g_widgetMgr.m_satNav.m_isCrashJunction) {
                g_feFade.m_pad = g_game.input.acceptPad;
                g_frontEnd.m_movie.m_worldMapMoving = false;       // 0x004D423A
                g_feFade.m_result = 0;
                g_feFade.m_startFlag = false;
                g_feFade.m_timer = g_feFadeDuration;
                g_feFade.m_phase = CFeFade::PHASE_FORWARD;
                if (g_sfx.m_started) {
                    g_frontEnd.m_movie.m_worldMapMoving = false;   // 0x004D423A
                    g_feFade.m_timer = g_feFadeDuration;
                    g_feFade.m_phase = CFeFade::PHASE_FORWARD;
                    g_feFade.m_result = 0;
                    g_feFade.m_startFlag = false;
                    return;
                }
                g_sfx.m_started = true;
                if (g_sfx.m_enabled) {
                    g_sfx.Play(0, kSoundFeStart, 0.4f, 1.0f, true, 0.0f);
                    return;
                }
                goto startTail;
            }
            g_widgetMgr.m_satNav.OpenLocation();
            g_widgetMgr.m_prompts.SetPrompts(0x800000105ULL, 0);
            if (g_widgetMgr.m_satNav.m_isCrashJunction) {
                m_page = 2;
                ShowTexts(false, true);
                return;
            }
            m_page = 4;
            ShowTexts(false, true);
            return;
        }
        if (g_game.input.MenuBack(0)) {
            if (m_mapPrepared)
                g_widgetMgr.m_satNav.Release();
            if (!m_regionMenuShown) {
                if (g_widgetMgr.m_vSelect.m_active)
                    g_widgetMgr.m_vSelect.DoRelease();
                g_widgetMgr.m_vSelect.Setup(440.0f, 150.0f, 30.0f, 40.0f, &m_listPos, (CMenuItem *)m_items, false, 136.0f);
                m_regionMenuShown = true;
            } else {
                g_widgetMgr.m_vSelect.StartSlide(false, true);
            }
            m_mapPrepared = false;
            g_widgetMgr.m_globe.Prepare(m_region);
            m_page = 0;
            ShowTexts(false, true);
            g_widgetMgr.m_background.m_active = false;
            g_widgetMgr.m_background.Close();
            g_frontEnd.CloseMovie();
            g_frontEnd.StopMovie();
            g_mapBackgroundPending = true;
            g_sfx.PlayGSweep();
            g_sfx.PlayBack();
            return;
        }
        if (g_game.input.MenuLeft(0)) {
            if (g_widgetMgr.m_satNav.PrevEntry())
                g_sfx.PlayIconHilite();
            return;
        }
        if (g_game.input.MenuRight(0)) {
            if (g_widgetMgr.m_satNav.NextEntry())
                g_sfx.PlayIconHilite();
            return;
        }
        if (!g_game.input.MenuPressedY(0))
            return;
        g_sfx.PlayBack();
    backCode49:
        g_feFade.m_result = 0x49;
    backTail:
        g_feFade.m_timer = g_feFadeDuration;
        if (g_sfx.m_backStarted) {
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = CFeFade::PHASE_BACK;
            g_feFade.m_startFlag = false;
            return;
        }
        {
            bool loop = true;
            if (!g_sfx.m_enabled) {
                loop = false;
                g_feFade.m_timer = g_feFadeDuration;
            }
            g_feFade.m_startFlag = false;
            g_feFade.m_phase = CFeFade::PHASE_BACK;
            g_sfx.m_backStarted = true;
            g_feFadeDuration = g_feFade.m_timer;
            g_sfx.Play(0, SOUND_BACK, 0.2f, 1.0f, loop, 0.0f);
        }
        return;
    case 2:
    case 4:
        {
            int picker = *(signed char *)&g_widgetMgr.m_satNav.m_viewState;
            if (picker == 3 && m_mapState != 3)
                g_widgetMgr.m_prompts.SetPrompts(PromptMask(g_widgetMgr.m_satNav.IsSelectedLocked() ? 0x101 : 0x105, 8), 3);
            m_mapState = picker;
            if (g_soundMgr.m_musicMode != 3)
                g_soundMgr.m_musicMode = 3;
            if (*(signed char *)&g_widgetMgr.m_satNav.m_viewState != 3)
                return;
        }
        if (m_textBlank)
            ShowTexts(true, true);
        if (g_game.input.MenuAccept(0) && !g_widgetMgr.m_satNav.IsSelectedLocked()) {
            g_feFade.m_pad = g_game.input.acceptPad;
            g_feFade.m_result = 0;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = CFeFade::PHASE_FORWARD;
            if (g_sfx.m_started) {
                g_feFade.m_timer = g_feFadeDuration;
                g_feFade.m_phase = CFeFade::PHASE_FORWARD;
                g_feFade.m_result = 0;
                g_feFade.m_startFlag = false;
                return;
            }
            g_sfx.m_started = true;
            if (g_sfx.m_enabled) {
                g_feFade.m_startFlag = false;
                g_sfx.Play(0, kSoundFeStart, 0.4f, 1.0f, true, 0.0f);
                return;
            }
        startTail:
            g_feFade.m_startFlag = false;
            g_feFade.m_result = 0;
            g_feFade.m_phase = CFeFade::PHASE_FORWARD;
            g_sfx.m_started = true;
            g_feFade.m_timer = g_feFadeDuration;
            g_sfx.Play(0, kSoundFeStart, 0.4f, 1.0f, false, 0.0f);
            return;
        }
        if (g_game.input.MenuBack(0)) {
            g_sfx.PlayBack();
            g_widgetMgr.m_satNav.LeaveLocation();
            m_page = 1;
            ShowTexts(false, true);
            g_widgetMgr.m_prompts.SetPrompts(0x800000105ULL, 0);
            return;
        }
        if ((g_game.input.MenuUp(0) && g_widgetMgr.m_satNav.MovePrev()) ||
            (g_game.input.MenuDown(0) && g_widgetMgr.m_satNav.MoveNext())) {
            ShowTexts(false, false);
            if (g_widgetMgr.m_satNav.IsSelectedLocked()) {
                g_widgetMgr.m_prompts.SetPrompts(0x800000101ULL, 3);
                return;
            }
            g_widgetMgr.m_prompts.SetPrompts(0x800000105ULL, 3);
            return;
        }
        if (!g_game.input.MenuPressedY(0))
            return;
        g_sfx.PlayBack();
        goto backCode49;
    default:
        return;
    }
}
#endif

// FUNCTION: 0x000755d0
void CB3CrashNavPage::Release()
{
    m_mapPrepared = false;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
extern const unsigned short g_feBlankText[2] = { 32, 0 }; // 0x0038F358
bool g_mapBackgroundPending = false;                                // 0x004A1D46
// ==== end of data ====
