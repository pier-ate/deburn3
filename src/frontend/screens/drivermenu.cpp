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
void FormatBankText(unsigned short *out, ...)
{
    const int *args = reinterpret_cast<const int *>(&out + 1);
    FormatTextArgs(args, out, g_textBank->strings[0x3B5], args + 1);
}

static inline CFeListPos *EntryList(CB3MyBurnoutPage *s) { return (CFeListPos *)((char *)s + 0x80C); }

// CFeListPos::Prev (0xCBDA0) is inlined here; Next (0xCBDC0) is called.
static inline bool ListPrev(CFeListPos *l)
{
    if (l->pos != 0) {
        l->pos--;
        return true;
    }
    return false;
}

#include "profile/calculateddata.h"
extern struct CFeHelpText g_feHelp;  // 0x0046889C
#define g_singleHelp IN_OBJECT(g_feHelp, 0, CFeHelpText *)  // 0x0046889C

// FUNCTION: 0x0007be00
// Makes the screen current, snapshots the profile, fills in its seven entries and lays the menu out.
bool CB3MyBurnoutPage::Activate()
{
    SetCurrentScreen(this);
    CONV_STACK_THIS();
    ApplyProfile(g_profile);
    memcpy(&g_profileCopyB, &g_calculatedData, sizeof(SProfileUnlocks));
    m_list.pos = m_selection;
    m_list.count = 7;
    // Every entry must be written through a pointer of its own.
    CMenuItem *items = m_items;
    items->text = g_textBank->strings[0x1AF];
    items->disabled = false;
    items->isNew = false;
    CMenuItem *second = &m_items[1];
    second->text = g_textBank->strings[0x36E];
    second->disabled = false;
    second->isNew = false;
    CMenuItem *third = &m_items[2];
    third->text = g_textBank->strings[0x283];
    third->disabled = false;
    third->isNew = false;
    CMenuItem *fourth = &m_items[3];
    fourth->text = g_textBank->strings[0x1B0];
    fourth->disabled = false;
    fourth->isNew = false;
    CMenuItem *fifth = &m_items[4];
    fifth->text = g_textBank->strings[0x1B1];
    fifth->disabled = false;
    fifth->isNew = false;
    CMenuItem *sixth = &m_items[5];
    sixth->text = g_textBank->strings[0xDC];
    sixth->disabled = false;
    sixth->isNew = false;
    CMenuItem *seventh = &m_items[6];
    seventh->text = g_textBank->strings[0xBE3];
    seventh->disabled = false;
    seventh->isNew = false;
    m_808 = -1;
    g_widgetMgr.m_vSelect.Setup(84.0f, 240.0f, 30.0f, 40.0f, &m_list, items, false, 192.0f, false);
    g_widgetMgr.m_heading.SetText(14, g_textBank->strings[0xC9]);
    g_widgetMgr.m_background.Open(0);
    g_widgetMgr.m_prompts.Prepare(0x105, 3);
    g_widgetMgr.m_promptBar.Refresh();
    const unsigned short *help = g_textBank->strings[0xD8];
    g_singleHelp.list.pos = 0;
    g_singleHelp.text = help;
    g_singleHelp.list.count = 1;
    g_widgetMgr.m_helpBar.SetHelp(&g_singleHelp, krPopupTop, &g_singleHelp.list, 0);
    ShowPanel(m_selection);
    return true;
}

// FUNCTION: 0x0007c060
// While idle: accept leaves through the fade-out (phase 3), back leaves (phase 4), up/down move the
// selection and rebuild the panel beside the menu.
void CB3MyBurnoutPage::Update()
{
    if (g_feFade.m_phase != 5)
        return;
    COnlinePlayerInput *player = &g_onlinePlayers[g_onlineActivePlayer];
    if (P23Raw<short>(player, 0x40)) {
        m_selection = EntryList(this)->pos;
        g_feFade.m_pad = g_game.input.acceptPad;
        g_feFade.m_result = 1;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 3;
        PlayFeStartSound();
    } else if (P23Raw<short>(player, 0x58)) {
        g_feFade.m_result = 3;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 4;
        PlayFeBackSound();
    } else {
        // Up and down must share this one body, with `l` set inside each test.
        CFeListPos *l;
        if ((P23Raw<short>(player, 0x28) && ListPrev(l = EntryList(this))) ||
            (P23Raw<short>(player, 0x34) && (l = EntryList(this))->Next())) {
            m_selection = l->pos;
            ShowPanel(m_selection);
        }
    }
}

