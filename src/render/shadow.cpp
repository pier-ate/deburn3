// shadow (config/tu_split.csv tu 80, 0x43350-0x43FC0, .CRT$XCU segment 74).
// Only the small state helper is decompiled so far. Not yet attempted: 0x43350, 0x43570, 0x43850,
// 0x43920 (16 callers), 0x43BF0 (texture-bind helper, texture in EAX, 18 callers), 0x43D40,
// 0x43DF0, 0x43EC0 (needs a SetVertexShaderConstant4 stand-in: register in ECX, data in EDX) and
// 0x43EF0.
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include <xtl.h>
#include "rw/rwcore.h"

extern unsigned char g_shadowFlag;      // 0x004A1D29 (placeholder name)

// FUNCTION: 0x00043b80
// Back to normal alpha blending (16 callers across the game).
void ResetAlphaBlend()
{
    g_shadowFlag = 0;
    RwXbSetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    RwXbSetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
}
