// SELECT OPTIONS for a single event (CB3SingleEventGameOptionsPage, g_screenMgr+0x2340): the player picks the region, the
// track and, in a race, the number of rivals. "Random" is the first entry of the lists. The rows depend on the kind of event
// (m_mode, g_gameSubMode): 0 race, 1 time attack, 2 road rage, 3 crash. For a crash event there is one row with the junction,
// but the flow opens another screen for those (flow/singleevent.cpp).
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
inline float UnplacedConstants243(float r) { return r * krPopupWidth; }
#include "core/vec2.h"
#include "core/rdataconst.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/menudesc.h"
#include "frontend/menuoption.h"            // COptionRange
#include "core/textbank.h"
#include "core/conv.h"
#include "frontend/fecommon.h"
#include "audio/sfxplayer.h"
#include "game/b3game.h"
#include "assets/events.h"
#include "assets/idlist.h"
#include "assets/trackregion.h"         // inline twins (Start expands Find/FindTrackIndex/GetRegion)
#include "game/input.h"

extern const float krItemTextCentreX[9];  // 0x00572104 where the value's text is centred, per kind of row

#include "profile/calculateddata.h"

#include "frontend/randomunlock.h"      // PickRandomCrashEvent, g_crashEventIds

// COption::InitChoice (0x78D50) as the game inlines it into the menu builders (cf. CB3MultiplayerGameOptionsPage).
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

// Opens the menu. The menu builders must keep both arguments in locals.
static __forceinline void OpenOptions(const CFeListPos *list, const COption *rows)
{
    g_widgetMgr.m_vOptionsSelect.OpenList((const SMenuHeader *)list, k240, rows);
}

// The menu for mode 2: the same body. Start keeps two separate arms that both call 0x8D490, as it has two equal mode
// tables (kStateMode1 / kStateMode2 below): two equal functions the linker folded (/OPT:ICF).
void CB3SingleEventGameOptionsPage::ShowMenuMode2(unsigned short count)
{
    CONV_STACK(count);
    CFeListPos *list = &m_cursor;
    list->pos = count;
    list->count = 2;
    COption *rows = m_options;
    InitChoiceInl(rows, g_textBank->strings[TEXT_OPTION_REGION], m_regionTexts, (char)m_numRegions, 0, 0);
    int numTracks = m_numTracks;
    if (numTracks > 1)
        InitChoiceInl(&m_options[1], g_textBank->strings[TEXT_OPTION_TRACK], m_trackTexts, (char)numTracks, 0, 0);
    else
        InitChoiceInl(&m_options[1], g_textBank->strings[TEXT_OPTION_TRACK], m_trackTexts, (char)numTracks, 1, 0);
    OpenOptions(list, rows);
    unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[0].kind;
    if (type != 0 && type != 6)
        g_widgetMgr.m_vOptionsSelect.SetItem(0, m_region, krItemTextCentreX[type]);
    type = g_widgetMgr.m_vOptionsSelect.Items()[1].kind;
    if (type != 0 && type != 6)
        g_widgetMgr.m_vOptionsSelect.SetItem(1, m_track, krItemTextCentreX[type]);
}
extern const int g_trackTextIds[];    // 0x0039ED70 (.rdata: 36 text ids)
CgsID PickRandomTrackB();               // 0x9AC40 (CB3OnlineGameOptionsPage)
CgsID __stdcall PickRandomTrackInRegion(int region);    // 0x9ADB0

// CIdList::GetRegion as Start expands it. The name buffer must have 13 bytes: CgsIDToString writes 12 characters and the
// NUL, and a bigger one changes the stack layout.
static __forceinline int TrackIdRegion8(CgsID id)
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

