// Front-end screens C_vt_003ABE5C, C_vt_003ABF54 and C_vt_003AC09C (config/tu_split.csv tu 216,
// 0x7E660-0x80290, .CRT$XCU segment 200..207: headers H1 H2 H3 H5 H4 H6). The TU also holds the
// folded Slot1 of C_vt_003AC0E8 (0x7F9C0), whose own methods are at 0x70BF0.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/fescreen.h"
#include "game/savegame.h"
#include "frontend/widgetmgr.h"
#include "core/textbank.h"
#include "cg1/wstring.h"
#include "cg1/unicode.h"
#include "audio/sfxplayer.h"
#include "frontend/online/screens_C_vt_003ABF04.h"
#include "frontend/online/screens_C_vt_003ABF34.h"
#include <stdio.h>

// The screen objects touched below (two state words after the vtable).
struct SScreenState
{
    void *vtbl;
    int   state;                        // +0x04
    int   sub;                          // +0x08
};

// The name typed on the on-screen keyboard (0x553F44, owned by widgetmgr.cpp).
extern const unsigned short *g_fe_553F44;

// The save-flow object at 0x55AB74 (0x7FFE0's this).
struct SNameEntryFlow
{
    void   *vtbl;
    bool    m_04;                       // +0x04
    char    pad05[3];
    int     sub;                        // +0x08
    int     slot;                       // +0x0C
    unsigned short *text;               // +0x10 (g_feTextHeap block, 0x100 characters)
    unsigned short *rows[3];            // +0x14 (blocks of 0x12 characters)
    int     m_20;                       // +0x20 the previous g_options+0x3F
    float   m_24;                       // +0x24
};

// 0x7F040 (this=ESI): opens the name-entry screen (keyboard and message box widgets).
bool OpenNameEntry(SNameEntryFlow *s);

// 0x7FFE0 (this=ESI): the typed name is confirmed; stores it and starts saving.
void ConfirmNameEntry(SNameEntryFlow *s);

// 0x80270: hides the hint widget again (tail jump to its Release).
void HideHintWidget();

// A UTF-16 argument for WStrFormat: a short inline buffer and an optional string that replaces it.
struct SNumberArg
{
    UTF16        buf[30];
    const UTF16 *text;
};

// FUNCTION: 0x0007f9c0
// Slot 1 of C_vt_003AC0E8 (vtable 0x3AC0E8): just resets the save flows (a tail jump).
void C_vt_003AC0E8::Slot1()
{
    ResetSaveFlows();
}

// FUNCTION: 0x0007e960
// Opens the screen with the message box widget and the title text.
bool C_vt_003ABE5C::Activate()
{
    SetCurrentScreen(this);
    g_widgetMgr.m_w68F0.Func_D0890(false, 5, 0, 0, 0);
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x1B0]);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x105, 0, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    return true;
}

// FUNCTION: 0x0007e8a0
// Replaces the message box with prompt 6 (style on) and puts the hint widget back to 0x105.
void ShowPrompt6On()
{
    if (g_widgetMgr.m_w68F0.m_active)
        g_widgetMgr.m_w68F0.Release();
    g_widgetMgr.m_w68F0.Func_D0890(true, 6, 0, 0, 0);
    if (g_widgetMgr.m_w0D80.m_active)
        g_widgetMgr.m_w0D80.Release();
    g_widgetMgr.m_w0D80.Func_D4700(0x105, 0, 3);
}

// FUNCTION: 0x0007e900
// Formats *value as "%u" through a UTF-16 argument slot into dst with the format `fmt`.
void FormatUnsigned(const unsigned *value, UTF16 *dst, const UTF16 *fmt)
{
    char text[32];
    SNumberArg arg;
    arg.text = 0;
    sprintf(text, "%u", *value);
    Utf8ToUnicode(text, arg.buf, 30);
    WStrFormat(dst, fmt, arg.text ? arg.text : arg.buf, 0, 0, 0);
}

