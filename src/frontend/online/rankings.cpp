// The online leaderboard screen: one of nine boards (Burnout points, crash total, takedowns, distances, records per track and
// per crash junction), shown from the top, around the player's own rank or for the player's friends, five ranks at a time.
#include "core/consts/barrier.h"
#include "core/consts/units.h"
#include "core/consts/allmaths.h"
#include "core/consts/worldaxes.h"
#include "core/consts/unitscale.h"
#include "core/consts/matrixaxes.h"
#include "core/consts/randomfloat.h"
#include "core/consts/frametime.h"
#include "core/consts/smallranges.h"
#include "core/consts/objectaxes.h"
#include "core/consts/speeds.h"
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
#include "core/consts/highlightfade.h"
#include "core/inobject.h"
#include "frontend/online/rankings.h"
#include "net/netsession.h"
#include "audio/sfxplayer.h"
#include "game/b3game.h"
#include "assets/progressiondata.h"    // FindCrashEventIndex
#include "camera/tracktables.h"         // FindTrackIndex
#include "frontend/fetext.h"            // FormatMoney, FormatTime
#include "cg1/wstring.h"
#include "cg1/unicode.h"
#include "frontend/fecommon.h"          // FormatDistanceText
#include "frontend/fesprite.h"          // g_frontEndShared.m_text
#include "frontend/online/boardinput.h"                // g_frontEndShared.m_strings.m_next
#include <stdlib.h>
#include "core/conv.h"
#include "core/maths.h"                 // Max
#include "game/savegame.h"              // g_profile, g_progress
#include "camera/cartables.h"           // GetCarId
#include "frontend/fedraw.h"            // DrawFeIconBox, SizeFeIconBox
#include "cg1/cgsid.h"
#include <string.h>
#include "render/graphicsmgr.h"

#include "core/vec2init.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory: do not rename.
// What BuildTable uses them for: krCellTextHeight is the height of every text, krRankRowHeight
// that of the ranks' rows, krOwnRowGap, krCaptionRowGap, krFirstRankRowGap and krRankRowGap are the gaps above the rows,
// krPositionColumnGap, krBoardColumnGap and krPlayerNameGap those left of the columns.
const float krOwnRowGap   = 0.0f;
const float krHeadingIndent     = 0.0f;
const float krRankRowHeight     = 32.0f;
const float krCaptionRowGap     = 18.0f;
const float krFirstRankRowGap     = 2.0f;
const float krRankRowGap    = 8.0f;
const float krPositionColumnGap         = 12.0f;
const float krBoardColumnGap            = 5.0f;
const float krPlayerNameGap        = 20.0f;
const float krCellTextHeight = 26.0f;

const float krTableLeft = krTilePixels * 3.0f;                          // 0x0056F41C 48
const float krResultTableTopEdge = krTilePixels * 7.0f;                 // 0x0056F404 112
const float krBoardSizeX = krTilePixels * 34.0f;                        // 0x0056F484 544
const float krTableSizeY = krTilePixels * 17.0f;                        // 0x0056F42C 272
const float krScrollBarHeightInPixels = krTilePixels * 14.0f;           // 0x0056F474 224
const CVec2 kScrollBarAnchor(600.0f, 160.0f);                           // 0x00405D40
const CVec2 kScrollBarPivot(0.5f, 0.0f);                                // 0x00405D48

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants270(float r) { return r * krHeadingIndent + r * krPopupWidth; }
extern int g_rankBoardIds[];            // 0x003EB0A8 the server's board number for each board 0..8

// FUNCTION: 0x000b23f0
// Formats the value of leaderboard entry `rank` into dst: the field text is a plain number
// that is shown as a count, money, a distance, or a time in milliseconds by board (an EBoard; "-" stays text).
void __stdcall FormatRankField(int rank, unsigned short *dst, int board)
{
    CONV_STACK(dst);
    CONV_STACK(board);
    char fieldText[0x20];
    if (rank >= 0 && rank < RankQueryCount(g_netSession.m_lobby.m_rankQuery))
        RankQueryGetField(g_netSession.m_lobby.m_rankQuery, 2, rank, fieldText, 0x20);
    if (strcmp(fieldText, "-") == 0) {
        Utf8ToUnicode(fieldText, dst, 0x20);
        return;
    }
    int value = atoi(fieldText);
    switch (board) {
    case CB3OnlineRecordsDisplayMenuPage::BOARD_TOP_DRIVERS:
    case CB3OnlineRecordsDisplayMenuPage::BOARD_ONLINE_TAKEDOWNS:
    case CB3OnlineRecordsDisplayMenuPage::BOARD_TRACK_TAKEDOWNS:
        {
            unsigned magnitude = value;
            UTF16 *out = dst;
            if (value < 0) {
                magnitude = -value;
                *out++ = g_minusSign;
            }
            IntToWStr(out, magnitude, 1, g_thousandSep);
        }
        break;
    case CB3OnlineRecordsDisplayMenuPage::BOARD_ONCOMING:
    case CB3OnlineRecordsDisplayMenuPage::BOARD_DRIFT:
        FormatDistanceText(dst, (float)value);
        break;
    case CB3OnlineRecordsDisplayMenuPage::BOARD_LAP_TIME:
        FormatTime(dst, (float)value * 0.001f);
        break;
    case CB3OnlineRecordsDisplayMenuPage::BOARD_CRASH_MASTERS:
    case CB3OnlineRecordsDisplayMenuPage::BOARD_CRASH:
    case CB3OnlineRecordsDisplayMenuPage::BOARD_TEAM_CRUSH:
        FormatMoney(dst, value);
        break;
    }
}

// Profile / record helpers the results screen reads (profile.cpp, profile/records.cpp).
struct SProfileRecord;
struct SGameProgress;
CgsID GetFavouriteVehicleID();                                 // 0x0001BD10 (the profile's favourite car)
CgsID GetLongestOncomingVehicle(const SProfileRecord *profile);        // 0x0001BAB0
CgsID GetLongestDriftVehicle(const SProfileRecord *profile);        // 0x0001BBA0
#include "profile/records.h"
STrackRecords *__stdcall TrackRecords(SRecords *records, CgsID track);   // 0x0001EF80 (profile/records.cpp)
SEventRecords *__stdcall EventRecords(SRecords *records, CgsID event);   // 0x0001EFB0
// The player's own records of a board's track or crash junction.
static __forceinline STrackRecords *TrackRec(CB3OnlineRecordsDisplayMenuPage *s) { return TrackRecords((SRecords *)&g_progress, s->m_key); }
static __forceinline SEventRecords *EventRec(CB3OnlineRecordsDisplayMenuPage *s) { return EventRecords((SRecords *)&g_progress, s->m_key); }
#include "profile/calculateddata.h"
struct CFeIconXform; struct CFeStyledCell; struct CFeTextCell;      // cell callback argument types (cg1/fenode.h)
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);                              // 0x001C3750 (a draw callback)
void FeGetCellTextSize(CVec2 *out, int unused, CFeStyledCell *cell);                              // 0x001C4750 (a draw callback)

