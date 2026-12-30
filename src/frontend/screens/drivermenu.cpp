// The driver details menu (CB3MyBurnoutPage, g_screenMgr+0x2F0): seven entries; beside the menu it shows the profile's
// totals, what has been collected, or a picture for the selected entry.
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
#include "core/inobject.h"
#include "frontend/drivermenu.h"
#include "core/textbank.h"
#include "cg1/wstring.h"
#include "cg1/unicode.h"
#include "frontend/screenviews.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "frontend/online/lobbypage.h"
#include "core/conv.h"
#include "game/savegame.h"
#include "frontend/helpbar.h"
#include "frontend/online/playerstats.h"
#include "frontend/fedraw.h"
#include "frontend/fetext.h"
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "render/graphicsmgr.h"

// The file's own constants, in the game's order.
const float krStatTextHeight       = 20.0f;
const float krPortraitWidthPixels  = 256.0f;
const float krPortraitHeightPixels = 128.0f;

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
// Some of them stand in the code as plain numbers and must stay so.
inline float UnplacedConstants214(float r) { return r * krStatTextHeight + r * krPortraitWidthPixels + r * krPortraitHeightPixels + r * krPopupWidth; }

// FUNCTION: 0x0007bdd0
// Writes "a of b" (text 0x3B5) for the two integers that follow `out`.
void FormatCountOf(unsigned short *out, ...)
{
    const int *args = reinterpret_cast<const int *>(&out + 1);
    FormatTextArgs(args, out, g_textBank->strings[TEXT_N_OF_M], args + 1);
}

static inline CFeListPos *EntryList(CB3MyBurnoutPage *s) { return &s->m_list; }

// CFeListPos::Prev (0xCBDA0) is inlined here; Next (0xCBDC0) is called.
static inline bool ListPrev(CFeListPos *list)
{
    if (list->pos != 0) {
        list->pos--;
        return true;
    }
    return false;
}

#include "profile/calculateddata.h"
extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_singleHelp IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C

// FUNCTION: 0x0007be00
// Makes the screen current, works out what the profile has open and notes that as already seen (g_profileCopyB), and opens the
// menu with its seven entries.
bool CB3MyBurnoutPage::Activate()
{
    SetCurrentScreen(this);
    CONV_STACK_THIS();
    ApplyProfile(g_profile);
    memcpy(&g_profileCopyB, &g_calculatedData, sizeof(SProfileUnlocks));
    m_list.pos = m_selection;
    m_list.count = NUM_ENTRIES;
    // Every entry must be written through a pointer of its own.
    CMenuItem *items = m_items;
    items->text = g_textBank->strings[TEXT_PROGRESS];
    items->disabled = false;
    items->isNew = false;
    CMenuItem *second = &m_items[1];
    second->text = g_textBank->strings[TEXT_REWARDS];
    second->disabled = false;
    second->isNew = false;
    CMenuItem *third = &m_items[2];
    third->text = g_textBank->strings[TEXT_RECORDS];
    third->disabled = false;
    third->isNew = false;
    CMenuItem *fourth = &m_items[3];
    fourth->text = g_textBank->strings[TEXT_PROFILE];
    fourth->disabled = false;
    fourth->isNew = false;
    CMenuItem *fifth = &m_items[4];
    fifth->text = g_textBank->strings[TEXT_SETTINGS];
    fifth->disabled = false;
    fifth->isNew = false;
    CMenuItem *sixth = &m_items[5];
    sixth->text = g_textBank->strings[TEXT_TRAINING];
    sixth->disabled = false;
    sixth->isNew = false;
    CMenuItem *seventh = &m_items[6];
    seventh->text = g_textBank->strings[TEXT_EXTRAS];
    seventh->disabled = false;
    seventh->isNew = false;
    m_808 = -1;
    g_widgetMgr.m_vSelect.Setup(84.0f, 240.0f, 30.0f, 40.0f, &m_list, items, false, 192.0f, false);
    g_widgetMgr.m_heading.SetText(HEADING_MENU, g_textBank->strings[TEXT_SELECT_OPTION]);
    g_widgetMgr.m_background.Open(CB3BackgroundComponent::STYLE_DARK_MOVIE);
    g_widgetMgr.m_prompts.Prepare(HINT_BACK | HINT_SELECT | HINT_CHANGE, PADARROW_UP_DOWN);
    g_widgetMgr.m_promptBar.Refresh();
    const unsigned short *help = g_textBank->strings[TEXT_HELP_DRIVER_DETAILS];
    g_singleHelp.list.pos = 0;
    g_singleHelp.text = help;
    g_singleHelp.list.count = 1;
    g_widgetMgr.m_helpBar.SetHelp(&g_singleHelp, krPopupTop, &g_singleHelp.list, 0);
    ShowPanel(m_selection);
    return true;
}

