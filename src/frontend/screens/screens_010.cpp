// The debug/cheat menu screen C_vt_003ABF74 (g_screenMgr+0xC0) and its entry classes
// (config/tu_split.csv tu 197, 0x76A10-0x77430, .CRT$XCU segment 189: headers H1 H2 H3 H5 H4 H6).
// The TU really starts at 0x769F0 (C_vt_003ABF74::Activate; 0x76A10 is inside it).
#include <float.h>
#include <stdio.h>
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/fescreen.h"
#include "cg1/unicode.h"
#include "track/series.h"

enum { MENU_LEFT = 0, MENU_RIGHT = 1, MENU_UP = 2, MENU_DOWN = 3, MENU_ACCEPT = 4 };

// Debug switches the menu writes (placeholders).
extern bool g_debugSwitch_4A1D47;       // 0x004A1D47
extern bool g_debugSwitch_4A1D48;       // 0x004A1D48
extern bool g_debugSwitch_4A1D49;       // 0x004A1D49
extern char g_mode_4D4C28[];            // 0x004D4C28 a game-mode rules object (CLink::mode)
extern bool g_mode_4D4C74;              // 0x004D4C74 (its +0x4C)
extern int  g_73B2A8;                   // 0x0073B2A8 (non-zero: no action entry)
extern int  g_seriesStage;              // 0x004D5220 (CSeries::m_stage of g_race.sub)

// The event descriptors g_seriesTable points at (only the type is read here).
struct CFeEventDef
{
    char pad00[0x14];
    int  type;                          // +0x14 (0..6)
};

// FUNCTION: 0x00076c90
// While idle: back applies the settings and leaves; up/down move; accept/left/right go to the
// highlighted entry (activate/decrease/increase) and refresh the texts.
void C_vt_003ABF74::Slot0()
{
    if (g_feScreenPhase != 5)
        return;

    CPad *pad = &g_race.input.pads[g_race.input.padOfPlayer[0]];
    if (g_race.input.MenuBack(0)) {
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
    if (g_race.current) {
        if (g_race.current->owner == (CTask *)&g_race.sub) {
            // (AddItem written out by hand here and below: the game inlines it only at these
            // five places, and BuildList relies on the out-of-line copy's clobbers.)
            if (!g_73B2A8 && m_numShown < 9)
                m_shown[m_numShown++] = &m_item04;
            switch (((CFeEventDef *)g_seriesTable[g_seriesStage])->type) {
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
        if (g_race.current && (void *)g_race.current->mode == g_mode_4D4C28 && m_numShown < 9)
            m_shown[m_numShown++] = &m_item8C;
    }
    if (m_numShown < 9)
        m_shown[m_numShown++] = &m_item98;
    if (m_numShown < 9)
        m_shown[m_numShown++] = &m_itemB0;
    if (m_numShown < 9)
        m_shown[m_numShown++] = &m_itemA4;
}

// FUNCTION: 0x000771d0
void C_vt_003ABF74::Apply()
{
    if (g_race.current && (void *)g_race.current->mode == g_mode_4D4C28)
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
    Utf8ToUnicode((UTF16 *)arg, text, sizeof(text));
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
    Utf8ToUnicode((UTF16 *)arg, text, sizeof(text));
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
        hundredths = (int)((rest - seconds) * 100.0f) % 100;
    }
    _snprintf(text, sizeof(text), "%s: %02d:%02d:%02d", m_name, minutes, seconds, hundredths);
    Utf8ToUnicode((UTF16 *)arg, text, sizeof(text));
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
    Utf8ToUnicode((UTF16 *)arg, text, sizeof(text));
}
