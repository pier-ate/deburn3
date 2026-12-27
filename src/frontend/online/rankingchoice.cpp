// The online records' first screen (CB3OnlineSelectTrackPage): picks what to show the records of, a track of one of the
// three regions or a crash event.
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
#include "game/raceobj.h"
#include "assets/trackregion.h"         // TrackIndexOf (FindTrackIndex 0x158640 expanded)
#include "assets/idlist.h"
#include "assets/events.h"
#include "assets/vehicledb.h"
#include "cg1/cgsid.h"
#include "frontend/fescreen.h"          // PlayFeStartSound, PlayFeBackSound
#include "frontend/felist.h"

extern const int g_optionTextIds[];     // 0x0039ED70 (.rdata: 36 text ids)
extern const float krItemTextCentreX[9];  // 0x00572104 the scale per item type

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
    if (g_feFade.m_screen == &g_screenMgr.m_loadingScreen) {
        g_feFade.Reset();
        g_feFade.m_loading = false;
    }
    g_feFade.m_screen = this;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 2;

    m_numCrashEvents = 0;
    int v = 0;
    do {
        m_crashEvents[m_numCrashEvents] = g_crashEventIds[v];
        m_crashEventTexts[m_numCrashEvents] = (v >= 0) ? 0x5ad + v : 0x47b;
        m_numCrashEvents++;
        v++;
    } while (v < kNumCrashEventIds);
    if (m_crashEventChoice >= m_numCrashEvents)
        m_crashEventChoice = 0;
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
                    text = 0x2CC;
                    break;
                case REGION_EU:
                    text = 0x2CD;
                    break;
                case REGION_AS:
                    text = 0x2CE;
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
    int pickedRegion = m_regions[m_region];
    m_numTracks = 0;
    for (int i = 0; i < g_game.trackList.count; i++) {
        CgsID id = g_game.trackList.ids[i];
        if (TrackIdRegion13(id) == pickedRegion) {
            m_tracks[m_numTracks] = id;
            int variant = TrackIndexOf(id);
            m_trackTexts[m_numTracks] = variant > -1 ? g_optionTextIds[variant] : 0x4E9;
            m_numTracks++;
        }
    }
    if (m_trackChoice >= m_numTracks)
        m_trackChoice = 0;
    g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[0x283]);
    static_cast<CB3OnlineSelectTrackPage *>(this)->ShowMenu(ROW_REGION);
    g_widgetMgr.m_background.Open(0);
    g_widgetMgr.m_prompts.Prepare(0x141, 3);
    g_widgetMgr.m_promptBar.Refresh();
    m_state = 0;
    return true;
}

// FUNCTION: 0x000b2820 ?Update@CB3OnlineSelectTrackPage@@
void CB3OnlineSelectTrackPage::Update()
{
    if (g_feFade.m_phase == 5) {
        switch (m_state) {
        case 0:
            UpdateMenu();
            break;
        case 1:
            UpdateScroll();
            break;
        }
    }
}

