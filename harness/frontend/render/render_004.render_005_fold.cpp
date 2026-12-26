// esc335: 2D-library callees the render_005 harness left to /FORCE:UNRESOLVED (foldaudit FOLD/CALL unres row of
// 0xF8B90). Game shapes: Flush2D 0x1C69C0 (no params), Set2DMode 0x1C82E0 (mode=ESI), Draw2DColouredVerts
// 0x1C7960 (pts=EAX, four on the stack, caller-pop, aligned frame). Distinct sinks (esc330).
#include "cg1/twod.h"
#include "core/conv.h"
#include "common/align.h"

static void (*volatile g_r5fp)();
static volatile int g_r5sink[8];
// esc676: Flush2D = the real render2d_006.cpp body (r2d6 case file).
// esc676: Set2DMode = the real render2d_006.cpp body (r2d6 case file).
// esc676: Draw2DColouredVerts = the real render2d_006.cpp body (r2d6 case file).
