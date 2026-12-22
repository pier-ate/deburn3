// The debug/cheat menu screen C_vt_003ABF74 (g_screenMgr+0xC0) and its entry classes
// (config/tu_split.csv tu 197, 0x76A10-0x77430, .CRT$XCU segment 189: headers H1 H2 H3 H5 H4 H6).
// The TU really starts at 0x769F0 (C_vt_003ABF74::Activate; 0x76A10 is inside it).
#include <float.h>
#include "core/rdataconst.h"            // g_k3A2928
#include <stdio.h>
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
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
extern char g_mode_4D4C28[];            // 0x004D4C28 a game-mode rules object (CLink::mode)
extern bool g_mode_4D4C74;              // 0x004D4C74 (its +0x4C)
extern int  g_73B2A8;                   // 0x0073B2A8 (non-zero: no action entry)

// The event descriptors g_seriesTable points at (only the type is read here).
struct CFeEventDef
{
    char pad00[0x14];
    int  type;                          // +0x14 (0..6)
};

extern void ForceCompletion(int screen);        // 0x00076FD0 (the action entry's handler)
extern unsigned short *g_feTextHeap;            // 0x00559278 bump allocator for screen texts (64 bytes each)

// CB3BackgroundComponent::Open (mode 7), expanded: the fader block written through a reference local with the
// layer numbers read as two member reads (esc326 rule, the 0x8B210/0x74C60 form); its deleted 16-byte object
// gives the caller's `and esp,-16` frame (esc328).
static __forceinline void FeFaderOpen7()
{
    CONV_ALIGN16_OBJ();
    CB3BackgroundComponent &fader = g_widgetMgr.m_w0000;
    int lo = g_widgetMgr.m_w0000.m_layer + 1;
    int hi = g_widgetMgr.m_w0000.m_layer + 2;
    fader.m_64 = g_feFlag_55927D;
    fader.m_0B = false;
    fader.m_68 = false;
    fader.m_active = true;
    fader.m_style = 7;
    fader.m_fade = -1.0f;
    fader.m_fadeTime = -1.0f;
    g_feTexDict.m_layers[hi].mode = 16;
    g_feTexDict.m_layers[lo].mode = 8;
}

// FUNCTION: 0x000769f0 (NONMATCHING f43d 100 unchanged: f43b's stmtsweep best (`m_item14.m_max = ..` behind `m_item74.m_value`, 94) is NOT the game's store order (+0x24 emitted behind +0x84; the game stores it at 0x76A55 right after item04): rejected; item74 in the game's emitted order min, max, name, value, step 108; w26c 148 -> 100: the harness did not escape the SetCurrentScreen globals (g_feCurrentScreen, g_feFlag_55927F, g_feScreenTimer, g_feScreenPhase) or g_mode_4D4C74 / g_raceState (screens_010.activate.cpp g_actEscape3), so their stores sank below the item stores; item stores in the game's order (item14 max first, item44/item5C max first); left: the item-store schedule (ours hoists the float / 1 / INT_MAX constants and the 0x80/0x84 stores, the game keeps the order), the game reads m_numShown as a dword for `m_list.count` (ours narrows to `mov ax, word`: pointer-local / int-local forms did not change it); escaping g_debugSwitch_* gives 97 but breaks Apply 0x771D0 (stores stay in order there); esc649 183 -> 148: the frame now matches (`and esp,-16; push ecx`): the driver's stand-ins for SetText 0xC9240, Refresh 0xD3AF0, Func_D4700 and Setup 0xF0EA0 had no W, so this not-AE function had no provider count; with ALIGN_NEED-style W in all four (screens_010.activate.cpp) it is a provider (>= 4 W callees) and FeFaderOpen7's dead CVec4 makes the realign 16; left: store scheduling (item fields interleaved, constants in EAX/ECX); esc328 188 -> 184: fader block in the esc326 form (FeFaderOpen7, CONV_ALIGN16_OBJ inside); the `and esp,-16` frame still does not appear, also with ALIGN_UNTRUSTED_CALL in the driver (the game's caller 0x6779A); the game's frame: is `push ebp; mov ebp,esp; and esp,-16; push ecx` (unexplained 16-byte alignment, as at 0x7E960/0x85440) and its stores are scheduled differently (item fields interleaved, constants kept in EAX/ECX); tried: aligned CVec4 local in the Setup stand-in, unused CVec4/CVec2/double locals, hand-expanded SetCurrentScreen, item store order)
// NOTE: config/tu_split.csv lists this function as 0x1F bytes (0x769F0..0x76A10, cut by the
// 0x76A10 "start"); it really runs to 0x76C86. Becomes the current screen, fills in the entries'
// names and limits, lays the list out and opens the plain backdrop.
bool C_vt_003ABF74::Activate()
{
    SetCurrentScreen(this);

    m_item04.m_name = "FORCE COMPLETION";
    m_item04.m_func = ForceCompletion;
    m_item04.m_arg = (int)this;

    m_item14.m_max = g_raceState.numRacers;
    m_item14.m_name = "FIN. POSITION";
    m_item14.m_value = 1;
    m_item14.m_min = 1;
    m_item14.m_step = 1;

    m_item2C.m_name = "FIN. SCORE";
    m_item2C.m_value = 0;
    m_item2C.m_min = 0;
    m_item2C.m_step = 100;
    m_item2C.m_max = 0x7FFFFFFF;

    m_item44.m_max = 0x7FFFFFFF;
    m_item44.m_name = "FIN. CASH";
    m_item44.m_value = 0;
    m_item44.m_min = 0;
    m_item44.m_step = 1000;

    m_item5C.m_max = 0x7FFFFFFF;
    m_item5C.m_step = 1;
    m_item5C.m_name = "FIN. TAKEDOWNS";
    m_item5C.m_value = 0;
    m_item5C.m_min = 0;

    m_item74.m_name = "FIN. TIME";
    m_item74.m_value = 60.0f;
    m_item74.m_min = 0.0f;
    m_item74.m_max = 3600.0f;
    m_item74.m_step = 1.0f;

    m_item8C.m_name = "R.RAGE INVINCIBLE";
    m_item8C.m_value = !g_mode_4D4C74;
    m_item98.m_name = "SHOW POSITION";
    m_item98.m_value = g_debugSwitch_4A1D47;
    m_itemA4.m_name = "LT. MESSAGES";
    m_itemA4.m_value = g_debugSwitch_4A1D48;
    m_itemB0.m_name = "LT. CRASH";
    m_itemB0.m_value = g_debugSwitch_4A1D49;

    m_numShown = 0;
    BuildList();
    for (int i = 0; i < m_numShown; i++) {
        unsigned short *text = g_feTextHeap;
        g_feTextHeap += 32;
        m_texts[i] = text;
        text[0] = 0;
    }
    m_list.pos = 0;
    m_list.count = m_numShown;
    RefreshTexts();

    g_widgetMgr.m_w0AC4.Setup(84.0f, 240.0f, 30.0f, 40.0f, &m_list, m_menu, false, kScreenWidth, false);
    g_widgetMgr.m_w0A98.SetText(5, L"CHEATS");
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
    if (g_feScreenPhase != 5)
        return;

    CPad *pad = &g_game.input.pads[g_game.input.padOfPlayer[0]];
    if (g_game.input.MenuBack(0)) {
        Apply();
        g_fe_557A68 = 3;
        g_feScreenPhase = 3;
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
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
    g_fe_557A68 = 3;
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
