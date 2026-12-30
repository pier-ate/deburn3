// The statistics of another online player (class CB3OnlinePlayerStatsPage): fetched from the server, a summary of six rows with
// the favourite car, and the whole list of fifteen values to scroll through. Names with "Option" or "Opt" mean these values.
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
#include "core/maths.h"
#include "frontend/online/playerstats.h"
#include "core/textbank.h"
#include "cg1/wstring.h"
#include "camera/cartables.h"
#include "frontend/fecommon.h"
#include "frontend/fetext.h"
#include "frontend/drivermenu.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "net/netsession.h"
#include "frontend/online/lobbypage.h"
#include "audio/sfxplayer.h"
#include "game/b3game.h"
#include "cg1/cgsid.h"
#include "cg1/fenode.h"
#include "frontend/fedraw.h"
#include "track/texdict.h"
#include "frontend/fesprite.h"
#include "frontend/feicons.h"
#include <string.h>
#include <stdlib.h>
#include "render/graphicsmgr.h"
#include "core/inobject.h"
#include "core/conv.h"
#include "frontend/onlineflowscreens.h"
#include "frontend/carpictures.h"
#include "frontend/helpbar.h"
#include "frontend/online/onlinefe.h"
#include "frontend/online/boardinput.h"                 // g_frontEndShared.m_strings.m_next, RawAt
#include "cg1/unicode.h"
#include "cg1/lobbyclient.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory: do not rename.
// krIconSpan and krPictureMiddleYB are the width and the height of the car's picture, krValueRise the height of the list's texts.
const float krCellTextHeight  = 20.0f;
const float krTitleTextHeight = 20.0f;
extern const wchar_t kNoValueText[] = L"---";  // 0x00394570

const float krRowFade = krFadeLevel * (2.0f / 3.0f);                    // 0x0056F230 0.233333
const float krIconSpan = krTilePixels * 7.0f;                           // 0x0056F208 112
const float krPictureMiddleYB = krIconSpan * 0.5f;                      // 0x0056F1F4 56
const float krValueRise = krTilePixels * 1.5f;                          // 0x0056F228 24

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants267(float r) { return r * krPopupWidth; }

extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_singleHelp IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C the single help entry

