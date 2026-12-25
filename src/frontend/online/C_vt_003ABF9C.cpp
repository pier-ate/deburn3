// An online settings screen C_vt_003ABF9C (config/tu_split.csv tu 272, 0xB0460-0xB2520, .CRT$XCU
// segment 257: headers H1 H2 H3 H5 H4 H6 H7).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "core/hconst/h7.h"
#include "frontend/online/screens_C_vt_003ABF9C.h"
#include "net/netsession_min.h"
#include "audio/sfxplayer.h"
#include "game/raceobj.h"
#include "assets/vehicledb.h"          // FindVehicleIndex
#include "camera/tracktables.h"         // FindTrackIndex
#include "frontend/fetext.h"            // FormatMoney, FormatTime
#include "cg1/wstring.h"
#include "cg1/unicode.h"
#include "frontend/fecommon.h"          // FormatDistanceText
#include "frontend/fesprite.h"          // g_feTextColour
#include "frontend/online/screens_C_vt_003ABF04.h"     // g_feTextHeap
#include <stdlib.h>
#include "core/conv.h"
#include "core/maths.h"                 // Max
#include "game/savegame.h"              // g_profile, g_progress
#include "camera/cartables.h"           // GetCarId
#include "frontend/fedraw.h"            // DrawFeIconBox, SizeFeIconBox
#include "cg1/cgsid.h"
#include <string.h>

extern float g_fe_56F424;               // 0x0056F424 menu width
extern float g_fe_56F484, g_fe_56F42C, g_fe_56F41C, g_fe_56F404, g_fe_56F474;   // 0x0056F484 ... text box / scroll list tuning
#include "core/vec2init.h"
extern SVec2Init g_fe_405D48Data;  // 0x00405D48
#define g_fe_405D48 ((CVec2 &)g_fe_405D48Data)
extern SVec2Init g_fe_405D40Data;  // 0x00405D40
#define g_fe_405D40 ((CVec2 &)g_fe_405D40Data)
extern int g_rankBoardIds[];            // 0x003EB0A8 (.data: leaderboard column per phase 0..8)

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

// Profile / record helpers the results screen reads (profile_001.cpp, profile_002.cpp).
struct SProfileRecord;
struct SGameProgress;
CgsID ProfileCar();                                 // 0x0001BD10 (the profile's favourite car)
CgsID CarAOf(const SProfileRecord *profile);        // 0x0001BAB0 (profile=EAX; profile_001.cpp)
CgsID CarBOf(const SProfileRecord *profile);        // 0x0001BBA0 (profile=EAX)
struct SRecords; struct STrackRecords; struct SEventRecords;
STrackRecords *__stdcall TrackRecords(SRecords *records, CgsID track);   // 0x0001EF80 (profile_002.cpp)
SEventRecords *__stdcall EventRecords(SRecords *records, CgsID event);   // 0x0001EFB0
// The record of the track/event id at this+0xEE8, read as raw bytes here.
static __forceinline char *TrackRec(void *self) { return (char *)TrackRecords((SRecords *)&g_progress, RawAt<CgsID>(self, 0xEE8)); }
static __forceinline char *EventRec(void *self) { return (char *)EventRecords((SRecords *)&g_progress, RawAt<CgsID>(self, 0xEE8)); }
extern float g_44D134, g_44D13C;                    // 0x0044D134 / 0x0044D13C best distances A / B
struct CFeIconXform; struct CFeStyledCell; struct CFeTextCell;      // cell callback argument types (cg1/fenode.h)
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell);                              // 0x001C3750 (a draw callback)
void FeDrawCellText(CVec2 *out, int unused, CFeStyledCell *cell);                              // 0x001C4750 (a draw callback)

// The sign and digits of a signed count (inlined in 0xB1A70 for each of the three count cases).
static __forceinline void FormatSignedCount(unsigned short *dst, int value)
{
    if (value < 0) {
        value = -value;
        *dst++ = g_minusSign;
    }
    IntToWStr(dst, value, 1, g_thousandSep);
}

// FUNCTION: 0x000b1a70 ?Func_B1A70@COnlineScreen3ABF9C@@QAEXXZ
// (matched in the ddc project: own rank entry read first, FormatSignedCount stores the minus after the negate)
// Fills the results screen's own leaderboard row (name, rank text, favourite car and cell callbacks): from this player's leaderboard entry when there is one, else from the saved profile / records for the selected board.
void COnlineScreen3ABF9C::Func_B1A70()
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
            RawAt<CgsID>(this, 0xBA0) = ProfileCar();
            break;
        case 1:
            FormatMoney(rankText, *(int *)((char *)g_profile + 0x44));
            RawAt<CgsID>(this, 0xBA0) = ProfileCar();
            break;
        case 2:
            FormatSignedCount(rankText, *(int *)((char *)g_profile + 0x200));
            RawAt<CgsID>(this, 0xBA0) = ProfileCar();
            break;
        case 3:
            FormatDistanceText(rankText, g_44D134);
            RawAt<CgsID>(this, 0xBA0) = CarAOf(g_profile);
            break;
        case 4:
            FormatDistanceText(rankText, g_44D13C);
            RawAt<CgsID>(this, 0xBA0) = CarBOf(g_profile);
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


// esc44 wrapper (esc72): Func_B1EA0 realigns its frame (CVec4 colour stores); a direct call from it into
// FormatRankField -> FormatTime -> FormatArgs -> WStrFormat takes EBX (WStrFormat's arg4) away in the whole program.
static __forceinline void FormatRankFieldW(int rank, unsigned short *dst, int column)
{
    FormatRankField(rank, dst, column);
}