// FUNCTION: 0x0007ee90
// Stores the typed name (when there is one) in the profile, hides the keyboard and leaves the screen.
void C_vt_003AC09C::Func_7EE90()
{
    unsigned length = 0;
    while (g_fe_553F44[length] != 0)
        length++;
    if (length == 0)
        return;
    WStrNCpy(g_profile->name, g_fe_553F44, 9);
    PlayFeStartSound();
    g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
    g_fe_557A68 = 3;
    g_feScreenPhase = 3;
    g_feFlag_55927F = false;
    g_feScreenTimer = g_fe_557838;
    PlayFeStartSound();
}

// FUNCTION: 0x0007ef80
// Backs out of the name entry: the back cue, the keyboard hidden, the screen left.
void C_vt_003AC09C::Func_7EF80()
{
    PlayFeBackSound();
    g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
    g_fe_557A68 = 3;
    g_feScreenPhase = 3;
    g_feFlag_55927F = false;
    g_feScreenTimer = g_fe_557838;
    PlayFeStartSound();
}

// FUNCTION: 0x0007ffe0 (NONMATCHING only the callee-saved EBX push: the game pushes ebx at entry, we shrink-wrap it after the strlen loop; tried: early returns, nested ifs, WStrLen with a typed local)
void ConfirmNameEntry(SNameEntryFlow *s)
{
    if (s->sub == 0xE) {
        unsigned length = 0;
        while (g_fe_553F44[length] != 0)
            length++;
        if (length != 0) {
            if (g_fe_553F44)
                WStrNCpy(g_profile->name, g_fe_553F44, 9);
            s->sub = 5;
            s->m_24 = 0.0f;
            if (s->m_04) {
                s->m_20 = (signed char)g_options.pad3F;
                g_options.pad3F = 1;
            }
            g_saveJob.StartSlot(s->slot, g_profile->name, 0);
            g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
            if (g_widgetMgr.m_w68F0.m_active)
                g_widgetMgr.m_w68F0.Release();
            g_widgetMgr.m_w68F0.Func_D0890(false, 0, g_textBank->strings[0x8C0], 0, 0);
            HideHintWidget();
            g_sfx.Func_141440();
        }
    }
}

// FUNCTION: 0x000800c0
// When the sub-state reaches 0xE: back to 0, shows the title box and starts the load, plays the
// "back" cue once and hides the widget at g_widgetMgr+0xF40.
void ScreenFinishLoadStep(SScreenState *s)
{
    if (s->sub != 0xE)
        return;
    s->sub = 0;
    if (g_widgetMgr.m_w68F0.m_active)
        g_widgetMgr.m_w68F0.Release();
    g_widgetMgr.m_w68F0.Func_D0890(false, 0, g_textBank->strings[0x8C1], 0, 0);
    HideHintWidget();
    StartLoad();
    if (!g_sfx.m_backStarted) {
        g_sfx.m_backStarted = true;
        if (g_sfx.m_enabled)
            g_sfx.Play(g_sfx.m_channelA, 0x53706B33CF000000ui64, 0.2f, 1.0f, true, 0.0f);
        else
            g_sfx.Play(g_sfx.m_channelB, 0x53706B33CF000000ui64, 0.2f, 1.0f, false, 0.0f);
    }
    g_widgetMgr.m_w0F40.Func_CDDD0(false, 0);
}

// FUNCTION: 0x00080170
// Same as 0x7E8A0 with the style off.
void ShowPrompt6Off()
{
    if (g_widgetMgr.m_w68F0.m_active)
        g_widgetMgr.m_w68F0.Release();
    g_widgetMgr.m_w68F0.Func_D0890(false, 6, 0, 0, 0);
    if (g_widgetMgr.m_w0D80.m_active)
        g_widgetMgr.m_w0D80.Release();
    g_widgetMgr.m_w0D80.Func_D4700(0x105, 0, 3);
}

// FUNCTION: 0x000801d0
// Shows the hint widget's text for `kind` (0..4) after releasing it.
void ShowHintForKind(int kind)
{
    if (g_widgetMgr.m_w0D80.m_active)
        g_widgetMgr.m_w0D80.Release();
    switch (kind) {
    case 1:
        g_widgetMgr.m_w0D80.Func_D4700(0x108, 0, 3);
        break;
    case 2:
        g_widgetMgr.m_w0D80.Func_D4700(0x10, 0, 3);
        break;
    case 4:
        g_widgetMgr.m_w0D80.Func_D4700(0x105, 0, 3);
        break;
    case 0:
    case 3:
        g_widgetMgr.m_w0D80.Func_D4700(0x109, 0, 3);
        break;
    }
}

