// HARNESS-LINK: d3d8ltcg.lib xgraphicsltcg.lib xboxkrnl.lib /FORCE:UNRESOLVED /FORCE:MULTIPLE
// The real caller and the real CLine3D::Draw 0x14090 (esc674): CAppState::DrawDebug 0x13FB0 and its TU.
// i5v: with trackdebugdraw.drawhulls.cpp this is the smallest set of whole-program objects that gives DrawCollisionTris 0x116E30
// its code of the full link (60 -> 0): both debug passes real, both called from the real DrawDebug.
#include "../../src/app/appstate.cpp"