// The sign and digits of a signed count.
static __forceinline void FormatSignedCount(unsigned short *dst, int value)
{
    if (value < 0) {
        value = -value;
        *dst++ = g_minusSign;
    }
    IntToWStr(dst, value, 1, g_thousandSep);
}

// FUNCTION: 0x000b1a70 ?FillOwnRow@CB3OnlineRecordsDisplayMenuPage@@QAEXXZ
// Fills the player's own row at the top (rank, value, car and cell callbacks): from the player's leaderboard entry
// when there is one, else from the saved profile and records.
void CB3OnlineRecordsDisplayMenuPage::FillOwnRow()
{
    CLobbyClient *lobby = &g_netSession.m_lobby;
    int ownEntry = lobby->FindOwnRankEntry();
    unsigned short *valueText = m_texts[ROW_OWN][COL_VALUE];
    char field[0x20];
    if (ownEntry != -1) {
        int entry = lobby->FindOwnRankEntry();
        if (entry != -1 && entry >= 0 && entry < RankQueryCount(lobby->m_rankQuery))
            RankQueryGetField(lobby->m_rankQuery, 0, entry, field, 0x20);
        Utf8ToUnicode(field, m_texts[ROW_OWN][COL_POSITION], 0x20);
        FormatRankField(ownEntry, valueText, m_board);
        m_carIcons[ROW_OWN].id = 0;
        entry = lobby->FindOwnRankEntry();
        if (entry != -1 && entry >= 0 && entry < RankQueryCount(lobby->m_rankQuery)) {
            if (RankQueryGetField(lobby->m_rankQuery, 3, entry, field, 0x20)) {
                int carIndex = atoi(field);
                if (carIndex >= 0 && carIndex < 0x43)
                    m_carIcons[ROW_OWN].id = GetCarId(carIndex);
            }
        }
        if (m_board == BOARD_ONCOMING)
            lobby->GetRankField(5, ownEntry, field, 0x20);
        else if (m_board == BOARD_TEAM_CRUSH)
            lobby->GetRankField(6, ownEntry, field, 0x20);
        else
            lobby->GetRankField(4, ownEntry, field, 0x20);
        Utf8ToUnicode(field, m_texts[ROW_OWN][COL_COUNTRY], 0x20);
    } else {
        Utf8ToUnicode("-", m_texts[ROW_OWN][COL_POSITION], 0x20);
        Utf8ToUnicode("-", m_texts[ROW_OWN][COL_COUNTRY], 0x20);
        switch (m_board) {
        case BOARD_TOP_DRIVERS:
            FormatSignedCount(valueText, g_profile->burnoutPoints);
            m_carIcons[ROW_OWN].id = GetFavouriteVehicleID();
            break;
        case BOARD_CRASH_MASTERS:
            FormatMoney(valueText, g_profile->crashDamage);
            m_carIcons[ROW_OWN].id = GetFavouriteVehicleID();
            break;
        case BOARD_ONLINE_TAKEDOWNS:
            FormatSignedCount(valueText, g_profile->onlineTakedowns);
            m_carIcons[ROW_OWN].id = GetFavouriteVehicleID();
            break;
        case BOARD_ONCOMING:
            FormatDistanceText(valueText, g_calculatedData.m_oncomingDistance);
            m_carIcons[ROW_OWN].id = GetLongestOncomingVehicle(g_profile);
            break;
        case BOARD_DRIFT:
            FormatDistanceText(valueText, g_calculatedData.m_driftDistance);
            m_carIcons[ROW_OWN].id = GetLongestDriftVehicle(g_profile);
            break;
        case BOARD_TRACK_TAKEDOWNS:
            FormatSignedCount(valueText, TrackRec(this)->tables[1].rows[0].value);
            m_carIcons[ROW_OWN].id = GetCarId((unsigned char)TrackRec(this)->tables[1].rows[0].car);
            break;
        case BOARD_LAP_TIME:
            FormatTime(valueText, *(float *)&TrackRec(this)->tables[0].rows[0].value);
            m_carIcons[ROW_OWN].id = GetCarId((unsigned char)TrackRec(this)->tables[0].rows[0].car);
            break;
        case BOARD_CRASH:
            FormatMoney(valueText, EventRec(this)->crashTotals.rows[0].value);
            m_carIcons[ROW_OWN].id = GetCarId((unsigned char)EventRec(this)->crashTotals.rows[0].car);
            break;
        case BOARD_TEAM_CRUSH:
            FormatMoney(valueText, EventRec(this)->results.rows[0].value);
            m_carIcons[ROW_OWN].id = GetCarId((unsigned char)EventRec(this)->results.rows[0].car);
            break;
        }
    }
    if (m_carIcons[ROW_OWN].id != 0) {
        m_cells[ROW_OWN][COL_CAR].draw = (PTableCellCb)DrawFeIconBox;
        m_cells[ROW_OWN][COL_CAR].measure = (PTableCellCb)SizeFeIconBox;
    } else {
        m_cells[ROW_OWN][COL_CAR].draw = 0;
        m_cells[ROW_OWN][COL_CAR].measure = 0;
    }
    m_cells[ROW_OWN][COL_NAME].draw = (PTableCellCb)DrawFeCellFitB;
    m_cells[ROW_OWN][COL_NAME].measure = (PTableCellCb)FeGetCellTextSize;
    m_cells[ROW_OWN][COL_POSITION].draw = (PTableCellCb)DrawFeCellFitB;
    m_cells[ROW_OWN][COL_POSITION].measure = (PTableCellCb)FeGetCellTextSize;
    m_cells[ROW_OWN][COL_VALUE].draw = (PTableCellCb)DrawFeCellFitB;
    m_cells[ROW_OWN][COL_VALUE].measure = (PTableCellCb)FeGetCellTextSize;
    m_cells[ROW_OWN][COL_COUNTRY].draw = (PTableCellCb)DrawFeCellFitB;
    m_cells[ROW_OWN][COL_COUNTRY].measure = (PTableCellCb)FeGetCellTextSize;
}


// SetupRankingData must call FormatRankField through this helper: called directly, functions further down take their
// parameters in other registers.
static __forceinline void FormatRankFieldW(int rank, unsigned short *dst, int board)
{
    FormatRankField(rank, dst, board);
}

