// A front-end panel sprite with two parameters (config/tu_split.csv tu 347, 0xFAD30-0xFB810).
// Front-end 2D code filed under net/ (see include/net/fesprites.h). The draw callback 0xFAE00 is in
// src/net/net_004_panelex.cpp: 22 harness drivers include this file next to their own DrawFePanelEx stand-in.
#include "net/fesprites.h"
#include "frontend/fefade.h"

// FUNCTION: 0x000fad30 ?SetupPanelEx@CFeSpriteSetup@@
void CFeSpriteSetup::SetupPanelEx(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size, int a,
                                  int b)
{
    invSize = CVec2(1.0f / size->x, 1.0f / size->y);
    m_28 = a;
    *(int *)&m_2C = b;
    pos = *anchor - *pivot * *size;
    this->size = *size;
    colour = g_feFade.m_white;
    draw = DrawFePanelEx;
}

// ==== data this file owns (b5x; tools/defdata.py, values and order from the XBE) ====
#include "core/startvalue.h"
float g_fePanelEdge = StartValue(1.0f);                  // 0x00572814
float g_fePanelLineW = StartValue(1.9f);                 // 0x00572808
CVec2 g_fePanelUvFill[2] = { CVec2(0.96875f, 0.96875f), CVec2(1.0f, 1.0f) }; // 0x005727F8
CVec2 g_fePanelUvOpen[2] = { CVec2(0.0f, 0.0f), CVec2(1.0f, 1.0f) }; // 0x005727E0
CVec2 g_fePanelUvClosed[2] = { CVec2(1.0f, 1.0f), CVec2(0.0f, 0.0f) }; // 0x00572838
// ==== end of data ====
