// Front-end screen C_vt_003ABF1C (config/tu_split.csv tu 241, 0x8C920-0x8D630, g_screenMgr+0x2340;
// .CRT$XCU segment 230: headers H1 H2 H3 H5 H4 H6). Start (0x8C920) is not decompiled yet. (p13_fe)
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/widgetmgr.h"
#include "frontend/screenmgr.h"
#include "frontend/menudesc.h"
#include "core/textbank.h"
#include "core/conv.h"
#include "frontend/fecommon.h"
#include "audio/sfxplayer.h"
#include "game/raceobj.h"
#include "assets/events.h"
#include "assets/idlist.h"
#include "game/input.h"

extern float g_fe_572104[];             // 0x00572104 the scale per item type

// FUNCTION: 0x0008cdb0 (NONMATCHING the game's Slot0 has an `and esp,-8; push ecx` frame and non-tail calls; ours is frameless with a tail jmp. esc5 (R7b): with only two callees it cannot be a provider, and no toy realigns such a virtual; a `switch` with a deleted CVec2 local and an untrusted caller gives the right body and pads but no `and esp` (35 vs 45); tried: aligned locals in the callee stand-ins, aligned caller helpers, this-in-EDI stand-in shapes)
// Per-frame update: while the screen is in phase 5, runs the step for its sub-state.
void C_vt_003ABF1C::Slot0()
{
    if (g_feScreenPhase == 5) {
        int state = *(int *)((char *)this + 0x6c4);
        if (state == 0)
            Func_8CDF0();
        else if (state == 1)
            Func_8D020();
    }
}

// FUNCTION: 0x0008d590 (matches with SetItem's int-`on` overload; the driver's stand-in was the bool one)
// Sets the options menu up with this screen's items and switches the first item off.
void C_vt_003ABF1C::ShowMenu(unsigned short count)
{
    CONV_STACK(count);
    char *p = (char *)this;
    SMenuHeader *header = (SMenuHeader *)(p + 0x24);
    header->count = count;
    header->columns = 1;
    unsigned char style = (unsigned char)p[0x6b0];
    SMenuBody *body = (SMenuBody *)(p + 0x28);
    body->title = g_textBank->strings[699];
    body->items = p + 0x518;
    body->style = style;
    body->kind = 4;
    body->m_0e = 0;
    body->m_10 = 0;
    body->m_04 = 0;
    g_widgetMgr.m_w0B9C.Func_EF170(header, 240.0f, body);
    unsigned char type = g_widgetMgr.m_w0B9C.Items()[0].type;
    if (type != 0 && type != 6) {
        int on = *(int *)(p + 0x6bc);
        g_widgetMgr.m_w0B9C.SetItem(0, on, g_fe_572104[type]);
    }
}

// FUNCTION: 0x0008d330 ShowMenuThree (NONMATCHING same jle diamond as 0x8D490/0x79880: the game keeps `m_0e = style2 > 1 ? 0 : 1` as a branch (cmp hoisted after the style load, dl=4 shared, EBP as a third callee-saved temp, hence the entry `push ecx` pad and the title/style stores in other registers) where ours if-converts to setle; tried: if/else both polarities, set-0-then-1, bool local, ternary)
// The three-column variant of ShowMenuTwo: a third body (+0x50, kind 5) over the items at +0xc8.
void C_vt_003ABF1C::ShowMenuThree(unsigned short count)
{
    CONV_STACK(count);
    char *p = (char *)this;
    SMenuHeader *header = (SMenuHeader *)(p + 0x24);
    header->count = count;
    header->columns = 3;
    SMenuBody *body = (SMenuBody *)(p + 0x28);
    body->title = g_textBank->strings[685];
    body->style = (unsigned char)p[0xec];
    body->kind = 4;
    body->m_0e = 0;
    body->m_10 = 0;
    body->m_04 = 0;
    body->items = p + 0xdc;
    SMenuBody *body2 = (SMenuBody *)(p + 0x3c);
    body2->title = g_textBank->strings[698];
    int style2 = *(int *)(p + 0x1e0);
    body2->m_04 = 0;
    body2->m_10 = 0;
    body2->kind = 4;
    body2->style = (unsigned char)style2;
    body2->items = p + 0x190;
    if (style2 > 1)
        body2->m_0e = 0;
    else
        body2->m_0e = 1;
    SMenuBody *body3 = (SMenuBody *)(p + 0x50);
    body3->title = g_textBank->strings[691];
    body3->items = p + 0xc8;
    body3->style = (unsigned char)(p[0xca] - p[0xc8]);
    body3->kind = 5;
    body3->m_0e = 0;
    body3->m_10 = 0;
    body3->m_04 = 0;
    g_widgetMgr.m_w0B9C.Func_EF170(header, 240.0f, body);
    unsigned char type = g_widgetMgr.m_w0B9C.Items()[0].type;
    if (type != 0 && type != 6) {
        int on = *(int *)(p + 0x6b4);
        g_widgetMgr.m_w0B9C.SetItem(0, on, g_fe_572104[type]);
    }
    type = g_widgetMgr.m_w0B9C.Items()[1].type;
    if (type != 0 && type != 6) {
        int on = *(int *)(p + 0x6b8);
        g_widgetMgr.m_w0B9C.SetItem(1, on, g_fe_572104[type]);
    }
    type = g_widgetMgr.m_w0B9C.Items()[2].type;
    if (type != 0 && type != 6) {
        int on = *(int *)(p + 0x6c0);
        g_widgetMgr.m_w0B9C.SetItem(2, on, g_fe_572104[type]);
    }
}

