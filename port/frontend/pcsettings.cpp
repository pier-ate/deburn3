// PC port: the PC SETTINGS screen, built from the game's own front-end widgets (port/include/port/pcsettings.h;
// docs/research/pc-port.md "PC settings").
//
// It is drawn like the game's option screens (GAMEPLAY C_vt_003AC04C, AUDIO C_vt_003ABFD4): a CB3VOptionsSelectComponent
// list (g_widgetMgr.m_w0B9C, up to 9 rows: label, value box and value text or a volume bar), the DRIVER DETAILS heading
// with the page's caption, the fader and the prompt bar (Cancel / Change / Confirm). Three pages share one screen
// object: the settings, and two keyboard pages (the keys of the d-pad / Start / Back, and of the buttons and triggers;
// the settings' KEYBOARD row opens the first, whose BUTTONS AND TRIGGERS row opens the second).
// A page change leaves the screen with a result code of its own (0x70-0x72), which the options flow state
// (port/src/frontend/flow/C_vt_003AC174.cpp) hands back to PcSettingsResult once the fade is over, so each page opens
// through the game's own screen life cycle (fade in, widgets released by CFeFade::Reset).
//
// Values change with left / right and apply at once (port/platform/settings.cpp PortSettingsSet); A confirms and
// writes b3port.ini, B cancels (restores the settings the screen was entered with). On a key row A waits for a key
// (Escape or the gamepad's B cancels); a key another action has is swapped onto that action.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/fescreen.h"
#include "frontend/flow.h"
#include "frontend/widgetmgr.h"
#include "frontend/menudesc.h"
#include "frontend/felist.h"
#include "frontend/C_vt_003AB4C8.h"
#include "net/netsession_min.h"
#include "game/savegame.h"
#include "core/textbank.h"
#include "audio/sfxplayer.h"
#include "render/graphicsmgr.h"

#include "../gfx/gfx.h"

#include <port/pcsettings.h>
#include <port/settings.h>
#include <port/window.h>

#include <math.h>
#include <stdio.h>
#include <string.h>

extern float g_fe_572104[];             // 0x00572104 the value column x per item type

namespace {

typedef unsigned short UChar;

enum { MENU_LEFT = 0, MENU_RIGHT = 1, MENU_UP = 2, MENU_DOWN = 3, MENU_SELECT = 4, MENU_BACK = 6 };
enum Page { PAGE_MAIN, PAGE_KEYS1, PAGE_KEYS2, PAGE_COUNT };
// (the widget has room for 9 rows: one KEYBOARD row opens the first keyboard page, which leads on to the second)
enum MainRow { R_RES, R_DISPLAY, R_WIDE, R_HUD, R_VSYNC, R_FPS, R_VOLUME, R_RUMBLE, R_KEYS1, R_MAIN_COUNT };
// CB3VOptionsSelectComponent item types (CItem4C8::type = SMenuBody::kind): 0 an action, 1 a fixed text (no arrows),
// 3 a text from a table (arrows), 7 a volume bar of 20 steps
enum { T_ACTION = 0, T_TEXT = 1, T_CHOICE = 3, T_BAR = 7 };
enum { CODE_DONE = 1, CODE_MAIN = 0x70, CODE_KEYS1 = 0x71, CODE_KEYS2 = 0x72 };
const int kKeyReset = -2;               // the RESET row of the first keyboard page
const int kKeyMore = -3;                // the first keyboard page's row to the second

struct RowDef {
    const char *label;
    unsigned char type;
    int action;                         // PortKeyAction on the keyboard pages, kKeyReset, or -1
};

const RowDef kMain[R_MAIN_COUNT] = {
    {"RESOLUTION", T_CHOICE, -1},
    {"DISPLAY MODE", T_CHOICE, -1},
    {"WIDESCREEN", T_CHOICE, -1},
    {"HUD / MENUS", T_CHOICE, -1},
    {"VSYNC", T_CHOICE, -1},
    {"FRAME LIMITER", T_CHOICE, -1},
    {"MASTER VOLUME", T_BAR, -1},
    {"GAMEPAD RUMBLE", T_CHOICE, -1},
    {"KEYBOARD", T_ACTION, -1},
};
const RowDef kKeys1[] = {
    {"D-PAD UP", T_TEXT, PK_UP},
    {"D-PAD DOWN", T_TEXT, PK_DOWN},
    {"D-PAD LEFT / STEER", T_TEXT, PK_LEFT},
    {"D-PAD RIGHT / STEER", T_TEXT, PK_RIGHT},
    {"START", T_TEXT, PK_START},
    {"BACK", T_TEXT, PK_BACK},
    {"BUTTONS AND TRIGGERS", T_ACTION, kKeyMore},
    {"RESET ALL KEYS", T_ACTION, kKeyReset},
};
const RowDef kKeys2[] = {
    {"A BUTTON", T_TEXT, PK_A},
    {"B BUTTON", T_TEXT, PK_B},
    {"X BUTTON", T_TEXT, PK_X},
    {"Y BUTTON", T_TEXT, PK_Y},
    {"WHITE BUTTON", T_TEXT, PK_WHITE},
    {"BLACK BUTTON", T_TEXT, PK_BLACK},
    {"LEFT TRIGGER", T_TEXT, PK_LT},
    {"RIGHT TRIGGER", T_TEXT, PK_RT},
};
const struct { const RowDef *rows; int count; const char *caption; } kPages[PAGE_COUNT] = {
    {kMain, R_MAIN_COUNT, "PC SETTINGS"},
    {kKeys1, sizeof kKeys1 / sizeof kKeys1[0], "KEYBOARD"},
    {kKeys2, sizeof kKeys2 / sizeof kKeys2[0], "KEYBOARD"},
};

const float kFpsChoices[] = {59.94f, 60.0f, 0.0f};

// UTF-16 copies of the ASCII texts (the game's text is UTF-16, `unsigned short`)
void Widen(UChar *dst, size_t n, const char *src)
{
    size_t i = 0;
    for (; src[i] && i + 1 < n; i++)
        dst[i] = (unsigned char)src[i];
    dst[i] = 0;
}

class CPcSettingsScreen : public CScreen
{
public:
    void Slot0();                       // the per-frame input (the front end's screen tick)
    void Slot1() {}                     // release: the widgets are released by CFeFade::Reset