// FUNCTION: 0x000adfe0 ?OpenPlayerStats@@YG_NPAXPBD@Z
// Opens the screen for the player `name`: menu ("stats", "continue"), help bar, button hints, "retrieving profile data", and
// asks the server for the player's values; the prompt becomes an error message when that fails at once.
bool __stdcall OpenPlayerStats(void *screen, const char *name)
{
    if (g_frontEndShared.m_screen == &g_screenMgr.m_loadingScreen) {
        g_frontEndShared.Reset();
        g_frontEndShared.m_loading = false;
    }
    g_frontEndShared.m_screen = screen;
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = 0.0f;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_FADE_IN;
    CB3OnlinePlayerStatsPage *page = (CB3OnlinePlayerStatsPage *)screen;
    // Room for the texts: the six values of the summary, seven rows of value and caption, the player's name.
    unsigned short **slots = page->m_summaryTexts;       // (the captions of the summary are texts of the bank)
    int left = 6;
    do {
        unsigned short *text = g_frontEndShared.m_strings.m_next;
        g_frontEndShared.m_strings.m_next += 0x10;
        *slots = text;
        slots++;
    } while (--left);
    slots = page->m_captionTexts;               // slots[-0x95] below is m_valueTexts
    left = 7;
    do {
        unsigned short *text = g_frontEndShared.m_strings.m_next;
        g_frontEndShared.m_strings.m_next += 0x18;
        slots[-0x95] = text;
        text = g_frontEndShared.m_strings.m_next;
        g_frontEndShared.m_strings.m_next += 0x2C;
        *slots = text;
        slots++;
    } while (--left);
    unsigned short *nameText = g_frontEndShared.m_strings.m_next;
    g_frontEndShared.m_strings.m_next += 0x20;
    page->m_name = nameText;
    Utf8ToUnicode(name, nameText, 0x20);

    // The menu.
    CFeListPos *list = &page->m_pos;
    CMenuItem *items = page->m_items;
    list->pos = CB3OnlinePlayerStatsPage::ROW_WHOLE_LIST;
    list->count = CB3OnlinePlayerStatsPage::ROWS;
    items[CB3OnlinePlayerStatsPage::ROW_WHOLE_LIST].text = g_textBank->strings[TEXT_STATS];
    items[CB3OnlinePlayerStatsPage::ROW_WHOLE_LIST].disabled = false;
    items[CB3OnlinePlayerStatsPage::ROW_WHOLE_LIST].isNew = false;
    page->m_items[CB3OnlinePlayerStatsPage::ROW_CONTINUE].text = g_textBank->strings[TEXT_PROFILE_CONTINUE];
    page->m_items[CB3OnlinePlayerStatsPage::ROW_CONTINUE].disabled = false;
    page->m_items[CB3OnlinePlayerStatsPage::ROW_CONTINUE].isNew = false;
    g_widgetMgr.m_vSelect.Setup(krMenuIndent, 240.0f, krMenuGapX, krMenuGapY, list, items, false, 156.0f, false);

    // Heading, background, button hints and the help line.
    g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_DRIVER_DETAILS]);
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_DARK_MOVIE);
    g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_SELECT | HINT_CHANGE, PADARROW_UP_DOWN);
    g_widgetMgr.m_promptBar.Refresh();

    const unsigned short *help = g_textBank->strings[TEXT_HELP_DRIVER_DETAILS];
    g_singleHelp.list.pos = 0;
    g_singleHelp.text = help;
    g_singleHelp.list.count = 1;
    g_widgetMgr.m_helpBar.SetHelp(&g_singleHelp, krPopupTop, &g_singleHelp.list, 0);

    // "Retrieving profile data", without a button.
    const unsigned short *const *strings = g_textBank->strings;
    const unsigned short *prompt = g_textBank->strings[TEXT_RETRIEVING_PROFILE];
    const unsigned short *button1 = 0;
    const unsigned short *button2 = 0;
    if (g_promptButtons[MSGBOX_TEXT].first <= 9)
        button1 = strings[g_buttonTextIds[g_promptButtons[MSGBOX_TEXT].first]];
    if (g_promptButtons[MSGBOX_TEXT].second <= 9)
        button2 = strings[g_buttonTextIds[g_promptButtons[MSGBOX_TEXT].second]];
    g_widgetMgr.m_messageBox.SetPromptTexts(MSGBOX_TEXT, prompt, button1, button2, ANSWER_NONE, false);

    // Asks the server for the player's values.
    page->m_state = CB3OnlinePlayerStatsPage::STATE_WAITING;
    int status = LOBBYREQ_FAILED;
    if (LobbyTrackerGetRows(g_netSession.m_lobby.m_statsTracker) > 0) {
        if (LobbyTrackerSetColumn(g_netSession.m_lobby.m_statsTracker, 0, name) == 0) {
            CLobbyClient *lobby = &g_netSession.m_lobby;
            lobby->m_busy = true;
            lobby->m_requestDone = false;
            lobby->m_failed = false;
            lobby->m_sessionDropped = false;
            lobby->m_lastError = 0;
            lobby->m_statsPending = true;
            status = lobby->GetLobbyStatus();
        } else {
            g_netSession.m_lobby.m_statsPending = false;
        }
    }
    if (status == LOBBYREQ_FAILED) {
        page->m_state = CB3OnlinePlayerStatsPage::STATE_FAILED;
        if (g_widgetMgr.m_messageBox.m_active)
            g_widgetMgr.m_messageBox.DoRelease();
        if (g_widgetMgr.m_vSelect.m_active)
            g_widgetMgr.m_vSelect.Release();
        if (g_widgetMgr.m_table.m_active)
            g_widgetMgr.m_table.DoRelease();
        const unsigned short *const *strings2 = g_textBank->strings;
        prompt = strings2[TEXT_PROFILE_FAILED];
        button1 = 0;
        button2 = 0;
        if (g_promptButtons[MSGBOX_OK].first <= 9)
            button1 = strings2[g_buttonTextIds[g_promptButtons[MSGBOX_OK].first]];
        if (g_promptButtons[MSGBOX_OK].second <= 9)
            button2 = strings2[g_buttonTextIds[g_promptButtons[MSGBOX_OK].second]];
        g_widgetMgr.m_messageBox.SetPromptTexts(MSGBOX_OK, prompt, button1, button2, ANSWER_OK, false);
    }
    return true;
}

