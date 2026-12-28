// An event set-up screen (CB3MultiplayerGameOptionsPage, g_screenMgr+0x2A08): region, track and a number, or a crash event, much like
// CB3SingleEventGameOptionsPage but with another choice of tracks. Also the initialisers of menu options, two random picks of a track,
// and CMenuScreen::Reset.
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

// The file's own constants, in the game's order: the tables further down.

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants207(float r) { return r * krPopupWidth; }
#include "core/inobject.h"
#include "core/conv.h"
#include "core/rdataconst.h"
#include "core/textbank.h"
#include "frontend/menuoption.h"
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/menudesc.h"
#include "frontend/randomunlock.h"
#include "assets/idlist.h"
#include "assets/events.h"
#include "cg1/cgsid.h"
#include "audio/sfxplayer.h"
#include "game/raceobj.h"
#include "game/savegame.h"                           // SProfileRecord, g_profile
#include "frontend/fecommon.h"
#include "frontend/online/lobbypage.h"               // g_onlinePlayers
#include "frontend/flowviews.h"                      // CScreenView2A08 (0x78DD0)
#include "assets/trackregion.h"                      // TrackIdRegion

// FUNCTION: 0x00078d50
void COption::InitChoice(int textId, const void *choices, char count, bool disabled, const bool *choiceDisabled)
{
    label = g_textBank->strings[textId];
    this->choices = choices;
    this->count = count;
    kind = OPTION_CHOICE;
    this->disabled = disabled;
    this->choiceDisabled = choiceDisabled;
    shortened = 0;
}

// FUNCTION: 0x00078d90
void COption::InitRange(const COptionRange *range, int textId, bool disabled, const bool *choiceDisabled)
{
    label = g_textBank->strings[textId];
    this->range = range;
    count = range->max - range->min;
    kind = OPTION_RANGE;
    this->disabled = disabled;
    this->choiceDisabled = choiceDisabled;
    shortened = 0;
}

CgsID PickRandomTrackA();
CgsID __stdcall PickRandomTrackAInRegion(int region);
extern const int g_optionTextIds[];     // 0x0039ED70 (.rdata: 36 text ids)


// CIdList::IsEnabled (0x1575A0) on the track list, as an inline copy.
static __forceinline bool TrackListEnabled(CgsID id)
{
    for (int i = 0; i < g_game.trackList.count; i++) {
        if (g_game.trackList.ids[i] == id)
            return g_game.trackList.enabled[i] != 0;
    }
    return true;
}

// TrackAvailable with CIdList::IsEnabled / Find and FindTrackIndex written out; 0x78DD0 must use this one. The name
// buffer must have 13 bytes, here and in the next function.
static __forceinline bool TrackAvailableInl(CgsID id)
{
    char name[13];                      // 12 characters and the terminator
    CgsIDToString(id, name);
    if (name[3] == 'M')
        return false;
    if (TrackListEnabled(id))
        return false;
    if (IdListIndexOf(&g_game.trackList, id) < 0)
        return false;
    int variant = TrackIndexOf(id);
    return variant == -1 || g_calculatedData.m_trackOpen[variant];
}

// TrackIdRegion (assets/trackregion.h) with a 13-byte name buffer.
static __forceinline int TrackIdRegion13(CgsID id)
{
    char name[13];
    CgsIDToString(id, name);
    switch (name[0]) {
    case 'A':
        return REGION_AS;
    case 'E':
        return REGION_EU;
    }
    return name[0] == 'U' ? REGION_US : REGION_NONE;
}

// The track filter both loops of 0x78DD0 share: skip names with an 'M' in the fourth character, tracks
// that are enabled already or not in the list, and variants that are not open.
static __forceinline bool TrackAvailable(CgsID id)
{
    char name[16];
    CgsIDToString(id, name);
    if (name[3] == 'M')
        return false;
    if (g_game.trackList.IsEnabled(id))
        return false;
    if (g_game.trackList.Find(id) < 0)
        return false;
    int t = FindTrackIndex(id);
    return t == -1 || g_calculatedData.m_trackOpen[t];
}
CgsID PickRandomTrackA();
CgsID __stdcall PickRandomTrackAInRegion(int region);

