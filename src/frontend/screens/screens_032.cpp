// Front-end screens C_vt_003ABE94 / C_vt_003AC064 slot 0 (config/tu_split.csv tu 243,
// 0x8D6C0-0x8D753, .CRT$XCU segment 232: headers H1 H2 H3 H5 H4 H6).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/fescreen.h"

// FUNCTION: 0x0008d6c0
// Slot 0 of both C_vt_003ABE94 (g_screenMgr+0x37F4) and C_vt_003AC064 (+0xD88): the "press
// start" wait. Once pad 0 confirms, start the fade-out.
void C_vt_003ABE94::Slot0()
{
    if (g_feFade.m_phase == 5 && g_game.input.MenuAccept(0))
        BeginScreenExit(false);
}