extern CVec4 g_feItemColour;  // 0x00557880
// m4p (14): the texts / cells addresses as indexes, row arrays, through a reference or with equal arms 14 (equal arms on row 260); 16 forms.
// m9l (14 unchanged, 13 forms): equal arms on cells / texts at one use each 14-164, the row pointers' order 18.
// m17s (38 forms, 14 holds): dead copies, references, late offsets 14; the row product in a local 18; cells written out 18-38; walked pointers 197-216.
// m21s (11 forms, 14 holds): cells as [row][col] records 14, by reference 60; the texts as records 34-37, both 34-79.
// FUNCTION: 0x000b1ea0 ?Func_B1EA0@@YG_NPAVCOnlineScreen3ABF9C@@H@Z (NONMATCHING w54b: the whole diff is the order of the first two row-base spills (game cells 0x3B0 -> [esp+1c] then texts 0xB40 -> [esp+14]; ours texts then cells; the slots themselves agree); re-tried with variants.py: texts+cb at row scope before cells 60, icon at row scope first 24, cb before texts 23, all four at row scope in the game's order 34; esc385 105 -> 19: the rows are table rows 2..shown+2 of the screen's row tables (cells +0x40, texts +0xB10, callbacks +0xD38, icons +0xBA0, the first two rows are the header) in a `for (row = 2; row < shown + 2; row++, first++)` (first++ in the header, not the body: 75 -> 23), the fifth arm is `else if (col == 4)` (the game tests it), texts declared before cells (setup order). Left: only the end-of-row strength-reduced pointer increments: game cells, icons, texts, callbacks then first; ours texts, cells, icons, callbacks. Tried: esc387 explicit row pointers advanced in the for header in the game's order (213), cells hoisted to the row scope (23); icon pointer declared at the top (after cells 30, after cb 24), `first++, row++` (71: cells first but first++ moves in, esi reload at loop head); esc396 (score now 23 at HEAD): texts/cb hoisted to the row scope after cells (23), cells/icon/texts/cb all row scope in the game's order (24), cb declared before texts (23), texts/cb/icon as per-use expressions (58): ours always sets up texts (0xB40) before cells (0x3B0), whatever the declaration order; earlier: per-column callback address vs row base, bases at 0x3B0/0xB40/0xDC0 with negative offsets, a do-while over `left`)
// k2o (23, unchanged): the row addresses at row / column / arm scope or written out, all 72 combinations; the list
// position is stored in both cases as in the game (branch 0xB22D8 now lands on the store).
// m13l (14, unchanged): one text cell written out turns the increments right but moves the set-up (18-38).
// l2a (Opus): 23 -> 14: the four row addresses at row scope in the order callbacks, icon, texts, cells. The set-up
// spills now agree; left: the end of the row advances texts before cells (the game cells first), one byte longer.
// Fills the visible leaderboard rows (at most five) from rank entry `first`: per row the cell colours,
// the five cell texts, the draw callbacks and the car icon. With no entries it shows the failure
// prompt and returns false; otherwise it clamps the list view and (re)opens the list widget.
bool __stdcall Func_B1EA0(COnlineScreen3ABF9C *screen, int first)
{
    char *self = (char *)screen;
    if (RankQueryCount(g_netSession.m_lobby.m_rankQuery) <= 0) {
        screen->m_phase = 5;
        g_netSession.m_lobby.m_failed = false;
        g_netSession.m_lobby.m_busy = false;
        g_netSession.m_lobby.m_aborted = true;
        if (g_widgetMgr.m_w0E70.m_active)
            g_widgetMgr.m_w0E70.Func_CCC90();
        const unsigned short *const *strings = g_textBank->strings;
        const unsigned short *text = strings[0x4DA];
        const unsigned short *button1 = 0;
        const unsigned short *button2 = 0;
        if (g_promptButtons[2].first <= 9)
            button1 = strings[g_buttonTextIds[g_promptButtons[2].first]];
        if (g_promptButtons[2].second <= 9)
            button2 = strings[g_buttonTextIds[g_promptButtons[2].second]];
        g_widgetMgr.m_w0E70.SetPromptTexts(2, text, button1, button2, 0, false);
        return false;
    }
    int shown = Min(5, RankQueryCount(g_netSession.m_lobby.m_rankQuery));
    {
        for (int row = 2; row < shown + 2; row++, first++) {
            void **cb = (void **)(self + 0xD48 + row * 0x3C);
            char *icon = self + 0xBA0 + row * 0x20;
            unsigned short **texts = (unsigned short **)(self + 0xB18 + row * 0x14);
            char *cells = self + 0x90 + row * 0x190;
            for (int col = 0; col < 5; col++) {
                char field[0x20];
                if (col == 0) {
                    if (first >= 0 && first < RankQueryCount(g_netSession.m_lobby.m_rankQuery))
                        RankQueryGetField(g_netSession.m_lobby.m_rankQuery, 0, first, field, 0x20);
                    if (strcmp(field, "-") == 0) {
                        *(CVec4 *)(cells - 0x50) = g_feColourHighlight;
                        *(CVec4 *)(cells + 0x00) = g_feColourHighlight;
                        *(CVec4 *)(cells + 0x50) = g_feColourHighlight;
                        *(CVec4 *)(cells + 0xA0) = g_feColourHighlight;
                        *(CVec4 *)(cells + 0xF0) = g_feColourHighlight;
                    } else {
                        *(CVec4 *)(cells - 0x50) = g_feFade.colour;
                        *(CVec4 *)(cells + 0x00) = g_feFade.colour;
                        *(CVec4 *)(cells + 0x50) = g_feFade.colour;
                        *(CVec4 *)(cells + 0xA0) = g_feFade.colour;
                        *(CVec4 *)(cells + 0xF0) = g_feFade.colour;
                    }
                    Utf8ToUnicode(field, texts[-2], 0x20);
                    cb[-4] = (void *)DrawFeCellFitB;
                    cb[-3] = (void *)FeDrawCellText;
                } else if (col == 1) {
                    FormatRankFieldW(first, texts[-1], RawAt<char>(self, 0xF04));
                    cb[-1] = (void *)DrawFeCellFitB;
                    cb[0] = (void *)FeDrawCellText;
                } else if (col == 2) {
                    if (first >= 0 && first < RankQueryCount(g_netSession.m_lobby.m_rankQuery))
                        RankQueryGetField(g_netSession.m_lobby.m_rankQuery, -3, first, field, 0x20);
                    Utf8ToUnicode(field, texts[0], 0x20);
                    cb[2] = (void *)DrawFeCellFitB;
                    cb[3] = (void *)FeDrawCellText;
                } else if (col == 3) {
                    if (RawAt<char>(self, 0xF04) == 3) {
                        if (first >= 0 && first < RankQueryCount(g_netSession.m_lobby.m_rankQuery))
                            RankQueryGetField(g_netSession.m_lobby.m_rankQuery, 5, first, field, 0x20);
                    } else if (RawAt<char>(self, 0xF04) == 8) {
                        g_netSession.m_lobby.GetRankField(6, first, field, 0x20);
                    } else {
                        g_netSession.m_lobby.GetRankField(4, first, field, 0x20);
                    }
                    Utf8ToUnicode(field, texts[1], 0x20);
                    cb[5] = (void *)DrawFeCellFitB;
                    cb[6] = (void *)FeDrawCellText;
                } else if (col == 4) {
                    RawAt<int>(icon, 8) = 0;
                    cb[8] = 0;
                    cb[9] = 0;
                    if (first >= 0 && first < RankQueryCount(g_netSession.m_lobby.m_rankQuery)) {
                        if (RankQueryGetField(g_netSession.m_lobby.m_rankQuery, 3, first, field, 0x20)) {
                            int id = atoi(field);
                            if (id >= 0 && id < 0x43) {
                                RawAt<CgsID>(icon, 0) = GetCarId(id);
                                cb[8] = (void *)DrawFeIconBox;
                                cb[9] = (void *)SizeFeIconBox;
                            }
                        }
                    }
                }
            }
        }
    }
    g_widgetMgr.m_w49D0.Func_ED6C0();
    CFeListPos *view = (CFeListPos *)(self + 0xEDC);
    unsigned short pos = view->pos;
    view->count = shown;
    if (pos >= shown)
        pos = view->pos - 1;            // re-read: `pos--` gives `add eax,0xffff`, the game has `dec eax` (k2o)
    view->pos = pos;                    // stored in both cases, as in the game
    if (g_widgetMgr.m_w4A10.m_active) {
        void *block = g_widgetMgr.m_w4A10.Raw<void *>(0x14);
        g_widgetMgr.m_w4A10.m_active = false;
        if (block) {
            g_feTexDict.Free(g_widgetMgr.m_w4A10.m_layer, block);
            g_widgetMgr.m_w4A10.Raw<void *>(0x14) = 0;
        }
    }
    g_widgetMgr.m_w4A10.Raw<CFeListPos *>(0x0C) = view;
    g_widgetMgr.m_w4A10.Raw<void *>(0x10) = RawAt<void *>(&g_widgetMgr.m_w49D0, 0xC);
    g_widgetMgr.m_w4A10.m_active = true;
    g_widgetMgr.m_w4A10.m_0B = false;
    g_widgetMgr.m_w4A10.Raw<int>(0x18) = -1;
    g_widgetMgr.m_w4A10.Raw<int>(0x1C) = 2;
    return true;
}