// ---- 0x7C210: the screen's stats list (five rows of three cells) ----
struct CTexture;
struct SStatsItem { float x, y; bool flag; };                        // 0xC
struct SStatsCall { void *draw; void *text; void *cell; };           // 0xC: draw, text and cell callbacks
struct SStatsIcon                                                    // 0x40: the car icon cell of a row
{
    CIconCell cell;                     // +0x00
    CTexture *tex;                      // +0x30
    char      pad[0xC];
};
struct SStatsList                                                    // 0x134, the list state PrepareRowBackgrounds reads
{
    float       posX, posY;             // +0x00
    int         rows, cols;             // +0x08
    SStatsItem *items;                  // +0x10
    SStatsItem *colItems;               // +0x14
    SStatsCall *callArr;                // +0x18
    int         workText;                   // +0x1C
    SStatsItem  itemArr[5];             // +0x20
    SStatsItem  colArr[3];              // +0x5C
    SStatsCall  calls[15];              // +0x80 (row * 3 + column, as SStatsView::cells)
};
typedef char CheckSize_SStatsList[sizeof(SStatsList) == 0x134 ? 1 : -1];
struct SStatsView                                                    // the screen as 0x7C210 sees it
{
    int          vptr, m_selection;
    const UTF16 *label[5];              // +0x08
    UTF16        text[5][16];           // +0x1C
    char         pad[4];
    CListCell    cells[15];             // +0xC0 (row * 3 + column)
    int          workText;                 // +0x570
    char         pad574[0x580 - 0x574];
    SStatsIcon   icons[5];              // +0x580
    SStatsList   list;                  // +0x6C0
};
typedef char CheckOffset_SStatsList[offsetof(SStatsView, list) == 0x6C0 ? 1 : -1];

extern CVec4F g_driverStatsHiddenColour;              // 0x004A2C70 shadow colour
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
#define g_driverIconsTexture IN_OBJECT(g_carSlots, 0x61c, CTexture **)  // 0x00464634
struct CFeStyledCell;
struct CFeIconXform; struct CFeStyledCell; struct CFeTextCell;      // cell callback argument types (cg1/fenode.h)
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);   // 0x1C3750
void FeDrawCellText(CVec2 *out, int unused, CFeStyledCell *cell);      // 0x1C4750 (cdecl)
bool AllGoalsDoneFor(int key);          // 0x1D010 (key=ECX)

// FormatBankText (0x7BDD0) written out. It must pass the addresses of its own parameters; `args` is not used.
static __forceinline void FormatPairAt(int *args, UTF16 *out, int a, int b)
{
    FormatTextArgs(&a, out, g_textBank->strings[0x3B5], &b);
}

static __forceinline void InitStatsList(SStatsView *v)
{
    // every field must be reached through v->list, no pointer to it
    v->list.items = v->list.itemArr;
    v->list.colItems = v->list.colArr;
    v->list.rows = 5;
    v->list.cols = 3;
    v->list.callArr = v->list.calls;
    v->list.workText = v->workText;
    *(CVec2 *)&v->list.posX = CVec2(-1.0f, -1.0f);
    v->list.colArr[0].x = 40.0f;
    v->list.colArr[0].y = 176.0f;
    v->list.colArr[0].flag = false;
    v->list.colArr[1].x = 0.0f;
    v->list.colArr[1].y = 48.0f;
    v->list.colArr[1].flag = false;
    v->list.colArr[2].x = 0.0f;
    v->list.colArr[2].y = 48.0f;
    v->list.colArr[2].flag = false;
    v->list.itemArr[0].x = 0.0f;
    v->list.itemArr[0].y = 32.0f;
    v->list.itemArr[0].flag = false;
    for (int i = 1; i < 5; i++) {
        v->list.itemArr[i].x = 12.0f;
        v->list.itemArr[i].y = 32.0f;
        v->list.itemArr[i].flag = false;
    }
}