// FUNCTION: 0x00078dd0 ?Prepare@CScreenView2A08@@QAE_NH@Z
// Sets the screen up; `value` is the mode: lists the unlocked crash events, the regions (US, EU, AS) that have a track to
// offer and the tracks of the chosen region, then builds the menu for the mode. "Random" (text 0x2CB) is the first
// entry of each list. Each of the two track loops must have its own counter.
// CScreenView2A08 is another view of the same object, g_screenMgr.m_multiplayerGameOptions.
bool CScreenView2A08::Prepare(int value)
{
    CB3MultiplayerGameOptionsPage *screen = (CB3MultiplayerGameOptionsPage *)this;
    screen->m_mode = value;
    if (g_feFade.m_screen == &g_screenMgr.m_loadingScreen) {
        g_feFade.Reset();
        g_feFade.m_loading = false;
    }
    g_feFade.m_screen = this;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 2;
    screen->m_minOpponents = 0;
    screen->m_maxOpponents = 4;
    if (screen->m_opponents > 4)
        screen->m_opponents = 4;
    screen->m_crashEventTexts[0] = 0x2CB;
    screen->m_crashEvents[0] = PickRandomCrashEvent();
    screen->m_numCrashEvents = 1;
    int i = 0;
    do {        // must stay a do-while
        if (!IsLocked(i)) {
            screen->m_crashEvents[screen->m_numCrashEvents] = g_crashEventIds[i];
            int text = i + 0x5AD;
            if (i < 0)
                text = 0x47B;
            screen->m_crashEventTexts[screen->m_numCrashEvents] = text;
            screen->m_numCrashEvents++;
        }
        i++;
    } while (i < 100);
    if (screen->m_crashEvent >= screen->m_numCrashEvents)
        screen->m_crashEvent = 0;
    screen->m_regions[0] = REGION_NONE;
    screen->m_regionTexts[0] = 0x2CB;
    screen->m_numRegions = 1;
    int region;
    for (region = 0; region < 3; region++) {
        for (int t = 0; t < g_game.trackList.count; t++) {
            CgsID id = g_game.trackList.ids[t];
            if (!TrackAvailableInl(id))
                continue;
            if (TrackIdRegion13(id) == region) {
                screen->m_regions[screen->m_numRegions] = region;
                int text;
                switch (region) {
                case REGION_US: text = 0x2CC; break;
                case REGION_EU: text = 0x2CD; break;
                case REGION_AS: text = 0x2CE; break;
                default:        text = 0;     break;
                }
                screen->m_regionTexts[screen->m_numRegions] = text;
                screen->m_numRegions++;
                break;
            }
        }
    }
    if (screen->m_region >= screen->m_numRegions)
        screen->m_region = 0;
    screen->m_trackTexts[0] = 0x2CB;
    if (screen->m_region == 0) {
        screen->m_tracks[0] = PickRandomTrackA();
        screen->m_numTracks = 1;
    } else {
        region = screen->m_regions[screen->m_region];
        screen->m_tracks[0] = PickRandomTrackAInRegion(region);
        screen->m_numTracks = 1;
        for (int t = 0; t < g_game.trackList.count; t++) {
            CgsID id = g_game.trackList.ids[t];
            if (!TrackAvailableInl(id))
                continue;
            if (TrackIdRegion13(id) == region) {
                screen->m_tracks[screen->m_numTracks] = id;
                int v = -1;
                for (int j = 0; j < kNumTrackVariants; j++) {
                    if (g_trackVariants[j] == id) {
                        v = j;
                        break;
                    }
                }
                screen->m_trackTexts[screen->m_numTracks] = v > -1 ? g_optionTextIds[v] : 0x4E9;
                screen->m_numTracks++;
            }
        }
    }
    if (screen->m_track >= screen->m_numTracks)
        screen->m_track = 0;
    switch (screen->m_mode) {
    case 2:
    case 3:
        screen->ShowMenuOneCol(0);
        break;
    default:
        screen->ShowMenuThreeCols(0);
        break;
    case 1:
        screen->ShowMenuTwoCols(0);
        break;
    }
    g_widgetMgr.m_background.Open(0);
    g_widgetMgr.m_prompts.Prepare(0x111, 3);
    g_widgetMgr.m_promptBar.Refresh();
    screen->m_state = CEventOptionsScreen::STATE_MENU;
    return true;
}

