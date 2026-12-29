// The STATS page of the driver details (CB3MyBurnoutRewardsStatsPage): a scrolling list of 30 figures from the profile (takedowns,
// distances, medals, favourite car ...); "goal" in a name of this file means such a line, but in GroupGoalsMet a takedown target.
// Also the opening of the trophies page (CB3MyBurnoutRewardsTrophiesPage).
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
#include "core/inobject.h"
#include "gamemodes/racestats.h"
#include "render/graphicsmgr.h"
extern int g_language;               // 0x0045B9BC (audio/musicplayerdata.h pulls in <xtl.h>)
#include "frontend/flow.h"              // LANGUAGE_
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "frontend/flowscreens.h"       // CB3MyBurnoutRewardsTrophiesPage
#include "cg1/wstring.h"
#include "score/crashmessage.h"
#include "frontend/fescreen.h"
#include "audio/sfxplayer.h"
#include "game/b3game.h"
#include "core/conv.h"
extern int g_feArrowsEnabled;           // 0x004A1D70 (widgets/table)

#include "game/savegame.h"
#include "profile/calculateddata.h"
#include "camera/cartables.h"
#include "camera/tracktables.h"
#include "frontend/drivermenu.h"
#include "core/assign.h"

// The file's own constants, in the game's order. The names of the derived ones decide their order in memory: do not rename.
extern const wchar_t kNoGoalText[] = L"---";    // 0x003913F8
const float krGoalColumnGap = 40.0f;

const float krRevealSeconds = krFadeLevel;                              // 0x0056BDA0 0.35
const float krGoalTextSize = krTilePixels * 1.5f;                       // 0x0056BD78 24

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants225(float r) { return r * krGoalColumnGap + r * krPopupWidth; }

// FUNCTION: 0x000817d0
void FormatPercentText(UTF16 *dst, int value)
{
    FormatInt(&value, dst, g_textBank->strings[TEXT_PERCENT]);
}

// FUNCTION: 0x00081800
// Writes a distance in metres with its unit: feet for the two kinds of English, metres otherwise. Only for German, French and
// Spanish a space is put before the unit.
void FormatDistanceText(UTF16 *dst, float metres)
{
    int lang = g_language;
    float dist;
    int textId;
    if (lang == LANGUAGE_ENGLISH_UK || lang == LANGUAGE_ENGLISH) {
        dist = metres * 3.28084f;
        textId = TEXT_DETAILS_FEET;
    } else {
        dist = metres;
        textId = TEXT_DETAILS_METRES;
    }
    const UTF16 *unit = g_textBank->strings[textId];
    UTF16 *p = dst;
    if (dist < 0.0f) {
        dist = 0.0f - dist;
        *p++ = g_minusSign;
    }
    int n = (int)dist;
    if (n < 0) {
        n = -n;
        *p++ = g_minusSign;
    }
    IntToWStr(p, n, 0, g_thousandSep);
    if (lang >= LANGUAGE_GERMAN && lang <= LANGUAGE_SPANISH) {
        UTF16 space[2] = { ' ', 0 };
        WStrCat(dst, space);
    }
    WStrCpy(dst + WStrLen(dst), unit);
}

// FUNCTION: 0x000818f0
// Shows the list of figures: becomes the current screen and builds the widgets.
bool CB3MyBurnoutRewardsStatsPage::Show()
{
    if (g_frontEndShared.m_screen == &g_screenMgr.m_loadingScreen) {
        g_frontEndShared.Reset();
        g_frontEndShared.m_loading = false;
    }
    g_frontEndShared.m_screen = this;
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = 0.0f;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_FADE_IN;
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_DARK_MOVIE);
    g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_CANCEL | HINT_CHANGE, PADARROW_UP_DOWN);
    g_widgetMgr.m_promptBar.Refresh();
    g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_STATS]);
    m_firstRow = 0;
    BuildStatList();
    return true;
}

