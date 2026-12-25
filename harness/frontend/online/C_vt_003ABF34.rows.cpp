// LTCG stand-ins for the callees of ShowRows 0x9FC20 (src/frontend/online/C_vt_003ABF34.cpp), with the
// conventions read off the original (copied from the ABF9C / AC0F0 / ABF94 drivers), plus the .data
// constants it passes by address.
#include "frontend/online/screens_C_vt_003ABF34.h"
#include "frontend/widgetmgr.h"
#include "frontend/felist.h"
#include "core/vec4.h"
#include "common/conv.h"
#include "common/pin.h"

static void (*volatile g_rowsClob)();
static volatile int g_rowsSink[16];
static volatile float g_rowsF;
static CVec2 *volatile g_rowsAligned;
static CVec4 *volatile g_rowsAligned16;
#define ROWS_ALIGNED_FRAME() CVec2 rows_v(1.0f, 2.0f); g_rowsAligned = &rows_v

// The .data constants ShowRows passes by address (48.0 / 544.0 / 0.5 pairs) and the pop-up's metrics.
CVec2 g_fe_405480, g_fe_405488, g_fe_405490, g_fe_405498, g_fe_4054A0;  extern CVec2 g_fe_56EB68;  extern CVec2 g_fe_4A2FD0;
extern float g_fe_56EB54;

// 0xECA20 CB3TableComponent::Func_ECA20: this and four pointers on the stack (ret 0x14), calls out.
bool CB3TableComponent::Func_ECA20(const void *a, const void *b, const void *c, const void *d)
{
    CONV_STACK_THIS(); CONV_STACK(a); CONV_STACK(b); CONV_STACK(c); CONV_STACK(d);
    ROWS_ALIGNED_FRAME();
    g_rowsSink[0] = (int)a + (int)b + (int)c + (int)d;
    g_rowsClob();
    return true;
}
// 0xED6C0 CB3TableComponent::Func_ED6C0: this on the stack (ret 4), calls out; realigns the frame.
void CB3TableComponent::Func_ED6C0() { CONV_STACK_THIS(); ROWS_ALIGNED_FRAME(); g_rowsSink[1] = m_10; g_rowsClob(); }
// 0xE2880 C_vt_003AB5D8::Init: this and anchor on the stack, list=EAX, pivot=ECX, height=XMM0, ret 8; realigns to 16.
bool C_vt_003AB5D8::Init(const CVec2 *anchor, const CVec2 *pivot, const CFeListPos *list, float height)
{
    CONV_STACK_THIS();
    CONV_STACK(anchor);
    g_rowsSink[4] = list->pos << (int)pivot;
    g_rowsSink[5] = (int)pivot->x;
    g_rowsF = height;
    CVec4 al;
    al.x = 1.0f;
    g_rowsAligned16 = &al;
    g_rowsClob();
    g_rowsSink[6] = (int)anchor->x;
    return true;
}
// 0x1C4750 FeDrawCellText (cdecl): writes the cell's size to out and clobbers.
struct CFeStyledCell;
void FeDrawCellText(CVec2 *out, int unused, CFeStyledCell *cell)
{
    CONV_STACK(out); CONV_STACK(unused); CONV_STACK(cell);      // the game's body never reads the second argument
    g_rowsSink[7] = (int)cell;
    out->x = g_rowsF;
    out->y = g_rowsF;
    g_rowsClob();
}