// FUNCTION: 0x000b2350 ?ShowResultPrompt@COnlineScreen3ABF9C@@
// One FeSetPrompt per arm: the inlined copies are tail-merged at the join (esc8).
void COnlineScreen3ABF9C::ShowResultPrompt(int second)
{
    m_phase = 5;
    g_netSession.m_lobby.m_failed = false;
    g_netSession.m_lobby.m_busy = false;
    g_netSession.m_lobby.m_aborted = true;
    if (g_widgetMgr.m_w0E70.m_active)
        g_widgetMgr.m_w0E70.Func_CCC90();
    if (second == 0)
        FeSetPrompt(2, g_textBank->strings[0x4D9], 0, false);
    else
        FeSetPrompt(2, g_textBank->strings[0x4DA], 0, false);
}

extern int g_fe_3EB098;                 // 0x003EB098 (.data, 0x2A2): the help text id of the open settings page

// FUNCTION: 0x000b0460 OnlineSettingsOpen
// Makes the settings screen the current screen: the 7x5 text slots and the name buffer come from the
// text heap, the title text and help id are picked by `mode` (0..8), then the first menu is built.
bool __stdcall OnlineSettingsOpen(void *screen, int mode, CgsID vehicle)
{
    CONV_STACK(screen);
    CONV_STACK(mode);
    CONV_STACK(vehicle);
    COnlineScreen3ABF9C *settingsScreen = (COnlineScreen3ABF9C *)screen;
    char *base = (char *)screen;
    if (g_feCurrentScreen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFlag_55927D = false;
    }
    g_feCurrentScreen = screen;
    g_feFlag_55927F = false;
    g_feScreenTimer = 0.0f;
    g_feScreenPhase = 2;
    unsigned short **textSlots = (unsigned short **)(base + 0xB10);
    for (char row = 0; row < 7; row++) {
        for (char col = 0; col < 5; col++) {
            unsigned short *text = g_feTextHeap;
            g_feTextHeap += 0x20;
            textSlots[row * 5 + col] = text;
        }
    }
    unsigned short *nameBuffer = g_feTextHeap;
    g_feTextHeap += 0x20;
    *(unsigned short **)(base + 0xC80) = nameBuffer;
    Utf8ToUnicode(g_netSession.m_lobby.m_userName, *(unsigned short **)(base + 0xB18), 0x20);
    base[0xF04] = (char)mode;
    switch ((char)mode) {
    case 0:
        g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x287]);
        g_fe_3EB098 = 0x2A2;
        break;
    case 1:
        g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x288]);
        g_fe_3EB098 = 0x2A3;
        break;
    case 2:
        g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x28A]);
        g_fe_3EB098 = 0x2A4;
        break;
    case 3:
        g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x28D]);
        g_fe_3EB098 = 0x2A5;
        break;
    case 4:
        g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x28E]);
        g_fe_3EB098 = 0x2A5;
        break;
    case 5:
        g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x292]);
        g_fe_3EB098 = 0x2A8;
        break;
    case 6:
        g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x293]);
        g_fe_3EB098 = 0x2A9;
        break;
    case 7:
        g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x29C]);
        g_fe_3EB098 = 0x2A3;
        break;
    case 8:
        g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x29D]);
        g_fe_3EB098 = 0x2A3;
        break;
    }
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x145, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    settingsScreen->Func_B1660();
    *(int *)(base + 0xEE8) = (int)vehicle;
    *(int *)(base + 0xEF0) = 0;
    *(int *)(base + 0xF00) = 1;
    *(int *)(base + 0xEEC) = (int)(vehicle >> 32);
    settingsScreen->Func_B06F0();
    return true;
}