// The caption text ids (0x3EB058, initialised data).
static int s_captionIds[15] = { TEXT_STAT_BURNOUT_POINTS, TEXT_STAT_CRASH_DAMAGE, TEXT_STAT_TAKEDOWNS_ONLINE, TEXT_STAT_RACE_EVENTS_ONLINE, TEXT_STAT_CRASH_EVENTS_ONLINE, TEXT_STAT_EVENTS_COMPLETED, TEXT_STAT_GOLD_MEDALS, TEXT_STAT_FAVORITE_VEHICLE,
                                TEXT_STAT_LONGEST_ONCOMING, TEXT_STAT_LONGEST_ONCOMING_TRACK, TEXT_STAT_LONGEST_DRIFT, TEXT_STAT_LONGEST_DRIFT_CAR, TEXT_STAT_SIGNATURE_TAKEDOWNS, TEXT_STAT_TAKEDOWN_TARGETS, TEXT_STAT_GAME_COMPLETE };

extern const int g_carTextIds[];        // 0x0039FFB8 (.rdata: text id per car)
extern const int g_trackTextIds[];     // 0x0039ED70 (.rdata: text id per track, 36)

// The functions below must call IntToWStr through this helper: called directly, IntToWStr takes its parameters in other
// registers.
static __forceinline void StatDigits(UTF16 *p, unsigned n)
{
    IntToWStr(p, n, 1, g_thousandSep);
}

// Formats a signed number with the thousands separator.
#define FORMAT_SIGNED(dst, val)                     do {                                                UTF16 *p_ = (dst);                              int v_ = (val);                                 if (v_ < 0) {                                       v_ = -v_;                                       *p_++ = g_minusSign;                        }                                               StatDigits(p_, v_);        } while (0)