// FUNCTION: 0x0008c920 ?Start@CB3SingleEventGameOptionsPage@@
// Opens the event set-up screen: three pick lists, each
// with a random entry (text 0x2CB) first: the open crash events, the regions that have an open track and the open tracks
// of the chosen region; then the menu for the mode (two or three rows), the title (text 0x181) and the button prompts.
bool CB3SingleEventGameOptionsPage::Start(int mode)
{
    m_mode = mode;
    if (g_feFade.m_screen == &g_screenMgr.m_loadingScreen) {
        g_feFade.Reset();
        g_feFade.m_loading = false;
    }
    // ONLY-MATCHING: SetCurrentScreen's four stores must all be volatile, so that they stay together and in order.
    *(void *MATCH_VOLATILE *)&g_feFade.m_screen = this;
    *(MATCH_VOLATILE bool *)&g_feFade.m_startFlag = false;
    *(MATCH_VOLATILE float *)&g_feFade.m_timer = 0.0f;
    *(MATCH_VOLATILE int *)&g_feFade.m_phase = CFeFade::PHASE_FADE_IN;
    m_minOpponents = 0;
    m_maxOpponents = 5;

    m_crashEventTexts[0] = 0x2CB;
    m_crashEvents[0] = PickRandomCrashEvent();
    m_numCrashEvents = 1;
    int &countA = m_numCrashEvents;
    int i = 0;
    do {
        if (IsLocked(i))
            continue;
        m_crashEvents[countA] = g_crashEventIds[i];
        m_crashEventTexts[countA] = i >= 0 ? i + 0x5AD : 0x47B;
        countA++;
    } while (++i < 100);
    if (m_crashEvent >= countA)
        m_crashEvent = 0;

    int &countB = m_numRegions;
    m_regions[0] = REGION_NONE;
    m_regionTexts[0] = 0x2CB;
    countB = 1;
    for (int r = 0; r < 3; r++) {
        for (int i = 0; i < g_game.trackList.count; i++) {
            CgsID id = g_game.trackList.ids[i];
            if (IdListIndexOf(&g_game.trackList, id) < 0)
                continue;
            int t = TrackIndexOf(id);
            if (t != -1 && !g_calculatedData.m_trackOpen[t])
                continue;
            if (TrackIdRegion8(id) != r)
                continue;
            m_regions[countB] = r;
            int text;
            switch (r) {
            case REGION_US:
                text = TEXT_USA;
                break;
            case REGION_EU:
                text = TEXT_EUROPE;
                break;
            case REGION_AS:
                text = TEXT_FAR_EAST;
                break;
            default:
                text = 0;
                break;
            }
            m_regionTexts[countB] = text;
            countB++;
            break;
        }
    }
    if (m_region >= countB)
        m_region = 0;

    int &countC = m_numTracks;
    m_trackTexts[0] = 0x2CB;
    if (m_region == 0) {
        m_tracks[0] = PickRandomTrackB();
        countC = 1;
    } else {
        int region = m_regions[m_region];
        m_tracks[0] = PickRandomTrackInRegion(region);
        countC = 1;
        // ONLY-MATCHING: the count and the index must both be read again at the loop head.
        for (int i = 0; i < *(MATCH_VOLATILE int *)&g_game.trackList.count; i++) {
            CgsID id = g_game.trackList.ids[*(MATCH_VOLATILE int *)&i];
            if (IdListIndexOf(&g_game.trackList, id) < 0)
                continue;
            int t = TrackIndexOf(id);
            if (t != -1 && !g_calculatedData.m_trackOpen[t])
                continue;
            if (TrackIdRegion8(id) != region)
                continue;
            m_tracks[countC] = id;
            int index = TrackIndexOf(id);
            m_trackTexts[countC] = index > -1 ? g_trackTextIds[index] : 0x4E9;
            countC++;
        }
    }
    if (m_track >= countC)
        m_track = 0;

    g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[TEXT_SELECT_OPTIONS]);
    switch (m_mode) {                   // must read the stored mode, not `mode`

    case 1:
        ShowMenuTwo(0);
        break;
    case 2:
        ShowMenuMode2(0);
        break;
    case 3:
        ShowMenu(0);
        break;
    default:
        ShowMenuThree(0);
        break;
    }
    g_widgetMgr.m_background.Open(0);
    g_widgetMgr.m_prompts.Prepare(0x111, 3);
    g_widgetMgr.m_promptBar.Refresh();
    m_state = STATE_MENU;
    return true;
}

