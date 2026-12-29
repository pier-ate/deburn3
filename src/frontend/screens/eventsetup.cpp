// SELECT OPTIONS for a single event (CB3SingleEventGameOptionsPage, g_screenMgr+0x2340): the player picks the region, the
// track and, in a race, the number of rivals. "Random" is the first entry of the lists. The rows depend on the kind of event
// (m_mode, g_gameSubMode): 0 race, 1 time attack (a burning lap), 2 road rage, 3 crash. For a crash event there is
// one row with the junction, but the flow opens another screen for those (flow/singleevent.cpp).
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

extern const float krValueColumnX[9];  // 0x00572104 where the value's text is centred, per kind of row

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
    g_widgetMgr.m_vOptionsSelect.OpenList((const CFeListPos *)list, k240, rows);
}

// The menu for a road rage: the same body as a burning lap's, ShowBurningLapMenu. Start keeps two separate arms that both call
// 0x8D490, as it has two equal mode tables (kStateMode1 / kStateMode2 below): two equal functions the linker folded
// (/OPT:ICF).
void CB3SingleEventGameOptionsPage::ShowRoadRageMenu(unsigned short selected)
{
    CONV_STACK(selected);
    CFeListPos *list = &m_cursor;
    list->pos = selected;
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
    if (type != OPTION_ACTION && type != OPTION_YES_NO)
        g_widgetMgr.m_vOptionsSelect.SetItem(0, m_region, krValueColumnX[type]);
    type = g_widgetMgr.m_vOptionsSelect.Items()[1].kind;
    if (type != OPTION_ACTION && type != OPTION_YES_NO)
        g_widgetMgr.m_vOptionsSelect.SetItem(1, m_track, krValueColumnX[type]);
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
// Opens the event set-up screen for `mode` (SINGLE_): three pick lists, each
// with a random entry first: the open crash events, the regions that have an open track and the open tracks
// of the chosen region; then the menu for the mode (one to three rows), the title and the button prompts.
bool CB3SingleEventGameOptionsPage::Start(int mode)
{
    m_mode = mode;
    if (g_frontEndShared.m_screen == &g_screenMgr.m_loadingScreen) {
        g_frontEndShared.Reset();
        g_frontEndShared.m_loading = false;
    }
    // ONLY-MATCHING: SetCurrentScreen's four stores must all be volatile, so that they stay together and in order.
    *(void *MATCH_VOLATILE *)&g_frontEndShared.m_screen = this;
    *(MATCH_VOLATILE bool *)&g_frontEndShared.m_startFlag = false;
    *(MATCH_VOLATILE float *)&g_frontEndShared.m_timer = 0.0f;
    *(MATCH_VOLATILE int *)&g_frontEndShared.m_phase = CFrontEndShared::PHASE_FADE_IN;
    m_minOpponents = 0;
    m_maxOpponents = 5;

    m_crashEventTexts[0] = TEXT_RANDOM;
    m_crashEvents[0] = PickRandomCrashEvent();
    m_numCrashEvents = 1;
    int &numCrashEvents = m_numCrashEvents;
    int i = 0;
    do {
        if (IsCrashEventLocked(i))
            continue;
        m_crashEvents[numCrashEvents] = g_crashEventIds[i];
        m_crashEventTexts[numCrashEvents] = i >= 0 ? i + TEXT_CRASH_EVENT_NAME : TEXT_LOBBY_INVALID_GAME_ID;
        numCrashEvents++;
    } while (++i < 100);
    if (m_crashEvent >= numCrashEvents)
        m_crashEvent = 0;

    // The regions, as soon as one open track of theirs is found.
    int &numRegions = m_numRegions;
    m_regions[0] = REGION_NONE;
    m_regionTexts[0] = TEXT_RANDOM;
    numRegions = 1;
    for (int region = 0; region < 3; region++) {
        for (int i = 0; i < g_game.trackList.count; i++) {
            CgsID id = g_game.trackList.ids[i];
            if (IdListIndexOf(&g_game.trackList, id) < 0)
                continue;
            int trackIndex = TrackIndexOf(id);
            if (trackIndex != -1 && !g_calculatedData.m_trackOpen[trackIndex])
                continue;
            if (TrackIdRegion8(id) != region)
                continue;
            m_regions[numRegions] = region;
            int text;
            switch (region) {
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
            m_regionTexts[numRegions] = text;
            numRegions++;
            break;
        }
    }
    if (m_region >= numRegions)
        m_region = 0;

    // The tracks of the chosen region; with a random region there is only a random track.
    int &numTracks = m_numTracks;
    m_trackTexts[0] = TEXT_RANDOM;
    if (m_region == 0) {
        m_tracks[0] = PickRandomTrackB();
        numTracks = 1;
    } else {
        int region = m_regions[m_region];
        m_tracks[0] = PickRandomTrackInRegion(region);
        numTracks = 1;
        // ONLY-MATCHING: the count and the index must both be read again at the loop head.
        for (int i = 0; i < *(MATCH_VOLATILE int *)&g_game.trackList.count; i++) {
            CgsID id = g_game.trackList.ids[*(MATCH_VOLATILE int *)&i];
            if (IdListIndexOf(&g_game.trackList, id) < 0)
                continue;
            int trackIndex = TrackIndexOf(id);
            if (trackIndex != -1 && !g_calculatedData.m_trackOpen[trackIndex])
                continue;
            if (TrackIdRegion8(id) != region)
                continue;
            m_tracks[numTracks] = id;
            int index = TrackIndexOf(id);
            m_trackTexts[numTracks] = index > -1 ? g_trackTextIds[index] : TEXT_UNKNOWN_TRACK;
            numTracks++;
        }
    }
    if (m_track >= numTracks)
        m_track = 0;

    // The menu.
    g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_SELECT_OPTIONS]);
    switch (m_mode) {                   // must read the stored mode, not `mode`

    case SINGLE_BURNING_LAP:
        ShowBurningLapMenu(0);
        break;
    case SINGLE_ROAD_RAGE:
        ShowRoadRageMenu(0);
        break;
    case SINGLE_CRASH:
        ShowCrashMenu(0);
        break;
    default:
        ShowRaceMenu(0);
        break;
    }
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_DARK_MOVIE);
    g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_CONTINUE | HINT_CHANGE, PADARROW_UP_DOWN);
    g_widgetMgr.m_promptBar.Refresh();
    m_state = STATE_MENU;
    return true;
}