// FUNCTION: 0x000ae320 ?Update@CB3OnlinePlayerStatsPage@@UAEXXZ
// The screen's update, by its state: waits for the player's 16 values from the server (or fails to the prompt), waits
// for the prompt to be answered, handles the menu beside the summary (whole list / leave) or
// browses the whole list (back / up / down).
void CB3OnlinePlayerStatsPage::Update()
{
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return;
    CPad *player = &g_pads[g_padOfPlayer1];
    switch (m_state) {
    case STATE_WAITING: {
        CLobbyClient *lobby = &g_netSession.m_lobby;
        switch (lobby->GetLobbyStatus()) {
        case LOBBYREQ_PENDING:
            return;
        case LOBBYREQ_DONE: {
            // The 16 values, in the order of the members from m_score on.
            memset(&m_score, 0, 0x40);
            int *value = &m_score;
            for (unsigned i = 0; i < 16; i++) {
                char buf[0x20];
                if (!LobbyTrackerGetCell(g_netSession.m_lobby.m_statsTracker, 0, i, buf, 0x20))
                    goto fail;
                if (lobby->GetLobbyStatus() == LOBBYREQ_FAILED)
                    goto fail;
                *value = atoi(buf);
                value++;
            }
            m_state = STATE_SUMMARY;
            if (g_widgetMgr.m_messageBox.m_active)
                g_widgetMgr.m_messageBox.DoRelease();
            // Numbers of cars and tracks that this game does not know become the first one (but the number of cars, 0x43, and
            // that of tracks, 0x24, themselves pass).
            if (m_favouriteCar < 0 || m_favouriteCar > 0x43)
                m_favouriteCar = 0;
            if (m_driftCar < 0 || m_driftCar > 0x43)
                m_driftCar = 0;
            if (m_oncomingTrack < 0 || m_oncomingTrack > 0x24)
                m_oncomingTrack = 0;
            ShowSummary();
            return;
        }
        case LOBBYREQ_FAILED:
        fail: {
            m_state = STATE_FAILED;
            if (g_widgetMgr.m_messageBox.m_active)
                g_widgetMgr.m_messageBox.DoRelease();
            if (g_widgetMgr.m_vSelect.m_active)
                g_widgetMgr.m_vSelect.Release();
            if (g_widgetMgr.m_table.m_active)
                g_widgetMgr.m_table.DoRelease();
            const unsigned short *text = g_textBank->strings[TEXT_PROFILE_FAILED];
            const unsigned short *button2 = 0;
            const unsigned short *button1 = 0;
            if (g_promptButtons[MSGBOX_OK].first <= 9)
                button1 = g_textBank->strings[g_buttonTextIds[g_promptButtons[MSGBOX_OK].first]];
            if (g_promptButtons[MSGBOX_OK].second <= 9)
                button2 = g_textBank->strings[g_buttonTextIds[g_promptButtons[MSGBOX_OK].second]];
            g_widgetMgr.m_messageBox.SetPromptTexts(MSGBOX_OK, text, button1, button2, ANSWER_OK, false);
            return;
        }
        }
        return;
    }
    case STATE_FAILED:
        if (g_widgetMgr.m_messageBox.Poll(0, true))
            return;
        g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_timer = g_feFadeDuration;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
        PlayFeBackSound();
        return;
    case STATE_SUMMARY:
        if (player->menu.rep[kMenuAccept].pressed) {
            if (m_pos.pos == ROW_WHOLE_LIST) {
                if (g_widgetMgr.m_vSelect.m_active)
                    g_widgetMgr.m_vSelect.Release();
                g_widgetMgr.m_prompts.SetPrompts(HINT_BACK | HINT_CHANGE, PADARROW_UP_DOWN);
                ShowWholeList();
                return;
            }
            g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
            g_frontEndShared.m_pad = g_game.input.acceptPad;
            PlayFeStartSound();
            return;
        }
        if (player->menu.rep[kMenuBack].pressed) {
            g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
            g_frontEndShared.m_startFlag = false;
            g_frontEndShared.m_timer = g_feFadeDuration;
            g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
            PlayFeBackSound();
            return;
        }
        if (player->menu.rep[kMenuUp].pressed && m_pos.Prev())
            return;
        if (player->menu.rep[kMenuDown].pressed)
            m_pos.Next();
        return;
    case STATE_WHOLE_LIST:
        if (g_game.input.MenuBack(0)) {
            if (g_widgetMgr.m_vSelect.m_active)
                g_widgetMgr.m_vSelect.Release();
            g_widgetMgr.m_prompts.SetPrompts(HINT_BACK | HINT_SELECT | HINT_CHANGE, PADARROW_UP_DOWN);
            g_widgetMgr.m_vSelect.SetupDefault(&m_pos, m_items, krMenuTotalWidth);
            ShowSummary();
            return;
        }
        if (g_game.input.MenuUp(0)) {
            if (m_index > 0) {
                g_sfx.PlayVertical();
                m_index = m_index - 1;
                UpdateList();
            }
            return;
        }
        if (g_game.input.MenuDown(0)) {
            if (m_index < STATS - 1) {
                g_sfx.PlayVertical();
                m_index = m_index + 1;
                UpdateList();
            }
        }
        return;
    }
}

struct CFeStyledCell;
struct CFeIconXform; struct CFeStyledCell; struct CFeTextCell;      // cell callback argument types (cg1/fenode.h)
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);   // 0x1C3750
void FeGetCellTextSize(CVec2 *out, int unused, CFeStyledCell *cell);      // 0x1C4750 (cdecl)
void DrawFeCellTextFit(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeTextCell *cell);               // 0x1C4030 (address only: the title row's draw callback)

// The same for FormatTextArgs 0x7CC90, called by ShowSummary. done and total must come in by value.
static __forceinline void StatTotalText(int done, unsigned short *out, const unsigned short *fmt, int total)
{
    FormatTextArgs(&done, out, fmt, &total);
}

