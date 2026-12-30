// The choice behind the last entry of the online records' menu (CB3OnlineSelectTrackPage): what to show the records of, a track of
// one of the three regions or a crash event.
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
inline float UnplacedConstants271(float r) { return r * krPopupWidth; }
#include "core/rdataconst.h"
#include "frontend/online/rankingchoice.h"
#include "frontend/widgetmgr.h"
#include "frontend/menudesc.h"
#include "core/textbank.h"
#include "core/conv.h"
#include "audio/sfxplayer.h"
#include "game/b3game.h"
#include "assets/trackregion.h"         // TrackIndexOf (FindTrackIndex 0x158640 expanded)
#include "assets/idlist.h"
#include "assets/events.h"
#include "assets/progressiondata.h"
#include "cg1/cgsid.h"
#include "frontend/fescreen.h"          // PlayFeStartSound, PlayFeBackSound
#include "frontend/felist.h"

extern const int g_trackTextIds[];     // 0x0039ED70 (.rdata: 36 text ids)
extern const float krValueColumnX[9];  // 0x00572104 where the value's text is centred, per kind of row

// TrackIdRegion (trackregion.h), but with a buffer of 13 bytes; that size must stay.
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

// FUNCTION: 0x000b2520
// Becomes the current screen: lists the crash events, one entry per region that has tracks and the tracks of the
// chosen region, then shows the menu.
bool COnlineScreenSelection::Prepare()
{
    if (g_frontEndShared.m_screen == &g_screenMgr.m_loadingScreen) {
        g_frontEndShared.Reset();
        g_frontEndShared.m_loading = false;
    }
    g_frontEndShared.m_screen = this;
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = 0.0f;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_FADE_IN;

    // The crash events.
    m_numCrashEvents = 0;
    int event = 0;
    do {
        m_crashEvents[m_numCrashEvents] = g_crashEventIds[event];
        m_crashEventTexts[m_numCrashEvents] = (event >= 0) ? TEXT_CRASH_EVENT_NAME + event : TEXT_LOBBY_INVALID_GAME_ID;
        m_numCrashEvents++;
        event++;
    } while (event < kNumCrashEventIds);
    if (m_crashEventChoice >= m_numCrashEvents)
        m_crashEventChoice = 0;
    // The regions that have a track.
    m_numRegions = 0;
    int region = 0;
    while (region < 3) {
        int i = 0;
        while (i < g_game.trackList.count) {
            if (TrackIdRegion13(g_game.trackList.ids[i]) == region) {
                m_regions[m_numRegions] = region;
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
                m_regionTexts[m_numRegions] = text;
                m_numRegions++;
                break;
            }
            i++;
        }
        region++;
    }
    if (m_region >= m_numRegions)
        m_region = 0;
    // The tracks of the chosen region.
    int pickedRegion = m_regions[m_region];
    m_numTracks = 0;
    for (int i = 0; i < g_game.trackList.count; i++) {
        CgsID id = g_game.trackList.ids[i];
        if (TrackIdRegion13(id) == pickedRegion) {
            m_tracks[m_numTracks] = id;
            int index = TrackIndexOf(id);
            m_trackTexts[m_numTracks] = index > -1 ? g_trackTextIds[index] : TEXT_UNKNOWN_TRACK;
            m_numTracks++;
        }
    }
    if (m_trackChoice >= m_numTracks)
        m_trackChoice = 0;
    // Shows the menu.
    g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_RECORDS]);
    static_cast<CB3OnlineSelectTrackPage *>(this)->ShowMenu(ROW_REGION);
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_DARK_MOVIE);
    g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_FRIENDS | HINT_CHANGE, PADARROW_UP_DOWN);
    g_widgetMgr.m_promptBar.Refresh();
    m_state = STATE_MENU;
    return true;
}

// FUNCTION: 0x000b2820 ?Update@CB3OnlineSelectTrackPage@@
void CB3OnlineSelectTrackPage::Update()
{
    if (g_frontEndShared.m_phase == CFrontEndShared::PHASE_SHOWN) {
        switch (m_state) {
        case STATE_MENU:
            UpdateMenu();
            break;
        case STATE_CHANGE_VALUE:
            ChangeValue();
            break;
        }
    }
}

