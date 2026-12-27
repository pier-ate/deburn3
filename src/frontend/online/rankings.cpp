// The online leaderboard screen: one of nine boards (cash, takedowns, distances, records per track and per crash
// junction ...), shown from the top, around the player's own rank or for the player's friends, five ranks at a time.
// Some names in the code still call it a "settings" screen.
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
#include "net/netsession_min.h"
#include "audio/sfxplayer.h"
#include "game/raceobj.h"
#include "assets/vehicledb.h"          // FindCrashEventIndex
#include "camera/tracktables.h"         // FindTrackIndex
#include "frontend/fetext.h"            // FormatMoney, FormatTime
#include "cg1/wstring.h"
#include "cg1/unicode.h"
#include "frontend/fecommon.h"          // FormatDistanceText
#include "frontend/fesprite.h"          // g_feFade.m_text
#include "frontend/online/boardinput.h"                // g_feFade.m_strings.m_next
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
const float krFirstColumnLeft   = 0.0f;
const float krHeadingIndent     = 0.0f;
const float krRowTextHeight     = 32.0f;
const float krRankColumnGap     = 18.0f;
const float krNameColumnGap     = 2.0f;
const float krValueColumnGap    = 8.0f;
const float krTopMargin         = 12.0f;
const float krRowGap            = 5.0f;
const float krSectionGap        = 20.0f;
const float krHeadingTextHeight = 26.0f;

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
// Formats column `column` of leaderboard entry `rank` into dst: the field text is a plain number
// that is shown as a count, money, a distance, or a time in milliseconds by column ("-" stays text).
void __stdcall FormatRankField(int rank, unsigned short *dst, int column)
{
    CONV_STACK(dst);
    CONV_STACK(column);
    char fieldText[0x20];
    if (rank >= 0 && rank < RankQueryCount(g_netSession.m_lobby.m_rankQuery))
        RankQueryGetField(g_netSession.m_lobby.m_rankQuery, 2, rank, fieldText, 0x20);
    if (strcmp(fieldText, "-") == 0) {
        Utf8ToUnicode(fieldText, dst, 0x20);
        return;
    }
    int value = atoi(fieldText);
    switch (column) {
    case 0:
    case 2:
    case 5:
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
    case 3:
    case 4:
        FormatDistanceText(dst, (float)value);
        break;
    case 6:
        FormatTime(dst, (float)value * 0.001f);
        break;
    case 1:
    case 7:
    case 8:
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
struct SRecords; struct STrackRecords; struct SEventRecords;
STrackRecords *__stdcall TrackRecords(SRecords *records, CgsID track);   // 0x0001EF80 (profile/records.cpp)
SEventRecords *__stdcall EventRecords(SRecords *records, CgsID event);   // 0x0001EFB0
// The record of the track/event id at this+0xEE8, read as raw bytes here.
static __forceinline char *TrackRec(void *self) { return (char *)TrackRecords((SRecords *)&g_progress, RawAt<CgsID>(self, 0xEE8)); }
static __forceinline char *EventRec(void *self) { return (char *)EventRecords((SRecords *)&g_progress, RawAt<CgsID>(self, 0xEE8)); }
#include "profile/calculateddata.h"
struct CFeIconXform; struct CFeStyledCell; struct CFeTextCell;      // cell callback argument types (cg1/fenode.h)
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);                              // 0x001C3750 (a draw callback)
void FeDrawCellText(CVec2 *out, int unused, CFeStyledCell *cell);                              // 0x001C4750 (a draw callback)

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
    unsigned short *rankText = RawAt<unsigned short *>(this, 0xB14);
    char field[0x20];
    if (ownEntry != -1) {
        int entry = lobby->FindOwnRankEntry();
        if (entry != -1 && entry >= 0 && entry < RankQueryCount(lobby->m_rankQuery))
            RankQueryGetField(lobby->m_rankQuery, 0, entry, field, 0x20);
        Utf8ToUnicode(field, RawAt<unsigned short *>(this, 0xB10), 0x20);
        FormatRankField(ownEntry, rankText, RawAt<char>(this, 0xF04));
        RawAt<int>(this, 0xBA0) = 0;
        RawAt<int>(this, 0xBA4) = 0;
        entry = lobby->FindOwnRankEntry();
        if (entry != -1 && entry >= 0 && entry < RankQueryCount(lobby->m_rankQuery)) {
            if (RankQueryGetField(lobby->m_rankQuery, 3, entry, field, 0x20)) {
                int carIndex = atoi(field);
                if (carIndex >= 0 && carIndex < 0x43)
                    RawAt<CgsID>(this, 0xBA0) = GetCarId(carIndex);
            }
        }
        if (RawAt<char>(this, 0xF04) == 3)
            lobby->GetRankField(5, ownEntry, field, 0x20);
        else if (RawAt<char>(this, 0xF04) == 8)
            lobby->GetRankField(6, ownEntry, field, 0x20);
        else
            lobby->GetRankField(4, ownEntry, field, 0x20);
        Utf8ToUnicode(field, RawAt<unsigned short *>(this, 0xB1C), 0x20);
    } else {
        Utf8ToUnicode("-", RawAt<unsigned short *>(this, 0xB10), 0x20);
        Utf8ToUnicode("-", RawAt<unsigned short *>(this, 0xB1C), 0x20);
        switch (RawAt<char>(this, 0xF04)) {
        case 0:
            FormatSignedCount(rankText, *(int *)((char *)g_profile + 0x40));
            RawAt<CgsID>(this, 0xBA0) = GetFavouriteVehicleID();
            break;
        case 1:
            FormatMoney(rankText, *(int *)((char *)g_profile + 0x44));
            RawAt<CgsID>(this, 0xBA0) = GetFavouriteVehicleID();
            break;
        case 2:
            FormatSignedCount(rankText, *(int *)((char *)g_profile + 0x200));
            RawAt<CgsID>(this, 0xBA0) = GetFavouriteVehicleID();
            break;
        case 3:
            FormatDistanceText(rankText, g_calculatedData.m_oncomingDistance);
            RawAt<CgsID>(this, 0xBA0) = GetLongestOncomingVehicle(g_profile);
            break;
        case 4:
            FormatDistanceText(rankText, g_calculatedData.m_driftDistance);
            RawAt<CgsID>(this, 0xBA0) = GetLongestDriftVehicle(g_profile);
            break;
        case 5:
            FormatSignedCount(rankText, *(int *)(TrackRec(this) + 0xA4));
            RawAt<CgsID>(this, 0xBA0) = GetCarId(*(unsigned char *)(TrackRec(this) + 0x9E));
            break;
        case 6:
            FormatTime(rankText, *(float *)(TrackRec(this) + 0x18));
            RawAt<CgsID>(this, 0xBA0) = GetCarId(*(unsigned char *)(TrackRec(this) + 0x12));
            break;
        case 7:
            FormatMoney(rankText, *(int *)(EventRec(this) + 0x18));
            RawAt<CgsID>(this, 0xBA0) = GetCarId(*(unsigned char *)(EventRec(this) + 0x12));
            break;
        case 8:
            FormatMoney(rankText, *(int *)(EventRec(this) + 0xA4));
            RawAt<CgsID>(this, 0xBA0) = GetCarId(*(unsigned char *)(EventRec(this) + 0x9E));
            break;
        }
    }
    if (RawAt<CgsID>(this, 0xBA0) != 0) {
        RawAt<void *>(this, 0xD68) = (void *)DrawFeIconBox;
        RawAt<void *>(this, 0xD6C) = (void *)SizeFeIconBox;
    } else {
        RawAt<void *>(this, 0xD68) = 0;
        RawAt<void *>(this, 0xD6C) = 0;
    }
    RawAt<void *>(this, 0xD50) = (void *)DrawFeCellFitB;
    RawAt<void *>(this, 0xD54) = (void *)FeDrawCellText;
    RawAt<void *>(this, 0xD38) = (void *)DrawFeCellFitB;
    RawAt<void *>(this, 0xD3C) = (void *)FeDrawCellText;
    RawAt<void *>(this, 0xD44) = (void *)DrawFeCellFitB;
    RawAt<void *>(this, 0xD48) = (void *)FeDrawCellText;
    RawAt<void *>(this, 0xD5C) = (void *)DrawFeCellFitB;
    RawAt<void *>(this, 0xD60) = (void *)FeDrawCellText;
}


