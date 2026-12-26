// C_vt_003ABE5C: the game's source file of row 217 of config/xcu/header_profiles.csv. Part of screens_019.cpp until q2x (tools/filesplit.py; the evidence is in
// config/xcu/row_functions.csv).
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
#include "core/consts/oldnames.h"

// The file's own constants, in the game's order: the tables and texts further down, or none (row 217 of config/xcu/header_profiles.csv).

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants217(float r) { return r * krPopupWidth; }
#include "core/inobject.h"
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
#include "score/scoremessage.h"
#include "gamemodes/savestate.h"
#include "game/locks.h"
#include "game/raceobj.h"
#include "game/input.h"
#include "frontend/loadscreen.h"                // FeStartScreenForward (0x63A80)
#include "frontend/online/screens_C_vt_003ABE34.h"      // FeStartScreenBack (0x63B00)
#include "audio/soundmgr.h"

// The screen objects touched below (two state words after the vtable).
struct SScreenState
{
    void *vtbl;
    int   state;                        // +0x04
    int   sub;                          // +0x08
};

// A UTF-16 argument for WStrFormat: a short inline buffer and an optional string that replaces it.
struct SNumberArg
{
    UTF16        buf[30];
    const UTF16 *text;
};

void ShowPrompt6On();                                                       // 0x7E900, below (q2x: address order)
void FormatUnsigned(const unsigned *value, UTF16 *dst, const UTF16 *fmt);   // 0x7E960