// FUNCTION: 0x0008cdb0
// Per-frame update: while the screen is in phase 5, runs the step for its sub-state.
void CB3SingleEventGameOptionsPage::Update()
{
    CONV_ALIGN_OBJ();       // ONLY-MATCHING
    if (g_feFade.m_phase == CFeFade::PHASE_SHOWN) {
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

// UpdateMenu must play the move cue through this helper, and its other sounds through SfxPlayInline: called directly,
// FindSound (0x1C9E50) takes its parameters in other registers.
static __forceinline void EventMoveCue()
{
    g_sfx.PlayVertical();
}

// FUNCTION: 0x0008cdf0 ?UpdateMenu@CB3SingleEventGameOptionsPage@@
// Phase-5 step in state 0: accept starts the selected event (mode 3: a crash event with its track, otherwise a race
// track), back leaves with the back cue, up/down move the selection with the move cue, left/right change the row's value.
void CB3SingleEventGameOptionsPage::UpdateMenu()
{
    unsigned short *selected = &m_cursor.pos;
    unsigned short *count = &m_cursor.count;
    if (g_game.input.MenuAccept(0)) {
        if (m_mode == 3) {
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
        g_feFade.m_phase = CFeFade::PHASE_FORWARD;
        if (!g_sfx.m_started) {
            g_sfx.m_started = true;
            if (g_sfx.m_enabled)
                SfxPlayInline(0, SOUND_SELECT, 0.4f, 1.0f, true, 0.0f);
            else
                SfxPlayInline(0, SOUND_SELECT, 0.4f, 1.0f, false, 0.0f);
        }
        return;
    }
    if (g_game.input.MenuBack(0)) {
        g_feFade.m_result = 3;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = CFeFade::PHASE_BACK;
        if (!g_sfx.m_backStarted) {
            g_sfx.m_backStarted = true;
            if (g_sfx.m_enabled)
                SfxPlayInline(g_sfx.m_gameBank, SOUND_BACK, 0.2f, 1.0f, true, 0.0f);
            else
                SfxPlayInline(g_sfx.m_frontEndBank, SOUND_BACK, 0.2f, 1.0f, false, 0.0f);
        }
        return;
    }
    if (g_game.input.MenuUp(0) && *selected != 0) {
        (*selected)--;
        EventMoveCue();
        return;
    }
    if (g_game.input.MenuDown(0) && (int)*selected + 1 < (int)*count) {
        (*selected)++;
        EventMoveCue();
        return;
    }
    if (g_game.input.MenuLeft(0) || g_game.input.MenuRight(0))
        UpdateScroll();
}

// The rows (CEventOptionsScreen::ERow) of the menu by mode.
static const int kStateMode0[3]  = { 0, 1, 3 };         // 0x392808
static const int kStateMode1[2]  = { 0, 1 };            // 0x392814
static const int kStateMode2[2]  = { 0, 1 };            // 0x39281C
static const int kStateMode3[1]  = { 2 };               // 0x392824

// FUNCTION: 0x0008d020 ?UpdateScroll@CB3SingleEventGameOptionsPage@@
// Left/right on the selected row of the event-setup screen: changes the
// row's value (wrapping), refreshes its item and, for the region row, rebuilds the track list
// (0x79590 is the same step on the other event screen).
void CB3SingleEventGameOptionsPage::UpdateScroll()
{
    CONV_STACK_THIS();
    int mode = m_mode;
    int *cur;
    int hi;
    int lo;
    int variant;
    switch (mode) {
    default:
        variant = kStateMode0[m_cursor.pos];
        break;
    case 3:
        variant = kStateMode3[m_cursor.pos];
        break;
    case 2:
        variant = kStateMode2[m_cursor.pos];
        break;
    case 1:
        variant = kStateMode1[m_cursor.pos];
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
    if (!g_sfx.m_verticalStarted) {      // CSfxPlayer::PlayVertical inlined
        g_sfx.m_verticalStarted = true;
        if (g_sfx.m_enabled)
            SfxPlayInline(g_sfx.m_gameBank, SOUND_VERTICAL, 0.6f, 1.0f, true, 0.0f);
        else
            SfxPlayInline(g_sfx.m_frontEndBank, SOUND_VERTICAL, 0.6f, 1.0f, false, 0.0f);
    }
    if (variant != ROW_REGION)
        return;

    if (m_region == 0) {
        m_tracks[0] = PickRandomTrackB();
        m_numTracks = 1;
    } else {
        int region = m_regions[m_region];
        m_tracks[0] = PickRandomTrackInRegion(region);
        m_numTracks = 1;
        for (int i = 0; i < g_game.trackList.count; i++) {
            CgsID id = g_game.trackList.ids[i];
            if (g_game.trackList.Find(id) < 0)
                continue;
            int t = FindTrackIndex(id);
            if (t != -1 && !g_calculatedData.m_trackOpen[t])
                continue;
            if (g_game.trackList.GetRegion(id) != region)
                continue;
            m_tracks[m_numTracks] = id;
            int index = FindTrackIndex(id);
            m_trackTexts[m_numTracks] = index > -1 ? g_trackTextIds[index] : 0x4E9;
            m_numTracks++;
        }
    }
    m_track = 0;
    mode = m_mode;
    if (mode >= 0 && mode <= 2) {
        g_widgetMgr.m_vOptionsSelect.SetItemEnabled(1, m_numTracks > 1);
        type = g_widgetMgr.m_vOptionsSelect.Items()[1].kind;
        if (type != 0 && type != 6)
            g_widgetMgr.m_vOptionsSelect.SetItem(1, m_track, krItemTextCentreX[type]);
    }
}

// COption::InitRange (0x78D90) inlined: a range entry over min..max.
static __forceinline void InitRangeInl(COption *o, const COptionRange *range, const unsigned short *label, bool disabled, const bool *choiceDisabled)
{
    o->label = label;
    o->choices = range;
    o->count = (char)(range->max - range->min);
    o->kind = OPTION_RANGE;
    o->disabled = disabled;
    o->choiceDisabled = choiceDisabled;
    o->shortened = 0;
}

// FUNCTION: 0x0008d330 ?ShowMenuThree@CB3SingleEventGameOptionsPage@@QAEXG@Z
// The track row must get a whole InitChoiceInl in each arm, although only `disabled` differs.
// The three-row variant of ShowMenuTwo: a third row for the number of opponents.
void CB3SingleEventGameOptionsPage::ShowMenuThree(unsigned short count)
{
    CONV_STACK(count);
    CFeListPos *list = &m_cursor;
    list->pos = count;
    list->count = 3;
    COption *rows = m_options;
    InitChoiceInl(rows, g_textBank->strings[TEXT_OPTION_REGION], m_regionTexts, (char)m_numRegions, 0, 0);
    int numTracks = m_numTracks;
    if (numTracks > 1)
        InitChoiceInl(&m_options[1], g_textBank->strings[TEXT_OPTION_TRACK], m_trackTexts, (char)numTracks, 0, 0);
    else
        InitChoiceInl(&m_options[1], g_textBank->strings[TEXT_OPTION_TRACK], m_trackTexts, (char)numTracks, 1, 0);
    InitRangeInl(&m_options[2], (const COptionRange *)&m_minOpponents, g_textBank->strings[TEXT_OPTION_RIVALS], 0, 0);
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

// FUNCTION: 0x0008d490 ?ShowMenuTwo@CB3SingleEventGameOptionsPage@@
// The two-row variant: the region and the track.
void CB3SingleEventGameOptionsPage::ShowMenuTwo(unsigned short count)
{
    CONV_STACK(count);
    CFeListPos *list = &m_cursor;
    list->pos = count;
    list->count = 2;
    COption *rows = m_options;
    InitChoiceInl(rows, g_textBank->strings[TEXT_OPTION_REGION], m_regionTexts, (char)m_numRegions, 0, 0);
    int numTracks = m_numTracks;
    if (numTracks > 1)
        InitChoiceInl(&m_options[1], g_textBank->strings[TEXT_OPTION_TRACK], m_trackTexts, (char)numTracks, 0, 0);
    else
        InitChoiceInl(&m_options[1], g_textBank->strings[TEXT_OPTION_TRACK], m_trackTexts, (char)numTracks, 1, 0);
    OpenOptions(list, rows);
    unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[0].kind;
    if (type != 0 && type != 6)
        g_widgetMgr.m_vOptionsSelect.SetItem(0, m_region, krItemTextCentreX[type]);
    type = g_widgetMgr.m_vOptionsSelect.Items()[1].kind;
    if (type != 0 && type != 6)
        g_widgetMgr.m_vOptionsSelect.SetItem(1, m_track, krItemTextCentreX[type]);
}

// FUNCTION: 0x0008d590
// The one-row variant for mode 3: only the list of crash events.
void CB3SingleEventGameOptionsPage::ShowMenu(unsigned short count)
{
    CONV_STACK(count);
    CFeListPos *list = &m_cursor;
    list->pos = count;
    list->count = 1;
    COption *rows = m_options;
    InitChoiceInl(rows, g_textBank->strings[TEXT_OPTION_JUNCTION], m_crashEventTexts, (char)m_numCrashEvents, 0, 0);
    OpenOptions(list, rows);
    unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[0].kind;
    if (type != 0 && type != 6)
        g_widgetMgr.m_vOptionsSelect.SetItem(0, m_crashEvent, krItemTextCentreX[type]);
}

// FUNCTION: 0x0008d630
// A random one of the unlocked crash events, or 0. The loops must stay do-while.
CgsID PickRandomCrashEvent()
{
    int count = 0;
    int i = 0;
    do {
        if (!IsLocked(i))
            count++;
        i++;
    } while (i < kNumUnlockables);

    if (count > 0) {
        int pick = g_feRandom.Int() % count;

        int n = 0;
        CgsID id;
        i = 0;
        do {
            id = g_crashEventIds[i];
            if (!IsLocked(i)) {
                if (pick == n)
                    return id;
                n++;
            }
            i++;
        } while (i < kNumUnlockables);
        return id;
    }
    return 0;
}