// FUNCTION: 0x0008d490 ?ShowMenuTwo@C_vt_003ABF1C@@ (NONMATCHING the game keeps `if (style2 > 1) m_0e = 0; else m_0e = 1` as a jle diamond with the cmp hoisted next to the load (title/style stores in different registers: ebx pushed after, esi title), ours if-converts to setle; tried: if/else, set-1-then-0, early diamond, cast, unsigned style)
// The two-column variant of ShowMenu: a second body (+0x3C) with its own items (+0x190) and style (+0x1E0).
void C_vt_003ABF1C::ShowMenuTwo(unsigned short count)
{
    CONV_STACK(count);
    char *p = (char *)this;
    SMenuHeader *header = (SMenuHeader *)(p + 0x24);
    header->count = count;
    header->columns = 2;
    SMenuBody *body = (SMenuBody *)(p + 0x28);
    body->title = g_textBank->strings[685];
    body->style = (unsigned char)p[0xec];
    body->kind = 4;
    body->m_0e = 0;
    body->m_10 = 0;
    body->m_04 = 0;
    body->items = p + 0xdc;
    SMenuBody *body2 = (SMenuBody *)(p + 0x3c);
    body2->title = g_textBank->strings[698];
    int style2 = *(int *)(p + 0x1e0);
    body2->m_04 = 0;
    body2->m_10 = 0;
    body2->kind = 4;
    body2->style = (unsigned char)style2;
    body2->items = p + 0x190;
    if (style2 > 1)
        body2->m_0e = 0;
    else
        body2->m_0e = 1;
    g_widgetMgr.m_w0B9C.Func_EF170(header, 240.0f, body);
    unsigned char type = g_widgetMgr.m_w0B9C.Items()[0].type;
    if (type != 0 && type != 6) {
        int on = *(int *)(p + 0x6b4);
        g_widgetMgr.m_w0B9C.SetItem(0, on, g_fe_572104[type]);
    }
    type = g_widgetMgr.m_w0B9C.Items()[1].type;
    if (type != 0 && type != 6) {
        int on = *(int *)(p + 0x6b8);
        g_widgetMgr.m_w0B9C.SetItem(1, on, g_fe_572104[type]);
    }
}

extern bool g_trackOpen[];              // 0x0044D0CC per track
extern const int g_optionTextIds[];     // 0x0039ED70 (.rdata: 36 text ids)
CgsID PickRandomTrackB();               // 0x9AC40 (C_vt_003ABECC)
CgsID __stdcall PickRandomTrackInRegion(int region);    // 0x9ADB0

static const int kStateMode0[3]  = { 0, 1, 3 };         // 0x392808
static const int kStateMode1[2]  = { 0, 1 };            // 0x392814
static const int kStateMode2[2]  = { 0, 1 };            // 0x39281C
static const int kStateMode3[1]  = { 2 };               // 0x392824