// SetupRankingData must call FormatRankField through this helper: called directly, functions further down take their
// parameters in other registers.
static __forceinline void FormatRankFieldW(int rank, unsigned short *dst, int column)
{
    FormatRankField(rank, dst, column);
}


// The leaderboard's grid as SetupRankingData fills it: row 0 is the player's own, row 1 the captions, 2 to 6 the visible ranks (offsets
// from the screen object, the arrays BuildTable sets up below).
struct SRankCell                        // 0x50 bytes
{
    char  pad00[0x20];
    CVec4 colour;                       // +0x20
    char  pad30[0x20];
};
struct SRankIcon                        // 0x20 bytes
{
    CgsID carId;                        // +0x00
    int   m_08;                         // +0x08
    char  pad0C[0x14];
};
struct SRankCellDraw                    // 0x0C bytes
{
    void *draw;                         // +0x00
    void *size;                         // +0x04
    int   m_08;                         // +0x08
};
struct SRankTable
{
    char            pad000[0x20];
    SRankCell       cells[7][5];        // +0x020
    unsigned short *texts[7][5];        // +0xB10
    char            padB9C[4];
    SRankIcon       icons[7];           // +0xBA0
    char            padC80[0xD38 - 0xC80];
    SRankCellDraw   draws[7][5];        // +0xD38
};