// FUNCTION: 0x000b06f0 ?Func_B06F0@COnlineScreen3ABF9C@@
// Opening step of the online screen: closes whatever widgets are open, clears the per-phase
// text slots ([7][5] grid; the +0xD38 block holds 3-int cells per grid entry), builds the
// three-entry menu (the third only when the buddy roster is non-empty) and lays it out.
void COnlineScreen3ABF9C::Func_B06F0()
{
    if (g_widgetMgr.m_w49D0.m_active)
        g_widgetMgr.m_w49D0.Func_ED140();
    if (g_widgetMgr.m_w6078.m_active)
        g_widgetMgr.m_w6078.Release();
    if (g_widgetMgr.m_w0E70.m_active)
        g_widgetMgr.m_w0E70.Func_CCC90();
    if (g_widgetMgr.m_w4A10.m_active) {
        g_widgetMgr.m_w4A10.m_active = false;
        if (g_widgetMgr.m_w4A10.Raw<void *>(0x14)) {
            g_feTexDict.Free(g_widgetMgr.m_w4A10.m_layer, g_widgetMgr.m_w4A10.Raw<void *>(0x14));
            g_widgetMgr.m_w4A10.Raw<void *>(0x14) = 0;
        }
    }
    if (g_widgetMgr.m_w0AC4.m_active)
        g_widgetMgr.m_w0AC4.Release();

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
    g_widgetMgr.m_w0AC4.Setup(84.0f, 240.0f, 30.0f, 40.0f, menuList, (CMenuItem *)(self + 0xF0C), false, g_fe_56F424, false);
#undef MENU_ITEM
}

// FUNCTION: 0x000b08a0 ?Func_B08A0@COnlineScreen3ABF9C@@
// Phase 0 -> 1: closes whatever widgets are open, lays out the text box and the scroll list, and
// shows the first prompt (this=EAX).
// (The volatile read of +0xF00 reproduces the original's full dword load narrowed only at the store.)
void COnlineScreen3ABF9C::Func_B08A0()
{
    if (g_widgetMgr.m_w49D0.m_active)
        g_widgetMgr.m_w49D0.Func_ED140();
    if (g_widgetMgr.m_w6078.m_active)
        g_widgetMgr.m_w6078.Release();
    if (g_widgetMgr.m_w0E70.m_active)
        g_widgetMgr.m_w0E70.Func_CCC90();
    if (g_widgetMgr.m_w4A10.m_active) {
        g_widgetMgr.m_w4A10.m_active = false;
        if (g_widgetMgr.m_w4A10.Raw<void *>(0x14)) {
            g_feTexDict.Free(g_widgetMgr.m_w4A10.m_layer, g_widgetMgr.m_w4A10.Raw<void *>(0x14));
            g_widgetMgr.m_w4A10.Raw<void *>(0x14) = 0;
        }
    }
    if (g_widgetMgr.m_w0AC4.m_active)
        g_widgetMgr.m_w0AC4.Release();

    CVec2 boxAlign(g_fe_56F484, g_fe_56F42C);
    CVec2 boxPos(0.0f, 0.0f);
    CVec2 boxSize(g_fe_56F41C, g_fe_56F404);
    g_widgetMgr.m_w49D0.Func_ECA20(&boxSize, &boxPos, &boxAlign, (char *)this + 0xC88);

    float listHeight = g_fe_56F474;
    CFeListPos *visibleRange = (CFeListPos *)((char *)this + 0xEDC);
    visibleRange->pos = 0;
    visibleRange->count = 5;
    CFeListPos *entryList = (CFeListPos *)((char *)this + 0xEE0);
    int entryTotal = *(MATCH_VOLATILE int *)((char *)this + 0xF00);   // MATCH_VOLATILE: only form found (plain loses 0xB08A0)
    entryList->count = entryTotal;
    entryList->pos = 0;
    g_widgetMgr.m_w6078.Init(&g_fe_405D40, &g_fe_405D48, entryList, listHeight);
    m_phase = 1;

    const unsigned short *const *strings = g_textBank->strings;
    const unsigned short *promptText = strings[0x4D8];
    const unsigned short *button1Text = 0;
    const unsigned short *button2Text = 0;
    if (g_promptButtons[0].first <= 9)
        button1Text = strings[g_buttonTextIds[g_promptButtons[0].first]];
    if (g_promptButtons[0].second <= 9)
        button2Text = strings[g_buttonTextIds[g_promptButtons[0].second]];
    g_widgetMgr.m_w0E70.SetPromptTexts(0, promptText, button1Text, button2Text, 0xF, false);
}