// FUNCTION: 0x0007c060
// While the screen is shown: accept opens the entry, back leaves, up/down move the
// selection and rebuild the panel beside the menu.
void CB3MyBurnoutPage::Update()
{
    if (g_frontEndShared.m_phase != CFrontEndShared::PHASE_SHOWN)
        return;
    CPad *player = &g_pads[g_padOfPlayer1];
    if (player->menu.rep[kMenuAccept].pressed) {
        m_selection = EntryList(this)->pos;
        g_frontEndShared.m_pad = g_game.input.acceptPad;
        g_frontEndShared.m_result = CFrontEndShared::RESULT_DONE;
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_timer = g_feFadeDuration;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_FORWARD;
        PlayFeStartSound();
    } else if (player->menu.rep[kMenuBack].pressed) {
        g_frontEndShared.m_result = CFrontEndShared::RESULT_BACK;
        g_frontEndShared.m_startFlag = false;
        g_frontEndShared.m_timer = g_feFadeDuration;
        g_frontEndShared.m_phase = CFrontEndShared::PHASE_BACK;
        PlayFeBackSound();
    } else {
        // Up and down must share this one body, with `list` set inside each test.
        CFeListPos *list;
        if ((player->menu.rep[kMenuUp].pressed && ListPrev(list = EntryList(this))) ||
            (player->menu.rep[kMenuDown].pressed && (list = EntryList(this))->Next())) {
            m_selection = list->pos;
            ShowPanel(m_selection);
        }
    }
}

// ---- 0x7C210: the screen's stats list (five rows of three cells) ----
class CGtTexture;

extern CVec4F g_driverStatsHiddenColour;              // 0x004A2C70 transparent: the middle column, in the summary the same text as the right one
// The picture row the widget at 0x556E00 (CB3ImageRowComponent::Setup) gets from 0x7CB90.
extern CVec4F g_driverPictureColour;
extern CVec2 g_driverPicturePos, g_driverPicturePivot, g_driverPictureSize, g_driverPictureUV0, g_driverPictureUV1;
#include "core/vec2init.h"
extern SVec2Init g_driverStatsSizeData;  // 0x00403698 list size
#define g_driverStatsSize ((CVec2 &)g_driverStatsSizeData)
extern SVec2Init g_driverStatsIconSizeData;  // 0x004036A0 icon size
#define g_driverStatsIconSize ((CVec2 &)g_driverStatsIconSizeData)
extern SVec2Init g_driverStatsIconUV1Data[];  // 0x004036D0
#define g_driverStatsIconUV1 ((CVec2 *)g_driverStatsIconUV1Data)
extern SVec2Init g_driverStatsIconUV0Data[];  // 0x004036A8
#define g_driverStatsIconUV0 ((CVec2 *)g_driverStatsIconUV0Data)
#define g_driverIconsTexture IN_OBJECT(g_carSlots, 0x61c, CGtTexture **)  // 0x00464634
struct CFeStyledCell;
struct CFeIconXform; struct CFeStyledCell; struct CFeTextCell;      // cell callback argument types (cg1/fenode.h)
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);   // 0x1C3750
void FeGetCellTextSize(CVec2 *out, int unused, CFeStyledCell *cell);      // 0x1C4750 (cdecl)
bool AllGoalsDoneFor(int key);          // 0x1D010 (key=ECX)

// FormatCountOf (0x7BDD0) written out. It must pass the addresses of its own parameters; `args` is not used.
static __forceinline void FormatPairAt(int *args, UTF16 *out, int a, int b)
{
    FormatTextArgs(&a, out, g_textBank->strings[TEXT_N_OF_M], &b);
}