// FUNCTION: 0x00079320
// Slot 0: while the screen is idle, run the state's update.
void CB3MultiplayerGameOptionsPage::Update()
{
    CONV_ALIGN_NEED();      // ONLY-MATCHING
    if (g_feFade.m_phase == 5) {
        switch (m_state) {
        case STATE_MENU:
            UpdateMenu();
            break;
        case STATE_SCROLL:
            UpdateScroll();
            break;
        }
    }
}

// FUNCTION: 0x00079360 ?UpdateMenu@CB3MultiplayerGameOptionsPage@@
// State 0 of the screen: accept picks the chosen entry (a crash event for modes 2
// and 3, a track otherwise) and leaves with a sound, back leaves with the back sound, up/down
// move the selection and left/right change the row's value.
void CB3MultiplayerGameOptionsPage::UpdateMenu()
{
    if (g_game.input.MenuAccept(0)) {
        int mode = m_mode;
        if (mode >= 2 && mode <= 3) {
            m_crashEventId = m_crashEvents[m_crashEvent];
            m_trackId = GetEventTrack(m_crashEventId);
            m_numOpponents = 0;
        } else {
            m_trackId = m_tracks[m_track];
            m_crashEventId = 0;
            m_numOpponents = m_opponents;
        }
        g_feFade.m_pad = g_game.input.acceptPad;
        g_feFade.m_result = 0;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 3;
        if (!g_sfx.m_started) {
            g_sfx.m_started = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
        }
        return;
    }
    if (g_game.input.MenuBack(0)) {
        g_feFade.m_result = 3;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 4;
        if (!g_sfx.m_backStarted) {
            g_sfx.m_backStarted = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(g_sfx.m_gameBank, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_frontEndBank, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
        }
        return;
    }
    unsigned short *selected = &m_cursor.pos;
    unsigned short *count = &m_cursor.count;
    if (g_game.input.MenuUp(0) && *selected != 0) {
        (*selected)--;
        g_sfx.PlayVertical();
        return;
    }
    if (g_game.input.MenuDown(0) && (int)*selected + 1 < (int)*count) {
        (*selected)++;
        g_sfx.PlayVertical();
        return;
    }
    if (g_game.input.MenuLeft(0) || g_game.input.MenuRight(0))
        UpdateScroll();
}

extern const float krItemTextCentreX[9];  // 0x00572104 the scale per item type

// COption::InitChoice / InitRange as the game inlines them into the menu builders below.
static __forceinline void InitChoiceInl(COption *o, const unsigned short *label, const void *choices, char count, bool disabled, const bool *choiceDisabled)
{
    o->label = label;
    o->choices = choices;
    o->count = count;
    o->kind = OPTION_CHOICE;
    o->disabled = disabled;
    o->choiceDisabled = choiceDisabled;
    o->shortened = 0;
}

static __forceinline void InitRangeInl(COption *o, const COptionRange *range, const unsigned short *label, bool disabled, const bool *choiceDisabled)
{
    o->label = label;
    o->range = range;
    o->count = range->max - range->min;
    o->kind = OPTION_RANGE;
    o->disabled = disabled;
    o->choiceDisabled = choiceDisabled;
    o->shortened = 0;
}

// The rows (CEventOptionsScreen::ERow) of the menu by mode.
static const int kVariantMode0[3]  = { 0, 1, 3 };       // 0x3900E0
static const int kVariantMode1[2]  = { 0, 1 };          // 0x3900EC
static const int kVariantMode23[1] = { 2 };             // 0x3900F4

// FUNCTION: 0x00079590 ?UpdateScroll@CB3MultiplayerGameOptionsPage@@
// Left/right on the selected row of the event-setup screen: changes the
// row's value (wrapping), refreshes its item and, for the region row, rebuilds the track list.
// The `profile` local must come before `region`.
void CB3MultiplayerGameOptionsPage::UpdateScroll()
{
    CONV_STACK_THIS();
    int mode = m_mode;
    int *cur;
    int hi;
    int lo;
    int variant;
    switch (mode) {
    case 2:
    case 3:
        variant = kVariantMode23[m_cursor.pos];
        break;
    default:
        variant = kVariantMode0[m_cursor.pos];
        break;
    case 1:
        variant = kVariantMode1[m_cursor.pos];
        break;
    }

    switch (variant) {
    default:
        hi = m_numRegions;
        cur = &m_region;
        lo = 0;
        break;
    case ROW_OPPONENTS:
        cur = &m_opponents;
        lo = m_minOpponents;
        hi = m_maxOpponents + 1;
        break;
    case ROW_CRASH_EVENT:
        hi = m_numCrashEvents;
        cur = &m_crashEvent;
        lo = 0;
        break;
    case ROW_TRACK:
        hi = m_numTracks;
        cur = &m_track;
        lo = 0;
        break;
    }

    int old = *cur;
    CPad *pads[kNumPads];
    g_game.input.GetPads(pads, 0);
    bool left = false;
    for (char i = 0; i < kNumPads; i++) {
        if (pads[i] && pads[i]->menu.rep[kMenuLeft].pressed) {
            left = true;
            break;
        }
    }
    if (left) {
        if (--*cur < lo)
            *cur = hi - 1;
    } else if (g_game.input.MenuRight(0)) {
        if (++*cur >= hi)
            *cur = lo;
    }
    if (*cur == old)
        return;

    int row = m_cursor.pos;
    unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[row].kind;
    if (type != 0 && type != 6)
        g_widgetMgr.m_vOptionsSelect.SetItem(row, *cur, krItemTextCentreX[type]);
    if (variant != ROW_REGION)
        return;

    if (m_region == 0) {
        m_tracks[0] = PickRandomTrackA();
        m_numTracks = 1;
    } else {
        SProfileRecord *profile = g_profile;
        int region = m_regions[m_region];
        m_tracks[0] = PickRandomTrackAInRegion(region);
        m_numTracks = 1;
        for (int i = 0; i < g_game.trackList.count; i++) {
            CgsID id = g_game.trackList.ids[i];
            char name[CGSID_MAX_CHARS + 1];
            CgsIDToString(id, name);
            if (name[3] == 'M')
                continue;
            if (g_game.trackList.IsEnabled(id))
                continue;
            if (!profile->IsTrackOpen(id))
                continue;
            if (g_game.trackList.GetRegion(id) != region)
                continue;
            m_tracks[m_numTracks] = id;
            int index = FindTrackIndex(id);
            m_trackTexts[m_numTracks] = index > -1 ? g_optionTextIds[index] : 0x4E9;
            m_numTracks++;
        }
    }
    m_track = 0;
    mode = m_mode;
    if (mode >= 0 && mode <= 1) {
        g_widgetMgr.m_vOptionsSelect.SetItemEnabled(1, m_numTracks > 1);
        type = g_widgetMgr.m_vOptionsSelect.Items()[1].kind;
        if (type != 0 && type != 6)
            g_widgetMgr.m_vOptionsSelect.SetItem(1, m_track, krItemTextCentreX[type]);
    }
}

// Opens the menu. The menu builders must keep both arguments in locals.
static __forceinline void OpenOptions(const CFeListPos *list, const COption *rows)
{
    g_widgetMgr.m_vOptionsSelect.OpenList((const SMenuHeader *)list, k240, rows);
}

// FUNCTION: 0x00079880
// The second option must get a whole InitChoiceInl in each arm, although only disabled differs.
// Sets the three-column options menu up (header, three options) and applies the three items' values.
void CB3MultiplayerGameOptionsPage::ShowMenuThreeCols(unsigned short count)
{
    CONV_STACK(count);
    g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[0x14A]);
    CFeListPos *list = &m_cursor;
    list->pos = count;
    list->count = 3;
    COption *rows = m_options;
    InitChoiceInl(rows, g_textBank->strings[685], m_regionTexts, (char)m_numRegions, 0, 0);
    int numTracks = m_numTracks;
    if (numTracks > 1)
        InitChoiceInl(&m_options[1], g_textBank->strings[698], m_trackTexts, (char)numTracks, 0, 0);
    else
        InitChoiceInl(&m_options[1], g_textBank->strings[698], m_trackTexts, (char)numTracks, 1, 0);
    InitRangeInl(&m_options[2], (const COptionRange *)&m_minOpponents, g_textBank->strings[0x2B3], 0, 0);
    OpenOptions(list, rows);
    unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[0].kind;
    if (type != 0 && type != 6)
        g_widgetMgr.m_vOptionsSelect.SetItem(0, m_region, krItemTextCentreX[type]);
    type = g_widgetMgr.m_vOptionsSelect.Items()[1].kind;
    if (type != 0 && type != 6)
        g_widgetMgr.m_vOptionsSelect.SetItem(1, m_track, krItemTextCentreX[type]);
    type = g_widgetMgr.m_vOptionsSelect.Items()[2].kind;
    if (type != 0 && type != 6)
        g_widgetMgr.m_vOptionsSelect.SetItem(2, m_opponents, krItemTextCentreX[type]);
}

