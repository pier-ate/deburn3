// render2d/sprites extra (esc675): the REAL batch2d.cpp bodies of Draw2DRects 0x1C7430, Draw2DTexturedStrip
// 0x1C7710, Draw2DFlatRects 0x1C75C0 and Flush2D (see render2d006_real.h). Found with the esc674 sublink method
// (0x1C5500: render2d/sprites alone 234, + render2d/batch2d 31; harness 104 -> 21, the ltcgfull score).
// HARNESS-LINK: d3d8ltcg.lib xgraphicsltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED
#include "render2d006_real.h"
