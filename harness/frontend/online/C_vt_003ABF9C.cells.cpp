// Globals and callbacks of COnlineScreen3ABF9C::Func_B1660 (0xB1660), p411_fron. The two draw
// callbacks (0x1C3750 / 0x1C4750) only have their addresses stored.
#include "frontend/online/screens_C_vt_003ABF9C.h"
#include "frontend/fesprite.h"
#include "common/pin.h"

struct CFont;
static volatile int g_clSink;
struct CFeIconXform; struct CFeStyledCell; struct CFeTextCell;      // cell callback argument types (cg1/fenode.h)
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell) { ASM_OPAQUE(); g_clSink = 1; }
void FeDrawCellText(CVec2 *out, int unused, CFeStyledCell *cell) { g_clSink = 2; }
extern int g_settingsCaptionIds[];
CFont *g_fontSmall;
CVec4 g_feTextColour;
void *volatile g_clEscape[] = { &g_fontSmall, &g_feTextColour };
