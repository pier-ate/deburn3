// Prompt screen C_vt_003ABFEC (config/tu_split.csv tu 201, 0x780D0-0x787C0).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/fescreen.h"
#include "frontend/widgetmgr.h"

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