// FUNCTION: 0x00079a00
// The two-column variant of ShowMenuThreeCols (no third option, two items).
void CB3MultiplayerGameOptionsPage::ShowMenuTwoCols(unsigned short count)
{
    CONV_STACK(count);
    g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[0x14B]);
    CFeListPos *list = &m_cursor;
    list->pos = count;
    list->count = 2;
    COption *rows = m_options;
    InitChoiceInl(rows, g_textBank->strings[685], m_regionTexts, (char)m_numRegions, 0, 0);
    int numTracks = m_numTracks;
    if (numTracks > 1)
        InitChoiceInl(&m_options[1], g_textBank->strings[698], m_trackTexts, (char)numTracks, 0, 0);
    else
        InitChoiceInl(&m_options[1], g_textBank->strings[698], m_trackTexts, (char)numTracks, 1, 0);
    OpenOptions(list, rows);
    unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[0].kind;
    if (type != 0 && type != 6)
        g_widgetMgr.m_vOptionsSelect.SetItem(0, m_region, krItemTextCentreX[type]);
    type = g_widgetMgr.m_vOptionsSelect.Items()[1].kind;
    if (type != 0 && type != 6)
        g_widgetMgr.m_vOptionsSelect.SetItem(1, m_track, krItemTextCentreX[type]);
}

