// hud/stylisedtext2d extra (esc675): the REAL batch2d.cpp bodies of Draw2DTexturedStrip 0x1C7710, Draw2DColouredVerts,
// Flush2D and Set2DMode for the prompt draw callbacks (see harness/cg1/render2d/render2d006_real.h).
// No d3d8ltcg.lib here: the driver defines D3DDevice_SetPalette itself (LNK2005 against the library's).
// HARNESS-LINK: /FORCE:UNRESOLVED
// pb2: g_2dScratch is batch2d.cpp's own now; its copy here has another name, so that the driver's stays the first one in the program (see there).
#define g_2dScratch g_2dScratchOfBatch2d
#include "../cg1/render2d/render2d006_real.h"
