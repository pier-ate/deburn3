// esc335: symbols the render_004 harness left to /FORCE:UNRESOLVED (all at one address, foldaudit FOLD unres rows of
// 0xF7C20 / 0xF6DC0). Game shapes: Flush2D 0x1C69C0 (no params), Set2DMode 0x1C82E0 (mode=ESI),
// Draw2DColouredVerts 0x1C7960 (pts=EAX, four on the stack, caller-pop, aligned frame). Distinct sinks (esc330).
#include "cg1/twod.h"
#include "core/conv.h"
#include "common/align.h"

C2DTexture  *g_2dTexture;               // 0x004A1B78
unsigned int g_2dBatchCount;            // 0x004A1B9C
C2DTexture  *g_2dBoundTexture;          // 0x0075DB70
CVec2 g_feGlowOffsets[8];               // 0x00408FE0

static void (*volatile g_r4fp)();
static volatile int g_r4sink[8];
// esc676: Flush2D = the real render2d_006.cpp body (r2d6 case file).
// esc676: Set2DMode = the real render2d_006.cpp body (r2d6 case file).
// esc676: Draw2DColouredVerts = the real render2d_006.cpp body (r2d6 case file).