// FUNCTION: 0x000ae800 ?ShowSummary@CB3OnlinePlayerStatsPage@@QAEXXZ
// Fills the six captions and values of the summary (favourite car, name, Burnout points, crash damage, takedowns, events), builds
// its six-row table (the first row shows the car's picture) and opens the table widget over it.
// The part from the title mark to the icon must stay a block of its own.
void CB3OnlinePlayerStatsPage::ShowSummary()
{
    m_state = STATE_SUMMARY;
    // The captions and values.
    m_caption[0] = g_textBank->strings[TEXT_FAVORITE_CAR];
    m_summaryTexts[0][0] = 0;
    m_caption[1] = g_textBank->strings[TEXT_DRIVER_NAME];
    {
        const UTF16 *src = m_name;
        UTF16 *dst = m_summaryTexts[1];
        *dst = *src;
        while (*src != 0) {
            src++;
            dst++;
            *dst = *src;
        }
    }
    m_caption[2] = g_textBank->strings[TEXT_STAT_BURNOUT_POINTS];
    FORMAT_SIGNED(m_summaryTexts[2], m_score);
    m_caption[3] = g_textBank->strings[TEXT_STAT_CRASH_DAMAGE];
    FormatMoney(m_summaryTexts[3], m_crashDamage);
    m_caption[4] = g_textBank->strings[TEXT_BOARD_TAKEDOWNS];
    FORMAT_SIGNED(m_summaryTexts[4], m_takedowns);
    m_caption[5] = g_textBank->strings[TEXT_STAT_EVENTS_COMPLETED];
    StatTotalText(m_crashEventsCompleted + m_raceEventsCompleted, m_summaryTexts[5], g_textBank->strings[TEXT_N_OF_M], 0xAD);
    // The table: two columns, a tall first row for the car's picture.
    m_summaryGrid.rows = 6;
    m_summaryGrid.rowMetrics = m_summaryRowSizes;
    m_summaryGrid.colMetrics = m_summaryColSizes;
    m_summaryGrid.cols = 2;
    m_summaryGrid.cells = m_summaryGridCells[0];
    m_summaryGrid.textBuffer = m_workText;
    m_summaryGrid.maxSize = CVec2(-1.0f, -1.0f);
    m_summaryColSizes[0].size = 144.0f;
    m_summaryColSizes[0].gap = 40.0f;
    m_summaryColSizes[0].flexible = false;
    m_summaryColSizes[1].gap = 8.0f;
    m_summaryColSizes[1].size = 144.0f;
    m_summaryColSizes[1].flexible = false;
    m_summaryRowSizes[0].gap = 0.0f;
    m_summaryRowSizes[0].flexible = false;
    m_summaryRowSizes[0].size = 80.0f;
    for (int i = 1; i < 6; i++) {
        m_summaryRowSizes[i].gap = 8.0f;
        m_summaryRowSizes[i].size = 32.0f;
        m_summaryRowSizes[i].flexible = false;
    }
    // Its text cells: captions on the left, values on the right.
    for (int i = 0; i < 6; i++) {
        for (int j = 0; j < 2; j++) {
            const UTF16 *text;
            if (j == 0) {
                text = m_caption[i];
                m_cells[i * 2 + j].pivot = CVec2(0.0f, 0.5f);
            } else {
                text = m_summaryTexts[i];
                m_cells[i * 2 + j].pivot = CVec2(1.0f, 0.5f);
            }
            m_cells[i * 2 + j].colour = g_frontEndShared.colour;
            m_cells[i * 2 + j].text = text;
            m_cells[i * 2 + j].height = krCellTextHeight;
            m_cells[i * 2 + j].font = g_graphicsManager.m_fontSmall;
            m_cells[i * 2 + j].style = 0;
        }
    }
    for (char i = 0; i < 6; i++) {
        m_summaryGridCells[i][0].draw = (void *)DrawFeCellFitB;
        m_summaryGridCells[i][0].measure = (void *)FeGetCellTextSize;
        m_summaryGridCells[i][0].data = &m_cells[i * 2];
        m_summaryGridCells[i][1].draw = (void *)DrawFeCellFitB;
        m_summaryGridCells[i][1].measure = (void *)FeGetCellTextSize;
        m_summaryGridCells[i][1].data = &m_cells[i * 2 + 1];
    }
    // The first row: "favorite car" and the car's picture, which has the name of the car's id.
    {
        char name[13];
        m_titleMark.offset = CVec2(0.0f, 0.0f);
        m_titleMark.font = g_graphicsManager.m_font;
        m_titleMark.lineGap = 1.0f;
        m_titleMark.size = krTitleTextHeight;
        m_titleMark.firstLine = -1;
        m_titleMark.lastLine = -1;
        m_title.colour = g_frontEndShared.colour;
        m_title.pivot = CVec2(0.0f, 0.5f);
        m_title.width = 144.0f;
        m_title.right = 144.0f;
        m_title.text = m_caption[0];
        m_title.flags = 1;
        m_title.drawKind = 0;
        m_title.params = &m_titleMark;
        m_summaryGridCells[0][0].draw = (void *)DrawFeCellTextFit;
        m_summaryGridCells[0][0].measure = (void *)FeTextCellSize;
        m_summaryGridCells[0][0].data = &m_title;
        CgsID id = 0;
        if (m_favouriteCar != -1 && m_favouriteCar < NUM_CARS)
            id = g_carIds[m_favouriteCar];
        if (id == 0)
            id = 0x5B55839B95EB4000ui64;        // "COMPCAR1", the first car
        CgsIDToString(id, name);
        for (char *p = name + 11; *p == ' ' && p >= name; p--)
            *p = 0;
        m_icon.colour = g_frontEndShared.m_white;
        m_icon.size = CVec2(krIconSpan, krPictureMiddleYB);
        m_icon.pivot = CVec2(1.0f, 0.5f);
        m_icon.uv0 = CVec2(0.0f, 0.0f);
        m_icon.uv1 = CVec2(1.0f, 1.0f);
        m_iconTex = g_feTextures->Find(name);
        m_summaryGridCells[0][1].draw = (void *)DrawFeIcon;
        m_summaryGridCells[0][1].measure = (void *)FeGetIconSize;
        m_summaryGridCells[0][1].data = &m_icon;
    }
    if (g_widgetMgr.m_table.m_active)
        g_widgetMgr.m_table.DoRelease();
    {
        CVec2 size, pivot, anchor;
        size.x = 352.0f;
        size.y = 272.0f;
        pivot.x = 0.0f;
        pivot.y = 0.0f;
        anchor.x = 256.0f;
        anchor.y = 96.0f;
        g_widgetMgr.m_table.OpenHeadingAndBars(&m_summaryGrid, &anchor, &pivot, &size, m_numRows, m_summaryBars);
    }
}

