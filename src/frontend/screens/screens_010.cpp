// The debug/cheat menu screen C_vt_003ABF74 (g_screenMgr+0xC0) and its entry classes
// (config/tu_split.csv tu 197, 0x76A10-0x77430, .CRT$XCU segment 189: headers H1 H2 H3 H5 H4 H6).
// The TU really starts at 0x769F0 (C_vt_003ABF74::Activate; 0x76A10 is inside it).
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

// The file's own constants, in the game's order: the tables and texts further down, or none (row 202 of config/xcu/header_profiles.csv).

// Constants the game's file also has; where it reads them is not known. Like the headers' inline functions this one only keeps them in the file.
inline float UnplacedConstants202(float r) { return r * krPopupWidth; }
#include "core/inobject.h"
#include <float.h>
#include "core/rdataconst.h"            // g_k3A2928
#include <stdio.h>
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "game/racers.h"
#include "cg1/unicode.h"
#include "track/series.h"
#include "fx/fxtypes.h"
#include "gamemodes/modec.h"
#include "audio/sfxplayer.h"
#include "frontend/fecommon.h"

enum { MENU_LEFT = 0, MENU_RIGHT = 1, MENU_UP = 2, MENU_DOWN = 3, MENU_ACCEPT = 4 };

// Debug switches the menu writes (placeholders).
extern bool g_debugSwitch_4A1D47;       // 0x004A1D47
extern bool g_debugSwitch_4A1D48;       // 0x004A1D48
extern bool g_debugSwitch_4A1D49;       // 0x004A1D49
#define g_mode_4D4C28 IN_OBJECT(g_game, 0x2da88, char (*)[])  // 0x004D4C28 a game-mode rules object (CLink::mode)
#define g_mode_4D4C74 IN_OBJECT(g_game, 0x2dad4, bool *)  // 0x004D4C74 (its +0x4C)
#define g_73B2A8 IN_OBJECT(g_world, 0x12c8a8, int *)  // 0x0073B2A8 (non-zero: no action entry)

// The event descriptors g_seriesTable points at (only the type is read here).
struct CFeEventDef
{
    char pad00[0x14];
    int  type;                          // +0x14 (0..6)
};

extern void ForceCompletion(int screen);        // 0x00076FD0 (the action entry's handler)

// CB3BackgroundComponent::Open (mode 7), expanded: the fader block written through a reference local with the
// layer numbers read as two member reads (esc326 rule, the 0x8B210/0x74C60 form); its deleted 16-byte object
// gives the caller's `and esp,-16` frame (esc328).
static __forceinline void FeFaderOpen7()
{
    CONV_ALIGN16_OBJ();
    CB3BackgroundComponent &fader = g_widgetMgr.m_w0000;
    int lo = g_widgetMgr.m_w0000.m_layer + 1;
    int hi = g_widgetMgr.m_w0000.m_layer + 2;
    fader.m_64 = g_feFade.m_19fd;
    fader.m_0B = false;
    fader.m_68 = false;
    fader.m_active = true;
    fader.m_style = 7;
    fader.m_fade = -1.0f;
    fader.m_fadeTime = -1.0f;
    g_feFade.m_texDict.m_layers[hi].mode = 16;
    g_feFade.m_texDict.m_layers[lo].mode = 8;
}

// Fill in one menu entry each (inlined; the store order name, value, min, max, step decides the caller's code).
static __forceinline void SetFuncItem(C_vt_003ABF24 &item, const char *name, void (*func)(int), int arg)
{
    item.m_name = name;
    item.m_func = func;
    item.m_arg = arg;
}

static __forceinline void SetIntItem(C_vt_003AC074 &item, const char *name, int value, int min, int max, int step)
{
    item.m_name = name;
    item.m_value = value;
    item.m_min = min;
    item.m_max = max;
    item.m_step = step;
}