// SetArrows(1) / SetArrows(2) of CB3TableComponent (table.cpp) written out: one of the two scroll arrows dimmed.
// The colours must stand in these helpers, not in Update itself.
static __forceinline void StatArrowsLast()
{
    CVec4 on;
    on.x = 1.0f; on.y = 1.0f; on.z = 1.0f; on.w = 1.0f;
    CVec4 dim;
    dim.x = 1.0f; dim.y = 1.0f; dim.z = 1.0f; dim.w = 0.5f;
    if (g_feArrowsEnabled) {
        g_widgetMgr.m_table.m_arrow0->colour = on;
        g_widgetMgr.m_table.m_arrow1->colour = dim;
    }
}

static __forceinline void StatArrowsFirst()
{
    CVec4 on;
    on.x = 1.0f; on.y = 1.0f; on.z = 1.0f; on.w = 1.0f;
    CVec4 dim;
    dim.x = 1.0f; dim.y = 1.0f; dim.z = 1.0f; dim.w = 0.5f;
    if (g_feArrowsEnabled) {
        g_widgetMgr.m_table.m_arrow0->colour = dim;
        g_widgetMgr.m_table.m_arrow1->colour = on;
    }
}

// BuildStatList must call RefreshStatTexts through this helper.
static __forceinline void RefreshStatTextsCall(CB3MyBurnoutRewardsStatsPage *screen)
{
    RefreshStatTexts(screen);
}

// FUNCTION: 0x000819a0 ?Update@CB3MyBurnoutRewardsStatsPage@@
// Per-frame input of the list of figures: back leaves the screen, up/down scroll the list (first visible row
// 0..25) and the two scroll arrows dim at either end. Back leaves with the fade and the sound of
// "accept", as it does on the pages of the REWARDS menu and on RECORDS.
void CB3MyBurnoutRewardsStatsPage::Update()
{
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return;
    if (g_game.input.MenuBack(0)) {
        g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_timer = g_feFadeDuration;
        PlayFeStartSound();
        return;
    }
    int *firstRow = &m_firstRow;
    if (g_game.input.MenuUp(0)) {
        if (*firstRow > 0) {
            --*firstRow;
            RefreshStatTexts(this);
            g_sfx.PlayVertical();
        }
    } else if (g_game.input.MenuDown(0)) {
        if (*firstRow < 25) {
            ++*firstRow;
            RefreshStatTexts(this);
            g_sfx.PlayVertical();
        }
    }
    int row = *firstRow;
    if (row > 0) {
        if (row < 25) {
            g_widgetMgr.m_table.SetArrows(0);
        } else {
            StatArrowsLast();
        }
    } else if (row < 25) {
        StatArrowsFirst();
    }
}
extern const int g_carTextIds[];        // 0x0039FFB8

// "n of m" for one region: the entries above level 0, and all of them.
static __forceinline int RegionDone(const SRegionCount &r) { return r.byLevel[1] + r.byLevel[2] + r.byLevel[3]; }
CgsID GetFavouriteVehicleID();                     // 0x0001BD10
CgsID GetLongestOncomingTrack();                 // 0x0001BA90
CgsID GetLongestDriftTrack();                 // 0x0001BB80
CgsID GetLongestOncomingVehicle(const SProfileRecord *r);  // 0x0001BAB0
CgsID GetLongestDriftVehicle(const SProfileRecord *r);  // 0x0001BBA0

// Writes a signed number.
#define FormatSigned(out_, value_)                                                      do {                                                                                    UTF16 *o_ = (out_);                                                                 int    v_ = (value_);                                                               if (v_ < 0) {                                                                           v_ = -v_;                                                                           *o_++ = g_minusSign;                                                                    }                                                                                   IntToWStr(o_, v_, 1, g_thousandSep);                                            } while (0)

// The bank text of an id. FormatStatText must read the shared `text` through this helper.
static __forceinline const UTF16 *GoalBankText(int id)
{
    return g_textBank->strings[id];
}

typedef CB3MyBurnoutRewardsStatsPage CStatsPage;    // for its lines

