// esc335: 2D callees the frontend/render_010 harness left to /FORCE:UNRESOLVED (foldaudit FOLD/CALL unres row of
// 0xF9CE0). Game shapes: Draw2DFlatRects 0x1C75C0 (rects=EAX, colour=ECX, origin/count on the stack, caller-pop),
// DrawFeColouredQuad 0x1C7EC0 (corners=EAX, origin/count/colours on the stack, caller-pop). Distinct sinks (esc330).
#include "core/vec4.h"
#include "cg1/twod.h"
#include "core/conv.h"

static void (*volatile g_r10fp)();
static volatile int g_r10sink[6];
void Draw2DFlatRects(const CVec2 *rects, const CVec4 *colour, const CVec2 *origin, int count)
{
    CONV_STACK(origin); CONV_STACK(count);
    g_r10sink[0] = (int)(rects->x + colour->x + origin->x) + count;
    g_r10fp();
}
void DrawFeColouredQuad(const CVec2 *origin, const CVec2 *corners, int count, const CVec4 *colours)
{
    CONV_STACK(origin); CONV_STACK(count); CONV_STACK(colours);
    g_r10sink[1] = (int)corners;
    g_r10fp();
    g_r10sink[2] = (int)origin;
    g_r10sink[3] = (int)colours + count;
}