// FUNCTION: 0x0008d020 ?Func_8D020@C_vt_003ABF1C@@
// Left/right on the selected row of the event-setup screen (this on the stack, ret 4): changes the
// row's value (wrapping), refreshes its item and, for the track row, rebuilds the track list
// (0x79590 is the same step on the other event screen).
void C_vt_003ABF1C::Func_8D020()
{
    CONV_STACK_THIS();
    char *p = (char *)this;
    int mode = *(int *)(p + 0x20);
    int *cur;
    int hi;
    int lo;
    int variant;
    switch (mode) {
    default:
        variant = kStateMode0[*(unsigned short *)(p + 0x24)];
        break;
    case 3:
        variant = kStateMode3[*(unsigned short *)(p + 0x24)];
        break;
    case 2:
        variant = kStateMode2[*(unsigned short *)(p + 0x24)];
        break;
    case 1:
        variant = kStateMode1[*(unsigned short *)(p + 0x24)];
        break;
    }

    switch (variant) {
    default:
        hi = *(int *)(p + 0xEC);
        cur = (int *)(p + 0x6B4);
        lo = 0;
        break;
    case 3:
        cur = (int *)(p + 0x6C0);
        lo = *(unsigned short *)(p + 0xC8);
        hi = *(unsigned short *)(p + 0xCA) + 1;
        break;
    case 2:
        hi = *(int *)(p + 0x6B0);
        cur = (int *)(p + 0x6BC);
        lo = 0;
        break;
    case 1:
        hi = *(int *)(p + 0x1E0);
        cur = (int *)(p + 0x6B8);
        lo = 0;
        break;
    }

    int old = *cur;
    CPad *pads[kNumPads];
    g_race.input.GetPads(pads, 0);
    bool left = false;
    for (char i = 0; i < kNumPads; i++) {
        if (pads[i] && pads[i]->menu.rep[kMenuLeft].pressed) {
            left = true;
            break;
        }
    }
    if (left) {
        if (--*cur < lo)
            *cur = hi - 1;
    } else if (g_race.input.MenuRight(0)) {
        if (++*cur >= hi)
            *cur = lo;
    }
    if (*cur == old)
        return;

    int row = *(unsigned short *)(p + 0x24);
    unsigned char type = g_widgetMgr.m_w0B9C.Items()[row].type;
    if (type != 0 && type != 6)
        g_widgetMgr.m_w0B9C.SetItem(row, *cur, g_fe_572104[type]);
    if (!g_sfx.m_verticalStarted) {      // CSfxPlayer::Func_141400 inlined
        g_sfx.m_verticalStarted = true;
        if (g_sfx.m_enabled)
            g_sfx.Play(g_sfx.m_channelA, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, true, 0.0f);
        else
            g_sfx.Play(g_sfx.m_channelB, 0xC87DF1D0C73E0000ui64, 0.6f, 1.0f, false, 0.0f);
    }
    if (variant != 0)
        return;

    if (*(int *)(p + 0x6B4) == 0) {
        *(CgsID *)(p + 0xF0) = PickRandomTrackB();
        *(int *)(p + 0x1E0) = 1;
    } else {
        int region = *(int *)(p + 0xCC + *(int *)(p + 0x6B4) * 4);
        *(CgsID *)(p + 0xF0) = PickRandomTrackInRegion(region);
        *(int *)(p + 0x1E0) = 1;
        for (int i = 0; i < g_trackList.count; i++) {
            CgsID id = g_trackList.ids[i];
            if (g_trackList.Find(id) < 0)
                continue;
            int t = FindTrackIndex(id);
            if (t != -1 && !g_trackOpen[t])
                continue;
            if (g_trackList.GetRegion(id) != region)
                continue;
            *(CgsID *)(p + 0xF0 + *(int *)(p + 0x1E0) * 8) = id;
            int index = FindTrackIndex(id);
            *(int *)(p + 0x190 + *(int *)(p + 0x1E0) * 4) = index > -1 ? g_optionTextIds[index] : 0x4E9;
            (*(int *)(p + 0x1E0))++;
        }
    }
    *(int *)(p + 0x6B8) = 0;
    mode = *(int *)(p + 0x20);
    if (mode >= 0 && mode <= 2) {
        g_widgetMgr.m_w0B9C.SetItemEnabled(*(int *)(p + 0x1E0) > 1, 1);
        type = g_widgetMgr.m_w0B9C.Items()[1].type;
        if (type != 0 && type != 6)
            g_widgetMgr.m_w0B9C.SetItem(1, *(int *)(p + 0x6B8), g_fe_572104[type]);
    }
}

// FUNCTION: 0x0008cdf0 ?Func_8CDF0@C_vt_003ABF1C@@
// Phase-5 step in state 0: accept starts the selected event (mode 3 looks its track up from the
// event table at +0x1E8, otherwise the entry at +0xF0), back leaves with the back cue, up/down
// move the selection (+0x24 of the +0x26 entries) with the move cue, left/right enter state 1.
void C_vt_003ABF1C::Func_8CDF0()
{
    char *p = (char *)this;
    unsigned short *selected = (unsigned short *)(p + 0x24);
    unsigned short *count = (unsigned short *)(p + 0x26);
    if (g_race.input.MenuAccept(0)) {
        if (*(int *)(p + 0x20) == 3) {
            int index = *(int *)(p + 0x6bc);
            *(CgsID *)(p + 0x10) = *(CgsID *)(p + 0x1e8 + index * 8);
            *(CgsID *)(p + 0x8) = GetEventTrack(*(CgsID *)(p + 0x10));
            *(int *)(p + 0x18) = 0;
        } else {
            int index = *(int *)(p + 0x6b8);
            *(CgsID *)(p + 0x8) = *(CgsID *)(p + 0xf0 + index * 8);
            *(int *)(p + 0x10) = 0;
            *(int *)(p + 0x14) = 0;
            *(int *)(p + 0x18) = *(int *)(p + 0x6c0);
        }
        g_fe_557A6C = g_race.input.m_b38;
        g_fe_557A68 = 0;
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
        return;
    }
    if (g_race.input.MenuUp(0) && *selected != 0) {
        (*selected)--;
        g_sfx.Func_141400();
        return;
    }
    if (g_race.input.MenuDown(0) && (int)*selected + 1 < (int)*count) {
        (*selected)++;
        g_sfx.Func_141400();
        return;
    }
    if (g_race.input.MenuLeft(0) || g_race.input.MenuRight(0))
        Func_8D020();
}