static __forceinline void InitStatsList(CB3MyBurnoutPage *page)
{
    // every field must be reached through the page, no pointer to the grid
    page->m_statGrid.rowMetrics = page->m_statGridRows;
    page->m_statGrid.colMetrics = page->m_statGridCols;
    page->m_statGrid.rows = 5;
    page->m_statGrid.cols = 3;
    page->m_statGrid.cells = page->m_statGridCells;
    page->m_statGrid.textBuffer = page->m_statWorkText;
    page->m_statGrid.maxSize = CVec2(-1.0f, -1.0f);
    page->m_statGridCols[0].gap = 40.0f;
    page->m_statGridCols[0].size = 176.0f;
    page->m_statGridCols[0].flexible = false;
    page->m_statGridCols[1].gap = 0.0f;
    page->m_statGridCols[1].size = 48.0f;
    page->m_statGridCols[1].flexible = false;
    page->m_statGridCols[2].gap = 0.0f;
    page->m_statGridCols[2].size = 48.0f;
    page->m_statGridCols[2].flexible = false;
    page->m_statGridRows[0].gap = 0.0f;
    page->m_statGridRows[0].size = 32.0f;
    page->m_statGridRows[0].flexible = false;
    for (int i = 1; i < 5; i++) {
        page->m_statGridRows[i].gap = 12.0f;
        page->m_statGridRows[i].size = 32.0f;
        page->m_statGridRows[i].flexible = false;
    }
}

static __forceinline void ShowStatsList(CB3MyBurnoutPage *page)
{
    CVec2 pivot(0.0f, 0.0f);
    CVec2 anchor(288.0f, 112.0f);
    g_widgetMgr.m_table.PrepareRowBackgrounds(&anchor, &g_driverStatsSize, 0, &pivot, true, &page->m_statGrid, page->m_statBars);
}

// 0x7C210 must call IntToWStr through this helper: called directly, IntToWStr takes its parameters elsewhere.
static __forceinline UTF16 *StatsIntToWStr(UTF16 *dst, unsigned value, int minDigits, UTF16 separator)
{
    return IntToWStr(dst, value, minDigits, separator);
}

// Writes a signed number: the minus sign, then the digits of its magnitude. Must be a function, not a
// macro.
static __forceinline void FormatStat(UTF16 *dst, int value, UTF16 separator)
{
    if (value < 0) {
        value = -value;
        *dst++ = g_minusSign;
    }
    StatsIntToWStr(dst, value, 1, separator);
}

