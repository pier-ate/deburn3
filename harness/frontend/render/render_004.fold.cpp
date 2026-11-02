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
void Flush2D() { g_r4fp(); g_2dBatchCount = 0; }
void Set2DMode(int mode) { g_r4sink[0] = mode; g_r4fp(); g_r4sink[1] = mode; }
void Draw2DColouredVerts(const CVec2 *origin, const CVec2 *pts, int count, const CVec2 *uvs, const CVec4 *colours)
{
    CONV_STACK(origin); CONV_STACK(count); CONV_STACK(uvs); CONV_STACK(colours);
    ALIGN_NEED();
    g_r4sink[2] = (int)pts;
    g_r4fp();
    g_r4sink[3] = (int)origin;
    g_r4sink[4] = count;
    g_r4sink[5] = (int)uvs;
    g_r4sink[6] = (int)colours;
}
