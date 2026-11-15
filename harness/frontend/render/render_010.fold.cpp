// esc335: 2D callees the frontend/render_010 harness left to /FORCE:UNRESOLVED (foldaudit FOLD/CALL unres row of
// 0xF9CE0). Game shapes: Draw2DFlatRects 0x1C75C0 (rects=EAX, colour=ECX, origin/count on the stack, caller-pop),
// DrawFeColouredQuad 0x1C7EC0 (corners=EAX, origin/count/colours on the stack, caller-pop). Distinct sinks (esc330).
#include "core/vec4.h"
#include "cg1/twod.h"
#include "core/conv.h"

static void (*volatile g_r10fp)();
static volatile int g_r10sink[6];
// esc676: Draw2DFlatRects = the real render2d_006.cpp body (r2d6 case file).
// esc676: DrawFeColouredQuad = the real render2d_006.cpp body (r2d6 case file).