// FUNCTION: 0x000b2860 ?UpdateMenu@CB3OnlineSelectTrackPage@@QAEXXZ
// The menu's input. Accept on an enabled row stores the choice (a track or a crash event) and leaves the screen; back
// leaves too, Y opens the friends list; up/down move the cursor and switch the accept prompt; left/right change the row's
// value (0xB2B90).
// The locals `timer` and `eventIdHigh` must stay, and the two ways back must be written differently.
void CB3OnlineSelectTrackPage::UpdateMenu()
{
    if (g_game.input.MenuAccept(0) && !m_options[m_cursor.pos].disabled) {
        switch (m_cursor.pos) {
        case ROW_TRACK: {
            int sel = m_trackChoice;
            float timer = g_feFadeDuration;
            m_kind = ROW_TRACK;
            m_track = m_tracks[sel];
            ((int *)&m_crashEvent)[0] = 0;
            int *eventIdHigh = &((int *)&m_crashEvent)[1];
            *eventIdHigh = 0;
            g_frontEndShared.m_pad = g_game.input.acceptPad;
            g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE_0;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = timer;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
            PlayFeStartSound();
            return;
        }
        case ROW_CRASH_EVENT: {
            int sel = m_crashEventChoice;
            m_kind = ROW_CRASH_EVENT;
            m_crashEvent = m_crashEvents[sel];
            CgsID track = GetEventTrack(m_crashEvent);
            float timer = g_feFadeDuration;
            m_track = track;
            g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE_0;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = timer;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
            g_frontEndShared.m_pad = g_game.input.acceptPad;
            PlayFeStartSound();
            return;
        }
        default:
            return;
        }
    }
    if (g_game.input.MenuBack(0)) {
        g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_timer = g_feFadeDuration;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
        // PlayFeBackSound with the channel test inverted: must stay, it keeps this copy apart from the one below.
        if (!g_sfx.m_backStarted) {
            g_sfx.m_backStarted = true;
            if (!g_sfx.m_inGame)
                g_sfx.Play(g_sfx.m_frontEndBank, SOUND_BACK, 0.2f, 1.0f, false, 0.0f);
            else
                g_sfx.Play(g_sfx.m_gameBank, SOUND_BACK, 0.2f, 1.0f, true, 0.0f);
        }
        return;
    }
    if (g_game.input.MenuPressedY(0)) {
        OnlineScreenBack(CFrontEndShared::RESULT_FRIENDS_LIST);
        return;
    }
    // Up and down share the code behind `moved`.
    CFeListPos *list;
    if (g_game.input.MenuUp(0)) {
        list = &m_cursor;
        if (list->pos != 0) {
            list->pos--;
            goto moved;
        }
    }
    if (g_game.input.MenuDown(0)) {
        list = &m_cursor;
        if (list->Next())
            goto moved;
    }
    if (g_game.input.MenuLeft(0) || g_game.input.MenuRight(0))
        ChangeValue();
    return;
moved:
    {
        CB3PromptsComponent &w = g_widgetMgr.m_prompts;
        if (!m_options[list->pos].disabled && list->pos != ROW_REGION) {
            unsigned __int64 flags = w.m_prompts | HINT_SELECT;
            w.SetPrompts(flags, PADARROW_UP_DOWN);
        } else {
            unsigned __int64 flags = w.m_prompts & ~(unsigned __int64)HINT_SELECT;
            w.SetPrompts(flags, PADARROW_UP_DOWN);
        }
        g_sfx.PlayVertical();
    }
}

// FUNCTION: 0x000b2b90 ?ChangeValue@CB3OnlineSelectTrackPage@@QAEXXZ
// Left/right: changes the value of the row under the cursor; another region also rebuilds the list of tracks.
void CB3OnlineSelectTrackPage::ChangeValue()
{
    CONV_STACK_THIS();      // ONLY-MATCHING
    // The value under the cursor and the number of its choices.
    int row = m_cursor.pos;
    int limit;
    int *cur;
    switch (row) {
    case ROW_TRACK:
        limit = m_numTracks;
        cur = &m_trackChoice;
        break;
    case ROW_CRASH_EVENT:
        limit = m_numCrashEvents;
        cur = &m_crashEventChoice;
        break;
    default:
        limit = m_numRegions;
        cur = &m_region;
        break;
    }
    if (!g_sfx.m_verticalStarted) {
        g_sfx.m_verticalStarted = true;
        if (g_sfx.m_inGame)
            g_sfx.Play(g_sfx.m_gameBank, SOUND_VERTICAL, 0.6f, 1.0f, true, 0.0f);
        else
            g_sfx.Play(g_sfx.m_frontEndBank, SOUND_VERTICAL, 0.6f, 1.0f, false, 0.0f);
    }
    // Left or right goes round through them.
    int old = *cur;
    CPad *pads[kNumPads];
    g_game.input.GetPads(pads, 0);
    for (char i = 0; i < kNumPads; i++) {
        CPad *pad = pads[i];
        if (pad && pad->menu.rep[kMenuLeft].pressed) {
            if (--*cur < 0)
                *cur = limit - 1;
            goto moved;                 // out of the loop, past the test for right
        }
    }
    if (g_game.input.MenuRight(0)) {
        *cur = *cur + 1;
        if (*cur >= limit)
            *cur = 0;
    }
moved:
    if (*cur == old)
        return;
    unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[m_cursor.pos].kind;
    if (type != OPTION_ACTION && type != OPTION_YES_NO)
        g_widgetMgr.m_vOptionsSelect.SetItem(m_cursor.pos, *cur, krValueColumnX[type]);
    if (row > ROW_REGION && row <= ROW_CRASH_EVENT)
        return;
    // Another region: its tracks, from the first one, and the two rows below shown again.
    int region = m_regions[m_region];
    m_numTracks = 0;
    for (int i = 0; i < g_game.trackList.count; i++) {
        CgsID id = g_game.trackList.ids[i];
        char name[CGSID_MAX_CHARS + 1];
        CgsIDToString(id, name);
        int trackRegion;
        switch (name[0]) {
        case 'A':
            trackRegion = REGION_AS;
            break;
        case 'E':
            trackRegion = REGION_EU;
            break;
        default:
            trackRegion = (name[0] == 'U') ? REGION_US : REGION_NONE;
            break;
        }
        if (trackRegion == region) {
            m_tracks[m_numTracks] = id;
            int index = FindTrackIndex(id);
            m_trackTexts[m_numTracks] = index > -1 ? g_trackTextIds[index] : TEXT_UNKNOWN_TRACK;
            m_numTracks++;
        }
    }
    m_trackChoice = 0;
    g_widgetMgr.m_vOptionsSelect.SetItemEnabled(ROW_TRACK, m_numTracks > 0);
    g_widgetMgr.m_vOptionsSelect.SetItemEnabled(ROW_CRASH_EVENT, m_numCrashEvents > 0);
    type = g_widgetMgr.m_vOptionsSelect.Items()[ROW_TRACK].kind;
    if (type != OPTION_ACTION && type != OPTION_YES_NO)
        g_widgetMgr.m_vOptionsSelect.SetItem(ROW_TRACK, m_trackChoice, krValueColumnX[type]);
    type = g_widgetMgr.m_vOptionsSelect.Items()[ROW_CRASH_EVENT].kind;
    if (type != OPTION_ACTION && type != OPTION_YES_NO)
        g_widgetMgr.m_vOptionsSelect.SetItem(ROW_CRASH_EVENT, m_crashEventChoice, krValueColumnX[type]);
}