// FUNCTION: 0x00081bb0 FormatStatText
// Writes the name of line `line` (STAT_) or, with STATTEXT_FIGURE, its current value text into `out`.
// The favourite vehicle, the two tracks and the oncoming car must leave the switch with `break`, the drift car must copy its
// text itself.
bool FormatStatText(int line, int mode, UTF16 *out)
{
    CONV_STACK(out);
    const SProfileRecord *rec = g_profile;
    if (mode == CStatsPage::STATTEXT_NAME) {
        const UTF16 *text = g_textBank->strings[g_statNameIds[line]];
        if (text) {
            WStrCopy(out, text);
            return true;
        }
        out[0] = '?';
        out[1] = 0;
        return true;
    }
    int value;
    const UTF16 *text;
    switch (line) {
    // The plain counts.
    case CStatsPage::STAT_BURNOUT_POINTS: value = rec->burnoutPoints; goto fmt;
    case CStatsPage::STAT_CRASH_DAMAGE: value = rec->crashDamage; goto fmt;
    case CStatsPage::STAT_TAKEDOWNS_OFFLINE: value = g_calculatedData.m_offlineTakedowns; goto fmt;
    case CStatsPage::STAT_TAKEDOWNS_ONLINE: value = rec->onlineTakedowns; goto fmt;
    case CStatsPage::STAT_SLAMS_OFFLINE: value = rec->offlineSlams; goto fmt;
    case CStatsPage::STAT_SLAMS_ONLINE: value = rec->onlineSlams; goto fmt;
    case CStatsPage::STAT_RACES_OFFLINE: value = rec->offlineRaces; goto fmt;
    case CStatsPage::STAT_RACES_ONLINE: value = rec->onlineRaces; goto fmt;
    case CStatsPage::STAT_CRASHES_OFFLINE: value = rec->offlineCrashes; goto fmt;
    case CStatsPage::STAT_CRASHES_ONLINE: value = rec->onlineCrashes;
    fmt:
        FormatSigned(out, value);
        return true;
    case CStatsPage::STAT_EVENTS_UNLOCKED: {
        int unlocked = g_calculatedData.m_numEventsUnlocked + g_calculatedData.m_numCrashesUnlocked;
        UTF16 *digits = out;
        if (unlocked < 0) {
            UTF16 minus = g_minusSign;
            unlocked = -unlocked;
            *digits++ = minus;
        }
        IntToWStr(digits, unlocked, 1, g_thousandSep);
        return true;
    }
    // "n / m": events and medals. There are 173 events (0xAD). `total` is the number of events there are in a region, but in the row
    // of the world the number of events with a medal.
    case CStatsPage::STAT_EVENTS_COMPLETED: FormatCountOf(out, g_calculatedData.m_numCompleted, 0xAD); return true;
    case CStatsPage::STAT_GOLD_MEDALS:
        FormatSigned(out, g_calculatedData.m_numGold);      // in the game too: the next line writes over it
        FormatCountOf(out, g_calculatedData.m_numGold, g_calculatedData.m_medals[MEDALROW_US].total + g_calculatedData.m_medals[MEDALROW_EU].total + g_calculatedData.m_medals[MEDALROW_AS].total);
        return true;
    case CStatsPage::STAT_SPECIAL_GOLD: FormatCountOf(out, g_calculatedData.m_numSpecialGold, 10); return true;
    case CStatsPage::STAT_MEDALS: FormatCountOf(out, g_calculatedData.m_medals[MEDALROW_WORLD].total, 0xAD); return true;
    case CStatsPage::STAT_MEDALS_USA:
        // Must be this sum, not RegionDone.
        FormatCountOf(out, g_calculatedData.m_medals[MEDALROW_US].byLevel[3] + g_calculatedData.m_medals[MEDALROW_US].byLevel[2] + g_calculatedData.m_medals[MEDALROW_US].byLevel[1],
                       g_calculatedData.m_medals[MEDALROW_US].total);
        return true;
    case CStatsPage::STAT_MEDALS_EUROPE:
        FormatCountOf(out, RegionDone(g_calculatedData.m_medals[MEDALROW_EU]), g_calculatedData.m_medals[MEDALROW_EU].total);
        return true;
    case CStatsPage::STAT_MEDALS_FAR_EAST:
        FormatCountOf(out, RegionDone(g_calculatedData.m_medals[MEDALROW_AS]), g_calculatedData.m_medals[MEDALROW_AS].total);
        return true;
    // The favourite car, and the two longest runs: how far, where and in which car. "---" when there is none.
    case CStatsPage::STAT_FAVORITE_VEHICLE: {
        CgsID id = GetFavouriteVehicleID();
        if (id == 0)
            id = 0x5B55839B95EB4000ui64;        // "COMPCAR1", the compact car the player begins with
        int car = FindCarIndex(id);
        if (car != -1) {
            text = GoalBankText(car > -1 ? g_carTextIds[car] : TEXT_UNKNOWN_TRACK_CAPITALS);
            if (text)
                break;
        }
        WStrCopy(out, kNoGoalText);
        return true;
    }
    case CStatsPage::STAT_ONCOMING:
        if (g_calculatedData.m_oncomingDistance > 0.0f) {
            FormatDistanceText(out, g_calculatedData.m_oncomingDistance);
            return true;
        }
        WStrCopy(out, kNoGoalText);
        return true;
    case CStatsPage::STAT_ONCOMING_TRACK:
        if (g_calculatedData.m_oncomingDistance > 0.0f) {
            text = GoalBankText(GetTrackNameId(FindTrackIndex(GetLongestOncomingTrack())));
            break;
        }
        WStrCopy(out, kNoGoalText);
        return true;
    case CStatsPage::STAT_ONCOMING_CAR:
        if (g_calculatedData.m_oncomingDistance > 0.0f) {
            CgsID id = GetLongestOncomingVehicle(g_profile);
            if (id != 0) {
                int car = FindCarIndex(id);
                if (car != -1) {
                    text = GoalBankText(car > -1 ? g_carTextIds[car] : TEXT_UNKNOWN_TRACK_CAPITALS);
                    if (text)
                        break;
                }
            }
        }
        WStrCopy(out, kNoGoalText);
        return true;
    case CStatsPage::STAT_DRIFT:
        if (g_calculatedData.m_driftDistance > 0.0f) {
            FormatDistanceText(out, g_calculatedData.m_driftDistance);
            return true;
        }
        WStrCopy(out, kNoGoalText);
        return true;
    case CStatsPage::STAT_DRIFT_TRACK:
        if (g_calculatedData.m_driftDistance > 0.0f) {
            text = GoalBankText(GetTrackNameId(FindTrackIndex(GetLongestDriftTrack())));
            break;
        }
        WStrCopy(out, kNoGoalText);
        return true;
    case CStatsPage::STAT_DRIFT_CAR:
        if (g_calculatedData.m_driftDistance > 0.0f) {
            CgsID id = GetLongestDriftVehicle(g_profile);
            if (id != 0) {
                int car = FindCarIndex(id);
                if (car != -1) {
                    text = GoalBankText(car > -1 ? g_carTextIds[car] : TEXT_UNKNOWN_TRACK_CAPITALS);
                    if (text) {
                        WStrCopy(out, text);
                        return true;
                    }
                }
            }
        }
        WStrCopy(out, kNoGoalText);
        return true;
    // "n / m" again: what is collected.
    case CStatsPage::STAT_CAR_COUNT: FormatCountOf(out, g_calculatedData.m_numCarsUnlocked, NUM_CARS); return true;
    case CStatsPage::STAT_SIGNATURES: FormatCountOf(out, g_calculatedData.m_numSignatures, 20); return true;
    case CStatsPage::STAT_HEADLINES: FormatCountOf(out, g_calculatedData.m_numHeadlines, 10); return true;
    case CStatsPage::STAT_TARGETS: FormatCountOf(out, g_calculatedData.m_numTargetsMet, 20); return true;
    case CStatsPage::STAT_GAME_COMPLETE:  FormatPercentText(out, g_calculatedData.m_percentComplete); return true;
    default: return true;
    }
    WStrCopy(out, text);
    return true;
}