// FUNCTION: 0x00079b20
// The one-column variant of ShowMenuThreeCols for modes 2 and 3 (header text 0x14D, or 0x14E in mode 3):
// a single choice option, one item. Caller 0x78DD0 passes count 0.
void CB3MultiplayerGameOptionsPage::ShowMenuOneCol(unsigned short count)
{
    CONV_STACK(count);
    switch (m_mode) {
    case 2:
        goto plain;
    case 3:
        g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[0x14E]);
        break;
    default:
    plain:
        g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[0x14D]);
        break;
    }
    CFeListPos *list = &m_cursor;
    list->pos = count;
    list->count = 1;
    COption *rows = m_options;
    InitChoiceInl(rows, g_textBank->strings[0x2BB], m_crashEventTexts, (char)m_numCrashEvents, 0, 0);
    OpenOptions(list, rows);
    unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[0].kind;
    if (type != 0 && type != 6)
        g_widgetMgr.m_vOptionsSelect.SetItem(0, m_crashEvent, krItemTextCentreX[type]);
}

// FUNCTION: 0x00079bf0
// Picks a random track id among the listed tracks that are not enabled yet but are in the list and
// open in the profile (names with an 'M' in the fourth character are skipped). Callers 0x790B8, 0x796E1.
CgsID PickRandomTrackA()
{
    CgsID id;
    int count = 0;
    int i;
    char nameA[16];
    char nameB[16];
    for (i = 0; i < g_game.trackList.count; i++) {
        id = g_game.trackList.ids[i];
        CgsIDToString(id, nameA);
        if (nameA[3] == 'M')
            continue;
        if (g_game.trackList.IsEnabled(id))
            continue;
        if (g_game.trackList.Find(id) < 0)
            continue;
        int t = FindTrackIndex(id);
        if (t == -1 || g_calculatedData.m_trackOpen[t])
            count++;
    }
    int pick = g_feRandom.Int() % count;
    count = 0;      // must be the same variable again
    for (i = 0; i < g_game.trackList.count; i++) {
        id = g_game.trackList.ids[i];
        CgsIDToString(id, nameB);
        if (nameB[3] == 'M')
            continue;
        if (g_game.trackList.IsEnabled(id))
            continue;
        int f = -1;
        for (int j = 0; j < g_game.trackList.count; j++) {
            if (g_game.trackList.ids[j] == id) {
                f = j;
                break;
            }
        }
        if (f < 0)
            continue;
        int t = -1;
        for (int j = 0; j < kNumTrackVariants; j++) {
            if (g_trackVariants[j] == id) {
                t = j;
                break;
            }
        }
        if (t == -1 || g_calculatedData.m_trackOpen[t]) {
            if (pick == count)
                break;
            count++;
        }
    }
    return id;
}