static __forceinline void SetTimeItem(C_vt_003ABF64 &item, const char *name, float value, float min, float max, float step)
{
    item.m_name = name;
    item.m_value = value;
    item.m_min = min;
    item.m_max = max;
    item.m_step = step;
}

static __forceinline void SetBoolItem(C_vt_003AC01C &item, const char *name, bool value)
{
    item.m_name = name;
    item.m_value = value;
}

// The int parameter keeps the count a dword read, as in the game (0x76B94).
static __forceinline void InitList(CFeListPos &list, int count)
{
    list.pos = 0;
    list.count = count;
}

extern const wchar_t kCheatsTitle[] = L"CHEATS";    // 0x0038F9D8 (p5x: a constant array in the game)

// FUNCTION: 0x000769f0
// h4l 100 -> MATCH: the entries are filled in by inlined setters (each argument is evaluated before the entry's first
// store); the same stores written out here, in any order, scored 94-108. The `and esp,-16` frame needs the W callees
// of harness/frontend/screens/screens_010.activate.cpp (esc649) and FeFaderOpen7's dead object (esc328).
// NOTE: config/tu_split.csv lists this function as 0x1F bytes (0x769F0..0x76A10, cut by the
// 0x76A10 "start"); it really runs to 0x76C86. Becomes the current screen, fills in the entries'
// names and limits, lays the list out and opens the plain backdrop.
bool C_vt_003ABF74::Activate()
{
    SetCurrentScreen(this);

    SetFuncItem(m_item04, "FORCE COMPLETION", ForceCompletion, (int)this);
    SetIntItem(m_item14, "FIN. POSITION", 1, 1, g_raceState.numRacers, 1);
    SetIntItem(m_item2C, "FIN. SCORE", 0, 0, 0x7FFFFFFF, 100);
    SetIntItem(m_item44, "FIN. CASH", 0, 0, 0x7FFFFFFF, 1000);
    SetIntItem(m_item5C, "FIN. TAKEDOWNS", 0, 0, 0x7FFFFFFF, 1);
    SetTimeItem(m_item74, "FIN. TIME", 60.0f, 0.0f, 3600.0f, 1.0f);
    SetBoolItem(m_item8C, "R.RAGE INVINCIBLE", !g_mode_4D4C74);
    SetBoolItem(m_item98, "SHOW POSITION", g_debugSwitch_4A1D47);
    SetBoolItem(m_itemA4, "LT. MESSAGES", g_debugSwitch_4A1D48);
    SetBoolItem(m_itemB0, "LT. CRASH", g_debugSwitch_4A1D49);

    m_numShown = 0;
    BuildList();
    for (int i = 0; i < m_numShown; i++) {
        unsigned short *text = g_feFade.m_strings.m_next;
        g_feFade.m_strings.m_next += 32;
        m_texts[i] = text;
        text[0] = 0;
    }
    InitList(m_list, m_numShown);
    RefreshTexts();

    g_widgetMgr.m_w0AC4.Setup(84.0f, 240.0f, 30.0f, 40.0f, &m_list, m_menu, false, kScreenWidth, false);
    g_widgetMgr.m_w0A98.SetText(5, kCheatsTitle);
    g_widgetMgr.m_w0D80.Func_D4700(0x105, 15);
    g_widgetMgr.m_w0A7C.Refresh();

    FeFaderOpen7();
    return true;
}

