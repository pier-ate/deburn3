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
extern CVec2 g_fe_405D40, g_fe_405D48;  // 0x00405D40 / 0x00405D48 scroll list anchor / pivot
extern int g_rankBoardIds[];            // 0x003EB0A8 (.data: leaderboard column per phase 0..8)

// FUNCTION: 0x000b23f0 (NONMATCHING only the int case differs: the IntToWStr stand-in takes value in EDX in our build (game ECX: `mov ecx,edx` copies), so the minus-sign load/neg schedule differs; tried: FormatTime stand-in seconds=XMM0 + CONV_STACK(out) and IntToWStr stand-in not reusing dst after the call (47 -> 22), value/dst reused instead of magnitude/p locals (30), shift-count ECX pin in IntToWStr stand-in (27); suspect: IntToWStr stand-in convention, try including the real string_001.cpp body; best score 22)
// Formats column `column` of leaderboard entry `rank` into dst: the field text is a plain number
// that is shown as a count, money, a distance, or a time in milliseconds by column ("-" stays text).
void __stdcall FormatRankField(int rank, unsigned short *dst, int column)
{
    CONV_STACK(dst);
    CONV_STACK(column);
    char field[0x20];
    if (rank >= 0 && rank < RankQueryCount(g_netSession.m_lobby.m_rankQuery))
        RankQueryGetField(g_netSession.m_lobby.m_rankQuery, 2, rank, field, 0x20);
    if (strcmp(field, "-") == 0) {
        Utf8ToUnicode(field, dst, 0x20);
        return;
    }
    int value = atol(field);
    switch (column) {
    case 0:
    case 2:
    case 5:
        {
            unsigned magnitude = value;
            UTF16 *p = dst;
            if (value < 0) {
                magnitude = -value;
                *p++ = g_minusSign;
            }
            IntToWStr(p, magnitude, 1, g_thousandSep);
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
        *dst++ = g_minusSign;
        value = -value;
    }
    IntToWStr(dst, value, 1, g_thousandSep);
}

// FUNCTION: 0x000b1a70 ?Func_B1A70@COnlineScreen3ABF9C@@QAEXXZ (NONMATCHING)
// First draft: structure and callees follow the disassembly, but the harness build takes `this` on the
// stack (frame 0x28, EBP = this) where the game has this=EBX, its own rank entry in EBP and the rank
// text in ESI, so nearly every line differs. Not tried: a this=EBX shape (real-body callers, noinline
// helper call, board byte read once into a local), the stand-in conventions of ProfileCar/CarAOf/CarBOf/
// TrackRecords/EventRecords/GetCarId (new file C_vt_003ABF9C.b1a70.cpp, guesses from the pack).
// Fills the results screen's own row (own text, favourite car and the cell callbacks): from the
// leaderboard entry for this player when there is one, else from the saved profile / records by board.
void COnlineScreen3ABF9C::Func_B1A70()
{
    CLobbyClient *lobby = &g_netSession.m_lobby;
    unsigned short *rankText = RawAt<unsigned short *>(this, 0xB14);
    int own = lobby->FindOwnRankEntry();
    char field[0x20];
    char board = RawAt<char>(this, 0xF04);
    if (own != -1) {
        int entry = lobby->FindOwnRankEntry();
        if (entry != -1 && entry >= 0 && entry < RankQueryCount(lobby->m_rankQuery))
            RankQueryGetField(lobby->m_rankQuery, 0, entry, field, 0x20);
        Utf8ToUnicode(field, RawAt<unsigned short *>(this, 0xB10), 0x20);
        FormatRankField(own, rankText, board);
        RawAt<int>(this, 0xBA0) = 0;
        RawAt<int>(this, 0xBA4) = 0;
        entry = lobby->FindOwnRankEntry();
        if (entry != -1 && entry >= 0 && entry < RankQueryCount(lobby->m_rankQuery)) {
            if (RankQueryGetField(lobby->m_rankQuery, 3, entry, field, 0x20)) {
                int id = atol(field);
                if (id >= 0 && id < 0x43)
                    RawAt<CgsID>(this, 0xBA0) = GetCarId(id);
            }
        }
        int column;
        if (RawAt<char>(this, 0xF04) == 3)
            column = 5;
        else if (RawAt<char>(this, 0xF04) == 8)
            column = 6;
        else
            column = 4;
        lobby->GetRankField(column, own, field, 0x20);
        Utf8ToUnicode(field, RawAt<unsigned short *>(this, 0xB1C), 0x20);
    } else {
        Utf8ToUnicode("-", RawAt<unsigned short *>(this, 0xB10), 0x20);
        Utf8ToUnicode("-", RawAt<unsigned short *>(this, 0xB1C), 0x20);
        CgsID car;
        switch (RawAt<char>(this, 0xF04)) {
        case 0:
            FormatSignedCount(rankText, *(int *)((char *)g_profile + 0x40));
            car = ProfileCar();
            break;
        case 1:
            FormatMoney(rankText, *(int *)((char *)g_profile + 0x44));
            car = ProfileCar();
            break;
        case 2:
            FormatSignedCount(rankText, *(int *)((char *)g_profile + 0x200));
            car = ProfileCar();
            break;
        case 3:
            FormatDistanceText(rankText, g_44D134);
            car = CarAOf(g_profile);
            break;
        case 4:
            FormatDistanceText(rankText, g_44D13C);
            car = CarBOf(g_profile);
            break;
        case 5: {
            char *rec = TrackRec(this);
            FormatSignedCount(rankText, *(int *)(rec + 0xA4));
            rec = TrackRec(this);
            car = GetCarId(*(unsigned char *)(rec + 0x9E));
            break;
        }
        case 6: {
            char *rec = TrackRec(this);
            FormatTime(rankText, *(float *)(rec + 0x18));
            rec = TrackRec(this);
            car = GetCarId(*(unsigned char *)(rec + 0x12));
            break;
        }
        case 7: {
            char *rec = EventRec(this);
            FormatMoney(rankText, *(int *)(rec + 0x18));
            rec = EventRec(this);
            car = GetCarId(*(unsigned char *)(rec + 0x12));
            break;
        }
        case 8: {
            char *rec = EventRec(this);
            FormatMoney(rankText, *(int *)(rec + 0xA4));
            rec = EventRec(this);
            car = GetCarId(*(unsigned char *)(rec + 0x9E));
            break;
        }
        }
        RawAt<CgsID>(this, 0xBA0) = car;
    }
    if (RawAt<int>(this, 0xBA0) | RawAt<int>(this, 0xBA4)) {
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

// FUNCTION: 0x000b1ea0 ?Func_B1EA0@@YG_NPAVCOnlineScreen3ABF9C@@H@Z (NONMATCHING the prologue, empty-list prompt, MMX Min, the draw/text callbacks and the tail match in shape; the row loop differs in register homes: the game counts `lea eax,[shown+2]; cmp eax,2` and keeps the column index in EDI with the text-row pointer spilled and the callback pointer in EBX, ours keeps the column in ESI and the text pointer in EDI, so the per-column address chains shift; tried: per-column callback address vs row base with constant offsets, cell/text/callback bases at the game's 0x3B0/0xB40/0xDC0 with negative offsets, loop from r=2 to shown+2 (worse))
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
    for (int row = 0; row < shown; row++, first++) {
        for (int col = 0; col < 5; col++) {
            char field[0x20];
            char *cells = self + 0x3B0 + row * 0x190;           // five 0x50-byte cells, colour first
            unsigned short **texts = (unsigned short **)(self + 0xB40 + row * 0x14);
            void **cb = (void **)(self + 0xDC0 + row * 0x3C);   // five (draw, text) pairs, 12 bytes apart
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
            } else {
                char *icon = self + 0xBE0 + row * 0x20;        // car id (8 bytes) and a zero dword
                RawAt<int>(icon, 8) = 0;
                cb[8] = 0;
                cb[9] = 0;
                if (first >= 0 && first < RankQueryCount(g_netSession.m_lobby.m_rankQuery)) {
                    if (RankQueryGetField(g_netSession.m_lobby.m_rankQuery, 3, first, field, 0x20)) {
                        int id = atol(field);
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
    g_widgetMgr.m_w49D0.Func_ED6C0();
    CFeListPos *view = (CFeListPos *)(self + 0xEDC);
    view->count = shown;
    if (view->pos >= shown)
        view->pos--;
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

// FUNCTION: 0x000b2350 ?ShowResultPrompt@COnlineScreen3ABF9C@@ (NONMATCHING regalloc only: the game keeps g_textBank->strings in EAX across the join (ours EDX) and pushes the prompt id 2 after `mov ecx,0x550DA0; xor al,al`; p597: strings assigned in each arm + first-button read hoisted before the branch removed the reload and the hoist diff, 20 -> 14 diff rows; tried: FeSetPrompt inline, ternary-free arms, direct SetPromptTexts)
void COnlineScreen3ABF9C::ShowResultPrompt(int second)
{
    m_phase = 5;
    g_netSession.m_lobby.m_failed = false;
    g_netSession.m_lobby.m_busy = false;
    g_netSession.m_lobby.m_aborted = true;
    if (g_widgetMgr.m_w0E70.m_active)
        g_widgetMgr.m_w0E70.Func_CCC90();
    int first = g_promptButtons[2].first;
    const unsigned short *const *strings;
    const unsigned short *text;
    if (second == 0) {
        strings = g_textBank->strings;
        text = strings[0x4D9];
    } else {
        strings = g_textBank->strings;
        text = strings[0x4DA];
    }
    const unsigned short *button1 = 0;
    const unsigned short *button2 = 0;
    if (first <= 9)
        button1 = strings[g_buttonTextIds[first]];
    if (g_promptButtons[2].second <= 9)
        button2 = strings[g_buttonTextIds[g_promptButtons[2].second]];
    g_widgetMgr.m_w0E70.SetPromptTexts(2, text, button1, button2, 0, false);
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
    COnlineScreen3ABF9C *s = (COnlineScreen3ABF9C *)screen;
    char *self = (char *)screen;
    if (g_feCurrentScreen == &g_screenMgr.m_s0BFC) {
        g_feFade.Reset();
        g_feFlag_55927D = false;
    }
    g_feCurrentScreen = screen;
    g_feFlag_55927F = false;
    g_feScreenTimer = 0.0f;
    g_feScreenPhase = 2;
    unsigned short **slots = (unsigned short **)(self + 0xB10);
    for (char row = 0; row < 7; row++) {
        for (char col = 0; col < 5; col++) {
            unsigned short *text = g_feTextHeap;
            g_feTextHeap += 0x20;
            slots[row * 5 + col] = text;
        }
    }
    unsigned short *nameBuffer = g_feTextHeap;
    g_feTextHeap += 0x20;
    *(unsigned short **)(self + 0xC80) = nameBuffer;
    Utf8ToUnicode(g_netSession.m_lobby.m_userName, *(unsigned short **)(self + 0xB18), 0x20);
    self[0xF04] = (char)mode;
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
    s->Func_B1660();
    *(int *)(self + 0xEE8) = (int)vehicle;
    *(int *)(self + 0xEF0) = 0;
    *(int *)(self + 0xF00) = 1;
    *(int *)(self + 0xEEC) = (int)(vehicle >> 32);
    s->Func_B06F0();
    return true;
}

// FUNCTION: 0x000b06f0 ?Func_B06F0@COnlineScreen3ABF9C@@
// (the +0xD38 block is a [7][5] grid of 3-int cells indexed by the known col; lea edi,[row*15+0x35a])
// Opening step of the screen (this=EAX): closes whatever widgets are open, clears the per-phase
// text slots, builds the three-entry menu (the third only with buddies) and lays it out.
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
#define B06F0_ITEM(i) ((CMenuItem *)(self + 0xF0C))[i]
    B06F0_ITEM(0).text = g_textBank->strings[0x9D0];
    B06F0_ITEM(0).enabled = false;
    B06F0_ITEM(0).highlight = false;
    B06F0_ITEM(1).text = g_textBank->strings[0x9D1];
    B06F0_ITEM(1).enabled = false;
    B06F0_ITEM(1).highlight = false;
    CFeListPos *list;
    if (g_buddyClient.m_connected && BuddyApiRosterCount(g_buddyClient.m_ref) > 0) {
        B06F0_ITEM(2).text = g_textBank->strings[0x99];
        B06F0_ITEM(2).enabled = false;
        B06F0_ITEM(2).highlight = false;
        list = (CFeListPos *)(self + 0xF06);
        list->count = 3;
    } else {
        list = (CFeListPos *)(self + 0xF06);
        list->count = 2;
    }
    list->pos = 0;
    m_phase = 0;
    g_widgetMgr.m_w0AC4.Setup(84.0f, 240.0f, 30.0f, 40.0f, list, (CMenuItem *)(self + 0xF0C), false, g_fe_56F424, false);
#undef B06F0_ITEM
}

// FUNCTION: 0x000b08a0 ?Func_B08A0@COnlineScreen3ABF9C@@
// (the volatile read of +0xF00 reproduces the original's full dword load narrowed only at the store)
// Phase 0 -> 1: closes whatever widgets are open, lays out the text box and the scroll list, and
// shows the first prompt (this=EAX).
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

    float height = g_fe_56F474;
    CFeListPos *view = (CFeListPos *)((char *)this + 0xEDC);
    view->pos = 0;
    view->count = 5;
    CFeListPos *list = (CFeListPos *)((char *)this + 0xEE0);
    int total = *(volatile int *)((char *)this + 0xF00);
    list->count = total;
    list->pos = 0;
    g_widgetMgr.m_w6078.Init(&g_fe_405D48, list, &g_fe_405D40, height);
    m_phase = 1;

    const unsigned short *const *strings = g_textBank->strings;
    const unsigned short *text = strings[0x4D8];
    const unsigned short *button1 = 0;
    const unsigned short *button2 = 0;
    if (g_promptButtons[0].first <= 9)
        button1 = strings[g_buttonTextIds[g_promptButtons[0].first]];
    if (g_promptButtons[0].second <= 9)
        button2 = strings[g_buttonTextIds[g_promptButtons[0].second]];
    g_widgetMgr.m_w0E70.SetPromptTexts(0, text, button1, button2, 0xF, false);
}

// FUNCTION: 0x000b0ac0 ?Func_B0AC0@COnlineScreen3ABF9C@@QAEXXZ (NONMATCHING)
// NONMATCHING: same instruction sequence and call args; the game homes this in EBP (loaded from the stack
// at entry, before the status call) and ours in EDI (loaded after it), which shifts the names cursor and
// loop registers. Tried: board reread through this (as the game; removed the stack spill), names cursor
// as a walking pointer, a this=EBX loop-shaped Func_B1A70 stand-in (fixed EBX as zero register).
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
#define B0AC0_BOARD (*((char *)this + 0xF04))
        if (B0AC0_BOARD == 5 || B0AC0_BOARD == 6)
            index = FindTrackIndex(*(CgsID *)((char *)this + 0xEE8));
        else if (B0AC0_BOARD == 7 || B0AC0_BOARD == 8)
            index = FindVehicleIndex(*(CgsID *)((char *)this + 0xEE8));
        unsigned short page = *(unsigned short *)((char *)this + 0xF06);
        int result = 1;
        if (page == 0) {
            result = g_netSession.m_lobby.RequestRankTop(0, g_rankBoardIds[B0AC0_BOARD], index, -1);
        } else if (page == 1 || !g_buddyClient.m_connected) {
            result = g_netSession.m_lobby.RequestRankRange(1, g_rankBoardIds[B0AC0_BOARD], index, 0, -1);
        } else if (page == 2) {
            char names[100][16];
            const char *list[100];
            int count = 0;
            char *slot = &names[0][0];
            for (int i = 0; i < BuddyApiRosterCount(g_buddyClient.m_ref); i++) {
                char name[16];
                bool pending;
                g_buddyClient.GetBuddyName(i, name);
                g_buddyClient.IsPending(name, &pending);
                if (pending) {
                    strncpy(slot, name, 16);
                    list[count] = slot;
                    count++;
                    slot += 16;
                }
            }
            result = g_netSession.m_lobby.RequestRankUsers(2, g_rankBoardIds[B0AC0_BOARD], index, 0, list, count);
        }
#undef B0AC0_BOARD
        if (result != 1)
            m_phase = 3;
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

// FUNCTION: 0x000b0d20 ?Func_B0D20@COnlineScreen3ABF9C@@
// Phase 1 (waiting for the lobby): when the request has finished, asks for the player's own
// rank on the board of the current phase (phases 5/6 key it by track, 7/8 by vehicle) and moves
// on; a failed request shows the result prompt.
void COnlineScreen3ABF9C::Func_B0D20()
{
    CLobbyClient *lobby = &g_netSession.m_lobby;
    int index = 0;
    switch (lobby->GetRequestStatus()) {
    case 2: {
        char board = *((char *)this + 0xF04);
        if (board == 5 || board == 6)
            index = FindTrackIndex(*(CgsID *)((char *)this + 0xEE8));
        else if (board == 7 || board == 8)
            index = FindVehicleIndex(*(CgsID *)((char *)this + 0xEE8));
        if (g_netSession.m_lobby.RequestRankSelf(0, g_rankBoardIds[board], index) != 1)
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

// FUNCTION: 0x000b0e50 ?Func_B0E50@COnlineScreen3ABF9C@@ (NONMATCHING only the final list stores: the game loads w[ef8] first, adds w[ef0] and stores ee0 then ee2 (ax); ours loads ef0 first (add dx,[ef8]) and stores ee2 before ee0; tried: p608: pos store before `*total = rows` (3 operand rows left: game computes dx=[ef8]+[ef0] BEFORE loading rows and stores total before pos; pos in an int/short local was worse); pos/count store order swapped, short/unsigned short/int forms, rows local, reload of *total; esc84: `*first + *start` (operand order does not follow the source: still ef0 first), total store first (7 rows), inline SetRankRows(total, list, rows, pos) helper (store order right, operands still ef0 first, regs AX/ECX: 15 rows), pos = start; pos += first (14 rows); sv51: total-first with *start+*first / swapped / ushort casts / (short)start (all score 14), count = *total reload (worse), pos in a ushort local (worse), (short)start in the current order (12, no change); suspect: B1190 has the same tail (start+first+view->pos, total dword load between the adds), so both probably come from one shared inline list-refresh helper not yet found; best score 12)
// Phase 3 (waiting for the rank list): a failed request shows the result prompt; a finished one
// centres the view on the player's own rank (when on the first page), loads the rows and opens the
// list.
void COnlineScreen3ABF9C::Func_B0E50()
{
    char *self = (char *)this;
    CLobbyClient *lobby = &g_netSession.m_lobby;
    switch (lobby->GetRequestStatus()) {
    case 2: {
        CFeListPos *view = (CFeListPos *)(self + 0xEDC);
        CFeListPos *list = (CFeListPos *)(self + 0xEE0);
        int *first = (int *)(self + 0xEF0);
        int own = g_netSession.m_lobby.FindOwnRankEntry();
        if (*(unsigned short *)(self + 0xF06) == 0 && own != -1 &&
            RankQueryCount(g_netSession.m_lobby.m_rankQuery) > 5) {
            *first = own - 2;
            if (*first + 5 > RankQueryCount(g_netSession.m_lobby.m_rankQuery) &&
                RankQueryCount(g_netSession.m_lobby.m_rankQuery) > 5)
                *first = RankQueryCount(g_netSession.m_lobby.m_rankQuery) - 5;
            if (*first < 0)
                *first = 0;
            view->pos = own - *first - 2;
            view->count = 5;
        } else {
            *first = 0;
        }
        if (Func_B1EA0(this, *first)) {
            m_phase = 4;
            int *start = (int *)(self + 0xEF8);
            *start = RankQueryFunc_21AD80(g_netSession.m_lobby.m_rankQuery, 0, -0x5B);
            *(int *)(self + 0xEFC) = *start;
            int *total = (int *)(self + 0xF00);
            int rows = Max(*total, RankQueryCount(g_netSession.m_lobby.m_rankQuery) + *start);
            list->pos = *start + *first;
            *total = rows;
            list->count = rows;
            if (g_widgetMgr.m_w0E70.m_active)
                g_widgetMgr.m_w0E70.Func_CCC90();
        }
        break;
    }
    case 1: {
        m_phase = 5;
        g_netSession.m_lobby.m_failed = false;
        g_netSession.m_lobby.m_busy = false;
        g_netSession.m_lobby.m_aborted = true;
        if (g_widgetMgr.m_w0E70.m_active)
            g_widgetMgr.m_w0E70.Func_CCC90();
        const unsigned short *const *strings = g_textBank->strings;
        const unsigned short *text = strings[0x4D9];
        const unsigned short *button1 = 0;
        const unsigned short *button2 = 0;
        if (g_promptButtons[0].first <= 9)
            button1 = strings[g_buttonTextIds[g_promptButtons[0].first]];
        if (g_promptButtons[0].second <= 9)
            button2 = strings[g_buttonTextIds[g_promptButtons[0].second]];
        g_widgetMgr.m_w0E70.SetPromptTexts(2, text, button1, button2, 0, false);
        break;
    }
    }
}

// FUNCTION: 0x000b1080 ?Func_B1080@COnlineScreen3ABF9C@@QAEXXZ
// Phase 0: accept advances, back / the 0x10 button leaves with a sound, up/down move the selection
// (+0xF06 of the +0xF08 entries).
void COnlineScreen3ABF9C::Func_B1080()
{
    unsigned short *selected = (unsigned short *)((char *)this + 0xf06);
    unsigned short *count = (unsigned short *)((char *)this + 0xf08);
    if (g_race.input.MenuAccept(0)) {
        Func_B08A0();
        return;
    }
    if (g_race.input.MenuBack(0)) {
        g_fe_557A68 = 3;
    } else {
        if (g_race.input.MenuUp(0) && *selected != 0) {
            (*selected)--;
            return;
        }
        if (g_race.input.MenuDown(0) && (int)*selected + 1 < (int)*count) {
            (*selected)++;
            return;
        }
        if (!g_race.input.MenuPressed10(0))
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

// FUNCTION: 0x000b1190 ?Func_B1190@COnlineScreen3ABF9C@@ (NONMATCHING structure/branches/callee conventions match; the list-row store tails differ: the game re-reads view->pos from memory after the inlined Prev decrement (add dx,[edc]) and loads w[f00] as a dword between the adds, ours forwards the stored pos and loads a word; the Down branch keeps &view in EBX not ESI; tried: view pointer local vs macro, FeListPrev forceinline, total int/short, rows local before pos)
// Phase 4 (browsing the rank list): accept stores the highlighted entry and leaves, back returns
// to the start phase, the 0x10 button leaves with a sound, up/down/page keys move the view and
// refill the rows (Func_B1EA0) when it scrolls past the first or last row.
void COnlineScreen3ABF9C::Func_B1190()
{
    char *self = (char *)this;
    #define view ((CFeListPos *)(self + 0xEDC))
    CFeListPos *list = (CFeListPos *)(self + 0xEE0);
    int *first = (int *)(self + 0xEF0);
    short *start = (short *)(self + 0xEF8);
    #define total (*(int *)(self + 0xF00))
    if (g_race.input.MenuAccept(0)) {
        int entry = view->pos + *first;
        if (entry >= 0 && entry < RankQueryCount(g_netSession.m_lobby.m_rankQuery))
            RankQueryGetField(g_netSession.m_lobby.m_rankQuery, 1, entry, self + 4, 0x10);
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
    if (g_race.input.MenuBack(0)) {
        Func_B06F0();
        return;
    }
    if (g_race.input.MenuPressed10(0)) {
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
    if (g_race.input.MenuUp(0)) {
        if (FeListPrev(view)) {
            list->pos = *start + *first + view->pos;
            list->count = total;
            g_sfx.Func_141400();
            return;
        }
        if (*first <= 0)
            return;
        (*first)--;
        goto reload;
    }
    if (g_race.input.MenuDown(0)) {
        CFeListPos *v = view;
        if (v->Next()) {
            list->pos = *start + *first + v->pos;
            list->count = total;
            g_sfx.Func_141400();
            return;
        }
        int rows = RankQueryCount(g_netSession.m_lobby.m_rankQuery);
        unsigned short pos = v->pos;
        if (*first + pos < rows - 1) {
            ++*first;
            Func_B1EA0(this, *first);
            v->pos = pos;
            v->count = v->count;
            list->pos = *start + *first + pos;
            list->count = total;
            g_sfx.Func_141400();
        }
        return;
    }
    if (g_race.input.MenuPressed16(0)) {
        if (*first >= 5) {
            *first -= 5;
            Func_B1EA0(this, *first);
            list->pos = *start + view->pos + *first;
            list->count = total;
            g_sfx.Func_141400();
            return;
        }
        if (*first == 0)
            return;
        unsigned short count = view->count;
        *first = 0;
        view->pos = 0;
        view->count = count;
        goto reload;
    }
    if (g_race.input.MenuPressed17(0)) {
        if (view->pos + *first + 5 <= RankQueryCount(g_netSession.m_lobby.m_rankQuery) - 5) {
            *first += 5;
            goto reload;
        }
        if (view->pos + *first < RankQueryCount(g_netSession.m_lobby.m_rankQuery) - 1) {
            unsigned count = view->count;
            view->count = (unsigned short)count;
            view->pos = (unsigned short)(count - 1);
            goto reload;
        }
    }
    return;
reload:
    Func_B1EA0(this, *first);
    list->pos = *start + *first + view->pos;
    list->count = total;
    g_sfx.Func_141400();
}
#undef view
#undef total

// The settings table of the screen (0x7 rows of 5 cells), laid out from the member offsets of
// Func_B1660 (0xB1660): the cells at +0x20, their text pointers at +0xB10, the per-row records at
// +0xBA0, the column tables at +0xCA8 / +0xCFC and the draw records at +0xD38 (35 each, row * 5 + column).
struct SSettingsCell                    // 0x50 bytes
{
    char                   m_00[0x20];
    CVec4                  colour;      // +0x20
    CVec2                  pivot;       // +0x30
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

// FUNCTION: 0x000b1660 ?Func_B1660@COnlineScreen3ABF9C@@ (NONMATCHING frame, loop structure (rolled) and cell/draw record stores match in shape; the head differs: the game keeps zero in EDX/EDI (byte flag stores `mov [..],dl`, `mov [esp+0x10],edi`) and hoists -1/140/64/0/26 into XMM0-4 once, ours reloads constants per store and uses immediates; the store order of the column tables is a permutation; tried: int/char loop counters (int unrolls fully), do-while loops, pointer locals vs macros (locals spill this out of EAX), explicit flag stores)
// Builds the settings table: column widths and offsets, the colour / text / font of every cell (row 1
// holds the captions) and the draw callbacks of every cell record.
void COnlineScreen3ABF9C::Func_B1660()
{
    char *s = (char *)this;
#define cells ((SSettingsCell *)(s + 0x20))
#define texts ((const unsigned short **)(s + 0xB10))
#define rows ((SSettingsRow *)(s + 0xBA0))
#define colsA ((SSettingsColumn *)(s + 0xCA8))
#define colsB ((SSettingsColumn *)(s + 0xCFC))
#define draws ((SSettingsDraw *)(s + 0xD38))
    CVec2 invalid(-1.0f, -1.0f);
    CVec2 size(64.0f, 32.0f);
    CVec2 pivot(0.5f, 0.5f);

    colsB[1].y = 140.0f;
    colsB[0].x = 12.0f;
    colsB[2].x = 20.0f;
    colsB[0].y = 55.0f;
    colsB[2].y = 149.0f;
    colsB[1].x = 5.0f;
    colsB[3].x = 5.0f;
    colsB[4].x = 5.0f;
    colsB[3].y = 80.0f;
    *(int *)(s + 0xCA0) = (int)draws;
    *(int *)(s + 0xCA4) = *(int *)(s + 0xC80);
    colsA[1].x = 18.0f;
    *(SSettingsColumn **)(s + 0xC9C) = colsB;
    colsA[2].x = 2.0f;
    *(CVec2 *)(s + 0xC88) = invalid;
    colsB[4].y = 64.0f;
    colsA[0].y = 26.0f;
    colsA[0].x = 0.0f;
    colsA[1].y = colsA[2].y = colsA[3].y = colsA[4].y = colsA[5].y = colsA[6].y = 32.0f;
    colsA[3].x = colsA[4].x = colsA[5].x = colsA[6].x = 8.0f;
    *(int *)(s + 0xC90) = 7;
    *(int *)(s + 0xC94) = 5;
    *(SSettingsColumn **)(s + 0xC98) = colsA;
    colsB[0].flag = false;
    colsB[1].flag = false;
    colsB[2].flag = false;
    colsB[3].flag = false;
    colsB[4].flag = false;
    colsA[0].flag = false;
    colsA[1].flag = true;
    colsA[2].flag = false;
    colsA[3].flag = false;
    colsA[4].flag = false;
    colsA[5].flag = false;
    colsA[6].flag = false;

    int i = 0;
    do {
        rows[i].size = size;
        rows[i].pivot = pivot;
        int j = 0;
        do {
            int idx = i * 5 + j;
            SSettingsCell *cell = &cells[idx];
            if (i == 1) {
                cell->colour = g_feTextColour;
                cell->text = g_textBank->strings[g_settingsCaptionIds[j]];
            } else {
                cell->colour = g_feFade.colour;
                cell->text = texts[idx];
            }
            cell->textSize = 26.0f;
            cell->font = g_fontSmall;
            cell->m_4c = 0;
            if (j == 1)
                cell->pivot = CVec2(1.0f, 0.0f);
            else if (j == 4)
                cell->pivot = CVec2(0.5f, 0.0f);
            else
                cell->pivot = CVec2(0.0f, 0.0f);
            j++;
        } while (j < 5);
        i++;
    } while (i < 7);
    i = 0;
    do {
        int j = 0;
        do {
            int idx = i * 5 + j;
            SSettingsDraw *d = &draws[idx];
            if (i == 1) {
                d->draw = (void (*)())DrawFeCellFitB;
                d->drawText = (void (*)())FeDrawCellText;
                d->data = &cells[idx];
            } else if (j == 4) {
                d->draw = 0;
                d->drawText = 0;
                d->data = &rows[i];
            } else {
                d->draw = 0;
                d->drawText = 0;
                d->data = &cells[idx];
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

// FUNCTION: 0x000b15a0 ?PollBack@COnlineScreen3ABF9C@@ (NONMATCHING the game keeps `pop edi` at every exit (no shrink-wrap hoist above the first jne); we hoist it after the Poll test; tried: early return, nested if, if/else order, local result, phase-first, ternary channel)
void COnlineScreen3ABF9C::PollBack()
{
    if (!g_widgetMgr.m_w0E70.Poll(0, true)) {
        if (m_phase == 0) {
            g_fe_557A68 = 3;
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
        } else {
            Func_B06F0();
        }
    }
}
