// widgets/gradientbar extra (c1x, Opus): the REAL batch2d.cpp bodies of DrawFeSolidQuad 0x1C7C90 and DrawFeColouredQuad 0x1C7EC0. The driver's
// stand-ins pinned origin / colours and kept the pointers, so DrawFeBar's (0xB53F0) vectors escaped only in the harness.
// HARNESS-LINK: d3d8ltcg.lib xgraphicsltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED
#include "../../cg1/render2d/render2d006_real.h"
