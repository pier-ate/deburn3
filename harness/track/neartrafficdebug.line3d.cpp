// track/neartrafficdebug extra (esc674): the real CLine3D::Draw 0x14090 (src/app/appstate.cpp) in place of the driver stand-in.
// HARNESS-LINK: d3d8ltcg.lib xgraphicsltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED
#include "../app/line3d_real.h"
