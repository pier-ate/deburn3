// The driver details page (CB3MyBurnoutRewardsStatsPage): a scrolling list of 30 figures from the profile (takedowns, distances,
// medals, favourite car ...), called "goals" in the code. Also the opening of the extras slides (CExtrasSlide).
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
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "frontend/fecommon.h"
#include "frontend/flowscreens.h"       // CExtrasSlide
#include "cg1/wstring.h"
#include "score/scoremessage.h"
#include "frontend/fescreen.h"
#include "audio/sfxplayer.h"
#include "game/raceobj.h"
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
void FormatCountText(UTF16 *dst, int value)
{
    FormatInt(&value, dst, g_textBank->strings[0x3B4]);
}

// FUNCTION: 0x00081800
// Writes a distance in metres as "<number> <unit>": feet for languages 0 and 1, metres otherwise.
void FormatDistanceText(UTF16 *dst, float metres)
{
    int lang = g_language;
    float dist;
    int textId;
    if (lang == 0 || lang == 1) {
        dist = metres * 3.28084f;
        textId = 0x7D7;
    } else {
        dist = metres;
        textId = 0x7D6;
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
    if (lang >= 3 && lang <= 5) {
        UTF16 space[2] = { 0x20, 0 };
        WStrCat(dst, space);
    }
    WStrCpy(dst + WStrLen(dst), unit);
}

// FUNCTION: 0x000818f0
// Shows the goal list screen: becomes the current screen and builds the widgets.
bool CB3MyBurnoutRewardsStatsPage::Show()
{
    if (g_feFade.m_screen == &g_screenMgr.m_loadingScreen) {
        g_feFade.Reset();
        g_feFade.m_loading = false;
    }
    g_feFade.m_screen = this;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 2;
    g_widgetMgr.m_background.Open(0);
    g_widgetMgr.m_prompts.Prepare(0x103, 3);
    g_widgetMgr.m_promptBar.Refresh();
    g_widgetMgr.m_heading.SetText(14, g_textBank->strings[0x1B5]);
    *(int *)&m_data[0x71C] = 0;
    BuildGoalList();
    return true;
}

// SetArrows(1) / SetArrows(2) of CB3TableComponent (table.cpp) written out: one of the two scroll arrows dimmed.
// The colours must stand in these helpers, not in Update itself.
static __forceinline void GoalArrowsLast()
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

static __forceinline void GoalArrowsFirst()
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

// BuildGoalList must call RefreshGoalTexts through this helper.
static __forceinline void RefreshGoalTextsW(CB3MyBurnoutRewardsStatsPage *screen)
{
    RefreshGoalTexts(screen);
}

// FUNCTION: 0x000819a0 ?Update@CB3MyBurnoutRewardsStatsPage@@
// Per-frame input of the goal list screen: back leaves the screen, up/down scroll the list (first visible row
// 0..25) and the two scroll arrows dim at either end.
void CB3MyBurnoutRewardsStatsPage::Update()
{
    if (g_feFade.m_phase != 5)
        return;
    if (g_game.input.MenuBack(0)) {
        g_feFade.m_result = 3;
        g_feFade.m_phase = 3;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        PlayFeStartSound();
        return;
    }
    int *firstRow = (int *)&m_data[0x71C];
    if (g_game.input.MenuUp(0)) {
        if (*firstRow > 0) {
            --*firstRow;
            RefreshGoalTexts(this);
            g_sfx.PlayVertical();
        }
    } else if (g_game.input.MenuDown(0)) {
        if (*firstRow < 25) {
            ++*firstRow;
            RefreshGoalTexts(this);
            g_sfx.PlayVertical();
        }
    }
    int row = *firstRow;
    if (row > 0) {
        if (row < 25) {
            g_widgetMgr.m_table.SetArrows(0);
        } else {
            GoalArrowsLast();
        }
    } else if (row < 25) {
        GoalArrowsFirst();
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

// The bank text of an id. FormatGoalText must read the shared `text` through this helper.
static __forceinline const UTF16 *GoalBankText(int id)
{
    return g_textBank->strings[id];
}

// FUNCTION: 0x00081bb0 FormatGoalText
// Writes goal `goal`'s name (mode 0) or its current value text (mode 1) into `out`.
// Cases 19, 21, 22 and 24 must leave the switch with `break`, case 25 must copy its text itself.
bool FormatGoalText(int goal, int mode, UTF16 *out)
{
    CONV_STACK(out);
    const char *rec = (const char *)g_profile;
    if (mode == 0) {
        const UTF16 *text = g_textBank->strings[g_goalNameIds[goal]];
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
    switch (goal) {
    case 1: value = *(const int *)(rec + 0x40); goto fmt;
    case 2: value = *(const int *)(rec + 0x44); goto fmt;
    case 3: value = g_calculatedData.m_offlineTakedowns; goto fmt;
    case 4: value = *(const int *)(rec + 0x200); goto fmt;
    case 5: value = *(const int *)(rec + 0x204); goto fmt;
    case 6: value = *(const int *)(rec + 0x208); goto fmt;
    case 7: value = *(const int *)(rec + 0x33C); goto fmt;
    case 8: value = *(const int *)(rec + 0x334); goto fmt;
    case 9: value = *(const int *)(rec + 0x340); goto fmt;
    case 10: value = *(const int *)(rec + 0x338);
    fmt:
        FormatSigned(out, value);
        return true;
    case 11: {
        int v = g_calculatedData.m_numEventsUnlocked + g_calculatedData.m_numCrashesUnlocked;
        UTF16 *o = out;
        if (v < 0) {
            UTF16 minus = g_minusSign;
            v = -v;
            *o++ = minus;
        }
        IntToWStr(o, v, 1, g_thousandSep);
        return true;
    }
    case 12: FormatBankText(out, g_calculatedData.m_numCompleted, 0xAD); return true;
    case 13:
        FormatSigned(out, g_calculatedData.m_numGold);
        FormatBankText(out, g_calculatedData.m_numGold, g_calculatedData.m_medals[0].total + g_calculatedData.m_medals[1].total + g_calculatedData.m_medals[2].total);
        return true;
    case 14: FormatBankText(out, g_calculatedData.m_numSpecialGold, 10); return true;
    case 15: FormatBankText(out, g_calculatedData.m_medals[3].total, 0xAD); return true;
    case 16:
        // Must be this sum, not RegionDone.
        FormatBankText(out, g_calculatedData.m_medals[0].byLevel[3] + g_calculatedData.m_medals[0].byLevel[2] + g_calculatedData.m_medals[0].byLevel[1],
                       g_calculatedData.m_medals[0].total);
        return true;
    case 17:
        FormatBankText(out, RegionDone(g_calculatedData.m_medals[1]), g_calculatedData.m_medals[1].total);
        return true;
    case 18:
        FormatBankText(out, RegionDone(g_calculatedData.m_medals[2]), g_calculatedData.m_medals[2].total);
        return true;
    case 19: {
        CgsID id = GetFavouriteVehicleID();
        if (id == 0)
            id = 0x5B55839B95EB4000ui64;
        int car = FindCarIndex(id);
        if (car != -1) {
            text = GoalBankText(car > -1 ? g_carTextIds[car] : 0x4EA);
            if (text)
                break;
        }
        WStrCopy(out, kNoGoalText);
        return true;
    }
    case 20:
        if (g_calculatedData.m_oncomingDistance > 0.0f) {
            FormatDistanceText(out, g_calculatedData.m_oncomingDistance);
            return true;
        }
        WStrCopy(out, kNoGoalText);
        return true;
    case 21:
        if (g_calculatedData.m_oncomingDistance > 0.0f) {
            text = GoalBankText(GetTrackNameId(FindTrackIndex(GetLongestOncomingTrack())));
            break;
        }
        WStrCopy(out, kNoGoalText);
        return true;
    case 22:
        if (g_calculatedData.m_oncomingDistance > 0.0f) {
            CgsID id = GetLongestOncomingVehicle(g_profile);
            if (id != 0) {
                int car = FindCarIndex(id);
                if (car != -1) {
                    text = GoalBankText(car > -1 ? g_carTextIds[car] : 0x4EA);
                    if (text)
                        break;
                }
            }
        }
        WStrCopy(out, kNoGoalText);
        return true;
    case 23:
        if (g_calculatedData.m_driftDistance > 0.0f) {
            FormatDistanceText(out, g_calculatedData.m_driftDistance);
            return true;
        }
        WStrCopy(out, kNoGoalText);
        return true;
    case 24:
        if (g_calculatedData.m_driftDistance > 0.0f) {
            text = GoalBankText(GetTrackNameId(FindTrackIndex(GetLongestDriftTrack())));
            break;
        }
        WStrCopy(out, kNoGoalText);
        return true;
    case 25:
        if (g_calculatedData.m_driftDistance > 0.0f) {
            CgsID id = GetLongestDriftVehicle(g_profile);
            if (id != 0) {
                int car = FindCarIndex(id);
                if (car != -1) {
                    text = GoalBankText(car > -1 ? g_carTextIds[car] : 0x4EA);
                    if (text) {
                        WStrCopy(out, text);
                        return true;
                    }
                }
            }
        }
        WStrCopy(out, kNoGoalText);
        return true;
    case 26: FormatBankText(out, g_calculatedData.m_numCarsUnlocked, 0x43); return true;
    case 27: FormatBankText(out, g_calculatedData.m_numSignatures, 0x14); return true;
    case 28: FormatBankText(out, g_calculatedData.m_numHeadlines, 10); return true;
    case 29: FormatBankText(out, g_calculatedData.m_numTargetsMet, 0x14); return true;
    case 0:  FormatCountText(out, g_calculatedData.m_percentComplete); return true;
    default: return true;
    }
    WStrCopy(out, text);
    return true;
}

// The goal list screen's data as BuildGoalList lays it out (CB3MyBurnoutRewardsStatsPage keeps it as padding):
// five name cells and five description cells (0x50-byte rows whose sprite starts 0x20 in), the
// column table and the list layout the 0xECB60 widget takes.
struct CFeIconXform; struct CFeStyledCell; struct CFeTextCell;      // cell callback argument types (cg1/fenode.h)
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);                  // 0x001C3750
void FeDrawCellText(CVec2 *out, int unused, CFeStyledCell *cell);                  // 0x001C4750

struct SGoalCell                        // 0x30 bytes
{
    float          colour[4];           // +0x00 (a CVec4 stored through a cast: the screen is only 4-aligned here)
    float          pivot[2];            // +0x10
    char           m_18[8];
    float          scale;               // +0x20
    CFont         *font;                // +0x24
    const UTF16   *text;                // +0x28
    int            style;                // +0x2C
};
struct SGoalRow                         // 0x50 bytes
{
    char           m_00[0x20];
    SGoalCell      cell;                // +0x20
};
struct SGoalColumn { float x; float y; bool flag; };       // 0xC bytes
struct SGoalHook   { void (*draw)(); void (*drawText)(); void *row; };    // 0xC bytes
struct SGoalScreenView
{
    void          *m_vptr;              // +0x000
    UTF16          names[5][30];        // +0x004
    SGoalRow       nameRows[5];         // +0x130
    UTF16          descs[5][44];        // +0x2C0
    char           m_pad478[0x480 - 0x478];
    SGoalRow       descRows[5];         // +0x480
    int            workText;               // +0x610
    int            m_614;
    float          gridExtent[2];            // +0x618 (a CVec2)
    int            gridRows;               // +0x620 rows shown
    int            gridCols;               // +0x624
    SGoalColumn   *gridRowCells;               // +0x628
    float         *gridColCells;               // +0x62C
    SGoalHook     *gridHooks;               // +0x630
    int            gridWorkText;               // +0x634
    SGoalColumn    columns[5];          // +0x638
    float          col0Gap;               // +0x674
    float          col0Size;               // +0x678
    bool           m_67C;               // +0x67C
    float          col1Gap;               // +0x680
    float          col1Size;               // +0x684
    bool           m_688;               // +0x688
    SGoalHook      hooks[5][2];         // +0x68C per row: the description's, the name's; must have two dimensions
    char           m_pad704[0x72C - 0x704];
};
typedef char CheckSize_SGoalScreenView[sizeof(SGoalScreenView) == 0x72C ? 1 : -1];

// Layout constants of the goal list (.rdata).
extern const float g_k3A35C4;  // 0x003A35C4
extern const float g_k398CC0;  // 0x00398CC0
extern const float g_k395BE0;  // 0x00395BE0

// FUNCTION: 0x00082010 ?BuildGoalList@CB3MyBurnoutRewardsStatsPage@@QAE_NXZ
// Builds the goal list: the column table, the name and description cells and the list widget.
// The second loop must use full member paths, no row pointers.
bool CB3MyBurnoutRewardsStatsPage::BuildGoalList()
{
    SGoalScreenView *v = (SGoalScreenView *) this;
    CVec4 colour;
    colour.v = g_feFade.m_selected.v;
    v->gridRows = 5;
    v->gridCols = 2;
    v->gridRowCells = v->columns;
    v->gridColCells = &v->col0Gap;
    v->gridHooks = v->hooks[0];
    v->gridWorkText = v->workText;
    *(CVec2 *)v->gridExtent = CVec2(-1.0f, -1.0f);
    v->col0Gap = 48.0f;
    v->m_67C = false;
    v->col0Size = 304.0f;
    v->col1Size = 136.0f;
    v->col1Gap = 0.0f;
    v->m_688 = false;
    for (int i = 0; i < 5; i++) {
        if (i == 0)
            v->columns[i].x = 0.0f;
        else
            v->columns[i].x = g_k3A35C4;
        v->columns[i].y = krGoalTextSize;
        v->columns[i].flag = false;
    }
    CVec2 left(0.0f, 0.5f);
    CVec2 right(1.0f, 0.5f);
    for (int i = 0; i < 5; i++) {
        *(CVec2 *)v->descRows[i].cell.pivot = left;
        *(CVec4 *)v->descRows[i].cell.colour = colour;
        v->descRows[i].cell.text = v->descs[i];
        v->descRows[i].cell.scale = krGoalTextSize;
        v->descRows[i].cell.font = g_graphicsManager.m_fontSmall;
        v->descRows[i].cell.style = 0;
        *(CVec2 *)v->nameRows[i].cell.pivot = right;
        *(CVec4 *)v->nameRows[i].cell.colour = colour;
        v->nameRows[i].cell.text = v->names[i];
        v->nameRows[i].cell.scale = krGoalTextSize;
        v->nameRows[i].cell.font = g_graphicsManager.m_fontSmall;
        v->nameRows[i].cell.style = 0;
        v->hooks[i][0].draw = (void (*)())DrawFeCellFitB;
        v->hooks[i][0].drawText = (void (*)())FeDrawCellText;
        v->hooks[i][0].row = &v->descRows[i];
        v->hooks[i][1].draw = (void (*)())DrawFeCellFitB;
        v->hooks[i][1].drawText = (void (*)())FeDrawCellText;
        v->hooks[i][1].row = &v->nameRows[i];
    }
    CVec2 zero(0.0f, 0.0f);
    CVec2 size(5.2e+02f, g_k398CC0);
    CVec2 origin(4e+01f, g_k395BE0);
    g_widgetMgr.m_table.PrepareRowBackgrounds(&origin, &size, 1, &zero, true, v->gridExtent, &v->m_pad704[0]);
    RefreshGoalTextsW(this);
    return true;
}

// The empty row of RefreshGoalTexts. CONV_ALIGN16_OBJ must stand here, not in RefreshGoalTexts itself.
static __forceinline void GoalRowClear(UTF16 *desc, UTF16 *name)
{
    CONV_ALIGN16_OBJ();
    *desc = 0;
    *name = 0;
}

// FUNCTION: 0x00082290
// Fills the five visible rows. The goal's name goes into the left cells (`desc`), its value into the right ones (`name`).
void __stdcall RefreshGoalTexts(CB3MyBurnoutRewardsStatsPage *screen)
{
    char   *base  = (char *)screen;
    int     row   = 0;
    UTF16  *name  = (UTF16 *)(base + 4);
    UTF16  *desc  = (UTF16 *)(base + 0x2C0);
    for (; row < 5; row++, name += 30, desc += 44) {
        int goal = *(int *)(base + 0x720) + row;
        if (goal < 0 || goal >= 30) {
            GoalRowClear(desc, name);
        } else {
            const UTF16 *text = g_textBank->strings[g_goalNameIds[goal]];
            if (text) {
                WStrCpy(desc, text);
            } else {
                desc[0] = '?';
                desc[1] = 0;
            }
            FormatGoalText(goal, 1, name);
        }
    }
}

#define g_fe_559F8C IN_OBJECT(g_screenMgr, 0xbfc, char (*)[])  // 0x00559F8C
extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_singleHelp IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C

// Show must call SetHelp through this helper, with the text stored last.
static __forceinline void ExtrasSetHelp(CFeHelpText *help, const unsigned short *text, float width)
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

// FUNCTION: 0x00082350 ?Show@CExtrasSlide@@QAE_NXZ
// Opens the extras slides: makes the screen current, shows the background, the header, one icon per goal group
// (invisible while a goal of the group is still open) and the help bar.
// The order of the table stores must stay (pivots between positions[0] and [1]), and the group must be read back
// from m_movie.
bool CExtrasSlide::Show()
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
    ids[0] = 0x87; ids[1] = 0x87; ids[2] = 0x87; ids[3] = 0x87;
    colours[0].x = 1.0f; colours[0].y = 1.0f; colours[0].z = 1.0f; colours[0].w = 1.0f;
    colours[1].x = 1.0f; colours[1].y = 1.0f; colours[1].z = 1.0f; colours[1].w = 1.0f;
    colours[2].x = 1.0f; colours[2].y = 1.0f; colours[2].z = 1.0f; colours[2].w = 1.0f;
    colours[3].x = 1.0f; colours[3].y = 1.0f; colours[3].z = 1.0f; colours[3].w = 1.0f;
    zeros[0] = 0.0f; zeros[1] = 0.0f; zeros[2] = 0.0f; zeros[3] = 0.0f;
    zeros[4] = 0.0f; zeros[5] = 0.0f; zeros[6] = 0.0f; zeros[7] = 0.0f;
    uvs[0] = 0.25f; uvs[1] = 0.5f; uvs[2] = 0.25f; uvs[3] = 0.5f;
    uvs[4] = 0.25f; uvs[5] = 0.5f; uvs[6] = 0.25f; uvs[7] = 0.5f;
    if (g_feFade.m_screen == (void *)g_fe_559F8C) {
        g_feFade.Reset();
        g_feFade.m_loading = false;
    }
    g_feFade.m_screen = this;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 2;
    g_widgetMgr.m_background.Open(0);
    m_movie = 0;
    g_widgetMgr.m_prompts.Prepare(0, 3);
    g_widgetMgr.m_promptBar.Refresh();
    g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[0x1B2]);
    g_widgetMgr.m_tabbedDisplay.Setup(3, 0, 0, -1, 1, 1);
    m_08 = 0;
    for (int i = 0; i < 4; i++) {
        m_movie = i;
        if (!GroupGoalsMet(m_movie)) {
            CVec4 *c = &colours[i];
            c->x = 1.0f;
            c->y = 1.0f;
            c->z = 1.0f;
            c->w = 0.0f;
        }
    }
    m_movie = 0;
    g_widgetMgr.m_imageRow.Setup(&colours[0].x, 4, ids, positions, pivots, sizes, zeros, uvs);
    ExtrasSetHelp(&g_singleHelp, g_textBank->strings[0xC29], 80.0f);
    return true;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
int g_goalNameIds[30] = {                                // 0x003EAF58
    1239, 1200, 1201, 1202, 1204, 1205, 1206, 1209, 1210, 1211, 1212, 1213, 1214, 1215, 1216, 1217, 1218, 1219, 1220,
    1221, 1222, 1223, 1224, 1226, 1227, 1228, 1229, 1231, 1233, 1237,
};
// ==== end of data ====