// FUNCTION: 0x00076c90
// While idle: back applies the settings and leaves; up/down move; accept/left/right go to the
// highlighted entry (activate/decrease/increase) and refresh the texts.
void C_vt_003ABF74::Slot0()
{
    if (g_feFade.m_phase != 5)
        return;

    CPad *pad = &g_game.input.pads[g_game.input.padOfPlayer[0]];
    if (g_game.input.MenuBack(0)) {
        Apply();
        g_feFade.m_result = 3;
        g_feFade.m_phase = 3;
        g_feFade.m_startFlag = false;
        g_feFade.m_timer = g_feFadeDuration;
        PlayFeStartSound();
    } else if (pad->menu.rep[MENU_UP].pressed && m_list.pos != 0) {
        m_list.pos--;
    } else if (pad->menu.rep[MENU_DOWN].pressed && m_list.pos + 1 < m_list.count) {
        m_list.pos++;
    } else if (!m_menu[m_list.pos].enabled) {
        if (pad->menu.rep[MENU_ACCEPT].pressed) {
            m_shown[m_list.pos]->Slot2();
            RefreshTexts();
        } else if (pad->menu.rep[MENU_LEFT].pressed) {
            m_shown[m_list.pos]->Slot0();
            RefreshTexts();
        } else if (pad->menu.rep[MENU_RIGHT].pressed) {
            m_shown[m_list.pos]->Slot1();
            RefreshTexts();
        }
    }
}

// FUNCTION: 0x00076e10
void C_vt_003ABF74::AddItem(CScreenItemI15 *item)
{
    if (m_numShown < 9)
        m_shown[m_numShown++] = item;
}

// FUNCTION: 0x00076e30
void C_vt_003ABF74::RefreshTexts()
{
    for (int i = 0; i < m_numShown; i++) {
        m_shown[i]->Slot3((int)m_texts[i]);
        CMenuItem *item = &m_menu[i];
        item->text = m_texts[i];
        item->enabled = false;
        item->highlight = false;
    }
}

// FUNCTION: 0x00076e80
// Picks the entries that apply to the current mode.
void C_vt_003ABF74::BuildList()
{
    if (g_game.current) {
        if (g_game.current->owner == (CTask *)&g_game.series) {
            // (AddItem written out by hand here and below: the game inlines it only at these
            // five places, and BuildList relies on the out-of-line copy's clobbers.)
            if (!g_73B2A8 && m_numShown < 9)
                m_shown[m_numShown++] = &m_item04;
            switch (((CFeEventDef *)g_seriesTable[g_game.series.stage])->type) {
            case 0:
            case 1:
                AddItem(&m_item74);
                AddItem(&m_item14);
                AddItem(&m_item2C);
                AddItem(&m_item5C);
                break;
            case 3:
                AddItem(&m_item5C);
                AddItem(&m_item2C);
                break;
            case 4:
                AddItem(&m_item74);
                AddItem(&m_item2C);
                break;
            case 6:
                AddItem(&m_item44);
                break;
            }
        }
        if (g_game.current && (void *)g_game.current->mode == g_mode_4D4C28 && m_numShown < 9)
            m_shown[m_numShown++] = &m_item8C;
    }
    if (m_numShown < 9)
        m_shown[m_numShown++] = &m_item98;
    if (m_numShown < 9)
        m_shown[m_numShown++] = &m_itemB0;
    if (m_numShown < 9)
        m_shown[m_numShown++] = &m_itemA4;
}

// The local racer's result block inside g_raceState.racerPool[0] (placeholder: the fields have no names yet).
#define RACER0_AT(T, off) (*(T *)((char *)&g_raceState.racerPool[0] + (off)))

