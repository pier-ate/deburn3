// TransformPointsSSE (0x38C00) is a plain function of render/trailend (inline-asm SSE loop, opaque to
// LTCG as in the game): link the real one (esc264, from ddc's harness).
#include "../../src/render/trailend.cpp"
#include "../render/rw.standins.cpp"       // render/trailend's RenderWare state globals