// FUNCTION: 0x000b1ea0 ?SetupRankingData@@YG_NPAVCB3OnlineRecordsDisplayMenuPage@@H@Z
// Fills the visible leaderboard rows (at most five) from rank entry `first`: per row the cell colours (darker for an empty rank, "-"),
// the five cell texts, the draw callbacks and the car icon. With no entries it shows the failure
// prompt and returns false; otherwise it takes one off the cursor if that is not below the number of rows shown (only one,
// however far it is off), and (re)opens the list widget.
// The grid must be indexed [row][col] with the variable, even where the column is known.
bool __stdcall SetupRankingData(CB3OnlineRecordsDisplayMenuPage *screen, int first)
{
    if (RankQueryCount(g_netSession.m_lobby.m_rankQuery) <= 0) {
        screen->m_phase = CB3OnlineRecordsDisplayMenuPage::PHASE_FAILED;
        g_netSession.m_lobby.m_failed = false;
        g_netSession.m_lobby.m_busy = false;
        g_netSession.m_lobby.m_requestDone = true;
        if (g_widgetMgr.m_messageBox.m_active)
            g_widgetMgr.m_messageBox.DoRelease();
        const unsigned short *const *strings = g_textBank->strings;
        const unsigned short *text = strings[TEXT_NO_RANKINGS_FOUND];
        const unsigned short *button1 = 0;
        const unsigned short *button2 = 0;
        if (g_promptButtons[MSGBOX_OK].first <= 9)
            button1 = strings[g_buttonTextIds[g_promptButtons[MSGBOX_OK].first]];
        if (g_promptButtons[MSGBOX_OK].second <= 9)
            button2 = strings[g_buttonTextIds[g_promptButtons[MSGBOX_OK].second]];
        g_widgetMgr.m_messageBox.SetPromptTexts(MSGBOX_OK, text, button1, button2, ANSWER_OK, false);
        return false;
    }
    int shown = Min(5, RankQueryCount(g_netSession.m_lobby.m_rankQuery));
    {
        for (int row = CB3OnlineRecordsDisplayMenuPage::ROW_FIRST_RANK; row < shown + CB3OnlineRecordsDisplayMenuPage::ROW_FIRST_RANK; row++, first++) {
            SOnlineCarIcon *icon = &screen->m_carIcons[row];
            for (int col = 0; col < CB3OnlineRecordsDisplayMenuPage::COLS; col++) {
                char field[0x20];
                if (col == CB3OnlineRecordsDisplayMenuPage::COL_POSITION) {
                    if (first >= 0 && first < RankQueryCount(g_netSession.m_lobby.m_rankQuery))
                        RankQueryGetField(g_netSession.m_lobby.m_rankQuery, 0, first, field, 0x20);
                    if (strcmp(field, "-") == 0) {
                        screen->m_labels[row][0].colour = g_frontEndShared.m_dimmed;
                        screen->m_labels[row][1].colour = g_frontEndShared.m_dimmed;
                        screen->m_labels[row][2].colour = g_frontEndShared.m_dimmed;
                        screen->m_labels[row][3].colour = g_frontEndShared.m_dimmed;
                        screen->m_labels[row][4].colour = g_frontEndShared.m_dimmed;
                    } else {
                        screen->m_labels[row][0].colour = g_frontEndShared.colour;
                        screen->m_labels[row][1].colour = g_frontEndShared.colour;
                        screen->m_labels[row][2].colour = g_frontEndShared.colour;
                        screen->m_labels[row][3].colour = g_frontEndShared.colour;
                        screen->m_labels[row][4].colour = g_frontEndShared.colour;
                    }
                    Utf8ToUnicode(field, screen->m_texts[row][col], 0x20);
                    screen->m_cells[row][col].draw = (PTableCellCb)DrawFeCellFitB;
                    screen->m_cells[row][col].measure = (PTableCellCb)FeGetCellTextSize;
                } else if (col == CB3OnlineRecordsDisplayMenuPage::COL_VALUE) {
                    FormatRankFieldW(first, screen->m_texts[row][col], screen->m_board);
                    screen->m_cells[row][col].draw = (PTableCellCb)DrawFeCellFitB;
                    screen->m_cells[row][col].measure = (PTableCellCb)FeGetCellTextSize;
                } else if (col == CB3OnlineRecordsDisplayMenuPage::COL_NAME) {
                    if (first >= 0 && first < RankQueryCount(g_netSession.m_lobby.m_rankQuery))
                        RankQueryGetField(g_netSession.m_lobby.m_rankQuery, -3, first, field, 0x20);
                    Utf8ToUnicode(field, screen->m_texts[row][col], 0x20);
                    screen->m_cells[row][col].draw = (PTableCellCb)DrawFeCellFitB;
                    screen->m_cells[row][col].measure = (PTableCellCb)FeGetCellTextSize;
                } else if (col == CB3OnlineRecordsDisplayMenuPage::COL_COUNTRY) {
                    if (screen->m_board == CB3OnlineRecordsDisplayMenuPage::BOARD_ONCOMING) {
                        if (first >= 0 && first < RankQueryCount(g_netSession.m_lobby.m_rankQuery))
                            RankQueryGetField(g_netSession.m_lobby.m_rankQuery, 5, first, field, 0x20);
                    } else if (screen->m_board == CB3OnlineRecordsDisplayMenuPage::BOARD_TEAM_CRUSH) {
                        g_netSession.m_lobby.GetRankField(6, first, field, 0x20);
                    } else {
                        g_netSession.m_lobby.GetRankField(4, first, field, 0x20);
                    }
                    Utf8ToUnicode(field, screen->m_texts[row][col], 0x20);
                    screen->m_cells[row][col].draw = (PTableCellCb)DrawFeCellFitB;
                    screen->m_cells[row][col].measure = (PTableCellCb)FeGetCellTextSize;
                } else if (col == CB3OnlineRecordsDisplayMenuPage::COL_CAR) {
                    icon->colour = 0;
                    screen->m_cells[row][col].draw = 0;
                    screen->m_cells[row][col].measure = 0;
                    if (first >= 0 && first < RankQueryCount(g_netSession.m_lobby.m_rankQuery)) {
                        if (RankQueryGetField(g_netSession.m_lobby.m_rankQuery, 3, first, field, 0x20)) {
                            int id = atoi(field);
                            if (id >= 0 && id < 0x43) {
                                icon->id = GetCarId(id);
                                screen->m_cells[row][col].draw = (PTableCellCb)DrawFeIconBox;
                                screen->m_cells[row][col].measure = (PTableCellCb)SizeFeIconBox;
                            }
                        }
                    }
                }
            }
        }
    }
    g_widgetMgr.m_table.FitToText();
    CFeListPos *view = &screen->m_view;
    unsigned short pos = view->pos;
    view->count = shown;
    if (pos >= shown)
        pos = view->pos - 1;            // must be read again, not `pos--`
    view->pos = pos;
    if (g_widgetMgr.m_tableSelect.m_active) {
        void *block = g_widgetMgr.m_tableSelect.m_bar;
        g_widgetMgr.m_tableSelect.m_active = false;
        if (block) {
            g_frontEndShared.m_spritePool.Free(g_widgetMgr.m_tableSelect.m_layer, block);
            g_widgetMgr.m_tableSelect.m_bar = 0;
        }
    }
    g_widgetMgr.m_tableSelect.m_list = view;
    g_widgetMgr.m_tableSelect.m_table = g_widgetMgr.m_table.m_text;
    g_widgetMgr.m_tableSelect.m_active = true;
    g_widgetMgr.m_tableSelect.m_0B = false;
    g_widgetMgr.m_tableSelect.m_shown = -1;
    g_widgetMgr.m_tableSelect.m_firstLine = 2;
    return true;
}