// FUNCTION: 0x000b1ea0 ?SetupRankingData@@YG_NPAVCB3OnlineRecordsDisplayMenuPage@@H@Z
// Fills the visible leaderboard rows (at most five) from rank entry `first`: per row the cell colours,
// the five cell texts, the draw callbacks and the car icon. With no entries it shows the failure
// prompt and returns false; otherwise it clamps the list view and (re)opens the list widget.
// The grid must be indexed [row][col] with the variable, even where the column is known.
bool __stdcall SetupRankingData(CB3OnlineRecordsDisplayMenuPage *screen, int first)
{
    char *self = (char *)screen;
    if (RankQueryCount(g_netSession.m_lobby.m_rankQuery) <= 0) {
        screen->m_phase = 5;
        g_netSession.m_lobby.m_failed = false;
        g_netSession.m_lobby.m_busy = false;
        g_netSession.m_lobby.m_aborted = true;
        if (g_widgetMgr.m_messageBox.m_active)
            g_widgetMgr.m_messageBox.DoRelease();
        const unsigned short *const *strings = g_textBank->strings;
        const unsigned short *text = strings[0x4DA];
        const unsigned short *button1 = 0;
        const unsigned short *button2 = 0;
        if (g_promptButtons[2].first <= 9)
            button1 = strings[g_buttonTextIds[g_promptButtons[2].first]];
        if (g_promptButtons[2].second <= 9)
            button2 = strings[g_buttonTextIds[g_promptButtons[2].second]];
        g_widgetMgr.m_messageBox.SetPromptTexts(2, text, button1, button2, 0, false);
        return false;
    }
    int shown = Min(5, RankQueryCount(g_netSession.m_lobby.m_rankQuery));
    SRankTable *table = (SRankTable *)self;
    {
        for (int row = 2; row < shown + 2; row++, first++) {
            SRankIcon *icon = &table->icons[row];
            for (int col = 0; col < 5; col++) {
                char field[0x20];
                if (col == 0) {
                    if (first >= 0 && first < RankQueryCount(g_netSession.m_lobby.m_rankQuery))
                        RankQueryGetField(g_netSession.m_lobby.m_rankQuery, 0, first, field, 0x20);
                    if (strcmp(field, "-") == 0) {
                        table->cells[row][0].colour = g_feFade.m_highlight;
                        table->cells[row][1].colour = g_feFade.m_highlight;
                        table->cells[row][2].colour = g_feFade.m_highlight;
                        table->cells[row][3].colour = g_feFade.m_highlight;
                        table->cells[row][4].colour = g_feFade.m_highlight;
                    } else {
                        table->cells[row][0].colour = g_feFade.colour;
                        table->cells[row][1].colour = g_feFade.colour;
                        table->cells[row][2].colour = g_feFade.colour;
                        table->cells[row][3].colour = g_feFade.colour;
                        table->cells[row][4].colour = g_feFade.colour;
                    }
                    Utf8ToUnicode(field, table->texts[row][col], 0x20);
                    table->draws[row][col].draw = (void *)DrawFeCellFitB;
                    table->draws[row][col].size = (void *)FeDrawCellText;
                } else if (col == 1) {
                    FormatRankFieldW(first, table->texts[row][col], RawAt<char>(self, 0xF04));
                    table->draws[row][col].draw = (void *)DrawFeCellFitB;
                    table->draws[row][col].size = (void *)FeDrawCellText;
                } else if (col == 2) {
                    if (first >= 0 && first < RankQueryCount(g_netSession.m_lobby.m_rankQuery))
                        RankQueryGetField(g_netSession.m_lobby.m_rankQuery, -3, first, field, 0x20);
                    Utf8ToUnicode(field, table->texts[row][col], 0x20);
                    table->draws[row][col].draw = (void *)DrawFeCellFitB;
                    table->draws[row][col].size = (void *)FeDrawCellText;
                } else if (col == 3) {
                    if (RawAt<char>(self, 0xF04) == 3) {
                        if (first >= 0 && first < RankQueryCount(g_netSession.m_lobby.m_rankQuery))
                            RankQueryGetField(g_netSession.m_lobby.m_rankQuery, 5, first, field, 0x20);
                    } else if (RawAt<char>(self, 0xF04) == 8) {
                        g_netSession.m_lobby.GetRankField(6, first, field, 0x20);
                    } else {
                        g_netSession.m_lobby.GetRankField(4, first, field, 0x20);
                    }
                    Utf8ToUnicode(field, table->texts[row][col], 0x20);
                    table->draws[row][col].draw = (void *)DrawFeCellFitB;
                    table->draws[row][col].size = (void *)FeDrawCellText;
                } else if (col == 4) {
                    icon->m_08 = 0;
                    table->draws[row][col].draw = 0;
                    table->draws[row][col].size = 0;
                    if (first >= 0 && first < RankQueryCount(g_netSession.m_lobby.m_rankQuery)) {
                        if (RankQueryGetField(g_netSession.m_lobby.m_rankQuery, 3, first, field, 0x20)) {
                            int id = atoi(field);
                            if (id >= 0 && id < 0x43) {
                                icon->carId = GetCarId(id);
                                table->draws[row][col].draw = (void *)DrawFeIconBox;
                                table->draws[row][col].size = (void *)SizeFeIconBox;
                            }
                        }
                    }
                }
            }
        }
    }
    g_widgetMgr.m_table.FitToText();
    CFeListPos *view = (CFeListPos *)(self + 0xEDC);
    unsigned short pos = view->pos;
    view->count = shown;
    if (pos >= shown)
        pos = view->pos - 1;            // must be read again, not `pos--`
    view->pos = pos;
    if (g_widgetMgr.m_tableSelect.m_active) {
        void *block = g_widgetMgr.m_tableSelect.Raw<void *>(0x14);
        g_widgetMgr.m_tableSelect.m_active = false;
        if (block) {
            g_feFade.m_texDict.Free(g_widgetMgr.m_tableSelect.m_layer, block);
            g_widgetMgr.m_tableSelect.Raw<void *>(0x14) = 0;
        }
    }
    g_widgetMgr.m_tableSelect.Raw<CFeListPos *>(0x0C) = view;
    g_widgetMgr.m_tableSelect.Raw<void *>(0x10) = RawAt<void *>(&g_widgetMgr.m_table, 0xC);
    g_widgetMgr.m_tableSelect.m_active = true;
    g_widgetMgr.m_tableSelect.m_0B = false;
    g_widgetMgr.m_tableSelect.Raw<int>(0x18) = -1;
    g_widgetMgr.m_tableSelect.Raw<int>(0x1C) = 2;
    return true;
}