// FUNCTION: 0x0007eb60
// Opens the name-entry screen: the title text, the keyboard widget with the profile name, the hint.
bool C_vt_003AC09C::Show()
{
    SetCurrentScreen(this);
    g_widgetMgr.m_w0000.Open(1);
    g_widgetMgr.m_w0A7C.Refresh();
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x194]);
    g_widgetMgr.m_w0F40.Func_CD7F0();
    g_widgetMgr.m_w0F40.Func_CDDD0(true, 0);
    g_widgetMgr.m_w0F40.m_3208 = 0x27E;
    g_widgetMgr.m_w0F40.Func_CED80B(g_widgetMgr.m_w0F40.m_19 ^ g_widgetMgr.m_w0F40.m_18,
                                    g_widgetMgr.m_w0F40.m_1A, g_widgetMgr.m_w0F40.m_1B);
    g_widgetMgr.m_w0F40.SetText(g_profile->name, true);
    g_widgetMgr.m_w0F40.Raw<int>(0x320C) = 9;
    if (g_widgetMgr.m_w0D80.m_active)
        g_widgetMgr.m_w0D80.Release();
    g_widgetMgr.m_w0D80.Func_D4700(0x105, 0, 0xF);
    return true;
}

// FUNCTION: 0x0007ea20
// Per-frame: polls the message box; a choice other than 0xC/0xD leaves the screen with that choice,
// 0xC leaves it with the back cue.
void C_vt_003ABE5C::Slot0()
{
    if (g_feScreenPhase == 5) {
        int r = g_widgetMgr.m_w68F0.Func_D1660(0, 1);
        switch (r) {
        default:
            m_selection = r;
            g_fe_557A6C = g_onlinePlayers[4].m_pad00[0];
            g_fe_557A68 = 0;
            g_feFlag_55927F = false;
            g_feScreenTimer = g_fe_557838;
            g_feScreenPhase = 3;
            PlayFeStartSound();
            break;
        case 0xC:
            g_fe_557A68 = 3;
            g_feFlag_55927F = false;
            g_feScreenTimer = g_fe_557838;
            g_feScreenPhase = 4;
            PlayFeBackSound();
            break;
        case 0xD:
            break;
        }
    }
}

// FUNCTION: 0x0007f040
bool OpenNameEntry(SNameEntryFlow *s)
{
    SetCurrentScreen(s);
    g_widgetMgr.m_w0000.Open(1);
    g_widgetMgr.m_w0A7C.Refresh();
    unsigned short *text = g_feTextHeap;
    g_feTextHeap += 0x100;
    s->text = text;
    unsigned short **row = s->rows;
    int n = 3;
    do {
        unsigned short *r = g_feTextHeap;
        g_feTextHeap += 0x12;
        *row++ = r;
    } while (--n);
    if (s->m_04)
        g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x195]);
    else
        g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x193]);
    s->m_24 = 0.0f;
    if (s->m_04) {
        s->sub = 0xF;
        if (g_widgetMgr.m_w68F0.m_active)
            g_widgetMgr.m_w68F0.Release();
        g_widgetMgr.m_w68F0.Func_D0890(false, 1, g_textBank->strings[0xC00], 1, 0);
        if (g_widgetMgr.m_w0D80.m_active)
            g_widgetMgr.m_w0D80.Release();
        g_widgetMgr.m_w0D80.Func_D4700(0x109, 0, 3);
        g_widgetMgr.m_w0F40.Func_CD7F0();
        return true;
    }
    s->sub = 0;
    if (g_widgetMgr.m_w68F0.m_active)
        g_widgetMgr.m_w68F0.Release();
    g_widgetMgr.m_w68F0.Func_D0890(false, 0, g_textBank->strings[0x8C1], 0, 0);
    if (g_widgetMgr.m_w0D80.m_active)
        g_widgetMgr.m_w0D80.Release();
    StartLoad();
    g_widgetMgr.m_w0F40.Func_CD7F0();
    return true;
}
