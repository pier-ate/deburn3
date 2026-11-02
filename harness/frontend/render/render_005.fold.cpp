// esc335: 2D-library callees the render_005 harness left to /FORCE:UNRESOLVED (foldaudit FOLD/CALL unres row of
// 0xF8B90). Game shapes: Flush2D 0x1C69C0 (no params), Set2DMode 0x1C82E0 (mode=ESI), Draw2DColouredVerts
// 0x1C7960 (pts=EAX, four on the stack, caller-pop, aligned frame). Distinct sinks (esc330).
#include "cg1/twod.h"
#include "core/conv.h"
#include "common/align.h"

static void (*volatile g_r5fp)();
static volatile int g_r5sink[8];
void Flush2D() { g_r5fp(); g_2dBatchCount = 0; }
void Set2DMode(int mode) { g_r5sink[0] = mode; g_r5fp(); g_r5sink[1] = mode; }
void Draw2DColouredVerts(const CVec2 *origin, const CVec2 *pts, int count, const CVec2 *uvs, const CVec4 *colours)
{
    CONV_STACK(origin); CONV_STACK(count); CONV_STACK(uvs); CONV_STACK(colours);
    ALIGN_NEED();
    g_r5sink[2] = (int)pts;
    g_r5fp();
    g_r5sink[3] = (int)origin;
    g_r5sink[4] = count;
    g_r5sink[5] = (int)uvs;
    g_r5sink[6] = (int)colours;
}
