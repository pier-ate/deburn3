// Front-end widget C_vt_003AB5B8 (config/tu_split.csv tu 292, 0xC2360-0xC2D90, g_widgetMgr+0x4B00).
// Only Init is decompiled so far.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "core/hconst/h6.h"
#include "frontend/widgetmgr.h"
#include "frontend/feheap.h"

static __forceinline void SetColour(CVec4 &dst, float x, float y, float z, float w)
{
    CVec4 c;
    c.x = x;
    c.y = y;
    c.z = z;
    c.w = w;
    dst = c;
}

// FUNCTION: 0x000c2360 (NONMATCHING the game does `add [g_feNextLayer],2` right after the layer store and the g_feWidgets link before the colour stores; we load/add the register later; tried: Register(2), open-coded, unescaped globals)
// Registers the widget (2 layers) and sets its colours (grey and a half-transparent black) and the
// four-entry id tables at +0x50 and +0x60 to {0, -1, -2, -3}.
void C_vt_003AB5B8::Init()
{
    Register(2);
    SetColour(Raw<CVec4>(0x70), 0.0f, 0.0f, 0.0f, 0.5f);
    SetColour(Raw<CVec4>(0x80), 0.6f, 0.6f, 0.6f, 1.0f);
    SetColour(Raw<CVec4>(0x90), 0.298039f, 0.298039f, 0.298039f, 1.0f);
    SetColour(Raw<CVec4>(0xa0), 0.298039f, 0.298039f, 0.298039f, 1.0f);
    SetColour(Raw<CVec4>(0xb0), 0.298039f, 0.298039f, 0.298039f, 1.0f);
    SetColour(Raw<CVec4>(0xc0), 0.6f, 0.6f, 0.6f, 1.0f);
    SetColour(Raw<CVec4>(0xd0), 0.6f, 0.6f, 0.6f, 0.5f);
    Raw<float>(0xe0) = 0.0f;
    Raw<int>(0x60) = 0;
    Raw<int>(0x64) = -1;
    Raw<int>(0x68) = -2;
    Raw<int>(0x6c) = -3;
    Raw<int>(0x50) = 0;
    Raw<int>(0x54) = -1;
    Raw<int>(0x58) = -2;
    Raw<int>(0x5c) = -3;
}
