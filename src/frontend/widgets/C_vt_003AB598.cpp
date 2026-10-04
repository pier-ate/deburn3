// Front-end widget C_vt_003AB598 (config/tu_split.csv tu 314, 0xD5DD0-0xD6160, .CRT$XCU segment
// 299: headers H1 H2 H3 H5 H4 H6). Not decompiled yet: 0xD5DD0 (set-up, this=EBX), 0xD5F30
// (slides the bars; this=ECX, the phase fraction in XMM4) and 0xD6070 (slot 0, which calls it).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/C_vt_003AB598.h"
#include "game/raceobj.h"
#include "frontend/fecommon.h"
#include "frontend/screenmgr.h"
#include "core/vec4.h"

// FUNCTION: 0x000d6070 (NONMATCHING block layout: orig branches `jle slide; cmp 5; jne zero; jmp end; slide: call; zero:` (slide block after the tests, falls into the w=0 store); ours puts slide first and re-tests phase==5; tried: nested if, goto keep, Ghidra form, merged conditions, w=0 in each arm)
// Slot 0: slide the bars while the screen phase is 2..4, and tint both icons with the camera
// target colour (fully transparent unless the phase is 5).
void C_vt_003AB598::Slot0(int arg)
{
    CVec4 colour = *(const CVec4 *)g_feCameraTarget;
    int phase = g_feScreenPhase;
    if (phase >= 2) {
        if (phase <= 4)
            SlideBars(g_fe_557A60);
        else if (phase == 5)
            goto keep;
    }
    colour.w = 0.0f;
keep:
    m_iconA->colour = colour;
    m_iconB->colour = colour;
}

// FUNCTION: 0x000d60f0
// Slot 1: free the sprites; the bars exist only outside special events.
void C_vt_003AB598::Release()
{
    int layer = m_layer;
    m_active = false;
    g_feTexDict.Free(m_iconA, layer + 1);
    m_iconA = 0;
    g_feTexDict.Free(m_iconB, layer + 1);
    m_iconB = 0;
    if (!(g_race.current && g_race.current == &g_special)) {
        g_feTexDict.Free(m_barA, layer);
        m_barA = 0;
        g_feTexDict.Free(m_barB, layer);
        m_barB = 0;
    }
}