// FUNCTION: 0x00076fd0 (h2l MATCH 76 -> 0: case 3 without locals: thresholds, takedowns and rank read from the racer's
// fields at every use (the game's ESI / EDX / ECX and `push ecx` for Retire follow), Retire called in both arms; case 4
// with `thresholds[--i] >= time`. SUPERSEDED history: the notes' cases 2/3 are today's cases 3/4 (switchcheck.py fix); w26c 119 -> 76: case 2 reads the thresholds pointer first, then the 0x111C / 0x1138 stores, a second read of m_item5C.m_value into a local (the game's second 0x1138 store and the loop compare use the same register), `thresholds[--i]` in a do/while (3 -> 0, index [eax*4-4], no strength reduction: the earlier `thresholds[i - 1]; i--` and `for (i = 2; i >= 0; ..)` forms were pointer-walked / counted from 2), Retire's argument as `arg = 5; if (rank == 4) arg = rank;`; left: thresholds in EDX/value in ESI where the game has ESI/EDX (+ the `push ebp` before the second store), the game's `push ecx` / `push 5` arms tail-merging into one call (ours selects the argument in EAX and calls); case 3 unchanged. esc397 128 -> 119, behaviour fix: case 1 also stores the entered position into g_block73B8A0 after Retire (the game's case 1 pushes 5/2 and jumps into case 0's call + store tail at 0x77019), which also gives `menu` in ESI in cases 0/1 (now the same instructions). Left: case 2 reads the threshold pointer before the 0x111C store in the game; the game's Retire(rank == 4 ? .. : 5) pushes ECX in the ==4 arm and 5 in the other (ours setne/add, or `push 4` with an if/else), and the threshold loops index [esi+eax*4-4] where ours walk a pointer; tried: do-while pointer, for i=2..0, for i=3..1 with i-1, extra dead menu read; esc397: thresholds read between the 0x111C and 0x1138 stores (no change), if/else Retire(rank)/Retire(5) (push 4, 119))
// DebugMenuAction ("FORCE COMPLETION"): copies the entered results (time, score, takedowns, position,
// cash) into the local racer's result block, according to the event type, and ends the race.
void ForceCompletion(int screen)
{
    C_vt_003ABF74 *menu = (C_vt_003ABF74 *)screen;
    switch (((CFeEventDef *)g_seriesTable[g_game.series.stage])->type) {
    case 0:
        RACER0_AT(float, 0x110C) = menu->m_item74.m_value;
        RACER0_AT(int, 0x111C) = menu->m_item2C.m_value;
        RACER0_AT(int, 0x1138) = menu->m_item5C.m_value;
        g_raceState.racerPool[0].Retire(1);
        *(short *)&g_block73B8A0 = (short)menu->m_item14.m_value;
        break;
    case 1:
        RACER0_AT(float, 0x110C) = menu->m_item74.m_value;
        RACER0_AT(int, 0x111C) = menu->m_item2C.m_value;
        RACER0_AT(int, 0x1138) = menu->m_item5C.m_value;
        if (menu->m_item14.m_value == 1)
            g_raceState.racerPool[0].Retire(5);
        else
            g_raceState.racerPool[0].Retire(2);
        // esc397 behaviour fix: the game stores the entered position here too (case 1's Retire
        // calls jump into case 0's call + store tail at 0x77019).
        *(short *)&g_block73B8A0 = (short)menu->m_item14.m_value;
        break;
    // switchcheck.py behaviour fix: the takedown and time arms are cases 3 and 4 (table 0x771B0: 3 -> 0x77063,
    // 4 -> 0x770CA; 2 and 5 go to the join 0x77145 with nothing done); they were cases 2 and 3.
    case 3: {
        RACER0_AT(int, 0x111C) = menu->m_item2C.m_value;
        RACER0_AT(int, 0x1138) = menu->m_item5C.m_value;
        RACER0_AT(int, 0x1138) = menu->m_item5C.m_value;    // twice in the game
        if (RACER0_AT(int *, 0x1150)) {
            int i = 3;
            do {
                if (RACER0_AT(int, 0x1138) >= RACER0_AT(int *, 0x1150)[--i] &&
                    (i > RACER0_AT(int, 0x1144) || RACER0_AT(int, 0x1144) == 4)) {
                    RACER0_AT(int, 0x1144) = i;
                    break;
                }
            } while (i != 0);
        }
        if (RACER0_AT(int, 0x1144) == 4)
            g_raceState.racerPool[0].Retire(RACER0_AT(int, 0x1144));
        else
            g_raceState.racerPool[0].Retire(5);
        break;
    }
    case 4: {
        RACER0_AT(int, 0x111C) = menu->m_item2C.m_value;
        float time = menu->m_item74.m_value;
        float *thresholds = RACER0_AT(float *, 0x114C);
        RACER0_AT(float, 0x110C) = time;
        RACER0_AT(float, 0x10DC) = menu->m_item74.m_value;
        if (thresholds) {
            int rank = RACER0_AT(int, 0x1140);
            int i = 3;
            do {
                if (thresholds[--i] >= time && (i > rank || rank == 4)) {
                    RACER0_AT(int, 0x1140) = i;
                    break;
                }
            } while (i != 0);
        }
        g_raceState.racerPool[0].Retire(1);
        break;
    }
    case 6:
        g_breakerState.m_override = menu->m_item44.m_value;
        g_raceState.racerPool[0].Retire(6);
        break;
    }
    g_feFade.m_result = 3;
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
}

