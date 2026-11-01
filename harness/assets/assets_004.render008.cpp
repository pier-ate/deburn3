// TransformPointsSSE (0x38C00) is a plain function of render_008 (inline-asm SSE loop, opaque to
// LTCG as in the game): link the real one (esc264, from ddc's harness).
#include "../../src/render/render_008.cpp"
#include "../render/rw.standins.cpp"       // render_008's RenderWare state globals