struct CFeIconXform; struct CFeStyledCell; struct CFeTextCell;      // cell callback argument types (cg1/fenode.h)
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);                  // 0x001C3750
void FeGetCellTextSize(CVec2 *out, int unused, CFeStyledCell *cell);                  // 0x001C4750

#include "core/rdataconst.h"

// FUNCTION: 0x00082010 ?BuildStatList@CB3MyBurnoutRewardsStatsPage@@QAE_NXZ
// Builds the table: its rows and columns, the cells with the names and the figures, and the widget that shows it.
// The second loop must use full member paths, no row pointers.
bool CB3MyBurnoutRewardsStatsPage::BuildStatList()
{
    CB3MyBurnoutRewardsStatsPage *v = this;
    CVec4 colour;
    colour.v = g_frontEndShared.m_selected.v;
    // The table: five rows, the names on the left and the figures on the right.
    v->m_grid.rows = 5;
    v->m_grid.cols = 2;
    v->m_grid.rowMetrics = v->m_gridRows;
    v->m_grid.colMetrics = v->m_gridCols;
    v->m_grid.cells = v->m_gridCells[0];
    v->m_grid.textBuffer = v->m_workText;
    v->m_grid.maxSize = CVec2(-1.0f, -1.0f);
    v->m_gridCols[0].gap = 48.0f;
    v->m_gridCols[0].flexible = false;
    v->m_gridCols[0].size = 304.0f;
    v->m_gridCols[1].size = 136.0f;
    v->m_gridCols[1].gap = 0.0f;
    v->m_gridCols[1].flexible = false;
    for (int i = 0; i < 5; i++) {
        if (i == 0)
            v->m_gridRows[i].gap = 0.0f;
        else
            v->m_gridRows[i].gap = kTwentyFour;
        v->m_gridRows[i].size = krGoalTextSize;
        v->m_gridRows[i].flexible = false;
    }
    CVec2 left(0.0f, 0.5f);
    CVec2 right(1.0f, 0.5f);
    for (int i = 0; i < 5; i++) {
        v->m_nameCells[i].pivot = left;
        v->m_nameCells[i].colour = colour;
        v->m_nameCells[i].text = v->m_nameTexts[i];
        v->m_nameCells[i].height = krGoalTextSize;
        v->m_nameCells[i].font = g_graphicsManager.m_fontSmall;
        v->m_nameCells[i].style = 0;
        v->m_valueCells[i].pivot = right;
        v->m_valueCells[i].colour = colour;
        v->m_valueCells[i].text = v->m_valueTexts[i];
        v->m_valueCells[i].height = krGoalTextSize;
        v->m_valueCells[i].font = g_graphicsManager.m_fontSmall;
        v->m_valueCells[i].style = 0;
        v->m_gridCells[i][0].draw = (void *)DrawFeCellFitB;
        v->m_gridCells[i][0].measure = (void *)FeGetCellTextSize;
        v->m_gridCells[i][0].data = &v->m_nameCells[i];
        v->m_gridCells[i][1].draw = (void *)DrawFeCellFitB;
        v->m_gridCells[i][1].measure = (void *)FeGetCellTextSize;
        v->m_gridCells[i][1].data = &v->m_valueCells[i];
    }
    CVec2 zero(0.0f, 0.0f);
    CVec2 size(5.2e+02f, k240);
    CVec2 origin(4e+01f, k128);
    g_widgetMgr.m_table.PrepareRowBackgrounds(&origin, &size, 1, &zero, true, &v->m_grid, v->m_bars);
    RefreshStatTextsCall(this);
    return true;
}