static __forceinline void ShowStatsList(SStatsView *v)
{
    CVec2 pivot(0.0f, 0.0f);
    CVec2 anchor(288.0f, 112.0f);
    g_widgetMgr.m_table.PrepareRowBackgrounds(&anchor, &g_driverStatsSize, 0, &pivot, true, &v->list, (char *)v + 0x7F4);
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
// Fills the five label/value rows of the stats list for entry `sel`: 0 is the
// profile summary (percent complete, events, score, takedowns, money), 1 what has been collected (cars, signature
// takedowns, headlines ...) with an icon in the middle column; then shows the list (g_widgetMgr+0x49D0).
// Cells and calls must be indexed as row * 3 + col at every use, and one `row` must serve all loops.
void CB3MyBurnoutPage::ShowStats(int sel)
{
#define v ((SStatsView *)this)          // must not be a local variable
    SProfileRecord *rec = g_profile;
    int pair[2];
    int row;
#define FormatPair(out, a, b) FormatPairAt(pair, (out), (a), (b))
    switch (sel) {
    case 1: {
        v->label[0] = g_textBank->strings[0x1B2];
        int done = 0;
        for (int i = 0; i < 4; i++)
            if (AllGoalsDoneFor(i))
                done++;
        FormatPair(v->text[0], done, 4);
        v->label[1] = g_textBank->strings[0x1B3];
        FormatPair(v->text[1], g_calculatedData.m_numCarsUnlocked, 0x43);
        v->label[2] = g_textBank->strings[0x6D9];
        FormatPair(v->text[2], g_calculatedData.m_numSignatures, 0x14);
        v->label[3] = g_textBank->strings[0xBD8];
        FormatPair(v->text[3], g_calculatedData.m_numSpecialGold, 10);
        v->label[4] = g_textBank->strings[0xBD9];
        FormatPair(v->text[4], g_calculatedData.m_numHeadlines, 10);
        InitStatsList(v);
        for (row = 0; row < v->list.rows; row++) {
            for (int col = 0; col < v->list.cols; col++) {
                if (col == 0) {
                    const UTF16 *name = v->label[row];
                    v->cells[row * 3 + col].pivot = CVec2(0.0f, 0.5f);
                    v->cells[row * 3 + col].colour = g_feFade.colour;
                    v->cells[row * 3 + col].text = name;
                    v->cells[row * 3 + col].height = 20.0f;
                    v->cells[row * 3 + col].font = g_graphicsManager.m_font;
                    v->cells[row * 3 + col].style = 0;
                    v->list.calls[row * 3 + col].draw = (void *)DrawFeCellFitB;
                    v->list.calls[row * 3 + col].text = (void *)FeDrawCellText;
                    v->list.calls[row * 3 + col].cell = &v->cells[row * 3 + col];
                } else if (col == 1) {
                    v->icons[row].cell.colour = g_feFade.m_white;
                    v->icons[row].cell.pivot = g_driverStatsIconSize;
                    v->icons[row].cell.m_18 = g_driverPicturePivot;
                    v->icons[row].cell.uv0 = g_driverStatsIconUV0[row];
                    v->icons[row].cell.uv1 = g_driverStatsIconUV1[row];
                    v->icons[row].tex = g_driverIconsTexture;
                    v->list.calls[row * 3 + col].draw = (void *)DrawFeIcon;
                    v->list.calls[row * 3 + col].text = (void *)FeDrawIconTextAt;
                    v->list.calls[row * 3 + col].cell = &v->icons[row].cell;
                } else {
                    v->cells[row * 3 + col].pivot = CVec2(1.0f, 0.5f);
                    v->cells[row * 3 + col].colour = g_feFade.colour;
                    v->cells[row * 3 + col].text = v->text[row];
                    v->cells[row * 3 + col].height = 20.0f;
                    v->cells[row * 3 + col].font = g_graphicsManager.m_font;
                    v->cells[row * 3 + col].style = 0;
                    v->list.calls[row * 3 + col].draw = (void *)DrawFeCellFitB;
                    v->list.calls[row * 3 + col].text = (void *)FeDrawCellText;
                    v->list.calls[row * 3 + col].cell = &v->cells[row * 3 + col];
                }
            }
        }
        break;
    }
    case 0: {
        v->label[0] = g_textBank->strings[0xBD7];
        FormatStat(v->text[0], g_calculatedData.m_percentComplete, 0);
        v->label[1] = g_textBank->strings[0x4BE];
        FormatPair(v->text[1], g_calculatedData.m_numCompleted, 0xAD);
        v->label[2] = g_textBank->strings[0x4B0];
        FormatStat(v->text[2], *(int *)((char *)rec + 0x40), g_thousandSep);
        v->label[3] = g_textBank->strings[0x249];
        FormatStat(v->text[3], g_calculatedData.m_offlineTakedowns + *(int *)((char *)rec + 0x200), g_thousandSep);
        v->label[4] = g_textBank->strings[0x4B1];
        FormatMoney(v->text[4], *(int *)((char *)rec + 0x44));
        InitStatsList(v);
        for (row = 0; row < v->list.rows; row++) {
            for (int col = 0; col < v->list.cols; col++) {
                const UTF16 *text;
                if (col == 0) {
                    text = v->label[row];
                    v->cells[row * 3 + col].pivot = CVec2(0.0f, 0.5f);
                } else {
                    text = v->text[row];
                    v->cells[row * 3 + col].pivot = CVec2(1.0f, 0.5f);
                }
                v->cells[row * 3 + col].colour = g_feFade.colour;
                v->cells[row * 3 + col].text = text;
                v->cells[row * 3 + col].height = 20.0f;
                v->cells[row * 3 + col].font = g_graphicsManager.m_font;
                v->cells[row * 3 + col].style = 0;
                if (col == 1)
                    v->cells[row * 3 + col].colour = g_driverStatsHiddenColour;
            }
        }
        for (row = 0; row < v->list.rows; row++) {
            for (int col = 0; col < v->list.cols; col++) {
                v->list.calls[row * 3 + col].draw = (void *)DrawFeCellFitB;
                v->list.calls[row * 3 + col].text = (void *)FeDrawCellText;
                v->list.calls[row * 3 + col].cell = &v->cells[row * 3 + col];
            }
        }
        break;
    }
    default:
        return;
    }
    ShowStatsList(v);
#undef FormatPair
#undef v
}

// FUNCTION: 0x0007cb90
// Rebuilds the panel beside the menu for entry `sel` (0..7): closes the two widgets and, for the entries
// that show a picture (2..5), sets that up; 0, 1 and 7 go to the stats list (0x7C210).
void CB3MyBurnoutPage::ShowPanel(int sel)
{
    if (g_widgetMgr.m_table.m_active)
        g_widgetMgr.m_table.DoRelease();
    if (g_widgetMgr.m_imageRow.m_active)
        g_widgetMgr.m_imageRow.Release();
    switch (sel) {
    case 0:
    case 1:
    case 7:
        ShowStats(sel);
        return;
    case 3: {
        int id = 0x84;
        g_widgetMgr.m_imageRow.Setup(&g_driverPictureColour.x, 1, &id, &g_driverPicturePos.x, &g_driverPicturePivot.x, &g_driverPictureSize.x, &g_driverPictureUV0.x, &g_driverPictureUV1.x);
        break;
    }
    case 4: {
        int id = 0x85;
        g_widgetMgr.m_imageRow.Setup(&g_driverPictureColour.x, 1, &id, &g_driverPicturePos.x, &g_driverPicturePivot.x, &g_driverPictureSize.x, &g_driverPictureUV0.x, &g_driverPictureUV1.x);
        break;
    }
    case 5: {
        int id = 0x86;
        g_widgetMgr.m_imageRow.Setup(&g_driverPictureColour.x, 1, &id, &g_driverPicturePos.x, &g_driverPicturePivot.x, &g_driverPictureSize.x, &g_driverPictureUV0.x, &g_driverPictureUV1.x);
        break;
    }
    case 2: {
        int id = 0x88;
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
    SNumberArg a, b;
    a.text = 0;
    sprintf(text, "%d", *args);
    Utf8ToUnicode(text, a.buf, 30);
    b.text = 0;
    sprintf(text, "%d", *rest);
    Utf8ToUnicode(text, b.buf, 30);
    WStrFormat(out, format, a.text ? a.text : a.buf, b.text ? b.text : b.buf, 0, 0);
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
