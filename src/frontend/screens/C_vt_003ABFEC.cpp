// Prompt screen C_vt_003ABFEC (config/tu_split.csv tu 201, 0x780D0-0x787C0).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"
#include "core/textbank.h"
#include "net/netsession_min.h"
#include "frontend/online/screens_C_vt_003ABF34.h"      // g_onlinePlayers

// FUNCTION: 0x000780d0
// Waits for the button prompt (g_widgetMgr+0xE70) to be dismissed, then leaves the screen.
bool C_vt_003ABFEC::PollPrompt()
{
    if (g_widgetMgr.m_w0E70.Poll(0, true) == 0) {
        g_fe_557A68 = 0;
        g_feFlag_55927F = false;
        g_fe_557A6C = g_race.input.m_b38;
        g_feScreenTimer = g_fe_557838;
        g_feScreenPhase = 3;
        PlayFeStartSound();
    }
    return true;
}

// FUNCTION: 0x00078160 ?Func_78160@C_vt_003ABFEC@@QAE_NXZ
// Phase-5 menu of the entry list at +0x14 (position) / +0x16 (count): accept picks an enabled entry,
// up/down move the position.
bool C_vt_003ABFEC::Func_78160()
{
    char *self = (char *)this;
    if (g_race.input.MenuAccept(0)) {
        unsigned pos = *(unsigned short *)(self + 0x14);
        if (self[0x1C + pos * 8] != 0)
            return true;
        *(int *)(self + 4) = pos;
        bool *netFlag = (bool *)((char *)&g_netSession + 0x9A55);
        if (pos == 3 && !*netFlag) {
            *netFlag = true;
            *(int *)(self + 0x10) = 0;
            const unsigned short **strings = g_textBank->strings;
            const unsigned short *text = strings[0x3E20 / 4];
            const unsigned short *button1 = 0;
            const unsigned short *button2 = 0;
            if (g_promptButtons[4].first <= 9)
                button1 = strings[g_buttonTextIds[g_promptButtons[4].first]];
            if (g_promptButtons[4].second <= 9)
                button2 = strings[g_buttonTextIds[g_promptButtons[4].second]];
            g_widgetMgr.m_w0E70.SetPromptTexts(2, text, button1, button2, 15, false);
            return true;
        }
        int player = g_onlinePlayers[4].m_pad00[0];
        g_fe_557A68 = 0;
        g_feFlag_55927F = false;
        g_feScreenTimer = g_fe_557838;
        g_feScreenPhase = 3;
        g_fe_557A6C = player;
        PlayFeStartSound();
        return true;
    }
    if (g_race.input.MenuUp(0)) {
        unsigned short pos = *(unsigned short *)(self + 0x14);
        if (pos != 0) {
            *(unsigned short *)(self + 0x14) = pos - 1;
            return true;
        }
    }
    if (g_race.input.MenuDown(0)) {
        unsigned short pos = *(unsigned short *)(self + 0x14);
        if (pos + 1 < *(unsigned short *)(self + 0x16))
            *(unsigned short *)(self + 0x14) = pos + 1;
    }
    return true;
}

// FUNCTION: 0x000782c0
// Per-frame update (slot 0): phase 0 polls the prompt, phase 1 runs 0x78160.
void C_vt_003ABFEC::Slot0()
{
    if (g_feScreenPhase == 5) {
        switch (*(int *)&m_data[0xC]) {
        case 0:
            PollPrompt();
            return;
        case 1:
            Func_78160();
            return;
        }
    }
}