// m4p (32): count with equal arms or through a reference at each use, a slot pointer, other declaration and loop heads 32-175; 17 forms.
// m10l (32): the count is one use short. `(count ? count : count)` as RequestRankUsers' last argument puts every register right but
// leaves its own `test ebx,ebx; jne` (34, soft 3); a volatile read of count into a local 44 (soft 4); memcpy copy, struct or
// array count, memset zero 32-184. About 95 forms.
// m14l (32): i zeroed before count 80, do-while 80, equal arms on this / n / the list store 32, with count as condition 89-135; 20 forms.
// m21s (19 forms, 32 holds): one more use of count behind the call or in arms 32; the board index in arms 176-189.
// FUNCTION: 0x000b0ac0 ?Func_B0AC0@COnlineScreen3ABF9C@@QAEXXZ (NONMATCHING)
// m12l (32, 26 forms): equal arms on count++ / the list store / the argument, count + 0, memcpy copies, a border: 32; `count ? count : count` 175.
// k2o (32, unchanged): 14 loop, name-list and wrapper forms.
// i1o 137 -> 32: the real lobby / buddy bodies in the harness, the buddy arm tests its own result, page > 2 shows
// the prompt too (the old source returned there). Left: count is EDI and the names cursor EBX in ours, the game has
// them the other way round (`mov edi, ebx` before the request). No effect on that: 8 forms of the loop body, a
// walking cursor, an inline gather helper (count returned, by reference, by pointer), count as unsigned / a copy.
// Phase 2 (waiting for the lobby): when the request has finished, asks for the leaderboard rows
// of the current board (phases 5/6 key it by track, 7/8 by vehicle): the top, a range, or (page 2
// with a buddy list) the buddies with a pending invite; moves on to phase 3, or shows the result
// prompt when the request fails. this is on the stack.
void COnlineScreen3ABF9C::Func_B0AC0()
{
    CLobbyClient *lobby = &g_netSession.m_lobby;
    int index = 0;
    switch (lobby->GetRequestStatus()) {
    case 2: {
        Func_B1A70();
        char board = m_board;
        if (board == 5 || board == 6)
            index = FindTrackIndex(m_key);
        else if (board == 7 || board == 8)
            index = FindVehicleIndex(m_key);
        int result = 1;
        if (m_page == 0) {
            result = g_netSession.m_lobby.RequestRankTop(0, g_rankBoardIds[board], index, -1);
        } else if (m_page == 1 || !g_buddyClient.m_connected) {
            result = g_netSession.m_lobby.RequestRankRange(1, g_rankBoardIds[board], index, 0, -1);
        } else if (m_page == 2) {
            char names[100][16];
            const char *list[100];
            int count = 0;
            for (int i = 0; i < BuddyApiRosterCount(g_buddyClient.m_ref); i++) {
                char name[16];
                bool pending;
                g_buddyClient.GetBuddyName(i, name);
                g_buddyClient.IsPending(name, &pending);
                if (pending) {
                    strncpy(names[count], name, 16);
                    list[count] = names[count];
                    count++;
                }
            }
            if (g_netSession.m_lobby.RequestRankUsers(2, g_rankBoardIds[m_board], index, 0, list, count) == 1) {
                ShowResultPrompt(0);
                break;
            }
            m_phase = 3;
            break;
        }
        if (result != 1) {
            m_phase = 3;
            return;
        }
        ShowResultPrompt(0);
        return;
    }
    case 1:
        m_phase = 5;
        g_netSession.m_lobby.m_failed = false;
        g_netSession.m_lobby.m_busy = false;
        g_netSession.m_lobby.m_aborted = true;
        if (g_widgetMgr.m_w0E70.m_active)
            g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x4D9], 0, false);
        break;
    }
}