// FUNCTION: 0x000b2350 ?ShowResultPrompt@CB3OnlineRecordsDisplayMenuPage@@
// Shows one of two failure texts as a prompt (0: the request failed, else: no entries) and waits for "back".
// FeSetPrompt must be called in each arm.
void CB3OnlineRecordsDisplayMenuPage::ShowResultPrompt(int second)
{
    m_phase = 5;
    g_netSession.m_lobby.m_failed = false;
    g_netSession.m_lobby.m_busy = false;
    g_netSession.m_lobby.m_aborted = true;
    if (g_widgetMgr.m_messageBox.m_active)
        g_widgetMgr.m_messageBox.DoRelease();
    if (second == 0)
        FeSetPrompt(2, g_textBank->strings[0x4D9], 0, false);
    else
        FeSetPrompt(2, g_textBank->strings[0x4DA], 0, false);
}

extern int g_settingsCaptionIds[5];     // 0x003EB094
#define g_rankingsValueCaptionId g_settingsCaptionIds[1]     // 0x003EB098 the caption of the value column, set for each board

// FUNCTION: 0x000b0460 PrepareRecordsDisplayPage
// Makes the leaderboard screen the current screen: the 7x5 text slots and the name buffer come from the
// text heap, the title text and the value column's caption are picked by the board `mode` (0..8), then the first
// menu is built. `vehicle` is the board's track or crash junction, where it has one.
bool __stdcall PrepareRecordsDisplayPage(void *screen, int mode, CgsID vehicle)
{
    CONV_STACK(screen);
    CONV_STACK(mode);
    CONV_STACK(vehicle);
    CB3OnlineRecordsDisplayMenuPage *settingsScreen = (CB3OnlineRecordsDisplayMenuPage *)screen;
    char *base = (char *)screen;
    if (g_feFade.m_screen == &g_screenMgr.m_loadingScreen) {
        g_feFade.Reset();
        g_feFade.m_loading = false;
    }
    g_feFade.m_screen = screen;
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = 0.0f;
    g_feFade.m_phase = 2;
    unsigned short **textSlots = (unsigned short **)(base + 0xB10);
    for (char row = 0; row < 7; row++) {
        for (char col = 0; col < 5; col++) {
            unsigned short *text = g_feFade.m_strings.m_next;
            g_feFade.m_strings.m_next += 0x20;
            textSlots[row * 5 + col] = text;
        }
    }
    unsigned short *nameBuffer = g_feFade.m_strings.m_next;
    g_feFade.m_strings.m_next += 0x20;
    *(unsigned short **)(base + 0xC80) = nameBuffer;
    Utf8ToUnicode(g_netSession.m_lobby.m_userName, *(unsigned short **)(base + 0xB18), 0x20);
    base[0xF04] = (char)mode;
    switch ((char)mode) {
    case 0:
        g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[0x287]);
        g_rankingsValueCaptionId = 0x2A2;
        break;
    case 1:
        g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[0x288]);
        g_rankingsValueCaptionId = 0x2A3;
        break;
    case 2:
        g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[0x28A]);
        g_rankingsValueCaptionId = 0x2A4;
        break;
    case 3:
        g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[0x28D]);
        g_rankingsValueCaptionId = 0x2A5;
        break;
    case 4:
        g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[0x28E]);
        g_rankingsValueCaptionId = 0x2A5;
        break;
    case 5:
        g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[0x292]);
        g_rankingsValueCaptionId = 0x2A8;
        break;
    case 6:
        g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[0x293]);
        g_rankingsValueCaptionId = 0x2A9;
        break;
    case 7:
        g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[0x29C]);
        g_rankingsValueCaptionId = 0x2A3;
        break;
    case 8:
        g_widgetMgr.m_heading.SetText(0xE, g_textBank->strings[0x29D]);
        g_rankingsValueCaptionId = 0x2A3;
        break;
    }
    g_widgetMgr.m_background.Open(0);
    g_widgetMgr.m_prompts.Prepare(0x145, 3);
    g_widgetMgr.m_promptBar.Refresh();
    settingsScreen->BuildTable();
    *(int *)(base + 0xEE8) = (int)vehicle;
    *(int *)(base + 0xEF0) = 0;
    *(int *)(base + 0xF00) = 1;
    *(int *)(base + 0xEEC) = (int)(vehicle >> 32);
    settingsScreen->OpenMenu();
    return true;
}

// FUNCTION: 0x000b06f0 ?OpenMenu@CB3OnlineRecordsDisplayMenuPage@@
// The screen's first step, also returned to: closes whatever widgets are open, clears the text slots
// ([7][5] grid; the +0xD38 block holds 3-int cells per grid entry) and opens the menu that asks what to show
// (the third entry, friends, only when the buddy list is not empty).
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
        if (g_widgetMgr.m_tableSelect.Raw<void *>(0x14)) {
            g_feFade.m_texDict.Free(g_widgetMgr.m_tableSelect.m_layer, g_widgetMgr.m_tableSelect.Raw<void *>(0x14));
            g_widgetMgr.m_tableSelect.Raw<void *>(0x14) = 0;
        }
    }
    if (g_widgetMgr.m_vSelect.m_active)
        g_widgetMgr.m_vSelect.Release();

    char *self = (char *)this;
    *(int *)(self + 0xF00) = 1;
    int row = 0;
    do {
        int col = 0;
        do {
            if (row != 0 || col != 2)
                *((unsigned short **)self)[0x2C4 + row * 5 + col] = 0;
            if (col == 4) {
                ((int (*)[5][3])(self + 0xD38))[row][col][0] = 0;
                ((int (*)[5][3])(self + 0xD38))[row][col][1] = 0;
            }
            col++;
        } while (col < 5);
        row++;
    } while (row < 7);