// FUNCTION: 0x0008cdb0
// Per-frame update: while the screen is shown, runs the step for its sub-state. Nothing sets STATE_SCROLL: UpdateMenu calls
// UpdateScroll itself.
void CB3SingleEventGameOptionsPage::Update()
{
    CONV_ALIGN_OBJ();       // ONLY-MATCHING
    if (g_frontEndShared.m_phase == CFrontEndShared::PHASE_SHOWN) {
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
// The step of STATE_MENU: accept keeps what is set (a crash event with its track, otherwise a track and the number of
// opponents) for the flow, which goes on to the choice of a car; back leaves with the back cue, up/down move the selection with
// the move cue, left/right change the row's value. The flow never opens the menu for a crash event.
void CB3SingleEventGameOptionsPage::UpdateMenu()
{
    unsigned short *selected = &m_cursor.pos;
    unsigned short *count = &m_cursor.count;
    if (g_game.input.MenuAccept(0)) {
        if (m_mode == SINGLE_CRASH) {
            m_crashEventId = m_crashEvents[m_crashEvent];
            m_trackId = GetEventTrack(m_crashEventId);
            m_numOpponents = 0;
        } else {
            m_trackId = m_tracks[m_track];
            m_crashEventId = 0;
            m_numOpponents = m_opponents;
        }
        g_frontEndShared.m_pad = g_game.input.acceptPad;
        g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE_0;
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_timer = g_feFadeDuration;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
        if (!g_sfx.m_selectStarted) {
            g_sfx.m_selectStarted = true;
            if (g_sfx.m_inGame)
                SfxPlayInline(0, SOUND_SELECT, 0.4f, 1.0f, true, 0.0f);
            else
                SfxPlayInline(0, SOUND_SELECT, 0.4f, 1.0f, false, 0.0f);
        }
        return;
    }
    if (g_game.input.MenuBack(0)) {
        g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_timer = g_feFadeDuration;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
        if (!g_sfx.m_backStarted) {
            g_sfx.m_backStarted = true;
            if (g_sfx.m_inGame)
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

// The rows (ROW_) of the menu by mode: a race, a burning lap, a road rage, a crash event. 0 = the region, 1 = the track,
// 2 = the crash event, 3 = the opponents.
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
    // What the selected row changes (ROW_), and the range of its values.
    int *value;
    int end;
    int first;
    int rowKind;
    switch (mode) {
    default:
        rowKind = kStateMode0[m_cursor.pos];
        break;
    case SINGLE_CRASH:
        rowKind = kStateMode3[m_cursor.pos];
        break;
    case SINGLE_ROAD_RAGE:
        rowKind = kStateMode2[m_cursor.pos];
        break;
    case SINGLE_BURNING_LAP:
        rowKind = kStateMode1[m_cursor.pos];
        break;
    }

    switch (rowKind) {
    default:
        end = m_numRegions;
        value = &m_region;
        first = 0;
        break;
    case ROW_OPPONENTS:
        value = &m_opponents;
        first = m_minOpponents;
        end = m_maxOpponents + 1;
        break;
    case ROW_CRASH_EVENT:
        end = m_numCrashEvents;
        value = &m_crashEvent;
        first = 0;
        break;
    case ROW_TRACK:
        end = m_numTracks;
        value = &m_track;
        first = 0;
        break;
    }

    // Left on one of player 1's pads (CInput::GetPads), or right.
    int old = *value;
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
        if (--*value < first)
            *value = end - 1;
    } else if (g_game.input.MenuRight(0)) {
        if (++*value >= end)
            *value = first;
    }
    if (*value == old)
        return;

    int row = m_cursor.pos;
    unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[row].kind;
    if (type != OPTION_ACTION && type != OPTION_YES_NO)
        g_widgetMgr.m_vOptionsSelect.SetItem(row, *value, krValueColumnX[type]);
    if (!g_sfx.m_verticalStarted) {      // CSfxPlayer::PlayVertical inlined
        g_sfx.m_verticalStarted = true;
        if (g_sfx.m_inGame)
            SfxPlayInline(g_sfx.m_gameBank, SOUND_VERTICAL, 0.6f, 1.0f, true, 0.0f);
        else
            SfxPlayInline(g_sfx.m_frontEndBank, SOUND_VERTICAL, 0.6f, 1.0f, false, 0.0f);
    }
    if (rowKind != ROW_REGION)
        return;

    // Another region: its tracks.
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
            int trackIndex = FindTrackIndex(id);
            if (trackIndex != -1 && !g_calculatedData.m_trackOpen[trackIndex])
                continue;
            if (g_game.trackList.GetRegion(id) != region)
                continue;
            m_tracks[m_numTracks] = id;
            int index = FindTrackIndex(id);
            m_trackTexts[m_numTracks] = index > -1 ? g_trackTextIds[index] : TEXT_UNKNOWN_TRACK;
            m_numTracks++;
        }
    }
    m_track = 0;
    mode = m_mode;
    if (mode >= SINGLE_RACE && mode <= SINGLE_ROAD_RAGE) {      // their second row is the track
        g_widgetMgr.m_vOptionsSelect.SetItemEnabled(1, m_numTracks > 1);
        type = g_widgetMgr.m_vOptionsSelect.Items()[1].kind;
        if (type != OPTION_ACTION && type != OPTION_YES_NO)
            g_widgetMgr.m_vOptionsSelect.SetItem(1, m_track, krValueColumnX[type]);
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

// FUNCTION: 0x0008d330 ?ShowRaceMenu@CB3SingleEventGameOptionsPage@@QAEXG@Z
// The track row must get a whole InitChoiceInl in each arm, although only `disabled` differs.
// The three-row variant of ShowBurningLapMenu: a third row for the number of opponents.
void CB3SingleEventGameOptionsPage::ShowRaceMenu(unsigned short selected)
{
    CONV_STACK(selected);
    CFeListPos *list = &m_cursor;
    list->pos = selected;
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
    if (type != OPTION_ACTION && type != OPTION_YES_NO)
        g_widgetMgr.m_vOptionsSelect.SetItem(0, m_region, krValueColumnX[type]);
    type = g_widgetMgr.m_vOptionsSelect.Items()[1].kind;
    if (type != OPTION_ACTION && type != OPTION_YES_NO)
        g_widgetMgr.m_vOptionsSelect.SetItem(1, m_track, krValueColumnX[type]);
    type = g_widgetMgr.m_vOptionsSelect.Items()[2].kind;
    if (type != OPTION_ACTION && type != OPTION_YES_NO)
        g_widgetMgr.m_vOptionsSelect.SetItem(2, m_opponents, krValueColumnX[type]);
}

// FUNCTION: 0x0008d490 ?ShowBurningLapMenu@CB3SingleEventGameOptionsPage@@
// The two-row variant: the region and the track.
void CB3SingleEventGameOptionsPage::ShowBurningLapMenu(unsigned short selected)
{
    CONV_STACK(selected);
    CFeListPos *list = &m_cursor;
    list->pos = selected;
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
    if (type != OPTION_ACTION && type != OPTION_YES_NO)
        g_widgetMgr.m_vOptionsSelect.SetItem(0, m_region, krValueColumnX[type]);
    type = g_widgetMgr.m_vOptionsSelect.Items()[1].kind;
    if (type != OPTION_ACTION && type != OPTION_YES_NO)
        g_widgetMgr.m_vOptionsSelect.SetItem(1, m_track, krValueColumnX[type]);
}

// FUNCTION: 0x0008d590
// The one-row variant for a crash event: only the list of junctions.
void CB3SingleEventGameOptionsPage::ShowCrashMenu(unsigned short selected)
{
    CONV_STACK(selected);
    CFeListPos *list = &m_cursor;
    list->pos = selected;
    list->count = 1;
    COption *rows = m_options;
    InitChoiceInl(rows, g_textBank->strings[TEXT_OPTION_JUNCTION], m_crashEventTexts, (char)m_numCrashEvents, 0, 0);
    OpenOptions(list, rows);
    unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[0].kind;
    if (type != OPTION_ACTION && type != OPTION_YES_NO)
        g_widgetMgr.m_vOptionsSelect.SetItem(0, m_crashEvent, krValueColumnX[type]);
}

// FUNCTION: 0x0008d630
// A random one of the unlocked crash events, or 0. The loops must stay do-while.
CgsID PickRandomCrashEvent()
{
    int count = 0;
    int i = 0;
    do {
        if (!IsCrashEventLocked(i))
            count++;
        i++;
    } while (i < kNumCrashEventIds);

    if (count > 0) {
        int pick = g_feRandom.Int() % count;

        int n = 0;
        CgsID id;
        i = 0;
        do {
            id = g_crashEventIds[i];
            if (!IsCrashEventLocked(i)) {
                if (pick == n)
                    return id;
                n++;
            }
            i++;
        } while (i < kNumCrashEventIds);
        return id;
    }
    return 0;
}