// The empty row of RefreshStatTexts. CONV_ALIGN16_OBJ must stand here, not in RefreshStatTexts itself.
static __forceinline void ClearStatRow(UTF16 *name, UTF16 *value)
{
    CONV_ALIGN16_OBJ();
    *name = 0;
    *value = 0;
}

// FUNCTION: 0x00082290
// Fills the five visible rows: the figure's name on the left, its value on the right.
void __stdcall RefreshStatTexts(CB3MyBurnoutRewardsStatsPage *screen)
{
    int     row   = 0;
    UTF16  *value = screen->m_valueTexts[0];
    UTF16  *name  = screen->m_nameTexts[0];
    for (; row < 5; row++, value += 30, name += 44) {
        int line = screen->m_firstRow + row;
        if (line < 0 || line >= CStatsPage::NUM_STATS) {
            ClearStatRow(name, value);
        } else {
            const UTF16 *text = g_textBank->strings[g_statNameIds[line]];
            if (text) {
                WStrCpy(name, text);
            } else {
                name[0] = '?';
                name[1] = 0;
            }
            FormatStatText(line, CStatsPage::STATTEXT_FIGURE, value);
        }
    }
}

extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_singleHelp IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C

// Show must call SetHelp through this helper, with the text stored last.
static __forceinline void SetStatHelp(CFeHelpText *help, const unsigned short *text, float width)
{
    help->list.pos = 0;
    help->list.count = 1;
    help->text = text;
    g_widgetMgr.m_helpBar.SetHelp(help, width, &help->list, 0);
}