// FUNCTION: 0x000b0d20 ?Func_B0D20@COnlineScreen3ABF9C@@
// Phase 1 (waiting for the lobby): when the request has finished, asks for the player's own
// rank on the board of the current phase (phases 5/6 key it by track, 7/8 by vehicle) and moves
// on; a failed request shows the result prompt.
void COnlineScreen3ABF9C::Func_B0D20()
{
    CLobbyClient *lobby = &g_netSession.m_lobby;
    int entryIndex = 0;
    switch (lobby->GetRequestStatus()) {
    case 2: {
        char boardType = *((char *)this + 0xF04);
        if (boardType == 5 || boardType == 6)
            entryIndex = FindTrackIndex(*(CgsID *)((char *)this + 0xEE8));
        else if (boardType == 7 || boardType == 8)
            entryIndex = FindVehicleIndex(*(CgsID *)((char *)this + 0xEE8));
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
        if (g_widgetMgr.m_w0E70.m_active)
            g_widgetMgr.m_w0E70.Func_CCC90();
        FeSetPrompt(2, g_textBank->strings[0x4D9], 0, false);
        break;
    }
}

// FUNCTION: 0x000b0e50 ?Func_B0E50@COnlineScreen3ABF9C@@
// (esc317: matched once the F00 store and the EF8/EF0 reads all go through the one `list` pointer; through
// raw `this` casts the add operands came out EF0 first, through mixed bases the reads moved after the store.)
// Phase 3 (waiting for the rank list): a failed request shows the result prompt; a finished one
// centres the view on the player's own rank (when on the first page), loads the rows and opens the
// list.
void COnlineScreen3ABF9C::Func_B0E50()
{
    CLobbyClient *lobby = &g_netSession.m_lobby;
    switch (lobby->GetRequestStatus()) {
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
            if (Func_B1EA0(this, *first)) {
                m_phase = 4;
                *(int *)(((char *) this) + 0xEFC) = *(int *)(((char *) this) + 0xEF8) = RankQueryFunc_21AD80(g_netSession.m_lobby.m_rankQuery, 0, -0x5B);
                int rows = Max(*(int *)(((char *) this) + 0xF00), RankQueryCount(g_netSession.m_lobby.m_rankQuery) + *(int *)(((char *) this) + 0xEF8));
                // Store and reads go through `list` (+0x20 = 0xF00, +0x18 = 0xEF8, +0x10 = 0xEF0): one base
                // pointer lets the reads be scheduled before the store (esc317).
                *(int *)((char *)list + 0x20) = rows;
                list->pos = (unsigned short)(*(unsigned short *)((char *)list + 0x18) + *(unsigned short *)((char *)list + 0x10));
                list->count = rows;
                if (g_widgetMgr.m_w0E70.m_active) {
                    g_widgetMgr.m_w0E70.Func_CCC90();
                }
            }
            break;
        }
    case 1 :
        {
            m_phase = 5;
            g_netSession.m_lobby.m_busy = g_netSession.m_lobby.m_failed = false;    // b3x: 0xB1002 stores m_failed first
            g_netSession.m_lobby.m_aborted = true;
            if (g_widgetMgr.m_w0E70.m_active) {
                g_widgetMgr.m_w0E70.Func_CCC90();
            }
            const unsigned short *text = g_textBank->strings[0x4D9];
            const unsigned short *button1 = 0;
            const unsigned short *button2 = 0;
            // Prompt 2's buttons (0x3EBCA8/0x3EBCAC; esc317 fixed [0], which read the wrong prompt).
            if (g_promptButtons[2].first <= 9) {
                button1 = g_textBank->strings[g_buttonTextIds[g_promptButtons[2].first]];
            }
            if (g_promptButtons[2].second <= 9) {
                button2 = g_textBank->strings[g_buttonTextIds[g_promptButtons[2].second]];
            }
            g_widgetMgr.m_w0E70.SetPromptTexts(2, text, button1, button2, 0, false);
            break;
        }
    }
}

