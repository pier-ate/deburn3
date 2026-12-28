// assets/hulldebug extra (esc675, esc674's merge item): the real CLine3D::Draw 0x14090 and CText3D::Draw 0x141D0
// (src/app/appstate.cpp) in place of the driver stand-ins, which wrote a.x / b.x and pos.x.
// HARNESS-LINK: d3d8ltcg.lib xgraphicsltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED
#include "../app/line3d_real.h"