#define MENU_ITEM(i) ((CMenuItem *)(self + 0xF0C))[i]
    MENU_ITEM(0).text = g_textBank->strings[0x9D0];
    MENU_ITEM(0).enabled = false;
    MENU_ITEM(0).highlight = false;
    MENU_ITEM(1).text = g_textBank->strings[0x9D1];
    MENU_ITEM(1).enabled = false;
    MENU_ITEM(1).highlight = false;
    CFeListPos *menuList;
    if (g_buddyClient.m_connected && BuddyApiRosterCount(g_buddyClient.m_ref) > 0) {
        MENU_ITEM(2).text = g_textBank->strings[0x99];
        MENU_ITEM(2).enabled = false;
        MENU_ITEM(2).highlight = false;
        menuList = (CFeListPos *)(self + 0xF06);
        menuList->count = 3;
    } else {
        menuList = (CFeListPos *)(self + 0xF06);
        menuList->count = 2;
    }
    menuList->pos = 0;
    m_phase = 0;
    g_widgetMgr.m_vSelect.Setup(84.0f, 240.0f, 30.0f, 40.0f, menuList, (CMenuItem *)(self + 0xF0C), false, krMenuTotalWidth, false);
#undef MENU_ITEM
}

// FUNCTION: 0x000b08a0 ?SetupTableData@CB3OnlineRecordsDisplayMenuPage@@
// From phase 0 to 1: closes whatever widgets are open, lays out the table and its scroll bar, and
// shows the "please wait" prompt.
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
        if (g_widgetMgr.m_tableSelect.Raw<void *>(0x14)) {
            g_feFade.m_texDict.Free(g_widgetMgr.m_tableSelect.m_layer, g_widgetMgr.m_tableSelect.Raw<void *>(0x14));
            g_widgetMgr.m_tableSelect.Raw<void *>(0x14) = 0;
        }
    }
    if (g_widgetMgr.m_vSelect.m_active)
        g_widgetMgr.m_vSelect.Release();

    CVec2 boxAlign(krBoardSizeX, krTableSizeY);
    CVec2 boxPos(0.0f, 0.0f);
    CVec2 boxSize(krTableLeft, krResultTableTopEdge);
    g_widgetMgr.m_table.PrepareSplitBackground(&boxSize, &boxPos, &boxAlign, (char *)this + 0xC88);

    float listHeight = krScrollBarHeightInPixels;
    CFeListPos *visibleRange = (CFeListPos *)((char *)this + 0xEDC);
    visibleRange->pos = 0;
    visibleRange->count = 5;
    CFeListPos *entryList = (CFeListPos *)((char *)this + 0xEE0);
    int entryTotal = *(MATCH_VOLATILE int *)((char *)this + 0xF00);   // ONLY-MATCHING: volatile
    entryList->count = entryTotal;
    entryList->pos = 0;
    g_widgetMgr.m_scrollBar.Init(&kScrollBarAnchor, &kScrollBarPivot, entryList, listHeight);
    m_phase = 1;

    const unsigned short *const *strings = g_textBank->strings;
    const unsigned short *promptText = strings[0x4D8];
    const unsigned short *button1Text = 0;
    const unsigned short *button2Text = 0;
    if (g_promptButtons[0].first <= 9)
        button1Text = strings[g_buttonTextIds[g_promptButtons[0].first]];
    if (g_promptButtons[0].second <= 9)
        button2Text = strings[g_buttonTextIds[g_promptButtons[0].second]];
    g_widgetMgr.m_messageBox.SetPromptTexts(0, promptText, button1Text, button2Text, 0xF, false);
}

// FUNCTION: 0x000b0ac0 ?RequestRows@CB3OnlineRecordsDisplayMenuPage@@QAEXXZ
// Phase 2 (waiting for the lobby): when the request has finished, asks for the leaderboard rows
// of the current board (boards 5/6 are per track, 7/8 per crash junction): the top, a range, or (page 2
// with a buddy list) the friends of the buddy list (`pending` is IsFriend's answer); moves on to phase 3, or shows the failure
// prompt when the request fails (or on a page above 2).
// Each arm must test its own request, and `i` must be declared before `count`.
void CB3OnlineRecordsDisplayMenuPage::RequestRows()
{
    CLobbyClient *lobby = &g_netSession.m_lobby;
    int index = 0;
    switch (lobby->GetLobbyStatus()) {
    case 2: {
        FillOwnRow();
        char board = m_board;
        if (board == 5 || board == 6)
            index = FindTrackIndex(m_key);
        else if (board == 7 || board == 8)
            index = FindCrashEventIndex(m_key);
        if (m_page == 0) {
            if (g_netSession.m_lobby.RequestRankTop(0, g_rankBoardIds[board], index, -1) != 1)
                m_phase = 3;
            else
                ShowResultPrompt(0);
        } else if (m_page == 1 || !g_buddyClient.m_connected) {
            if (g_netSession.m_lobby.RequestRankRange(1, g_rankBoardIds[board], index, 0, -1) != 1)
                m_phase = 3;
            else
                ShowResultPrompt(0);
        } else if (m_page == 2) {
            char names[100][16];
            const char *list[100];
            int i, count;
            for (i = 0, count = 0; i < BuddyApiRosterCount(g_buddyClient.m_ref); i++) {
                char name[16];
                bool pending;
                g_buddyClient.GetBuddyName(i, name);
                g_buddyClient.IsFriend(name, &pending);
                if (pending) {
                    strncpy(names[count], name, 16);
                    list[count] = names[count];
                    count++;
                }
            }
            if (g_netSession.m_lobby.RequestRankUsers(2, g_rankBoardIds[m_board], index, 0, list, count) != 1)
                m_phase = 3;
            else
                ShowResultPrompt(0);
        } else {
            ShowResultPrompt(0);
        }
        break;
    }
    case 1:
        m_phase = 5;
        g_netSession.m_lobby.m_failed = false;
        g_netSession.m_lobby.m_busy = false;
        g_netSession.m_lobby.m_aborted = true;
        if (g_widgetMgr.m_messageBox.m_active)
            g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(2, g_textBank->strings[0x4D9], 0, false);
        break;
    }
}