// FUNCTION: 0x000b2350 ?ShowResultPrompt@CB3OnlineRecordsDisplayMenuPage@@
// Shows one of two failure texts as a prompt with OK (0: the request failed, else: no entries); PollBack waits for the answer.
// Every call passes 0.
// FeSetPrompt must be called in each arm.
void CB3OnlineRecordsDisplayMenuPage::ShowResultPrompt(int noEntries)
{
    m_phase = PHASE_FAILED;
    g_netSession.m_lobby.m_failed = false;
    g_netSession.m_lobby.m_busy = false;
    g_netSession.m_lobby.m_requestDone = true;
    if (g_widgetMgr.m_messageBox.m_active)
        g_widgetMgr.m_messageBox.DoRelease();
    if (noEntries == 0)
        FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_RANKINGS_FAILED], ANSWER_OK, false);
    else
        FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_NO_RANKINGS_FOUND], ANSWER_OK, false);
}

extern int g_rankingsCaptionIds[5];     // 0x003EB094
#define g_rankingsValueCaptionId g_rankingsCaptionIds[1]     // 0x003EB098 the caption of the value column, set for each board

// FUNCTION: 0x000b0460 PrepareRecordsDisplayPage
// Makes the leaderboard screen the current screen: the 7x5 text slots and the table's work text come from the
// text heap, the title text and the value column's caption are picked by the board (an EBoard), then the first
// menu is built. `place` is the board's track or crash junction, where it has one.
bool __stdcall PrepareRecordsDisplayPage(void *screen, int board, CgsID place)
{
    CONV_STACK(screen);
    CONV_STACK(board);
    CONV_STACK(place);
    CB3OnlineRecordsDisplayMenuPage *page = (CB3OnlineRecordsDisplayMenuPage *)screen;
    if (g_frontEndShared.m_screen == &g_screenMgr.m_loadingScreen) {
        g_frontEndShared.Reset();
        g_frontEndShared.m_loading = false;
    }
    g_frontEndShared.m_screen = screen;
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = 0.0f;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_FADE_IN;
    unsigned short **textSlots = page->m_texts[0];
    for (char row = 0; row < CB3OnlineRecordsDisplayMenuPage::ROWS; row++) {
        for (char col = 0; col < CB3OnlineRecordsDisplayMenuPage::COLS; col++) {
            unsigned short *text = g_frontEndShared.m_strings.m_next;
            g_frontEndShared.m_strings.m_next += 0x20;
            textSlots[row * 5 + col] = text;
        }
    }
    unsigned short *workText = g_frontEndShared.m_strings.m_next;
    g_frontEndShared.m_strings.m_next += 0x20;
    page->m_workText = workText;
    Utf8ToUnicode(g_netSession.m_lobby.m_userName,
                  page->m_texts[CB3OnlineRecordsDisplayMenuPage::ROW_OWN][CB3OnlineRecordsDisplayMenuPage::COL_NAME], 0x20);
    page->m_board = (char)board;
    switch ((char)board) {
    case CB3OnlineRecordsDisplayMenuPage::BOARD_TOP_DRIVERS:
        g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_TOP_DRIVERS]);
        g_rankingsValueCaptionId = TEXT_RANKING_SCORE_TOTAL;
        break;
    case CB3OnlineRecordsDisplayMenuPage::BOARD_CRASH_MASTERS:
        g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_CRASH_MASTERS]);
        g_rankingsValueCaptionId = TEXT_RANKING_CRASH_TOTAL;
        break;
    case CB3OnlineRecordsDisplayMenuPage::BOARD_ONLINE_TAKEDOWNS:
        g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_AGGRESSIVE_RACERS]);
        g_rankingsValueCaptionId = TEXT_RANKING_TAKEDOWNS;
        break;
    case CB3OnlineRecordsDisplayMenuPage::BOARD_ONCOMING:
        g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_RANKING_LONGEST_ONCOMING]);
        g_rankingsValueCaptionId = TEXT_RANKING_DISTANCE;
        break;
    case CB3OnlineRecordsDisplayMenuPage::BOARD_DRIFT:
        g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_RANKING_LONGEST_DRIFT]);
        g_rankingsValueCaptionId = TEXT_RANKING_DISTANCE;
        break;
    case CB3OnlineRecordsDisplayMenuPage::BOARD_TRACK_TAKEDOWNS:
        g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_TOP_TAKEDOWNS]);
        g_rankingsValueCaptionId = TEXT_RECORD_TAKEDOWNS;
        break;
    case CB3OnlineRecordsDisplayMenuPage::BOARD_LAP_TIME:
        g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_TOP_LAP_TIMES]);
        g_rankingsValueCaptionId = TEXT_RECORD_LAP_TIME;
        break;
    case CB3OnlineRecordsDisplayMenuPage::BOARD_CRASH:
        g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_RANKING_CRASH]);
        g_rankingsValueCaptionId = TEXT_RANKING_CRASH_TOTAL;
        break;
    case CB3OnlineRecordsDisplayMenuPage::BOARD_TEAM_CRUSH:
        g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_RANKING_TEAM_CRUSH]);
        g_rankingsValueCaptionId = TEXT_RANKING_CRASH_TOTAL;
        break;
    }
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_DARK_MOVIE);
    g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_SELECT | HINT_FRIENDS | HINT_CHANGE, PADARROW_UP_DOWN);
    g_widgetMgr.m_promptBar.Refresh();
    page->BuildTable();
    page->m_first = 0;
    page->m_total = 1;
    page->m_key = place;
    page->OpenMenu();
    return true;
}

