// Stand-ins for the callees and data of C_vt_003ABED4_Layout (0x837F0), p514_mix: the text-box widget's
// Func_ECB60, the cell draw callbacks whose addresses the layout stores, and the globals it reads.
#include "frontend/screenmgr.h"
#include "frontend/widgetmgr.h"
#include "cg1/fenode.h"
#include "frontend/fedraw.h"
#include "common/conv.h"
#include "core/vec4.h"

static void (*volatile g_lyFp)();
static volatile int g_lySink[16];

CFont *g_fontSmall;                                     // 0x4D6188
CFont *g_font;                                          // 0x4D6180
CTexture *g_feTexture4646C8;                            // 0x4646C8
CVec4 g_feColour5577E0, g_feColour5577F0;               // 0x5577E0, 0x5577F0
CVec4 g_feColourSelected;                               // 0x557890
CVec4 g_feWhite;                                        // 0x557990 (the layout reads it as a CVec4: movaps)
void *volatile g_lyEsc[] = { &g_fontSmall, &g_font, &g_feTexture4646C8, &g_feColour5577E0, &g_feColour5577F0,
                             &g_feColourSelected, &g_feWhite };

// 0xECB60: this and c, d, flag, e, f on the stack (ret 0x18), a=EAX, b=ECX; realigns the frame.
bool CB3TableComponent::Func_ECB60(void *c, void *b, int a, void *d, bool flag, const void *e, const void *f)
{
    CONV_STACK_THIS(); CONV_STACK(c); CONV_STACK(d); CONV_STACK(flag); CONV_STACK(e); CONV_STACK(f);
    // a is stored first and the aligned local comes after the call, else a and b swap registers (h1l; not in the conv line)
    g_lySink[1] = a;
    g_lyFp();
    CVec4 al;
    al.x = 1.0f;
    g_lySink[0] = (int)&al;
    g_lySink[2] = (int)b;
    g_lySink[3] = (int)b + 1;
    g_lySink[4] = (int)c + (int)d + flag + (int)e + (int)f;
    return true;
}
// Cell callbacks: only their addresses are stored (0x1C3750, 0x1C4750, 0x1C4030, 0x1C4950, 0x1C4320, 0x1C4A00).
struct CFeIconXform; struct CFeStyledCell; struct CFeTextCell;      // cell callback argument types (cg1/fenode.h)
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell) { g_lySink[5] = 1; }
void FeDrawCellText(CVec2 *out, int unused, CFeStyledCell *cell) { g_lySink[6] = 2; }
void DrawFeCellTextFit(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeTextCell *cell) { g_lySink[7] = 3; }
void FeTextCellSize(CVec2 *out, int unused, CFeTextCell *cell) { g_lySink[8] = (int)out + unused + (int)cell; g_lyFp(); }
void DrawFeIcon(CVec2 *pos, const CVec2 *size, int a, int b, CFeIconRow *row) { g_lySink[9] = (int)pos + (int)size + a + b + (int)row; g_lyFp(); }
void FeDrawIconTextAt(CVec2 *out, int unused, CFeIconData *data) { g_lySink[10] = (int)out + unused + (int)data; g_lyFp(); }