// FUNCTION: 0x0007c210 ?ShowStats@CB3MyBurnoutPage@@QAEXH@Z
// Fills the five label/value rows of the stats list for entry `sel`: PROGRESS has the
// profile summary (percent complete, events, Burnout points, takedowns, crash damage), REWARDS what has been collected
// (trophies, cars, signature takedowns ...) with an icon in the middle column; then shows the list (g_widgetMgr+0x49D0).
// Cells and calls must be indexed as row * 3 + col at every use, and one `row` must serve all loops.
void CB3MyBurnoutPage::ShowStats(int sel)
{
    SProfileRecord *rec = g_profile;
    int pair[2];
    int row;
#define FormatPair(out, a, b) FormatPairAt(pair, (out), (a), (b))
    switch (sel) {
    case ENTRY_REWARDS: {
        // How much of each kind the player has, and of how many.
        m_statNames[0] = g_textBank->strings[TEXT_TROPHIES];
        int done = 0;
        for (int i = 0; i < 4; i++)
            if (AllGoalsDoneFor(i))
                done++;
        FormatPair(m_statTexts[0], done, 4);
        m_statNames[1] = g_textBank->strings[TEXT_YOUR_GARAGE];
        FormatPair(m_statTexts[1], g_calculatedData.m_numCarsUnlocked, 0x43);
        m_statNames[2] = g_textBank->strings[TEXT_SIGNATURE_TAKEDOWNS];
        FormatPair(m_statTexts[2], g_calculatedData.m_numSignatures, 0x14);
        m_statNames[3] = g_textBank->strings[TEXT_SPECIAL_EVENTS];
        FormatPair(m_statTexts[3], g_calculatedData.m_numSpecialGold, 10);
        m_statNames[4] = g_textBank->strings[TEXT_CRASH_HEADLINES];
        FormatPair(m_statTexts[4], g_calculatedData.m_numHeadlines, 10);
        // The table: name, picture, figure.
        InitStatsList(this);
        for (row = 0; row < m_statGrid.rows; row++) {
            for (int col = 0; col < m_statGrid.cols; col++) {
                if (col == 0) {
                    const UTF16 *name = m_statNames[row];
                    m_statCells[row * 3 + col].pivot = CVec2(0.0f, 0.5f);
                    m_statCells[row * 3 + col].colour = g_frontEndShared.colour;
                    m_statCells[row * 3 + col].text = name;
                    m_statCells[row * 3 + col].height = 20.0f;
                    m_statCells[row * 3 + col].font = g_graphicsManager.m_font;
                    m_statCells[row * 3 + col].style = 0;
                    m_statGridCells[row * 3 + col].draw = (void *)DrawFeCellFitB;
                    m_statGridCells[row * 3 + col].measure = (void *)FeGetCellTextSize;
                    m_statGridCells[row * 3 + col].data = &m_statCells[row * 3 + col];
                } else if (col == 1) {
                    m_statIcons[row].colour = g_frontEndShared.m_white;
                    m_statIcons[row].size = g_driverStatsIconSize;
                    m_statIcons[row].pivot = g_driverPicturePivot;
                    m_statIcons[row].uv0 = g_driverStatsIconUV0[row];
                    m_statIcons[row].uv1 = g_driverStatsIconUV1[row];
                    m_statIcons[row].texture = g_driverIconsTexture;
                    m_statGridCells[row * 3 + col].draw = (void *)DrawFeIcon;
                    m_statGridCells[row * 3 + col].measure = (void *)FeGetIconSize;
                    m_statGridCells[row * 3 + col].data = &m_statIcons[row];
                } else {
                    m_statCells[row * 3 + col].pivot = CVec2(1.0f, 0.5f);
                    m_statCells[row * 3 + col].colour = g_frontEndShared.colour;
                    m_statCells[row * 3 + col].text = m_statTexts[row];
                    m_statCells[row * 3 + col].height = 20.0f;
                    m_statCells[row * 3 + col].font = g_graphicsManager.m_font;
                    m_statCells[row * 3 + col].style = 0;
                    m_statGridCells[row * 3 + col].draw = (void *)DrawFeCellFitB;
                    m_statGridCells[row * 3 + col].measure = (void *)FeGetCellTextSize;
                    m_statGridCells[row * 3 + col].data = &m_statCells[row * 3 + col];
                }
            }
        }
        break;
    }
    case ENTRY_PROGRESS: {
        // The profile's totals.
        m_statNames[0] = g_textBank->strings[TEXT_PERCENT_COMPLETE];
        FormatStat(m_statTexts[0], g_calculatedData.m_percentComplete, 0);
        m_statNames[1] = g_textBank->strings[TEXT_STAT_EVENTS_COMPLETED];
        FormatPair(m_statTexts[1], g_calculatedData.m_numCompleted, 0xAD);
        m_statNames[2] = g_textBank->strings[TEXT_STAT_BURNOUT_POINTS];
        FormatStat(m_statTexts[2], rec->burnoutPoints, g_thousandSep);
        m_statNames[3] = g_textBank->strings[TEXT_BOARD_TAKEDOWNS];
        FormatStat(m_statTexts[3], g_calculatedData.m_offlineTakedowns + (int)rec->onlineTakedowns, g_thousandSep);
        m_statNames[4] = g_textBank->strings[TEXT_STAT_CRASH_DAMAGE];
        FormatMoney(m_statTexts[4], rec->crashDamage);
        // The table: name, nothing to see, figure.
        InitStatsList(this);
        for (row = 0; row < m_statGrid.rows; row++) {
            for (int col = 0; col < m_statGrid.cols; col++) {
                const UTF16 *text;
                if (col == 0) {
                    text = m_statNames[row];
                    m_statCells[row * 3 + col].pivot = CVec2(0.0f, 0.5f);
                } else {
                    text = m_statTexts[row];
                    m_statCells[row * 3 + col].pivot = CVec2(1.0f, 0.5f);
                }
                m_statCells[row * 3 + col].colour = g_frontEndShared.colour;
                m_statCells[row * 3 + col].text = text;
                m_statCells[row * 3 + col].height = 20.0f;
                m_statCells[row * 3 + col].font = g_graphicsManager.m_font;
                m_statCells[row * 3 + col].style = 0;
                if (col == 1)
                    m_statCells[row * 3 + col].colour = g_driverStatsHiddenColour;
            }
        }
        for (row = 0; row < m_statGrid.rows; row++) {
            for (int col = 0; col < m_statGrid.cols; col++) {
                m_statGridCells[row * 3 + col].draw = (void *)DrawFeCellFitB;
                m_statGridCells[row * 3 + col].measure = (void *)FeGetCellTextSize;
                m_statGridCells[row * 3 + col].data = &m_statCells[row * 3 + col];
            }
        }
        break;
    }
    default:
        return;
    }
    ShowStatsList(this);
#undef FormatPair
}