// COption::InitChoice (0x78D50) as the game inlines it into the menu builders (cf. CB3MultiplayerGameOptionsPage).
static __forceinline void InitRowChoice(COption *row, const unsigned short *label, const int *texts, char count, bool disabled, const bool *choiceDisabled)
{
    row->label = label;
    row->choices = texts;
    row->count = count;
    row->kind = OPTION_CHOICE;
    row->disabled = disabled;
    row->choiceDisabled = choiceDisabled;
    row->shortened = 0;
}

// FUNCTION: 0x000b2e50 ?ShowMenu@CB3OnlineSelectTrackPage@@
// Sets the menu of three rows up from this screen's lists and switches them to the values the screen holds. A row
// without values is locked. Both arms must fill the whole row.
void CB3OnlineSelectTrackPage::ShowMenu(unsigned short selected)
{
    CONV_STACK(selected);      // ONLY-MATCHING
    CFeListPos *list = &m_cursor;
    list->pos = selected;
    list->count = ROWS;
    COption *rows = m_options;
    InitRowChoice(rows, g_textBank->strings[TEXT_OPTION_REGION], m_regionTexts, (char)m_numRegions, 0, 0);
    COption *trackRow = &m_options[ROW_TRACK];
    int numTracks = m_numTracks;
    if (numTracks > 0)
        InitRowChoice(trackRow, g_textBank->strings[TEXT_OPTION_TRACK], m_trackTexts, (char)numTracks, 0, 0);
    else
        InitRowChoice(trackRow, g_textBank->strings[TEXT_OPTION_TRACK], m_trackTexts, (char)numTracks, 1, 0);
    COption *eventRow = &m_options[ROW_CRASH_EVENT];
    int numEvents = m_numCrashEvents;
    if (numEvents > 0)
        InitRowChoice(eventRow, g_textBank->strings[TEXT_OPTION_JUNCTION], m_crashEventTexts, (char)numEvents, 0, 0);
    else
        InitRowChoice(eventRow, g_textBank->strings[TEXT_OPTION_JUNCTION], m_crashEventTexts, (char)numEvents, 1, 0);
    g_widgetMgr.m_vOptionsSelect.OpenList((CFeListPos *)list, k240, rows);
    unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[ROW_REGION].kind;
    if (type != OPTION_ACTION && type != OPTION_YES_NO) {
        int choice = m_region;
        g_widgetMgr.m_vOptionsSelect.SetItem(ROW_REGION, choice, krValueColumnX[type]);
    }
    type = g_widgetMgr.m_vOptionsSelect.Items()[ROW_TRACK].kind;
    if (type != OPTION_ACTION && type != OPTION_YES_NO) {
        int choice = m_trackChoice;
        g_widgetMgr.m_vOptionsSelect.SetItem(ROW_TRACK, choice, krValueColumnX[type]);
    }
    type = g_widgetMgr.m_vOptionsSelect.Items()[ROW_CRASH_EVENT].kind;
    if (type != OPTION_ACTION && type != OPTION_YES_NO) {
        int choice = m_crashEventChoice;
        g_widgetMgr.m_vOptionsSelect.SetItem(ROW_CRASH_EVENT, choice, krValueColumnX[type]);
    }
}