// FUNCTION: 0x000b06f0 ?OpenMenu@CB3OnlineRecordsDisplayMenuPage@@
// The screen's first step, also returned to: closes whatever widgets are open, clears the text slots and the cars'
// cells and opens the menu that asks what to show (the third entry, friends, only when the buddy list is not empty).
void CB3OnlineRecordsDisplayMenuPage::OpenMenu()
{
    if (g_widgetMgr.m_table.m_active)
        g_widgetMgr.m_table.DoRelease();
    if (g_widgetMgr.m_scrollBar.m_active)
        g_widgetMgr.m_scrollBar.Release();
    if (g_widgetMgr.m_messageBox.m_active)
        g_widgetMgr.m_messageBox.DoRelease();
    if (g_widgetMgr.m_tableSelect.m_active) {
        g_widgetMgr.m_tableSelect.m_active = false;
        if (g_widgetMgr.m_tableSelect.m_bar) {
            g_frontEndShared.m_spritePool.Free(g_widgetMgr.m_tableSelect.m_layer, g_widgetMgr.m_tableSelect.m_bar);
            g_widgetMgr.m_tableSelect.m_bar = 0;
        }
    }
    if (g_widgetMgr.m_vSelect.m_active)
        g_widgetMgr.m_vSelect.Release();

    m_total = 1;
    int row = 0;
    do {
        int col = 0;
        do {
            if (row != ROW_OWN || col != COL_NAME)
                *m_texts[row][col] = 0;
            if (col == COL_CAR) {
                m_cells[row][col].draw = 0;
                m_cells[row][col].measure = 0;
            }
            col++;
        } while (col < COLS);
        row++;
    } while (row < ROWS);
    m_menu[PAGE_OWN].text = g_textBank->strings[TEXT_MY_LEADERBOARD];
    m_menu[PAGE_OWN].disabled = false;
    m_menu[PAGE_OWN].isNew = false;
    m_menu[PAGE_TOP_100].text = g_textBank->strings[TEXT_TOP_100];
    m_menu[PAGE_TOP_100].disabled = false;
    m_menu[PAGE_TOP_100].isNew = false;
    CFeListPos *menuList;
    if (g_buddyClient.m_connected && BuddyApiRosterCount(g_buddyClient.m_ref) > 0) {
        m_menu[PAGE_FRIENDS].text = g_textBank->strings[TEXT_FRIENDS_TITLE];
        m_menu[PAGE_FRIENDS].disabled = false;
        m_menu[PAGE_FRIENDS].isNew = false;
        menuList = &m_page;
        menuList->count = 3;
    } else {
        menuList = &m_page;
        menuList->count = 2;
    }
    menuList->pos = 0;
    m_phase = PHASE_MENU;
    g_widgetMgr.m_vSelect.Setup(84.0f, 240.0f, 30.0f, 40.0f, menuList, m_menu, false, krMenuTotalWidth, false);
}

// FUNCTION: 0x000b08a0 ?SetupTableData@CB3OnlineRecordsDisplayMenuPage@@
// From the menu to the first request: closes whatever widgets are open, lays out the table and its scroll bar, and
// shows "retrieving ranking list".
void CB3OnlineRecordsDisplayMenuPage::SetupTableData()
{
    if (g_widgetMgr.m_table.m_active)
        g_widgetMgr.m_table.DoRelease();
    if (g_widgetMgr.m_scrollBar.m_active)
        g_widgetMgr.m_scrollBar.Release();
    if (g_widgetMgr.m_messageBox.m_active)
        g_widgetMgr.m_messageBox.DoRelease();
    if (g_widgetMgr.m_tableSelect.m_active) {
        g_widgetMgr.m_tableSelect.m_active = false;
        if (g_widgetMgr.m_tableSelect.m_bar) {
            g_frontEndShared.m_spritePool.Free(g_widgetMgr.m_tableSelect.m_layer, g_widgetMgr.m_tableSelect.m_bar);
            g_widgetMgr.m_tableSelect.m_bar = 0;
        }
    }
    if (g_widgetMgr.m_vSelect.m_active)
        g_widgetMgr.m_vSelect.Release();

    CVec2 boxSize(krBoardSizeX, krTableSizeY);
    CVec2 boxPivot(0.0f, 0.0f);
    CVec2 boxAnchor(krTableLeft, krResultTableTopEdge);
    g_widgetMgr.m_table.PrepareSplitBackground(&boxAnchor, &boxPivot, &boxSize, &m_table);

    float listHeight = krScrollBarHeightInPixels;
    CFeListPos *visibleRange = &m_view;
    visibleRange->pos = 0;
    visibleRange->count = SHOWN_RANKS;
    CFeListPos *entryList = &m_list;
    int entryTotal = *(MATCH_VOLATILE int *)&m_total;   // ONLY-MATCHING: volatile
    entryList->count = entryTotal;
    entryList->pos = 0;
    g_widgetMgr.m_scrollBar.Init(&kScrollBarAnchor, &kScrollBarPivot, entryList, listHeight);
    m_phase = PHASE_WAIT_LOBBY;

    const unsigned short *const *strings = g_textBank->strings;
    const unsigned short *promptText = strings[TEXT_RETRIEVING_RANKINGS];
    const unsigned short *button1Text = 0;
    const unsigned short *button2Text = 0;
    if (g_promptButtons[MSGBOX_TEXT].first <= 9)
        button1Text = strings[g_buttonTextIds[g_promptButtons[MSGBOX_TEXT].first]];
    if (g_promptButtons[MSGBOX_TEXT].second <= 9)
        button2Text = strings[g_buttonTextIds[g_promptButtons[MSGBOX_TEXT].second]];
    g_widgetMgr.m_messageBox.SetPromptTexts(MSGBOX_TEXT, promptText, button1Text, button2Text, ANSWER_NONE, false);
}

