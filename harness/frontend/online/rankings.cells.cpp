// Globals and callbacks of CB3OnlineRecordsDisplayMenuPage::BuildTable (0xB1660), p411_fron. The two draw
// callbacks (0x1C3750 / 0x1C4750) only have their addresses stored.
#include "frontend/online/rankings.h"
#include "frontend/fesprite.h"
#include "common/pin.h"
#include "render/graphicsmgr.h"

struct CFont;
static volatile int g_clSink;
struct CFeIconXform; struct CFeStyledCell; struct CFeTextCell;      // cell callback argument types (cg1/fenode.h)
void DrawFeCellFitB(const CVec2 *pos, const CVec2 *limit, unsigned short *buf, const CFeIconXform *xf, CFeStyledCell *cell) { ASM_OPAQUE(); g_clSink = 1; }
void FeGetCellTextSize(CVec2 *out, int unused, CFeStyledCell *cell) { g_clSink = 2; }
extern int g_rankingsCaptionIds[];
void *volatile g_clEscape[] = { &g_graphicsManager.m_fontSmall, &g_frontEndShared.m_text };