// FUNCTION: 0x000b0d20 ?RequestOwnRank@CB3OnlineRecordsDisplayMenuPage@@
// Phase 1 (waiting for the lobby): when the request has finished, asks for the player's own
// rank on the current board (boards 5/6 are per track, 7/8 per crash junction) and moves
// on; a failed request shows the failure prompt.
void CB3OnlineRecordsDisplayMenuPage::RequestOwnRank()
{
    CLobbyClient *lobby = &g_netSession.m_lobby;
    int entryIndex = 0;
    switch (lobby->GetLobbyStatus()) {
    case 2: {
        char boardType = *((char *)this + 0xF04);
        if (boardType == 5 || boardType == 6)
            entryIndex = FindTrackIndex(*(CgsID *)((char *)this + 0xEE8));
        else if (boardType == 7 || boardType == 8)
            entryIndex = FindCrashEventIndex(*(CgsID *)((char *)this + 0xEE8));
        if (g_netSession.m_lobby.RequestRankSelf(0, g_rankBoardIds[boardType], entryIndex) != 1)
            m_phase = 2;
        else
            ShowResultPrompt(0);
        break;
    }
    case 1:
        m_phase = 5;
        g_netSession.m_lobby.m_failed = false;
        g_netSession.m_lobby.m_busy = false;
        g_netSession.m_lobby.m_aborted = true;
        if (g_widgetMgr.m_messageBox.m_active)
            g_widgetMgr.m_messageBox.DoRelease();
        FeSetPrompt(2, g_textBank->strings[0x4D9], 0, false);
        break;
    }
}

// FUNCTION: 0x000b0e50 ?UpdateWaitRanks@CB3OnlineRecordsDisplayMenuPage@@
// Phase 3 (waiting for the rank list): a failed request shows the result prompt; a finished one
// centres the view on the player's own rank (when on the first page), loads the rows and opens the
// list.
void CB3OnlineRecordsDisplayMenuPage::UpdateWaitRanks()
{
    CLobbyClient *lobby = &g_netSession.m_lobby;
    switch (lobby->GetLobbyStatus()) {
    case 2 :
        {
            CFeListPos *view = (CFeListPos *)(((char *) this) + 0xEDC);
            CFeListPos *list = (CFeListPos *)(((char *) this) + 0xEE0);
            int *first = (int *)(((char *) this) + 0xEF0);
            int own = g_netSession.m_lobby.FindOwnRankEntry();
            if ((*(unsigned short *)(((char *) this) + 0xF06) != 0) || (-1 == own) || (RankQueryCount(g_netSession.m_lobby.m_rankQuery) <= 5)) {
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
                m_phase = 4;
                *(int *)(((char *) this) + 0xEFC) = *(int *)(((char *) this) + 0xEF8) = RankQueryFunc_21AD80(g_netSession.m_lobby.m_rankQuery, 0, -0x5B);
                int rows = Max(*(int *)(((char *) this) + 0xF00), RankQueryCount(g_netSession.m_lobby.m_rankQuery) + *(int *)(((char *) this) + 0xEF8));
                // The store and the reads must go through `list` (+0x20 = 0xF00, +0x18 = 0xEF8, +0x10 = 0xEF0).
                *(int *)((char *)list + 0x20) = rows;
                list->pos = (unsigned short)(*(unsigned short *)((char *)list + 0x18) + *(unsigned short *)((char *)list + 0x10));
                list->count = rows;
                if (g_widgetMgr.m_messageBox.m_active) {
                    g_widgetMgr.m_messageBox.DoRelease();
                }
            }
            break;
        }
    case 1 :
        {
            m_phase = 5;
            g_netSession.m_lobby.m_busy = g_netSession.m_lobby.m_failed = false;    // m_failed must be stored first
            g_netSession.m_lobby.m_aborted = true;
            if (g_widgetMgr.m_messageBox.m_active) {
                g_widgetMgr.m_messageBox.DoRelease();
            }
            const unsigned short *text = g_textBank->strings[0x4D9];
            const unsigned short *button1 = 0;
            const unsigned short *button2 = 0;
            // Prompt 2's buttons (0x3EBCA8/0x3EBCAC).
            if (g_promptButtons[2].first <= 9) {
                button1 = g_textBank->strings[g_buttonTextIds[g_promptButtons[2].first]];
            }
            if (g_promptButtons[2].second <= 9) {
                button2 = g_textBank->strings[g_buttonTextIds[g_promptButtons[2].second]];
            }
            g_widgetMgr.m_messageBox.SetPromptTexts(2, text, button1, button2, 0, false);
            break;
        }
    }
}