// Helpers like StatDigits for the calls of FormatValue (all of them reach IntToWStr 0x1B2EF0 or WStrFormat). OptPercent writes
// a percentage, OptBankText "count of total".
static __forceinline void OptDistance(UTF16 *dst, float metres) { FormatDistanceText(dst, metres); }
static __forceinline void OptPercent(UTF16 *dst, int percent) { FormatPercentText(dst, percent); }
static __forceinline void OptMoney(UTF16 *dst, int dollars) { FormatMoney(dst, dollars); }
static __forceinline void OptBankText(UTF16 *dst, int count, int total) { FormatCountOf(dst, count, total); }

// A signed number with the thousands separator. FormatValue must use this function, ShowSummary the macro.
static __forceinline void SignedText(UTF16 *dst, int value)
{
    if (value < 0) {
        value = -value;
        *dst++ = g_minusSign;
    }
    StatDigits(dst, value);
}

// The text id of a track and of a car, or "unknown track" (for the car too).
static __forceinline int TrackTextId(int track)
{
    return track > -1 ? g_trackTextIds[track] : TEXT_UNKNOWN_TRACK;
}

static __forceinline int CarTextId(int car)
{
    return car > -1 ? g_carTextIds[car] : TEXT_UNKNOWN_TRACK_CAPITALS;
}