// FUNCTION: 0x000b0ac0 ?RequestRows@CB3OnlineRecordsDisplayMenuPage@@QAEXXZ
// PHASE_WAIT_OWN_RANK: when the request has finished, asks for the leaderboard rows
// of the current board (some boards are per track, some per crash junction): those around the player
// ("my leaderboard"), those from the top, or the player's friends (`isFriend` is IsFriend's answer); moves on to
// the next phase, or shows the failure prompt when the request fails.
// Each arm must test its own request, and `i` must be declared before `count`.
void CB3OnlineRecordsDisplayMenuPage::RequestRows()
{
    CLobbyClient *lobby = &g_netSession.m_lobby;
    int index = 0;
    switch (lobby->GetLobbyStatus()) {
    case LOBBYREQ_DONE: {
        FillOwnRow();
        char board = m_board;
        if (board == BOARD_TRACK_TAKEDOWNS || board == BOARD_LAP_TIME)
            index = FindTrackIndex(m_key);
        else if (board == BOARD_CRASH || board == BOARD_TEAM_CRUSH)
            index = FindCrashEventIndex(m_key);
        if (m_page.pos == PAGE_OWN) {
            if (g_netSession.m_lobby.RequestRankAroundSelf(0, g_rankBoardIds[board], index, -1) != LOBBYREQ_FAILED)
                m_phase = PHASE_WAIT_RANKS;
            else
                ShowResultPrompt(0);
        } else if (m_page.pos == PAGE_TOP_100 || !g_buddyClient.m_connected) {
            if (g_netSession.m_lobby.RequestRankRange(1, g_rankBoardIds[board], index, 0, -1) != LOBBYREQ_FAILED)
                m_phase = PHASE_WAIT_RANKS;
            else
                ShowResultPrompt(0);
        } else if (m_page.pos == PAGE_FRIENDS) {
            char names[100][16];
            const char *list[100];
            int i, count;
            for (i = 0, count = 0; i < BuddyApiRosterCount(g_buddyClient.m_ref); i++) {
                char name[16];
                bool isFriend;
                g_buddyClient.GetBuddyName(i, name);
                g_buddyClient.IsFriend(name, &isFriend);
                if (isFriend) {
                    strncpy(names[count], name, 16);
                    list[count] = names[count];
                    count++;
                }
            }
            if (g_netSession.m_lobby.RequestRankUsers(2, g_rankBoardIds[m_board], index, 0, list, count) != LOBBYREQ_FAILED)
                m_phase = PHASE_WAIT_RANKS;
            else
                ShowResultPrompt(0);
        } else {
            ShowResultPrompt(0);
        }
        break;
    }
    case LOBBYREQ_FAILED:
        m_phase = PHASE_FAILED;
        g_netSession.m_lobby.m_failed = false;
        g_netSession.m_lobby.m_busy = false;
        g_netSession.m_lobby.m_requestDone = true;
        if (g_widgetMgr.m_messageBox.m_active)
            g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_RANKINGS_FAILED], ANSWER_OK, false);
        break;
    }
}

// FUNCTION: 0x000b0d20 ?RequestOwnRank@CB3OnlineRecordsDisplayMenuPage@@
// PHASE_WAIT_LOBBY: when the request has finished, asks for the player's own
// rank on the current board (some boards are per track, some per crash junction) and moves
// on; a failed request shows the failure prompt.
void CB3OnlineRecordsDisplayMenuPage::RequestOwnRank()
{
    CLobbyClient *lobby = &g_netSession.m_lobby;
    int placeIndex = 0;
    switch (lobby->GetLobbyStatus()) {
    case LOBBYREQ_DONE: {
        char boardType = m_board;
        if (boardType == BOARD_TRACK_TAKEDOWNS || boardType == BOARD_LAP_TIME)
            placeIndex = FindTrackIndex(m_key);
        else if (boardType == BOARD_CRASH || boardType == BOARD_TEAM_CRUSH)
            placeIndex = FindCrashEventIndex(m_key);
        if (g_netSession.m_lobby.RequestRankSelf(0, g_rankBoardIds[boardType], placeIndex) != LOBBYREQ_FAILED)
            m_phase = PHASE_WAIT_OWN_RANK;
        else
            ShowResultPrompt(0);
        break;
    }
    case LOBBYREQ_FAILED:
        m_phase = PHASE_FAILED;
        g_netSession.m_lobby.m_failed = false;
        g_netSession.m_lobby.m_busy = false;
        g_netSession.m_lobby.m_requestDone = true;
        if (g_widgetMgr.m_messageBox.m_active)
            g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(MSGBOX_OK, g_textBank->strings[TEXT_RANKINGS_FAILED], ANSWER_OK, false);
        break;
    }
}

// FUNCTION: 0x000b0e50 ?UpdateWaitRanks@CB3OnlineRecordsDisplayMenuPage@@
// PHASE_WAIT_RANKS: a failed request shows the result prompt; a finished one
// centres the view on the player's own rank (for "my leaderboard"), loads the rows and opens the
// list. The cursor gets the own row's number less 2, not the own row: the top row, one of the next two when the player is one of
// the last two, or below 0 when the player is one of the first two.
void CB3OnlineRecordsDisplayMenuPage::UpdateWaitRanks()
{
    CLobbyClient *lobby = &g_netSession.m_lobby;
    switch (lobby->GetLobbyStatus()) {
    case LOBBYREQ_DONE:
        {
            CFeListPos *view = &m_view;
            CFeListPos *list = &m_list;
            int *first = &m_first;
            int own = g_netSession.m_lobby.FindOwnRankEntry();
            if ((m_page.pos != PAGE_OWN) || (-1 == own) || (RankQueryCount(g_netSession.m_lobby.m_rankQuery) <= 5)) {
                *first = 0;
            } else {
                *first = own - 2;
                if (*first + 5 > RankQueryCount(g_netSession.m_lobby.m_rankQuery)) {
                    if (RankQueryCount(g_netSession.m_lobby.m_rankQuery) > 5) {
                        *first = RankQueryCount(g_netSession.m_lobby.m_rankQuery) - 5;
                    }
                }
                if (*first < 0) {
                    *first = 0;
                }
                view->pos = own - *first - 2;
                view->count = 5;
            }
            if (SetupRankingData(this, *first)) {
                m_phase = PHASE_BROWSING;
                m_startCopy = m_start = RankQueryGetSize(g_netSession.m_lobby.m_rankQuery, 0, -0x5B);
                int rows = Max(m_total, RankQueryCount(g_netSession.m_lobby.m_rankQuery) + m_start);
                // The store and the reads must go through `list`: `page` is this page again.
                CB3OnlineRecordsDisplayMenuPage *page =
                    (CB3OnlineRecordsDisplayMenuPage *)((char *)list - offsetof(CB3OnlineRecordsDisplayMenuPage, m_list));
                page->m_total = rows;
                list->pos = (unsigned short)(*(unsigned short *)&page->m_start + *(unsigned short *)&page->m_first);
                list->count = rows;
                if (g_widgetMgr.m_messageBox.m_active) {
                    g_widgetMgr.m_messageBox.DoRelease();
                }
            }
            break;
        }
    case LOBBYREQ_FAILED:
        {
            m_phase = PHASE_FAILED;
            g_netSession.m_lobby.m_busy = g_netSession.m_lobby.m_failed = false;    // m_failed must be stored first
            g_netSession.m_lobby.m_requestDone = true;
            if (g_widgetMgr.m_messageBox.m_active) {
                g_widgetMgr.m_messageBox.DoRelease();
            }
            const unsigned short *text = g_textBank->strings[TEXT_RANKINGS_FAILED];
            const unsigned short *button1 = 0;
            const unsigned short *button2 = 0;
            if (g_promptButtons[MSGBOX_OK].first <= 9) {
                button1 = g_textBank->strings[g_buttonTextIds[g_promptButtons[MSGBOX_OK].first]];
            }
            if (g_promptButtons[MSGBOX_OK].second <= 9) {
                button2 = g_textBank->strings[g_buttonTextIds[g_promptButtons[MSGBOX_OK].second]];
            }
            g_widgetMgr.m_messageBox.SetPromptTexts(MSGBOX_OK, text, button1, button2, ANSWER_OK, false);
            break;
        }
    }
}