// FUNCTION: 0x00079db0
// Same as PickRandomTrackA but only counts/picks tracks of the given region.
// Callers 0x790E4, 0x79732.
CgsID __stdcall PickRandomTrackAInRegion(int region)
{
    CgsID id;
    int count = 0;
    int i;
    char nameA[16];
    char nameB[16];
    for (i = 0; i < g_game.trackList.count; i++) {
        id = g_game.trackList.ids[i];
        if (TrackIdRegion(id) == region) {
            CgsIDToString(id, nameA);
            if (nameA[3] == 'M')
                continue;
            if (g_game.trackList.IsEnabled(id))
                continue;
            if (g_game.trackList.Find(id) < 0)
                continue;
            int t = FindTrackIndex(id);
            if (t == -1 || g_calculatedData.m_trackOpen[t])
                count++;
        }
    }
    int pick = g_feRandom.Int() % count;
    count = 0;      // must be the same variable again
    for (i = 0; i < g_game.trackList.count; i++) {
        id = g_game.trackList.ids[i];
        if (TrackIdRegion(id) == region) {
            CgsIDToString(id, nameB);
            if (nameB[3] == 'M')
                continue;
            if (g_game.trackList.IsEnabled(id))
                continue;
            int f = -1;
            for (int j = 0; j < g_game.trackList.count; j++) {
                if (g_game.trackList.ids[j] == id) {
                    f = j;
                    break;
                }
            }
            if (f < 0)
                continue;
            int t = -1;
            for (int j = 0; j < kNumTrackVariants; j++) {
                if (g_trackVariants[j] == id) {
                    t = j;
                    break;
                }
            }
            if (t == -1 || g_calculatedData.m_trackOpen[t]) {
                if (pick == count)
                    break;
                count++;
            }
        }
    }
    return id;
}

// FUNCTION: 0x00079ff0
// Empties a menu screen's item list (every id set to the placeholder text 0x128).
void CMenuScreen::Reset()
{
    m_cursor = 0;
    m_count = 0;
    m_titleId = 0x128;
    for (int i = 0; i < 10; i++) {
        m_textIds[i] = 0x128;
        m_alwaysDisabled[i] = true;
        m_multiOnly[i] = false;
    }
    m_singlePad = false;
}