// FUNCTION: 0x000b1080 ?Func_B1080@COnlineScreen3ABF9C@@QAEXXZ
// List input phase: accept advances, back / the 0x10 button leaves with a sound, up/down move
// the selection through the entries.
void COnlineScreen3ABF9C::Func_B1080()
{
    unsigned short *selectedIndex = (unsigned short *)((char *)this + 0xf06);
    unsigned short *entryCount = (unsigned short *)((char *)this + 0xf08);
    if (g_game.input.MenuAccept(0)) {
        Func_B08A0();
        return;
    }
    if (g_game.input.MenuBack(0)) {
        g_fe_557A68 = 3;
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
        g_fe_557A68 = 0x24;
    }
    g_feFlag_55927F = false;
    g_feScreenTimer = g_fe_557838;
    g_feScreenPhase = 4;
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

// FUNCTION: 0x000b1190 ?Func_B1190@COnlineScreen3ABF9C@@
// i1o 128 -> MATCH: real members, both list positions set through one inline SetListPos (it makes the count an int
// read), the reload + list + sound tail written whole in every arm (no goto), the row counts of the last key in
// locals. (History: w34b: the game's reload tail is a duplicated call sequence merged by cross-jumping (each branch `push eax` = the new first, then jmp to the shared `push edi; call B1EA0`); a forceinline ReloadRankRows(this) at the four goto sites does not cross-jump (insns 262, 187); FeListPrev with a `moved` flag: no change; 128 at HEAD. Older: structure/branches/callee conventions match; the list-row store tails differ: the game re-reads view->pos from memory after the inlined Prev decrement (add dx,[edc]) and loads w[f00] as a dword between the adds, ours forwards the stored pos and loads a word; the Down branch keeps &view in EBX not ESI; esc398 tried: the real out-of-line Prev 0xCBDA0 (ONL_LIST_PREV in the driver + view->Prev(): the harness calls it instead of inlining, 171), `int count = total;` before the Up store (re-reads view->pos as the game but adds pos first and stores count first, 129; the sum as `(start + first) + pos`, a short/ushort partial-sum local and `pos + (start + first)` all 129); tried: view pointer local vs macro, FeListPrev forceinline, total int/short, rows local before pos)
// Phase 4 (browsing the rank list): accept stores the highlighted entry and leaves, back returns
// to the start phase, the 0x10 button leaves with a sound, up/down/page keys move the view and
// refill the rows (Func_B1EA0) when it scrolls past the first or last row.
void COnlineScreen3ABF9C::Func_B1190()
{
    if (g_game.input.MenuAccept(0)) {
        int entry = m_view.pos + m_first;
        if (entry >= 0 && entry < RankQueryCount(g_netSession.m_lobby.m_rankQuery))
            RankQueryGetField(g_netSession.m_lobby.m_rankQuery, 1, entry, m_name, 0x10);
        g_fe_557A68 = 0x2C;
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        g_feScreenPhase = 3;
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
        Func_B06F0();
        return;
    }
    if (g_game.input.MenuPressed10(0)) {
        g_fe_557A68 = 0x24;
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        g_feScreenPhase = 4;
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
            g_sfx.Func_141400();
            return;
        }
        if (m_first <= 0)
            return;
        m_first--;
        Func_B1EA0(this, m_first);
        SetListPos(&m_list, m_start + m_first + m_view.pos, m_total);
        g_sfx.Func_141400();
        return;
    }
    if (g_game.input.MenuDown(0)) {
        if (m_view.Next()) {
            SetListPos(&m_list, m_start + m_first + m_view.pos, m_total);
            g_sfx.Func_141400();
            return;
        }
        int rows = RankQueryCount(g_netSession.m_lobby.m_rankQuery);
        int pos = m_view.pos;
        if (m_first + pos < rows - 1) {
            m_first++;
            Func_B1EA0(this, m_first);
            SetListPos(&m_view, pos, m_view.count);
            SetListPos(&m_list, m_start + m_first + m_view.pos, m_total);
            g_sfx.Func_141400();
        }
        return;
    }
    if (g_game.input.MenuPressed16(0)) {
        if (m_first >= 5) {
            m_first -= 5;
            Func_B1EA0(this, m_first);
            SetListPos(&m_list, m_start + m_view.pos + m_first, m_total);
            g_sfx.Func_141400();
            return;
        }
        if (m_first == 0)
            return;
        m_first = 0;
        SetListPos(&m_view, 0, m_view.count);
        Func_B1EA0(this, m_first);
        SetListPos(&m_list, m_start + m_first + m_view.pos, m_total);
        g_sfx.Func_141400();
        return;
    }
    if (g_game.input.MenuPressed17(0)) {
        int last = RankQueryCount(g_netSession.m_lobby.m_rankQuery);
        if (m_view.pos + m_first + 5 <= last - 5) {
            m_first += 5;
            Func_B1EA0(this, m_first);
            SetListPos(&m_list, m_start + m_first + m_view.pos, m_total);
            g_sfx.Func_141400();
            return;
        }
        int rows = RankQueryCount(g_netSession.m_lobby.m_rankQuery);
        int entry = m_view.pos + m_first;
        if (entry < rows - 1) {
            SetListPos(&m_view, m_view.count - 1, m_view.count);
            Func_B1EA0(this, m_first);
            SetListPos(&m_list, m_start + m_first + m_view.pos, m_total);
            g_sfx.Func_141400();
            return;
        }
    }
}