// FUNCTION: 0x0007e660
// (state 2: keys 0x30/0x32 are two full case bodies the compiler tail-merges; one shared body schedules the call set-up differently)
// Key handling of the save-delete prompt flow (s = the object at 0x55AB68, s->sub = its message
// buffer): each state shows its message box and hint, and advances to the next state.
void SaveMenuKey(SScreenState *s, int key)
{
    switch (s->state) {
    case 1:
        switch (key) {
        case 0x2E:
            ShowPrompt6On();
            s->state = 4;
            return;
        case 0x2F:
            ShowPrompt6On();
            s->state = 4;
            return;
        case 0x32:
            ShowPrompt6On();
            s->state = 4;
            return;
        case 0x37:
            ShowPrompt6On();
            s->state = 4;
            return;
        case 0x38:
            ShowPrompt6On();
            s->state = 4;
            return;
        case 0x39:
            ShowPrompt6On();
            s->state = 4;
            return;
        case 0x3A:
            if (g_widgetMgr.m_w68F0.m_active)
                g_widgetMgr.m_w68F0.Release();
            g_widgetMgr.m_w68F0.Func_D0890(false, 3, g_textBank->strings[0x88], 1, 0);
            if (g_widgetMgr.m_w0D80.m_active)
                g_widgetMgr.m_w0D80.Release();
            g_widgetMgr.m_w0D80.Func_D4700(0x109, 3);
            s->state = 8;
            return;
        case 0x36:
            if (g_saveDevice.m_error != 1) {
                if (g_widgetMgr.m_w68F0.m_active)
                    g_widgetMgr.m_w68F0.Release();
                g_widgetMgr.m_w68F0.Func_D0890(false, 3, g_textBank->strings[0x87], 1, 0);
                if (g_widgetMgr.m_w0D80.m_active)
                    g_widgetMgr.m_w0D80.Release();
                g_widgetMgr.m_w0D80.Func_D4700(0x109, 3);
                s->state = 8;
                return;
            }
            if (g_widgetMgr.m_w68F0.m_active)
                g_widgetMgr.m_w68F0.Release();
            {
                unsigned bytes = g_saveJob.m_bytes;
                FormatUnsigned(&bytes, (UTF16 *)s->sub, g_textBank->strings[0x84]);
            }
            g_widgetMgr.m_w68F0.Func_D0890(false, 2, (const UTF16 *)s->sub, 0, 0);
            if (g_widgetMgr.m_w0D80.m_active)
                g_widgetMgr.m_w0D80.Release();
            g_widgetMgr.m_w0D80.Func_D4700(0x11, 3);
            s->state = 2;
            return;
        case 0x33:
            if (g_widgetMgr.m_w68F0.m_active)
                g_widgetMgr.m_w68F0.Release();
            s->state = 8;
            return;
        case 0x31:
            if (g_widgetMgr.m_w68F0.m_active)
                g_widgetMgr.m_w68F0.Release();
            {
                unsigned bytes = g_saveJob.m_bytes;
                FormatUnsigned(&bytes, (UTF16 *)s->sub, g_textBank->strings[0x84]);
            }
            g_widgetMgr.m_w68F0.Func_D0890(false, 2, (const UTF16 *)s->sub, 0, 0);
            if (g_widgetMgr.m_w0D80.m_active)
                g_widgetMgr.m_w0D80.Release();
            g_widgetMgr.m_w0D80.Func_D4700(0x11, 3);
            s->state = 2;
            return;
        }
        return;
    case 2:
        switch (key) {
        case 0x30:
            if (g_widgetMgr.m_w68F0.m_active)
                g_widgetMgr.m_w68F0.Release();
            g_widgetMgr.m_w68F0.Func_D0890(false, 0, g_textBank->strings[0x8C1], 0, 0);
            if (g_widgetMgr.m_w0D80.m_active)
                g_widgetMgr.m_w0D80.Release();
            s->state = 1;
            StartDelete();
            return;
        case 0x32:
            if (g_widgetMgr.m_w68F0.m_active)
                g_widgetMgr.m_w68F0.Release();
            g_widgetMgr.m_w68F0.Func_D0890(false, 0, g_textBank->strings[0x8C1], 0, 0);
            if (g_widgetMgr.m_w0D80.m_active)
                g_widgetMgr.m_w0D80.Release();
            s->state = 1;
            StartDelete();
            return;
        }
        return;
    case 4:
    case 8:
        if (key == 0x31) {
            if (g_widgetMgr.m_w68F0.m_active)
                g_widgetMgr.m_w68F0.Release();
            {
                unsigned bytes = g_saveJob.m_bytes;
                FormatUnsigned(&bytes, (UTF16 *)s->sub, g_textBank->strings[0x84]);
            }
            g_widgetMgr.m_w68F0.Func_D0890(false, 2, (const UTF16 *)s->sub, 0, 0);
            if (g_widgetMgr.m_w0D80.m_active)
                g_widgetMgr.m_w0D80.Release();
            g_widgetMgr.m_w0D80.Func_D4700(0x11, 3);
            s->state = 2;
        }
        return;
    }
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
    g_widgetMgr.m_w0D80.Func_D4700(0x105, 3);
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

// FUNCTION: 0x0007e960
// Opens the screen with the message box widget and the title text.
bool C_vt_003ABE5C::Activate()
{
    SetCurrentScreen(this);
    g_widgetMgr.m_w68F0.Func_D0890(false, 5, 0, 0, 0);
    g_widgetMgr.m_w0A98.SetText(0xE, g_textBank->strings[0x1B0]);
    g_widgetMgr.m_w0000.Open(0);
    g_widgetMgr.m_w0D80.Func_D4700(0x105, 3);
    g_widgetMgr.m_w0A7C.Refresh();
    return true;
}

// FUNCTION: 0x0007ea20
// Per-frame: polls the message box; a choice other than 0xC/0xD leaves the screen with that choice,
// 0xC leaves it with the back cue.
void C_vt_003ABE5C::Slot0()
{
    if (g_feFade.m_phase == 5) {
        int r = g_widgetMgr.m_w68F0.Func_D1660(0, 1);
        switch (r) {
        default:
            m_selection = r;
            g_feFade.m_pad = g_game.input.m_b38;
            g_feFade.m_result = 0;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 3;
            PlayFeStartSound();
            break;
        case 0xC:
            g_feFade.m_result = 3;
            g_feFade.m_startFlag = false;
            g_feFade.m_timer = g_feFadeDuration;
            g_feFade.m_phase = 4;
            PlayFeBackSound();
            break;
        case 0xD:
            break;
        }
    }
}