// FUNCTION: 0x000b1080 ?UpdateMenu@CB3OnlineRecordsDisplayMenuPage@@QAEXXZ
// Phase 0 (the menu): accept starts the query, back / the 0x10 button leaves with a sound, up/down move
// the selection.
void CB3OnlineRecordsDisplayMenuPage::UpdateMenu()
{
    unsigned short *selectedIndex = (unsigned short *)((char *)this + 0xf06);
    unsigned short *entryCount = (unsigned short *)((char *)this + 0xf08);
    if (g_game.input.MenuAccept(0)) {
        SetupTableData();
        return;
    }
    if (g_game.input.MenuBack(0)) {
        g_feFade.m_result = 3;
    } else {
        if (g_game.input.MenuUp(0) && *selectedIndex != 0) {
            (*selectedIndex)--;
            return;
        }
        if (g_game.input.MenuDown(0) && (int)*selectedIndex + 1 < (int)*entryCount) {
            (*selectedIndex)++;
            return;
        }
        if (!g_game.input.MenuPressed10(0))
            return;
        g_feFade.m_result = 0x24;
    }
    g_feFade.m_startFlag = false;
    g_feFade.m_timer = g_feFadeDuration;
    g_feFade.m_phase = 4;
    if (!g_sfx.m_backStarted) {
        g_sfx.m_backStarted = true;
        if (g_sfx.m_enabled)
            g_sfx.Play(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
        else
            g_sfx.Play(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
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

// FUNCTION: 0x000b1190 ?UpdateNormal@CB3OnlineRecordsDisplayMenuPage@@
// Phase 4 (browsing the rank list): accept stores the highlighted entry and leaves, back returns
// to the start phase, the 0x10 button leaves with a sound, up/down/page keys move the view and
// refill the rows (SetupRankingData) when it scrolls past the first or last row.
// The equal ends of the branches must be written out in each.
void CB3OnlineRecordsDisplayMenuPage::UpdateNormal()
{
    if (g_game.input.MenuAccept(0)) {
        int entry = m_view.pos + m_first;
        if (entry >= 0 && entry < RankQueryCount(g_netSession.m_lobby.m_rankQuery))
            RankQueryGetField(g_netSession.m_lobby.m_rankQuery, 1, entry, m_name, 0x10);
        g_feFade.m_result = 0x2C;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 3;
        if (!g_sfx.m_started) {
            g_sfx.m_started = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(0, 0xB701A7E2A9E00000ui64, 0.4f, 1.0f, false, 0.0f);
        }
        return;
    }
    if (g_game.input.MenuBack(0)) {
        OpenMenu();
        return;
    }
    if (g_game.input.MenuPressed10(0)) {
        g_feFade.m_result = 0x24;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        g_feFade.m_phase = 4;
        if (!g_sfx.m_backStarted) {
            g_sfx.m_backStarted = true;
            if (g_sfx.m_enabled)
                g_sfx.Play(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
            else
                g_sfx.Play(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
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
    if (g_game.input.MenuPressed16(0)) {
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
    if (g_game.input.MenuPressed17(0)) {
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

// The leaderboard's table once more (7 rows of 5 cells), as BuildTable (0xB1660) sets it up: the cells at +0x20, their text pointers at +0xB10, the per-row records at
// +0xBA0, the column tables at +0xCA8 / +0xCFC and the draw records at +0xD38 (35 each, row * 5 + column).
struct SSettingsCell                    // 0x50 bytes
{
    char                   m_00[0x20];
    CVec4                  colour;      // +0x20
    CVec2                  pivot;       // +0x30
    char                   m_38[8];
    float                  textSize;    // +0x40
    CFont                 *font;        // +0x44
    const unsigned short  *text;        // +0x48
    int                    style;
};
struct SSettingsRow                     // 0x20 bytes
{
    char  m_00[0x10];
    CVec2 pivot;                        // +0x10
    CVec2 size;                         // +0x18
};
struct SSettingsColumn                  // 0xC bytes
{
    float x, y;
    bool  flag;
    char  pad[3];
};
struct SSettingsDraw                    // 0xC bytes (cf. SOnlineCell)
{
    void (*draw)();
    void (*drawText)();
    void *data;
};
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);                  // 0x001C3750
void FeDrawCellText(CVec2 *out, int unused, CFeStyledCell *cell);                  // 0x001C4750
extern int g_settingsCaptionIds[5];     // 0x003EB094 (.data: text ids of the five column captions)

// FUNCTION: 0x000b1660 ?BuildTable@CB3OnlineRecordsDisplayMenuPage@@
// Builds the table: column widths and offsets, the colour / text / font of every cell (row 1
// holds the captions) and the draw callbacks of every cell record.
// The first loop must index the cells in full, the second must use the local `first`.
void CB3OnlineRecordsDisplayMenuPage::BuildTable()
{
    char *s = (char *) this;
#define cells ((SSettingsCell *)(s + 0x20))
#define texts ((const unsigned short **)(s + 0xB10))
#define rows ((SSettingsRow *)(s + 0xBA0))
#define colsA ((SSettingsColumn *)(s + 0xCA8))
#define colsB ((SSettingsColumn *)(s + 0xCFC))
#define draws ((SSettingsDraw *)(s + 0xD38))
    *(int *)(s + 0xC90) = 7;                            // rows
    *(int *)(s + 0xC94) = 5;                            // columns
    *(SSettingsColumn **)(s + 0xC98) = colsA;
    *(SSettingsColumn **)(s + 0xC9C) = colsB;
    *(SSettingsDraw **)(s + 0xCA0) = draws;
    *(int *)(s + 0xCA4) = *(int *)(s + 0xC80);
    *(CVec2 *)(s + 0xC88) = CVec2(-1.0f, -1.0f);
    colsB[0].x = krTopMargin;
    colsB[0].y = 55.0f;
    colsB[0].flag = false;
    colsB[1].x = krRowGap;
    colsB[1].y = 140.0f;
    colsB[1].flag = false;
    colsB[2].x = krSectionGap;
    colsB[2].y = 149.0f;
    colsB[2].flag = false;
    colsB[3].x = krRowGap;
    colsB[3].y = 80.0f;
    colsB[3].flag = false;
    colsB[4].x = krRowGap;
    colsB[4].y = 64.0f;
    colsB[4].flag = false;
    colsA[0].x = krFirstColumnLeft;
    colsA[0].y = krHeadingTextHeight;
    colsA[0].flag = false;
    colsA[1].x = krRankColumnGap;
    colsA[1].y = krRowTextHeight;
    colsA[1].flag = true;
    colsA[2].x = krNameColumnGap;
    colsA[2].y = krRowTextHeight;
    colsA[2].flag = false;
    colsA[3].x = krValueColumnGap;
    colsA[3].y = krRowTextHeight;
    colsA[3].flag = false;
    colsA[4].x = krValueColumnGap;
    colsA[4].y = krRowTextHeight;
    colsA[4].flag = false;
    colsA[5].x = krValueColumnGap;
    colsA[5].y = krRowTextHeight;
    colsA[5].flag = false;
    colsA[6].x = krValueColumnGap;
    colsA[6].y = krRowTextHeight;
    colsA[6].flag = false;
    int i;
    for (i = 0; i < 7; i++) {
        rows[i].size = CVec2(64.0f, krRowTextHeight);
        rows[i].pivot = CVec2(0.5f, 0.5f);
        for (int j = 0; j < 5; j++) {
            if (i == 1) {
                cells[i * 5 + j].colour = g_feFade.m_text;
                cells[i * 5 + j].text = g_textBank->strings[g_settingsCaptionIds[j]];
            } else {
                cells[i * 5 + j].colour = g_feFade.colour;
                cells[i * 5 + j].text = texts[i * 5 + j];
            }
            cells[i * 5 + j].textSize = krHeadingTextHeight;
            cells[i * 5 + j].font = g_graphicsManager.m_fontSmall;
            cells[i * 5 + j].style = 0;
            if (j == 1) {
                cells[i * 5 + j].pivot = CVec2(1.0f, 0.0f);
            } else if (j == 4) {
                cells[i * 5 + j].pivot = CVec2(0.5f, 0.0f);
            } else {
                cells[i * 5 + j].pivot = CVec2(0.0f, 0.0f);
            }
        }
    }
    i = 0;
    do {
        int j = 0;
        int first = i * 5;
        do {
            if (i != 1) {
                if (j == 4) {
                    draws[j + first].draw = 0;
                    draws[j + first].drawText = 0;
                    draws[j + first].data = &rows[i];
                } else {
                    draws[j + first].draw = 0;
                    draws[j + first].drawText = 0;
                    draws[j + first].data = &cells[j + first];
                }
            } else {
                draws[j + first].draw = (void (*)())DrawFeCellFitB;
                draws[j + first].data = &cells[j + first];
                draws[j + first].drawText = (void (*)())FeDrawCellText;
            }
            j++;
        } while (j < 5);
        i++;
    } while (i < 7);
}
#undef cells
#undef texts
#undef rows
#undef colsA
#undef colsB
#undef draws

// FUNCTION: 0x000b0a30 ?Update@CB3OnlineRecordsDisplayMenuPage@@
// The screen's update: one step per phase (0 menu, 1 to 3 waiting for the server, 4 browsing, 5 failure prompt).
void CB3OnlineRecordsDisplayMenuPage::Update()
{
    if (g_feFade.m_phase != 5)
        return;
    switch (m_phase) {
    case 0:
        UpdateMenu();
        return;
    case 1:
        RequestOwnRank();
        return;
    case 2:
        RequestRows();
        return;
    case 3:
        UpdateWaitRanks();
        return;
    case 4:
        UpdateNormal();
        return;
    case 5:
        PollBack();
        return;
    }
}

// FUNCTION: 0x000b15a0 ?PollBack@CB3OnlineRecordsDisplayMenuPage@@
// Phase 5: when the failure prompt is answered, goes back to the menu.
void CB3OnlineRecordsDisplayMenuPage::PollBack()
{
    CB3MessageBoxComponent *w = &g_widgetMgr.m_messageBox;
    if (w->Poll(0, true) == 0) {
        if (m_phase == 0) {
            g_feFade.m_result = 3;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 4;
            PlayFeBackSound();
        } else {
            OpenMenu();
        }
    }
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
#include "core/vec2init.h"
int g_settingsCaptionIds[5] = { 670, 674, 671, 672, 646 }; // 0x003EB094
int g_rankBoardIds[10] = { 0, 1, 2, 3, 4, 7, 6, 8, 9, 0 }; // 0x003EB0A8
// ==== end of data ====