// The settings table of the screen (0x7 rows of 5 cells), laid out from the member offsets of
// Func_B1660 (0xB1660): the cells at +0x20, their text pointers at +0xB10, the per-row records at
// +0xBA0, the column tables at +0xCA8 / +0xCFC and the draw records at +0xD38 (35 each, row * 5 + column).
struct SSettingsCell                    // 0x50 bytes
{
    char                   m_00[0x20];
    CVec4                  colour;      // +0x20
    CVec2                  pivot;       // +0x30
    char                   m_38[8];     // i4o: was missing, so the four members below sat 8 bytes too low
    float                  textSize;    // +0x40
    CFont                 *font;        // +0x44
    const unsigned short  *text;        // +0x48
    int                    m_4c;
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
extern CFont *g_fontSmall;              // 0x004D6188

// FUNCTION: 0x000b1660 ?Func_B1660@COnlineScreen3ABF9C@@ (k2o 7 -> MATCH: the head's stores in plain order, sizes and pointers first, then x, y, flag column by column. History: i4o 224 -> 7,instruction count equal: SSettingsCell lacked 8 bytes (behaviour bug: text size, font and text were stored 8 bytes too low), the row vectors are CVec2 temporaries in the loop, the second nest names `first = i * 5` after j, the head's store order from an order search. Left: three head stores (+0xC90, +0xC98, colsB[4].flag) in rotated places. Older: w55c 408 -> 224: the first nest writes `cells[i * 5 + j].f` directly (the game keeps no `cell` pointer / `idx` local there: every store recomputes `lea edx,[esi+ecx]; lea edx,[edx+edx*4]; shl edx,4`; a named `cell`/`idx` made VC keep a pointer register and fold differently) and tests j == 1 before j == 4 (game order); the SECOND nest stays on a named `idx` (direct expressions there: 238, hoisted-store order draw,drawText,data / j == 4 first: 226-229). Left (224): the head stores of the column tables are a permutation (game groups colsB/colsA by hoisted XMM0-4 and keeps i spilled at [esp+0x10] from the zero register EDI), the second nest hoists `draw = 0` above the j == 4 test and folds idx once (game: per-arm, j=4 folded: `lea edx,[ecx+ecx*2+0x35a]`); older: frame, loop structure (rolled) and cell/draw record stores match in shape; the head differs: the game keeps zero in EDX/EDI (byte flag stores `mov [..],dl`, `mov [esp+0x10],edi`) and hoists -1/140/64/0/26 into XMM0-4 once, ours reloads constants per store and uses immediates; the store order of the column tables is a permutation; tried: int/char loop counters (int unrolls fully), do-while loops, pointer locals vs macros (locals spill this out of EAX), explicit flag stores)
// Builds the settings table: column widths and offsets, the colour / text / font of every cell (row 1
// holds the captions) and the draw callbacks of every cell record.
void COnlineScreen3ABF9C::Func_B1660()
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
    colsB[0].x = 12.0f;
    colsB[0].y = 55.0f;
    colsB[0].flag = false;
    colsB[1].x = 5.0f;
    colsB[1].y = 140.0f;
    colsB[1].flag = false;
    colsB[2].x = 20.0f;
    colsB[2].y = 149.0f;
    colsB[2].flag = false;
    colsB[3].x = 5.0f;
    colsB[3].y = 80.0f;
    colsB[3].flag = false;
    colsB[4].x = 5.0f;
    colsB[4].y = 64.0f;
    colsB[4].flag = false;
    colsA[0].x = 0.0f;
    colsA[0].y = 26.0f;
    colsA[0].flag = false;
    colsA[1].x = 18.0f;
    colsA[1].y = 32.0f;
    colsA[1].flag = true;
    colsA[2].x = 2.0f;
    colsA[2].y = 32.0f;
    colsA[2].flag = false;
    colsA[3].x = 8.0f;
    colsA[3].y = 32.0f;
    colsA[3].flag = false;
    colsA[4].x = 8.0f;
    colsA[4].y = 32.0f;
    colsA[4].flag = false;
    colsA[5].x = 8.0f;
    colsA[5].y = 32.0f;
    colsA[5].flag = false;
    colsA[6].x = 8.0f;
    colsA[6].y = 32.0f;
    colsA[6].flag = false;
    int i;
    for (i = 0; i < 7; i++) {
        rows[i].size = CVec2(64.0f, 32.0f);
        rows[i].pivot = CVec2(0.5f, 0.5f);
        for (int j = 0; j < 5; j++) {
            if (i == 1) {
                cells[i * 5 + j].colour = g_feTextColour;
                cells[i * 5 + j].text = g_textBank->strings[g_settingsCaptionIds[j]];
            } else {
                cells[i * 5 + j].colour = g_feFade.colour;
                cells[i * 5 + j].text = texts[i * 5 + j];
            }
            cells[i * 5 + j].textSize = 26.0f;
            cells[i * 5 + j].font = g_fontSmall;
            cells[i * 5 + j].m_4c = 0;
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

// FUNCTION: 0x000b0a30 ?Slot0@COnlineScreen3ABF9C@@
void COnlineScreen3ABF9C::Slot0()
{
    if (g_feScreenPhase != 5)
        return;
    switch (m_phase) {
    case 0:
        Func_B1080();
        return;
    case 1:
        Func_B0D20();
        return;
    case 2:
        Func_B0AC0();
        return;
    case 3:
        Func_B0E50();
        return;
    case 4:
        Func_B1190();
        return;
    case 5:
        PollBack();
        return;
    }
}

// FUNCTION: 0x000b15a0 ?PollBack@COnlineScreen3ABF9C@@ (MATCH i9o in a fresh harness build and in the link, source unchanged. Older, at 19: the game keeps `pop edi` at every exit (no shrink-wrap hoist above the first jne); we hoist it after the Poll test; tried: early return, nested if, if/else order, local result, phase-first, ternary channel, sv58: switch on the result, widget pointer local, g_sfx pointer local, phase copy, back flag, goto exit, do-while 0, r kept to the Play arg; suspect: esc23 lazy-save placement, possibly the Poll stand-in shape or the direct driver call instead of via Slot0 (esc159: dropping the driver's direct call, leaving Slot0 as the only site as in the game (0xB0A92), changes nothing); best score 19)
void COnlineScreen3ABF9C::PollBack()
{
    C_vt_003AB5A0 *w = &g_widgetMgr.m_w0E70;
    if (w->Poll(0, true) == 0) {
        if (m_phase == 0) {
            g_fe_557A68 = 3;
            g_feFlag_55927F = false;
            g_feScreenTimer = g_fe_557838;
            g_feScreenPhase = 4;
            PlayFeBackSound();
        } else {
            Func_B06F0();
        }
    }
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
#include "core/vec2init.h"
int g_settingsCaptionIds[5] = { 670, 674, 671, 672, 646 }; // 0x003EB094
int g_fe_3EB098 = 674;                                   // 0x003EB098
int g_rankBoardIds[10] = { 0, 1, 2, 3, 4, 7, 6, 8, 9, 0 }; // 0x003EB0A8
SVec2Init g_fe_405D40Data = { 600.0f, 160.0f };          // 0x00405D40
SVec2Init g_fe_405D48Data = { 0.5f, 0.0f };              // 0x00405D48
float g_fe_56F424 = StartValue(640.0f);                  // 0x0056F424
float g_fe_56F41C = StartValue(48.0f);                   // 0x0056F41C
float g_fe_56F404 = StartValue(112.0f);                  // 0x0056F404
float g_fe_56F484 = StartValue(544.0f);                  // 0x0056F484
float g_fe_56F42C = StartValue(272.0f);                  // 0x0056F42C
float g_fe_56F474 = StartValue(224.0f);                  // 0x0056F474
// ==== end of data ====