// FUNCTION: 0x000771d0
void C_vt_003ABF74::Apply()
{
    if (g_game.current && (void *)g_game.current->mode == g_mode_4D4C28)
        g_mode_4D4C74 = !m_item8C.m_value;
    g_debugSwitch_4A1D47 = m_item98.m_value;
    g_debugSwitch_4A1D48 = m_itemA4.m_value;
    g_debugSwitch_4A1D49 = m_itemB0.m_value;
}

// FUNCTION: 0x00077220
void C_vt_003AC074::Slot0()
{
    m_value -= m_step;
    if (m_value < m_min)
        m_value = m_min;
}

// FUNCTION: 0x00077240
void C_vt_003AC074::Slot1()
{
    m_value += m_step;
    if (m_value > m_max)
        m_value = m_max;
}

// FUNCTION: 0x00077260
void C_vt_003AC074::Slot3(int arg)
{
    char text[32];
    _snprintf(text, sizeof(text), "%s: %d", m_name, m_value);
    Utf8ToUnicode(text, (UTF16 *)arg, sizeof(text));
}

// FUNCTION: 0x000772a0
void C_vt_003AC01C::Slot0()
{
    m_value = false;
}

// FUNCTION: 0x000772b0
void C_vt_003AC01C::Slot1()
{
    m_value = true;
}

// FUNCTION: 0x000772c0
void C_vt_003AC01C::Slot3(int arg)
{
    char text[32];
    _snprintf(text, sizeof(text), "%s: %s", m_name, m_value ? "YES" : "NO");
    Utf8ToUnicode(text, (UTF16 *)arg, sizeof(text));
}

// FUNCTION: 0x00077300
void C_vt_003ABF64::Slot0()
{
    m_value -= m_step;
    if (m_value < m_min)
        m_value = m_min;
}

// FUNCTION: 0x00077320
void C_vt_003ABF64::Slot1()
{
    m_value += m_step;
    if (m_value > m_max)
        m_value = m_max;
}

// FUNCTION: 0x00077340
void C_vt_003ABF64::Slot3(int arg)
{
    char text[32];
    int minutes, seconds, hundredths;
    if (m_value == FLT_MAX) {
        minutes = 0;
        seconds = 0;
        hundredths = 0;
    } else {
        minutes = (int)(m_value * (1.0f / 60.0f));
        float rest = m_value;
        rest -= (int)(rest / 60.0f) * 60.0f;
        seconds = (int)rest;
        hundredths = (int)((rest - seconds) * g_k3A2928) % 100;
    }
    _snprintf(text, sizeof(text), "%s: %02d:%02d:%02d", m_name, minutes, seconds, hundredths);
    Utf8ToUnicode(text, (UTF16 *)arg, sizeof(text));
}

// FUNCTION: 0x000773f0
void C_vt_003ABF24::Slot2()
{
    m_func(m_arg);
}

// FUNCTION: 0x00077400
void C_vt_003ABF24::Slot3(int arg)
{
    char text[32];
    _snprintf(text, sizeof(text), "%s", m_name);
    Utf8ToUnicode(text, (UTF16 *)arg, sizeof(text));
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
bool g_debugSwitch_4A1D47;                               // 0x004A1D47
bool g_debugSwitch_4A1D48;                               // 0x004A1D48
bool g_debugSwitch_4A1D49;                               // 0x004A1D49
// ==== end of data ====