// FUNCTION: 0x0007cb90
// Rebuilds the panel beside the menu for entry `sel`: closes the two widgets, then shows figures for PROGRESS and REWARDS
// (ShowStats), a picture for the next four and nothing for EXTRAS. There is no entry 7.
void CB3MyBurnoutPage::ShowPanel(int sel)
{
    if (g_widgetMgr.m_table.m_active)
        g_widgetMgr.m_table.DoRelease();
    if (g_widgetMgr.m_imageRow.m_active)
        g_widgetMgr.m_imageRow.Release();
    switch (sel) {
    case ENTRY_PROGRESS:
    case ENTRY_REWARDS:
    case NUM_ENTRIES:
        ShowStats(sel);
        return;
    case ENTRY_PROFILE: {
        int id = FEICON_MEMORY_CARD;
        g_widgetMgr.m_imageRow.Setup(&g_driverPictureColour.x, 1, &id, &g_driverPicturePos.x, &g_driverPicturePivot.x, &g_driverPictureSize.x, &g_driverPictureUV0.x, &g_driverPictureUV1.x);
        break;
    }
    case ENTRY_SETTINGS: {
        int id = FEICON_TOOLBOX;
        g_widgetMgr.m_imageRow.Setup(&g_driverPictureColour.x, 1, &id, &g_driverPicturePos.x, &g_driverPicturePivot.x, &g_driverPictureSize.x, &g_driverPictureUV0.x, &g_driverPictureUV1.x);
        break;
    }
    case ENTRY_TRAINING: {
        int id = FEICON_TRAINING_CAR;
        g_widgetMgr.m_imageRow.Setup(&g_driverPictureColour.x, 1, &id, &g_driverPicturePos.x, &g_driverPicturePivot.x, &g_driverPictureSize.x, &g_driverPictureUV0.x, &g_driverPictureUV1.x);
        break;
    }
    case ENTRY_RECORDS: {
        int id = FEICON_GLOBE;
        g_widgetMgr.m_imageRow.Setup(&g_driverPictureColour.x, 1, &id, &g_driverPicturePos.x, &g_driverPicturePivot.x, &g_driverPictureSize.x, &g_driverPictureUV0.x, &g_driverPictureUV1.x);
        break;
    }
    }
}

// A UTF-16 argument for WStrFormat: a short inline buffer and an optional string that replaces it.
struct SNumberArg
{
    UTF16        buf[30];
    const UTF16 *text;
};

// FUNCTION: 0x0007cc90
// Formats `format` with the two integers *args and *rest (each as "%d" in UTF-16) into `out`.
void FormatTextArgs(const int *args, unsigned short *out, const unsigned short *format, const int *rest)
{
    char text[32];
    SNumberArg first, second;
    first.text = 0;
    sprintf(text, "%d", *args);
    Utf8ToUnicode(text, first.buf, 30);
    second.text = 0;
    sprintf(text, "%d", *rest);
    Utf8ToUnicode(text, second.buf, 30);
    WStrFormat(out, format, first.text ? first.text : first.buf, second.text ? second.text : second.buf, 0, 0);
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/vec2init.h"
CVec2 g_driverPicturePos(450.0f, 215.0f);                       // 0x00403660
CVec2 g_driverPicturePivot(0.5f, 0.5f);                           // 0x00403668
CVec2 g_driverPictureSize(240.0f, 272.0f);                       // 0x00403670 (0x403678: the gap in front of the 16-byte colour)
CVec4F g_driverPictureColour(1.0f, 1.0f, 1.0f, 1.0f);              // 0x00403680
CVec2 g_driverPictureUV1(1.0f, 1.0f);                           // 0x00403690
SVec2Init g_driverStatsSizeData(336.0f, 272.0f);               // 0x00403698
SVec2Init g_driverStatsIconSizeData(48.0f, 60.8f);                 // 0x004036A0
SVec2Init g_driverStatsIconUV0Data[5] = {                         // 0x004036A8
    SVec2Init(0.0f, 0.0f), SVec2Init(0.25f, 0.5f), SVec2Init(0.25f, 0.0f), SVec2Init(0.0f, 0.5f), SVec2Init(0.5f, 0.0f),
};
SVec2Init g_driverStatsIconUV1Data[5] = {                         // 0x004036D0
    SVec2Init(0.25f, 0.5f), SVec2Init(0.5f, 1.0f), SVec2Init(0.5f, 0.5f), SVec2Init(0.25f, 1.0f), SVec2Init(0.75f, 0.5f),
};
CVec2 g_driverPictureUV0(0.0f, 0.0f);                           // 0x004A2C60
CVec4F g_driverStatsHiddenColour(0.0f, 0.0f, 0.0f, 0.0f);              // 0x004A2C70
// ==== end of data ====
