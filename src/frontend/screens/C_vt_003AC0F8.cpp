// Front-end screen C_vt_003AC0F8 (g_screenMgr+0x2A08) and the option-entry initialisers its menus
// share (config/tu_split.csv tu 203, 0x78D50-0x7A02F; no .CRT$XCU segment). The screen's Slot0
// is at 0x79320. Not yet decompiled here: 0x78DD0 (1360 bytes), 0x79360, 0x79590, 0x79720,
// 0x79880, 0x79A00, 0x79B20, 0x79BF0, 0x79DB0, 0x79FF0.
#include "core/conv.h"
#include "core/textbank.h"
#include "frontend/menuoption.h"
#include "frontend/screenmgr.h"

// FUNCTION: 0x00078d50
void COption::InitChoice(int textId, const void *choices, char count, char b, int c)
{
    label = g_textBank->strings[textId];
    m_08 = choices;
    this->count = count;
    kind = OPTION_CHOICE;
    m_0e = b;
    m_10 = c;
    m_04 = 0;
}

// FUNCTION: 0x00078d90
void COption::InitRange(const COptionRange *range, int textId, char b, int c)
{
    label = g_textBank->strings[textId];
    m_08 = range;
    count = range->max - range->min;
    kind = OPTION_RANGE;
    m_0e = b;
    m_10 = c;
    m_04 = 0;
}

// FUNCTION: 0x00079320
// Slot 0: while the screen is idle, run the mode's update (0 and 1 are the two modes).
void C_vt_003AC0F8::Slot0()
{
    CONV_ALIGN_NEED();
    if (g_feScreenPhase == 5) {
        switch (m_mode) {
        case 0:
            Func_79360();
            break;
        case 1:
            Func_79590();
            break;
        }
    }
}

// FUNCTION: 0x00079ff0
// Empties a menu screen's item list (every id set to the placeholder text 0x128).
void CMenuScreen::Reset()
{
    m_cursor = 0;
    m_count = 0;
    m_titleId = 0x128;
    for (int i = 0; i < 10; i++) {
        m_textIds[i] = 0x128;
        m_alwaysEnabled[i] = true;
        m_multiOnly[i] = false;
    }
    m_singlePad = false;
}