    void Open(int page, int cursor);
    void ShowRow(int i);
    void ChangeValue(int row, int dir);
    void Leave(int code, bool accept);

    CFeListPos m_list;                  // the cursor and row count (also the SMenuHeader the widget takes)
    SMenuBody m_body[9];
    const UChar *m_table[9][1];         // T_CHOICE: the one text of each row's table (value 0)
    UChar m_value[9][64];
    UChar m_cut[9][64];                 // SMenuBody::m_04: the widget's buffer for a text cut with an ellipsis
    UChar m_label[9][40];
    UChar m_caption[24];
    int m_page;
    int m_capture;                      // the row waiting for a key, -1 = none
    bool m_fullscreenShown;             // the DISPLAY MODE value on screen (F11 can change it meanwhile)
    uint32_t m_outShownW, m_outShownH;  // the output size the RESOLUTION row last showed
};

CPcSettingsScreen s_screen;
PortSettings s_entry;                   // what Cancel restores
bool s_active;                          // between PcSettingsEnter and leaving the screen with CODE_DONE
int s_mainCursor;                       // the main page's row to come back to from a keyboard page
int s_keysCursor;                       // the first keyboard page's row to come back to from the second

// The game's side of widescreen: CGraphicsManager::m_widescreen (Construct read the dashboard flag once) and the
// view the front end shows (SetView 0x2F380 gives it the 16:9 ratio); a race re-runs SetView when it loads. On and
// Fill both set the flag; Fill's wider views follow at once through port/render/wideviews.cpp (its per-frame pass).
void ApplyWidescreenToGame(int mode)
{
    bool on = mode != WIDE_OFF;
    if (g_graphicsManager.m_widescreen != on) {
        g_graphicsManager.m_widescreen = on;
        g_graphicsManager.SetView(0);
    }
}

void Apply(const PortSettings &st)
{
    PortSettingsSet(st);
    ApplyWidescreenToGame(st.widescreen);
}

void FormatValue(int page, int row, char *out, size_t n)
{
    const PortSettings &st = PortSettingsGet();
    if (page != PAGE_MAIN) {
        int a = kPages[page].rows[row].action;
        snprintf(out, n, "%s", a >= 0 ? PortKeyName(st.keys[a]) : "");
        return;
    }
    switch (row) {
    case R_RES: {
        uint32_t ow = 0, oh = 0;
        float fixed = gfx::FixedScale();
        if (fixed > 0.0f)
            snprintf(out, n, "x%g  (B3_RES_SCALE / scripted)", fixed);
        else if (st.resWidth > 0)
            snprintf(out, n, "%d x %d", st.resWidth, st.resHeight);
        else if (gfx::OutputSize(&ow, &oh))
            snprintf(out, n, "Native  (%u x %u)", ow, oh);
        else
            snprintf(out, n, "Native");
        break;
    }
    case R_DISPLAY: snprintf(out, n, "%s", st.fullscreen ? "Fullscreen" : "Windowed"); break;
    case R_WIDE: {
        static const char *const kWide[WIDE_COUNT] = {"Off (4:3)", "On (16:9)", "Fill"};
        if (st.widescreen == WIDE_FILL)   // the shape in force: the display's, at least 16:9
            snprintf(out, n, "Fill (%.2f:1)", gfx::DisplayAspect());
        else
            snprintf(out, n, "%s", st.widescreen >= 0 && st.widescreen < WIDE_COUNT ? kWide[st.widescreen] : "?");
        break;
    }
    case R_HUD: {
        static const char *const kHud[HUD_LAYOUT_COUNT] = {"Stretched (original)", "4:3 centred", "Edges"};
        const char *v = st.hudLayout >= 0 && st.hudLayout < HUD_LAYOUT_COUNT ? kHud[st.hudLayout] : "?";
        // only the widescreen picture stretches the 2D: shown greyed in words without it
        snprintf(out, n, st.widescreen ? "%s" : "%s  (widescreen only)", v);
        break;
    }
    case R_VSYNC: snprintf(out, n, "%s", st.vsync ? "On" : "Off"); break;
    case R_FPS:
        if (st.fps <= 0.0f)
            snprintf(out, n, "Off");
        else if (fabsf(st.fps - 59.94f) < 0.001f)
            snprintf(out, n, "59.94 Hz (Xbox)");
        else
            snprintf(out, n, "%g Hz", st.fps);
        break;
    case R_RUMBLE: snprintf(out, n, "%s", st.rumble ? "On" : "Off"); break;
    default: out[0] = 0; break;
    }
}

// The row's value, drawn by the widget (SetItem: value text, or the volume bar's level)
void CPcSettingsScreen::ShowRow(int i)
{
    unsigned char type = g_widgetMgr.m_w0B9C.Items()[i].type;
    if (type == T_ACTION)
        return;
    if (type == T_BAR) {
        int v = PortSettingsGet().volume / 5;
        if (v > 20)
            v = 20;
        g_widgetMgr.m_w0B9C.Items()[i].m_00[0xC] = (char)v;   // the bar's level, as the AUDIO screen keeps it
        g_widgetMgr.m_w0B9C.SetItem(i, v, g_fe_572104[type]);
        return;
    }
    char text[64];
    if (i == m_capture)
        snprintf(text, sizeof text, "Press a key   (Esc: cancel)");
    else
        FormatValue(m_page, i, text, sizeof text);
    Widen(m_value[i], 64, text);
    g_widgetMgr.m_w0B9C.SetItem(i, 0, g_fe_572104[type]);
}

void CPcSettingsScreen::Open(int page, int cursor)
{
    SetCurrentScreen(this);
    m_page = page;
    m_capture = -1;
    m_fullscreenShown = PortSettingsGet().fullscreen;
    m_outShownW = m_outShownH = 0;
    const RowDef *rows = kPages[page].rows;
    int count = kPages[page].count;
    m_list.pos = (unsigned short)(cursor < count ? cursor : 0);
    m_list.count = (unsigned short)count;
    for (int i = 0; i < count; i++) {
        SMenuBody *b = &m_body[i];
        Widen(m_label[i], 40, rows[i].label);
        m_value[i][0] = 0;
        m_table[i][0] = m_value[i];
        b->title = m_label[i];
        b->m_04 = (int)m_cut[i];
        // T_TEXT reads its text pointer at +8 itself, T_CHOICE a table of them
        b->items = rows[i].type == T_TEXT ? (void *)m_value[i] : (void *)m_table[i];
        b->style = rows[i].type == T_BAR ? 0x13 : 1;
        b->kind = rows[i].type;
        b->m_0e = 0;
        b->m_10 = 0;
    }
    // centred lower than the game's 240 when the page is long: the widget's panel starts 48 above the first row and
    // would cover the DRIVER DETAILS heading with 9 rows
    float centre = count > 7 ? 240.0f + (float)(count - 7) * 16.0f : 240.0f;
    g_widgetMgr.m_w0B9C.Func_EF170((const SMenuHeader *)&m_list, centre, m_body);
    for (int i = 0; i < count; i++)
        ShowRow(i);
    Widen(m_caption, 24, kPages[page].caption);
    // the heading's left-hand logo (style 14) comes from FeTitleEventTextId 0xC8710, which looks the current screen up
    // in a list of the game's screens (DRIVER DETAILS = 3 for the option screens): asked as the GAMEPLAY screen
    void *self = g_feCurrentScreen;
    g_feCurrentScreen = &g_screenMgr.m_s18B4;
    g_widgetMgr.m_w0A98.SetText(0xE, m_caption);
    g_feCurrentScreen = self;
    g_widgetMgr.m_w0000.Open(0);
    // the prompts: Cancel / Change / Confirm on the settings page, as GAMEPLAY and AUDIO; Back / Change / Select on the
    // keyboard pages (B goes back to the settings, A picks a row), as the SETTINGS menu
    if (page == PAGE_MAIN)
        g_widgetMgr.m_w0D80.Func_D4700(0x10A, 0xF);
    else
        g_widgetMgr.m_w0D80.Func_D4700(0x105, 3);
    g_widgetMgr.m_w0A7C.Refresh();
}

void CPcSettingsScreen::ChangeValue(int row, int dir)
{
    PortSettings st = PortSettingsGet();
    switch (row) {
    case R_RES: {
        // Native, then the standard sizes up to the desktop's; a size from the file that is not in the list steps to
        // its neighbour by area
        int choices[16][2];
        int n = PortResolutionChoices(choices, 16), cur = -1;
        long long area = (long long)st.resWidth * st.resHeight;
        for (int i = 0; i < n; i++)
            if (choices[i][0] == st.resWidth && choices[i][1] == st.resHeight)
                cur = i;
        int next;
        if (cur >= 0) {
            next = cur + dir;
        } else {   // between two list entries
            next = dir > 0 ? n : 0;
            for (int i = 1; i < n; i++) {
                long long a = (long long)choices[i][0] * choices[i][1];
                if (dir > 0 && a > area) { next = i; break; }
                if (dir < 0 && a < area) next = i;
            }
        }
        if (next < 0 || next >= n || (gfx::FixedScale() == 0.0f && next == cur))
            return;
        st.resWidth = choices[next][0];
        st.resHeight = choices[next][1];
        break;
    }
    case R_DISPLAY: st.fullscreen = !st.fullscreen; break;
    case R_WIDE: st.widescreen = (st.widescreen + dir + WIDE_COUNT) % WIDE_COUNT; break;
    case R_HUD: st.hudLayout = (st.hudLayout + dir + HUD_LAYOUT_COUNT) % HUD_LAYOUT_COUNT; break;
    case R_VSYNC: st.vsync = !st.vsync; break;
    case R_FPS: {
        int n = (int)(sizeof kFpsChoices / sizeof kFpsChoices[0]), cur = -1;
        for (int i = 0; i < n; i++)
            if (fabsf(st.fps - kFpsChoices[i]) < 0.001f)
                cur = i;
        cur = cur < 0 ? 0 : (cur + dir + n) % n;
        st.fps = kFpsChoices[cur];
        break;
    }
    case R_VOLUME:
        st.volume += dir * 5;
        if (st.volume < 0) st.volume = 0;
        if (st.volume > 100) st.volume = 100;
        break;
    case R_RUMBLE: st.rumble = !st.rumble; break;
    default: return;
    }
    if (!memcmp(&st, &PortSettingsGet(), sizeof st))
        return;
    Apply(st);
    g_sfx.Func_141400();                 // the option screens' change cue
    ShowRow(row);
    if (row == R_WIDE) {
        ShowRow(R_RES);                  // the resolution's width follows the shape
        ShowRow(R_HUD);                  // and the HUD layout applies or not
    }
}

// Leaves through the fade with a result code (phase 3 keeps the selected label, as an accept; 4 slides everything)
void CPcSettingsScreen::Leave(int code, bool accept)
{
    g_fe_557A68 = code;
    g_fe_557A6C = g_game.input.m_b38;
    g_feFlag_55927F = false;
    g_feScreenTimer = g_fe_557838;
    g_feScreenPhase = accept ? 3 : 4;
    if (accept)
        PlayFeStartSound();
    else
        PlayFeBackSound();
}

void CPcSettingsScreen::Slot0()
{
    if (g_feScreenPhase != 5)
        return;
    if (m_page == PAGE_MAIN && m_fullscreenShown != PortSettingsGet().fullscreen) {
        m_fullscreenShown = PortSettingsGet().fullscreen;   // F11 toggled it while the page is open
        ShowRow(R_DISPLAY);
    }
    uint32_t ow = 0, oh = 0;
    if (m_page == PAGE_MAIN && gfx::OutputSize(&ow, &oh) && (ow != m_outShownW || oh != m_outShownH)) {
        m_outShownW = ow;                                    // Native shows the window's size, which can change
        m_outShownH = oh;
        ShowRow(R_RES);
    }
    CPad *pad = &g_game.input.pads[g_game.input.padOfPlayer[0]];
    if (m_capture >= 0) {
        // waiting for a key: the keyboard feeds no pad meanwhile; Escape or the gamepad's B cancels
        int row = m_capture, code = PortKeyCapturePoll();
        if (code < 0 && pad->menu.rep[MENU_BACK].pressed) {
            PortKeyCaptureCancel();
            code = 0;
        }
        if (code < 0)
            return;
        m_capture = -1;
        int a = kPages[m_page].rows[row].action;
        if (code > 0 && a >= 0) {
            PortSettings st = PortSettingsGet();
            int old = st.keys[a];
            for (int j = 0; j < PK_COUNT; j++)
                if (j != a && st.keys[j] == code)
                    st.keys[j] = old;   // the key another action had: swapped
            st.keys[a] = code;
            Apply(st);
            g_sfx.Func_141400();
        }
        for (int i = 0; i < m_list.count; i++)
            ShowRow(i);
        return;
    }
    if (pad->menu.rep[MENU_UP].pressed && m_list.pos) {
        m_list.pos--;
        return;
    }
    if (pad->menu.rep[MENU_DOWN].pressed && m_list.pos + 1 < m_list.count) {
        m_list.pos++;
        return;
    }
    int row = m_list.pos;
    const RowDef &def = kPages[m_page].rows[row];
    if (pad->menu.rep[MENU_LEFT].pressed || pad->menu.rep[MENU_RIGHT].pressed) {
        if (m_page == PAGE_MAIN)
            ChangeValue(row, pad->menu.rep[MENU_RIGHT].pressed ? 1 : -1);
        return;
    }
    if (pad->menu.rep[MENU_SELECT].pressed) {
        if (m_page == PAGE_MAIN) {
            if (row == R_KEYS1) {
                s_mainCursor = row;
                s_keysCursor = 0;
                Leave(CODE_KEYS1, true);
            } else {
                PortSettingsSave();
                s_active = false;
                Leave(CODE_DONE, false);   // the game's option screens confirm through phase 4 with code 1 too
            }
        } else if (def.action == kKeyMore) {
            s_keysCursor = row;
            Leave(CODE_KEYS2, true);
        } else if (def.action == kKeyReset) {
            PortSettings st = PortSettingsGet();
            for (int a = 0; a < PK_COUNT; a++)
                st.keys[a] = PortDefaultKey(a);
            Apply(st);
            g_sfx.Func_141400();
            for (int i = 0; i < m_list.count; i++)
                ShowRow(i);
        } else if (def.action >= 0) {
            m_capture = row;
            PortKeyCaptureBegin();
            ShowRow(row);
        }
        return;
    }
    if (pad->menu.rep[MENU_BACK].pressed) {
        if (m_page == PAGE_MAIN) {
            Apply(s_entry);              // Cancel: the settings the screen was entered with
            s_active = false;
            Leave(CODE_DONE, false);
        } else {
            Leave(m_page == PAGE_KEYS2 ? CODE_KEYS1 : CODE_MAIN, false);   // the second page backs up to the first
        }
    }
}

} // namespace

const unsigned short *PcSettingsMenuLabel()
{
    static UChar s_label[16];
    if (!s_label[0])
        Widen(s_label, 16, "PC SETTINGS");
    return s_label;
}

void PcSettingsEnter()
{
    s_entry = PortSettingsGet();
    s_active = true;
    s_mainCursor = 0;
    s_screen.Open(PAGE_MAIN, 0);
}

bool PcSettingsResult(int code)
{
    if (!s_active)
        return false;
    switch (code) {
    case CODE_MAIN: s_screen.Open(PAGE_MAIN, s_mainCursor); return true;
    case CODE_KEYS1: s_screen.Open(PAGE_KEYS1, s_keysCursor); return true;
    case CODE_KEYS2: s_screen.Open(PAGE_KEYS2, 0); return true;
    default: return false;
    }
}
