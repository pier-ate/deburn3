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
#include "frontend/online/screens_C_vt_003ABF04.h"     // g_feTextHeap
#include <stdlib.h>
#include "core/conv.h"
#include "core/maths.h"                 // Max
#include <string.h>

extern float g_fe_56F424;               // 0x0056F424 menu width
extern float g_fe_56F484, g_fe_56F42C, g_fe_56F41C, g_fe_56F404, g_fe_56F474;   // 0x0056F484 ... text box / scroll list tuning
extern void *g_fe_554954;               // 0x00554954 a heap block of the widget at 0x554940
extern CVec2 g_fe_405D40, g_fe_405D48;  // 0x00405D40 / 0x00405D48 scroll list anchor / pivot
extern int g_rankBoardIds[];            // 0x003EB0A8 (.data: leaderboard column per phase 0..8)

// FUNCTION: 0x000b23f0 (NONMATCHING prologue, strcmp, atol call and all callee conventions match; the game moves the atol result into EDX right away (value lives in EDX through the switch; ecx/eax set up per case), ours keeps it in EAX and shuffles per case; tried: query not cached, magnitude/pointer locals in the int case, stand-in conventions (FormatMoney value=EDX))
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

// FUNCTION: 0x000b2350 ?ShowResultPrompt@COnlineScreen3ABF9C@@ (NONMATCHING: annotated as matching but the harness differs (drift check 2026-10-04; never matched at its last edit, tools/driftbisect.py))
void COnlineScreen3ABF9C::ShowResultPrompt(int second)
{
    m_phase = 5;
    g_netSession.m_lobby.m_failed = false;
    g_netSession.m_lobby.m_busy = false;
    g_netSession.m_lobby.m_aborted = true;
    if (g_widgetMgr.m_w0E70.m_active)
        g_widgetMgr.m_w0E70.Func_CCC90();
    const unsigned short *text;
    if (second == 0)
        text = g_textBank->strings[0x4D9];
    else
        text = g_textBank->strings[0x4DA];
    FeSetPrompt(2, text, 0, false);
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
    g_widgetMgr.m_w0D80.Func_D4700(0x145, 0, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    s->Func_B1660();
    *(int *)(self + 0xEE8) = (int)vehicle;
    *(int *)(self + 0xEF0) = 0;
    *(int *)(self + 0xF00) = 1;
    *(int *)(self + 0xEEC) = (int)(vehicle >> 32);
    s->Func_B06F0();
    return true;
}

// FUNCTION: 0x000b06f0 ?Func_B06F0@COnlineScreen3ABF9C@@ (NONMATCHING slot-clearing loop: the game keeps row in ECX with eax scratch and addresses the tables as lea eax,[col+row*4]; add eax,row / lea edi,[row*15+0x35a]; ours keeps row in EAX and uses imul row*0x3c, which rotates the later text-bank register chain; everything after the loop is otherwise identical; tried: for/do-while, unsigned counters, pointer-walk, int-index forms)
// Opening step of the screen (this=EAX): closes whatever widgets are open, clears the per-phase
// text slots, builds the three-entry menu (the third only with buddies) and lays it out.
void COnlineScreen3ABF9C::Func_B06F0()
{
    if (g_fe_55490A)
        g_widgetMgr.m_w49D0.Func_ED140();
    if (g_widgetMgr.m_w6078.m_active)
        g_widgetMgr.m_w6078.Release();
    if (g_widgetMgr.m_w0E70.m_active)
        g_widgetMgr.m_w0E70.Func_CCC90();
    if (g_fe_55494A) {
        g_fe_55494A = false;
        if (g_fe_554954) {
            g_feTexDict.Free(g_fe_554954, g_fe_554948);
            g_fe_554954 = 0;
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
                ((int *)self)[0x35A + row * 15] = 0;
                ((int *)self)[0x35B + row * 15] = 0;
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
    if (g_fe_55490A)
        g_widgetMgr.m_w49D0.Func_ED140();
    if (g_widgetMgr.m_w6078.m_active)
        g_widgetMgr.m_w6078.Release();
    if (g_widgetMgr.m_w0E70.m_active)
        g_widgetMgr.m_w0E70.Func_CCC90();
    if (g_fe_55494A) {
        g_fe_55494A = false;
        if (g_fe_554954) {
            g_feTexDict.Free(g_fe_554954, g_fe_554948);
            g_fe_554954 = 0;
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
    g_widgetMgr.m_w6078.Init(list, &g_fe_405D48, &g_fe_405D40, height);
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

// FUNCTION: 0x000b0e50 ?Func_B0E50@COnlineScreen3ABF9C@@ (NONMATCHING only the final list stores: the game loads w[ef8] first, adds w[ef0] and stores ee0 then ee2 (ax); ours loads ef0 first (add dx,[ef8]) and stores ee2 before ee0; tried: pos/count store order swapped, short/unsigned short/int forms, rows local, reload of *total)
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
            *total = rows;
            list->pos = *start + *first;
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