// FUNCTION: 0x000b2860 ?UpdateMenu@CB3OnlineSelectTrackPage@@QAEXXZ
// The menu's input. Accept on an enabled row stores the choice (a track or a crash event) and leaves the screen; back
// and MenuPressed10 leave too; up/down move the cursor and switch the accept prompt; left/right change the row's
// value (0xB2B90).
// The locals `timer` and `eventIdHigh` must stay, and the two ways back must be written differently.
void CB3OnlineSelectTrackPage::UpdateMenu()
{
    if (g_game.input.MenuAccept(0) && !m_options[m_cursor.pos].m_disabled) {
        switch (m_cursor.pos) {
        case ROW_TRACK: {
            int sel = m_trackChoice;
            float timer = g_feFadeDuration;
            m_kind = ROW_TRACK;
            m_track = m_tracks[sel];
            ((int *)&m_crashEvent)[0] = 0;
            int *eventIdHigh = &((int *)&m_crashEvent)[1];
            *eventIdHigh = 0;
            g_feFade.m_pad = g_game.input.acceptPad;
            g_feFade.m_result = 0;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = timer;
            g_feFade.m_phase = 3;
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
            g_feFade.m_result = 0;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = timer;
            g_feFade.m_phase = 3;
            g_feFade.m_pad = g_game.input.acceptPad;
            PlayFeStartSound();
            return;
        }
        default:
            return;
        }
    }
    if (g_game.input.MenuBack(0)) {
        g_feFade.m_result = 3;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 4;
        // PlayFeBackSound with the channel test inverted: must stay, it keeps this copy apart from the one below.
        if (!g_sfx.m_backStarted) {
            g_sfx.m_backStarted = true;
            if (!g_sfx.m_enabled)
                g_sfx.Play(g_sfx.m_frontEndBank, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
            else
                g_sfx.Play(g_sfx.m_gameBank, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
        }
        return;
    }
    if (g_game.input.MenuPressed10(0)) {
        OnlineScreenBack(0x24);
        return;
    }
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
        UpdateScroll();
    return;
moved:
    {
        CB3PromptsComponent &w = g_widgetMgr.m_prompts;
        if (!m_options[list->pos].m_disabled && list->pos != ROW_REGION) {
            unsigned __int64 flags = w.Raw<unsigned __int64>(0x10) | 4;
            w.SetPrompts(flags, 3);
        } else {
            unsigned __int64 flags = w.Raw<unsigned __int64>(0x10) & ~4ULL;
            w.SetPrompts(flags, 3);
        }
        g_sfx.PlayVertical();
    }
}

// FUNCTION: 0x000b2b90 ?UpdateScroll@CB3OnlineSelectTrackPage@@QAEXXZ
// Left/right: changes the value of the row under the cursor (1 track, 2 crash event, else the region, which
// also rebuilds the list of tracks).
void CB3OnlineSelectTrackPage::UpdateScroll()
{
    CONV_STACK_THIS();      // ONLY-MATCHING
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
        if (g_sfx.m_enabled)
            g_sfx.Play(g_sfx.m_gameBank, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, true, 0.0f);
        else
            g_sfx.Play(g_sfx.m_frontEndBank, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, false, 0.0f);
    }
    int old = *cur;
    CPad *pads[kNumPads];
    g_game.input.GetPads(pads, 0);
    for (char i = 0; i < kNumPads; i++) {
        CPad *pad = pads[i];
        if (pad && pad->menu.rep[0].pressed) {
            if (--*cur < 0)
                *cur = limit - 1;
            goto moved;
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
    unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[m_cursor.pos].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_vOptionsSelect.SetItem(m_cursor.pos, *cur, krItemTextCentreX[type]);
    if (row > ROW_REGION && row <= ROW_CRASH_EVENT)
        return;
    int region = m_regions[m_region];
    m_numTracks = 0;
    for (int i = 0; i < g_game.trackList.count; i++) {
        CgsID id = g_game.trackList.ids[i];
        char name[CGSID_MAX_CHARS + 1];
        CgsIDToString(id, name);
        int r;
        switch (name[0]) {
        case 'A':
            r = REGION_AS;
            break;
        case 'E':
            r = REGION_EU;
            break;
        default:
            r = (name[0] == 'U') ? REGION_US : REGION_NONE;
            break;
        }
        if (r == region) {
            m_tracks[m_numTracks] = id;
            int index = FindTrackIndex(id);
            m_trackTexts[m_numTracks] = index > -1 ? g_optionTextIds[index] : 0x4E9;
            m_numTracks++;
        }
    }
    m_trackChoice = 0;
    g_widgetMgr.m_vOptionsSelect.SetItemEnabled(ROW_TRACK, m_numTracks > 0);
    g_widgetMgr.m_vOptionsSelect.SetItemEnabled(ROW_CRASH_EVENT, m_numCrashEvents > 0);
    type = g_widgetMgr.m_vOptionsSelect.Items()[ROW_TRACK].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_vOptionsSelect.SetItem(ROW_TRACK, m_trackChoice, krItemTextCentreX[type]);
    type = g_widgetMgr.m_vOptionsSelect.Items()[ROW_CRASH_EVENT].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_vOptionsSelect.SetItem(ROW_CRASH_EVENT, m_crashEventChoice, krItemTextCentreX[type]);
}

// COption::InitChoice (0x78D50) as the game inlines it into the menu builders (cf. CB3MultiplayerGameOptionsPage).
static __forceinline void InitRowChoice(COption *row, const unsigned short *label, const int *texts, char count, char disabled, int choiceDisabled)
{
    row->label = label;
    row->m_choices = texts;
    row->count = count;
    row->kind = OPTION_CHOICE;
    row->m_disabled = disabled;
    row->m_choiceDisabled = choiceDisabled;
    row->shortened = 0;
}

// FUNCTION: 0x000b2e50 ?ShowMenu@CB3OnlineSelectTrackPage@@
// Sets the menu of three rows up from this screen's lists and switches them to the values the screen holds. A row
// without values is locked. Both arms must fill the whole row.
void CB3OnlineSelectTrackPage::ShowMenu(unsigned short count)
{
    CONV_STACK(count);      // ONLY-MATCHING
    CFeListPos *list = &m_cursor;
    list->pos = count;
    list->count = ROWS;
    COption *rows = m_options;
    InitRowChoice(rows, g_textBank->strings[0x2AD], m_regionTexts, (char)m_numRegions, 0, 0);
    COption *trackRow = &m_options[ROW_TRACK];
    int numTracks = m_numTracks;
    if (numTracks > 0)
        InitRowChoice(trackRow, g_textBank->strings[0x2BA], m_trackTexts, (char)numTracks, 0, 0);
    else
        InitRowChoice(trackRow, g_textBank->strings[0x2BA], m_trackTexts, (char)numTracks, 1, 0);
    COption *eventRow = &m_options[ROW_CRASH_EVENT];
    int numEvents = m_numCrashEvents;
    if (numEvents > 0)
        InitRowChoice(eventRow, g_textBank->strings[0x2BB], m_crashEventTexts, (char)numEvents, 0, 0);
    else
        InitRowChoice(eventRow, g_textBank->strings[0x2BB], m_crashEventTexts, (char)numEvents, 1, 0);
    g_widgetMgr.m_vOptionsSelect.OpenList((SMenuHeader *)list, g_k398CC0, (SMenuBody *)rows);
    unsigned char type = g_widgetMgr.m_vOptionsSelect.Items()[ROW_REGION].type;
    if (type != 0 && type != 6) {
        int on = m_region;
        g_widgetMgr.m_vOptionsSelect.SetItem(ROW_REGION, on, krItemTextCentreX[type]);
    }
    type = g_widgetMgr.m_vOptionsSelect.Items()[ROW_TRACK].type;
    if (type != 0 && type != 6) {
        int on = m_trackChoice;
        g_widgetMgr.m_vOptionsSelect.SetItem(ROW_TRACK, on, krItemTextCentreX[type]);
    }
    type = g_widgetMgr.m_vOptionsSelect.Items()[ROW_CRASH_EVENT].type;
    if (type != 0 && type != 6) {
        int on = m_crashEventChoice;
        g_widgetMgr.m_vOptionsSelect.SetItem(ROW_CRASH_EVENT, on, krItemTextCentreX[type]);
    }
}