// FUNCTION: 0x000b1080 ?UpdateMenu@CB3OnlineRecordsDisplayMenuPage@@QAEXXZ
// PHASE_MENU: accept starts the query, back leaves, Y opens the friends list, up/down move the selection.
void CB3OnlineRecordsDisplayMenuPage::UpdateMenu()
{
    unsigned short *selectedIndex = &m_page.pos;
    unsigned short *entryCount = &m_page.count;
    if (g_game.input.MenuAccept(0)) {
        SetupTableData();
        return;
    }
    if (g_game.input.MenuBack(0)) {
        g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
    } else {
        if (g_game.input.MenuUp(0) && *selectedIndex != 0) {
            (*selectedIndex)--;
            return;
        }
        if (g_game.input.MenuDown(0) && (int)*selectedIndex + 1 < (int)*entryCount) {
            (*selectedIndex)++;
            return;
        }
        if (!g_game.input.MenuPressedY(0))
            return;
        g_frontEndShared.m_result = CFrontEndShared::RESULT_FRIENDS_LIST;
    }
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = g_feFadeDuration;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
    if (!g_sfx.m_backStarted) {
        g_sfx.m_backStarted = true;
        if (g_sfx.m_inGame)
            g_sfx.Play(g_sfx.m_gameBank, SOUND_BACK, 0.2f, 1.0f, true, 0.0f);
        else
            g_sfx.Play(g_sfx.m_frontEndBank, SOUND_BACK, 0.2f, 1.0f, false, 0.0f);
    }
}

static __forceinline bool FeListPrev(CFeListPos *p)
{
    if (p->pos == 0)
        return false;
    p->pos--;
    return true;
}

static __forceinline void SetListPos(CFeListPos *list, int pos, int count)
{
    list->pos = pos;
    list->count = count;
}

// FUNCTION: 0x000b1190 ?UpdateBrowsing@CB3OnlineRecordsDisplayMenuPage@@
// PHASE_BROWSING: accept opens the highlighted player's statistics, back returns
// to the menu, Y opens the friends list, up/down and the triggers (five ranks at a time) move the view and
// refill the rows (SetupRankingData) when it scrolls past the first or last row.
// The equal ends of the branches must be written out in each.
void CB3OnlineRecordsDisplayMenuPage::UpdateBrowsing()
{
    if (g_game.input.MenuAccept(0)) {
        int entry = m_view.pos + m_first;
        if (entry >= 0 && entry < RankQueryCount(g_netSession.m_lobby.m_rankQuery))
            RankQueryGetField(g_netSession.m_lobby.m_rankQuery, 1, entry, m_name, 0x10);
        g_frontEndShared.m_result = CFrontEndShared::RESULT_PLAYER_STATS;
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_timer = g_feFadeDuration;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
        if (!g_sfx.m_selectStarted) {
            g_sfx.m_selectStarted = true;
            if (g_sfx.m_inGame)
                g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, SOUND_SELECT, 0.4f, 1.0f, false, 0.0f);
        }
        return;
    }
    if (g_game.input.MenuBack(0)) {
        OpenMenu();
        return;
    }
    if (g_game.input.MenuPressedY(0)) {
        g_frontEndShared.m_result = CFrontEndShared::RESULT_FRIENDS_LIST;
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_timer = g_feFadeDuration;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
        if (!g_sfx.m_backStarted) {
            g_sfx.m_backStarted = true;
            if (g_sfx.m_inGame)
                g_sfx.Play(g_sfx.m_gameBank, SOUND_BACK, 0.2f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_frontEndBank, SOUND_BACK, 0.2f, 1.0f, false, 0.0f);
        }
        return;
    }
    if (g_game.input.MenuUp(0)) {
        if (FeListPrev(&m_view)) {
            SetListPos(&m_list, m_start + m_first + m_view.pos, m_total);
            g_sfx.PlayVertical();
            return;
        }
        if (m_first <= 0)
            return;
        m_first--;
        SetupRankingData(this, m_first);
        SetListPos(&m_list, m_start + m_first + m_view.pos, m_total);
        g_sfx.PlayVertical();
        return;
    }
    if (g_game.input.MenuDown(0)) {
        if (m_view.Next()) {
            SetListPos(&m_list, m_start + m_first + m_view.pos, m_total);
            g_sfx.PlayVertical();
            return;
        }
        int rows = RankQueryCount(g_netSession.m_lobby.m_rankQuery);
        int pos = m_view.pos;
        if (m_first + pos < rows - 1) {
            m_first++;
            SetupRankingData(this, m_first);
            SetListPos(&m_view, pos, m_view.count);
            SetListPos(&m_list, m_start + m_first + m_view.pos, m_total);
            g_sfx.PlayVertical();
        }
        return;
    }
    if (g_game.input.MenuLeftTrigger(0)) {
        if (m_first >= 5) {
            m_first -= 5;
            SetupRankingData(this, m_first);
            SetListPos(&m_list, m_start + m_view.pos + m_first, m_total);
            g_sfx.PlayVertical();
            return;
        }
        if (m_first == 0)
            return;
        m_first = 0;
        SetListPos(&m_view, 0, m_view.count);
        SetupRankingData(this, m_first);
        SetListPos(&m_list, m_start + m_first + m_view.pos, m_total);
        g_sfx.PlayVertical();
        return;
    }
    if (g_game.input.MenuRightTrigger(0)) {
        int last = RankQueryCount(g_netSession.m_lobby.m_rankQuery);
        if (m_view.pos + m_first + 5 <= last - 5) {
            m_first += 5;
            SetupRankingData(this, m_first);
            SetListPos(&m_list, m_start + m_first + m_view.pos, m_total);
            g_sfx.PlayVertical();
            return;
        }
        int rows = RankQueryCount(g_netSession.m_lobby.m_rankQuery);
        int entry = m_view.pos + m_first;
        if (entry < rows - 1) {
            SetListPos(&m_view, m_view.count - 1, m_view.count);
            SetupRankingData(this, m_first);
            SetListPos(&m_list, m_start + m_first + m_view.pos, m_total);
            g_sfx.PlayVertical();
            return;
        }
    }
}

void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);                  // 0x001C3750
void FeGetCellTextSize(CVec2 *out, int unused, CFeStyledCell *cell);                  // 0x001C4750
extern int g_rankingsCaptionIds[5];     // 0x003EB094 (.data: text ids of the five column captions)