// FUNCTION: 0x000aee30
// Writes the text of value `index` (an EStat) into dst: with wantValue 0 its caption, otherwise the value. "---" stands for a
// distance, car or track the player has not got. Every copy must be WStrCopy, the text ids of the track and of the
// drift's car must go through the inline functions above.
bool CB3OnlinePlayerStatsPage::FormatValue(int index, UTF16 *dst, int wantValue)
{
    if (wantValue == 0) {
        const UTF16 *text = g_textBank->strings[s_captionIds[index]];
        if (text) {
            WStrCopy(dst, text);
        } else {
            dst[0] = '?';
            dst[1] = 0;
        }
        return true;
    }
    const UTF16 *text;
    switch (index) {
    case STAT_BURNOUT_POINTS:
        SignedText(dst, m_score);
        break;
    case STAT_CRASH_DAMAGE:
        OptMoney(dst, m_crashDamage);
        break;
    case STAT_TAKEDOWNS:
        SignedText(dst, m_takedowns);
        break;
    case STAT_RACE_EVENTS:
        SignedText(dst, m_onlineRaces);
        break;
    case STAT_CRASH_EVENTS:
        SignedText(dst, m_onlineCrashes);
        break;
    case STAT_EVENTS_COMPLETED:
        OptBankText(dst, m_crashEventsCompleted + m_raceEventsCompleted, 0xad);
        break;
    case STAT_GOLD_MEDALS:
        SignedText(dst, m_goldMedals);
        break;
    case STAT_FAVOURITE_CAR: {
        CgsID id = GetCarId(m_favouriteCar);
        if (id == 0)
            id = 0x5B55839B95EB4000ULL;         // "COMPCAR1", the first car
        int car = FindCarIndex(id);
        text = 0;
        if (car != -1) {
            int textId = CarTextId(car);
            text = g_textBank->strings[textId];
        }
        if (!text)
            text = kNoValueText;
        WStrCopy(dst, text);
        break;
    }
    case STAT_LONGEST_ONCOMING:
        if (m_oncomingDistance > 0) {
            OptDistance(dst, (float)m_oncomingDistance);
            break;
        }
        WStrCopy(dst, kNoValueText);
        break;
    case STAT_LONGEST_ONCOMING_TRACK:
        if (m_oncomingDistance > 0 && m_oncomingTrack > -1 && m_oncomingTrack < 0x24) {
            int textId = TrackTextId(m_oncomingTrack);
            text = g_textBank->strings[textId];
            WStrNCpy(dst, text, 0x18);
            break;
        }
        WStrCopy(dst, kNoValueText);
        break;
    case STAT_LONGEST_DRIFT:
        if (m_driftDistance > 0) {
            OptDistance(dst, (float)m_driftDistance);
            break;
        }
        WStrCopy(dst, kNoValueText);
        break;
    case STAT_LONGEST_DRIFT_CAR:
        if (m_driftDistance > 0 && m_driftCar > -1 && m_driftCar < 0x43) {
            int textId = CarTextId(m_driftCar);
            text = g_textBank->strings[textId];
            if (text) {
                WStrCopy(dst, text);
                break;
            }
        }
        WStrCopy(dst, kNoValueText);
        break;
    case STAT_SIGNATURE_TAKEDOWNS:
        OptBankText(dst, m_signatureTakedowns, 0x14);
        break;
    case STAT_TAKEDOWN_TARGETS:
        SignedText(dst, m_takedownTargets);
        break;
    case STAT_GAME_COMPLETE:
        OptPercent(dst, m_gameComplete);
        break;
    }
    return true;
}

struct CFeStyledCell;
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);   // 0x1C3750
void FeGetCellTextSize(CVec2 *out, int unused, CFeStyledCell *cell);      // 0x1C4750 (cdecl)