// Whether every goal of goal group `group` (five per group) has been met.
static __forceinline bool GroupGoalsMet(int group)
{
    for (int i = 0; i < 5; i++) {
        if (!g_calculatedData.m_targetMet[group * 5 + i])
            return false;
    }
    return true;
}

// FUNCTION: 0x00082350 ?Show@CB3MyBurnoutRewardsTrophiesPage@@QAE_NXZ
// Opens the trophies page: makes the screen current, shows the background, the header, one trophy per group of five targets
// (invisible while a target of the group is still open) and the help bar.
// The order of the table stores must stay (pivots between positions[0] and [1]), and the group must be read back
// from m_group.
bool CB3MyBurnoutRewardsTrophiesPage::Show()
{
    int   ids[4];
    float sizes[8];
    float pivots[8];
    float zeros[8];
    float positions[8];
    float uvs[8];
    CVec4 colours[4];
    positions[0] = 48.0f;
    pivots[0] = 0.5f; pivots[1] = 0.5f; pivots[2] = 0.5f; pivots[3] = 0.5f;
    pivots[4] = 0.5f; pivots[5] = 0.5f; pivots[6] = 0.5f; pivots[7] = 0.5f;
    positions[1] = 160.0f;
    positions[2] = 48.0f; positions[3] = 208.0f;
    positions[4] = 48.0f; positions[5] = 256.0f;
    positions[6] = 48.0f; positions[7] = 304.0f;
    sizes[0] = 32.0f; sizes[1] = 48.0f;
    sizes[2] = 32.0f; sizes[3] = 48.0f;
    sizes[4] = 32.0f; sizes[5] = 48.0f;
    sizes[6] = 32.0f; sizes[7] = 48.0f;
    ids[0] = FEICON_DRIVER_DETAILS; ids[1] = FEICON_DRIVER_DETAILS; ids[2] = FEICON_DRIVER_DETAILS; ids[3] = FEICON_DRIVER_DETAILS;
    colours[0].x = 1.0f; colours[0].y = 1.0f; colours[0].z = 1.0f; colours[0].w = 1.0f;
    colours[1].x = 1.0f; colours[1].y = 1.0f; colours[1].z = 1.0f; colours[1].w = 1.0f;
    colours[2].x = 1.0f; colours[2].y = 1.0f; colours[2].z = 1.0f; colours[2].w = 1.0f;
    colours[3].x = 1.0f; colours[3].y = 1.0f; colours[3].z = 1.0f; colours[3].w = 1.0f;
    zeros[0] = 0.0f; zeros[1] = 0.0f; zeros[2] = 0.0f; zeros[3] = 0.0f;
    zeros[4] = 0.0f; zeros[5] = 0.0f; zeros[6] = 0.0f; zeros[7] = 0.0f;
    uvs[0] = 0.25f; uvs[1] = 0.5f; uvs[2] = 0.25f; uvs[3] = 0.5f;
    uvs[4] = 0.25f; uvs[5] = 0.5f; uvs[6] = 0.25f; uvs[7] = 0.5f;
    if (g_frontEndShared.m_screen == &g_screenMgr.m_loadingScreen) {
        g_frontEndShared.Reset();
        g_frontEndShared.m_loading = false;
    }
    g_frontEndShared.m_screen = this;
    g_frontEndShared.m_startFlag = false;
    g_frontEndShared.m_timer = 0.0f;
    g_frontEndShared.m_phase = CFrontEndShared::PHASE_FADE_IN;
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_DARK_MOVIE);
    m_group = 0;
    g_widgetMgr.m_prompts.Prepare(0, PADARROW_UP_DOWN);
    g_widgetMgr.m_promptBar.Refresh();
    g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_TROPHIES]);
    g_widgetMgr.m_tabbedDisplay.Setup(CB3TabbedDisplayComponent::LIST_TROPHIES, 0, 0, -1, 1, 1);
    m_phase = PHASE_CHOOSING;
    // A trophy whose targets are not all met can't be seen.
    for (int i = 0; i < 4; i++) {
        m_group = i;
        if (!GroupGoalsMet(m_group)) {
            CVec4 *c = &colours[i];
            c->x = 1.0f;
            c->y = 1.0f;
            c->z = 1.0f;
            c->w = 0.0f;
        }
    }
    m_group = 0;
    g_widgetMgr.m_imageRow.Setup(&colours[0].x, 4, ids, positions, pivots, sizes, zeros, uvs);
    SetStatHelp(&g_singleHelp, g_textBank->strings[TEXT_HELP_TROPHIES], 80.0f);
    return true;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