// FUNCTION: 0x000b1660 ?BuildTable@CB3OnlineRecordsDisplayMenuPage@@
// Builds the table: column widths and offsets, the colour / text / font of every cell (row 1
// holds the captions) and the draw callbacks of every cell record.
// The first loop must index the cells in full, the second must use the local `first`.
void CB3OnlineRecordsDisplayMenuPage::BuildTable()
{
    m_table.numRows = ROWS;
    m_table.numCols = COLS;
    m_table.rows = m_rowTracks;
    m_table.cols = m_colTracks;
    m_table.cells = m_cells[0];
    m_table.workText = m_workText;
    m_table.maxSize = CVec2(-1.0f, -1.0f);
    m_colTracks[COL_POSITION].gap = krPositionColumnGap;
    m_colTracks[COL_POSITION].size = 55.0f;
    m_colTracks[COL_POSITION].flexible = false;
    m_colTracks[COL_VALUE].gap = krBoardColumnGap;
    m_colTracks[COL_VALUE].size = 140.0f;
    m_colTracks[COL_VALUE].flexible = false;
    m_colTracks[COL_NAME].gap = krPlayerNameGap;
    m_colTracks[COL_NAME].size = 149.0f;
    m_colTracks[COL_NAME].flexible = false;
    m_colTracks[COL_COUNTRY].gap = krBoardColumnGap;
    m_colTracks[COL_COUNTRY].size = 80.0f;
    m_colTracks[COL_COUNTRY].flexible = false;
    m_colTracks[COL_CAR].gap = krBoardColumnGap;
    m_colTracks[COL_CAR].size = 64.0f;
    m_colTracks[COL_CAR].flexible = false;
    m_rowTracks[ROW_OWN].gap = krOwnRowGap;
    m_rowTracks[ROW_OWN].size = krCellTextHeight;
    m_rowTracks[ROW_OWN].flexible = false;
    m_rowTracks[ROW_CAPTIONS].gap = krCaptionRowGap;
    m_rowTracks[ROW_CAPTIONS].size = krRankRowHeight;
    m_rowTracks[ROW_CAPTIONS].flexible = true;
    m_rowTracks[2].gap = krFirstRankRowGap;
    m_rowTracks[2].size = krRankRowHeight;
    m_rowTracks[2].flexible = false;
    m_rowTracks[3].gap = krRankRowGap;
    m_rowTracks[3].size = krRankRowHeight;
    m_rowTracks[3].flexible = false;
    m_rowTracks[4].gap = krRankRowGap;
    m_rowTracks[4].size = krRankRowHeight;
    m_rowTracks[4].flexible = false;
    m_rowTracks[5].gap = krRankRowGap;
    m_rowTracks[5].size = krRankRowHeight;
    m_rowTracks[5].flexible = false;
    m_rowTracks[6].gap = krRankRowGap;
    m_rowTracks[6].size = krRankRowHeight;
    m_rowTracks[6].flexible = false;
    int i;
    for (i = 0; i < ROWS; i++) {
        m_carIcons[i].size = CVec2(64.0f, krRankRowHeight);
        m_carIcons[i].pivot = CVec2(0.5f, 0.5f);
        for (int j = 0; j < COLS; j++) {
            if (i == ROW_CAPTIONS) {
                Label(i * 5 + j).colour = g_frontEndShared.m_text;
                Label(i * 5 + j).text = g_textBank->strings[g_rankingsCaptionIds[j]];
            } else {
                Label(i * 5 + j).colour = g_frontEndShared.colour;
                Label(i * 5 + j).text = m_texts[0][i * 5 + j];
            }
            Label(i * 5 + j).height = krCellTextHeight;
            Label(i * 5 + j).font = g_graphicsManager.m_fontSmall;
            Label(i * 5 + j).style = 0;
            if (j == COL_VALUE) {
                Label(i * 5 + j).pivot = CVec2(1.0f, 0.0f);
            } else if (j == COL_CAR) {
                Label(i * 5 + j).pivot = CVec2(0.5f, 0.0f);
            } else {
                Label(i * 5 + j).pivot = CVec2(0.0f, 0.0f);
            }
        }
    }
    i = 0;
    do {
        int j = 0;
        int first = i * 5;
        do {
            if (i != ROW_CAPTIONS) {
                if (j == COL_CAR) {
                    Cell(j + first).draw = 0;
                    Cell(j + first).measure = 0;
                    Cell(j + first).record = &m_carIcons[i];
                } else {
                    Cell(j + first).draw = 0;
                    Cell(j + first).measure = 0;
                    Cell(j + first).record = &Label(j + first);
                }
            } else {
                Cell(j + first).draw = (PTableCellCb)DrawFeCellFitB;
                Cell(j + first).record = &Label(j + first);
                Cell(j + first).measure = (PTableCellCb)FeGetCellTextSize;
            }
            j++;
        } while (j < COLS);
        i++;
    } while (i < ROWS);
}

// FUNCTION: 0x000b0a30 ?Update@CB3OnlineRecordsDisplayMenuPage@@
// The screen's update: one step per phase.
void CB3OnlineRecordsDisplayMenuPage::Update()
{
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return;
    switch (m_phase) {
    case PHASE_MENU:
        UpdateMenu();
        return;
    case PHASE_WAIT_LOBBY:
        RequestOwnRank();
        return;
    case PHASE_WAIT_OWN_RANK:
        RequestRows();
        return;
    case PHASE_WAIT_RANKS:
        UpdateWaitRanks();
        return;
    case PHASE_BROWSING:
        UpdateBrowsing();
        return;
    case PHASE_FAILED:
        PollBack();
        return;
    }
}

// FUNCTION: 0x000b15a0 ?PollBack@CB3OnlineRecordsDisplayMenuPage@@
// PHASE_FAILED: when the failure prompt is answered, goes back to the menu.
void CB3OnlineRecordsDisplayMenuPage::PollBack()
{
    CB3MessageBoxComponent *w = &g_widgetMgr.m_messageBox;
    if (w->Poll(0, true) == ANSWER_OK) {
        if (m_phase == PHASE_MENU) {
            g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
            PlayFeBackSound();
        } else {
            OpenMenu();
        }
    }
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
#include "core/vec2init.h"
int g_rankingsCaptionIds[5] = { TEXT_RANKING_POSITION, TEXT_RANKING_SCORE_TOTAL, TEXT_RANKING_NAME, TEXT_RANKING_COUNTRY, TEXT_RECORD_CAR }; // 0x003EB094
int g_rankBoardIds[10] = { 0, 1, 2, 3, 4, 7, 6, 8, 9, 0 }; // 0x003EB0A8
// ==== end of data ====
