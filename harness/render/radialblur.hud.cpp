#include "common/pin.h"
// Stand-ins for the 2D library callees of src/render/radialblur.cpp (0x2FFE0).
#include "core/vec2.h"
#include "core/vec4.h"
#include "core/conv.h"
#include "common/align.h"

static void (*volatile g_hudFp)();
static volatile int g_hudSink;
unsigned int g_2dBatchCount;
static volatile int g_hudBegin, g_hudEnd;
void HudBeginBatch() { g_hudBegin = 1; g_hudFp(); }                 // 0x1C72F0
void HudEndBatch() { g_hudEnd = 2; g_hudFp(); }                   // 0x1C6F30
void Flush2D() { g_hudFp(); g_2dBatchCount = 0; }   // 0x1C69C0
void Set2DMode(int mode)                            // 0x1C82E0 (mode=ESI)
{
    g_hudSink = mode;
    g_hudFp();
    g_hudSink += mode;
}
// 0x1C75C0: rects=EAX, colour=ECX, origin and count on the stack; an 8-aligned frame.
void Draw2DFlatRects(const CVec2 *rects, const CVec4 *colour, const CVec2 *origin, int count)
{ ASM_OPAQUE();   /* esc35: original is opaque (asm, tools/standinaudit.py) */
    CONV_STACK(origin);
    CONV_STACK(count);
    ALIGN_NEED();
    g_hudSink = (int)(rects->x + colour->x + origin->x) + count;
    g_hudFp();
}