int g_statNameIds[30] = {                                // 0x003EAF58
    TEXT_STAT_GAME_COMPLETE, TEXT_STAT_BURNOUT_POINTS, TEXT_STAT_CRASH_DAMAGE, TEXT_STAT_TAKEDOWNS_OFFLINE, TEXT_STAT_TAKEDOWNS_ONLINE, TEXT_STAT_SLAMS_OFFLINE, TEXT_STAT_SLAMS_ONLINE, TEXT_STAT_RACE_EVENTS_OFFLINE, TEXT_STAT_RACE_EVENTS_ONLINE, TEXT_STAT_CRASH_EVENTS_OFFLINE, TEXT_STAT_CRASH_EVENTS_ONLINE, TEXT_STAT_EVENTS_UNLOCKED, TEXT_STAT_EVENTS_COMPLETED, TEXT_STAT_GOLD_MEDALS, TEXT_STAT_SPECIAL_GOLD_MEDALS, TEXT_STAT_MEDALS, TEXT_STAT_MEDALS_USA, TEXT_STAT_MEDALS_EUROPE, TEXT_STAT_MEDALS_FAR_EAST,
    TEXT_STAT_FAVORITE_VEHICLE, TEXT_STAT_LONGEST_ONCOMING, TEXT_STAT_LONGEST_ONCOMING_TRACK, TEXT_STAT_LONGEST_ONCOMING_CAR, TEXT_STAT_LONGEST_DRIFT, TEXT_STAT_LONGEST_DRIFT_TRACK, TEXT_STAT_LONGEST_DRIFT_CAR, TEXT_STAT_CAR_COUNT, TEXT_STAT_SIGNATURE_TAKEDOWNS, TEXT_STAT_HEADLINES, TEXT_STAT_TAKEDOWN_TARGETS,
};
// ==== end of data ====