// FUNCTION: 0x000af090 ?ShowWholeList@CB3OnlinePlayerStatsPage@@QAE_NXZ
// Opens the whole list: builds the table of seven rows with caption and value (the middle one selected, the others
// fading), shows the table widget (g_widgetMgr+0x49D0) over it and fills the rows.
// `start` must be made before workText is set and copied after it.
bool CB3OnlinePlayerStatsPage::ShowWholeList()
{
    m_state = STATE_WHOLE_LIST;
    m_listGrid.cols = 2;
    m_listGrid.rows = 7;
    m_listGrid.rowMetrics = m_listRowSizes;
    m_listGrid.cells = m_listGridCells[0];
    m_listGrid.colMetrics = m_listColSizes;
    CVec2 start(-1.0f, -1.0f);
    m_listGrid.textBuffer = m_workText;
    m_listGrid.maxSize = start;
    m_listColSizes[0].gap = 48.0f;
    m_listColSizes[0].size = 304.0f;
    m_listColSizes[1].size = 176.0f;
    m_listColSizes[0].flexible = false;
    m_listColSizes[1].gap = 0.0f;
    m_listColSizes[1].flexible = false;
    for (int i = 0; i < 7; i++) {
        m_listRowSizes[i].gap = 8.0f;
        m_listRowSizes[i].size = 24.0f;
        m_listRowSizes[i].flexible = false;
    }
    // The cells of each row; the middle row is the selected one.
    for (int i = 0; i < 7; i++) {
        CVec4 colour;
        if (i == 3) {
            colour = g_frontEndShared.m_selected;
        } else {
            colour = g_frontEndShared.colour;
            colour.w = 1.0f - AbsInt(i - 3) * krRowFade;
        }
        m_captionCells[i].pivot = CVec2(0.0f, 0.5f);
        m_captionCells[i].colour = colour;
        m_captionCells[i].text = m_captionTexts[i];
        m_captionCells[i].height = krValueRise;
        m_captionCells[i].font = g_graphicsManager.m_fontSmall;
        m_captionCells[i].style = 0;
        m_valueCells[i].pivot = CVec2(1.0f, 0.5f);
        m_valueCells[i].colour = colour;
        m_valueCells[i].text = m_valueTexts[i];
        m_valueCells[i].height = krValueRise;
        m_valueCells[i].font = g_graphicsManager.m_fontSmall;
        m_valueCells[i].style = 0;
        m_listGridCells[i][0].draw = (void *)DrawFeCellFitB;
        m_listGridCells[i][0].measure = (void *)FeGetCellTextSize;
        m_listGridCells[i][0].data = &m_captionCells[i];
        m_listGridCells[i][1].draw = (void *)DrawFeCellFitB;
        m_listGridCells[i][1].measure = (void *)FeGetCellTextSize;
        m_listGridCells[i][1].data = &m_valueCells[i];
    }
    if (g_widgetMgr.m_table.m_active)
        g_widgetMgr.m_table.DoRelease();
    {
        CVec2 size, pivot, anchor;
        size.x = 560.0f;
        size.y = 240.0f;
        pivot.x = 0.0f;
        pivot.y = 0.0f;
        anchor.x = 40.0f;
        anchor.y = 128.0f;
        g_widgetMgr.m_table.PrepareRowBackgrounds(&anchor, &size, 0, &pivot, true, &m_listGrid, m_listBars);
    }
    UpdateList();
    return true;
}

// Writes the caption of value `index`, or "?" when the text is missing (what FormatValue does with wantValue 0).
static __forceinline void OptionCaption(int index, UTF16 *dst)
{
    const UTF16 *text = g_textBank->strings[s_captionIds[index]];
    if (text) {
        WStrCpy(dst, text);
    } else {
        dst[0] = '?';
        dst[1] = 0;
    }
}

// FUNCTION: 0x000af380 ?UpdateList@CB3OnlinePlayerStatsPage@@
// Fills the seven rows around the selected value: the texts, and for the bar behind each a colour that fades with the
// distance from the middle row; rows outside the list are empty.
// `index` must be declared before `bar`.
void CB3OnlinePlayerStatsPage::UpdateList()
{
    CONV_STACK_THIS();
    for (int i = 0; i < 7; i++) {
        int index = i + m_index - 3;
        CFeSpriteDef **bar = &m_listBars[i];
        if (index >= 0 && index < STATS) {
            OptionCaption(index, m_captionTexts[i]);
            FormatValue(index, m_valueTexts[i], 1);
            CVec4 colour;
            colour.x = 1.0f;
            colour.y = 1.0f;
            colour.z = 1.0f;
            colour.w = 1.0f - AbsInt(i - 3) * krRowFade;
            if (*bar)
                (*bar)->colour = colour;
        } else {
            m_captionTexts[i][0] = 0;
            m_valueTexts[i][0] = 0;
            if (*bar) {
                CVec4 colour;
                colour.x = 0.0f;
                colour.y = 0.0f;
                colour.z = 0.0f;
                colour.w = 0.0f;
                (*bar)->colour = colour;
            }
        }
    }
}


// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
// ==== end of data ====
