// Harness driver for src/frontend/widgets/widgets_008.cpp.
#include "frontend/fedraw.h"
#include "common/pin.h"

static void (*volatile g_clobIcon)();
static volatile float g_sinkIcon;
void DrawFeIcon(CVec2 *pos, const CVec2 *size, int a, int b, CFeIconRow *row)
{
    g_clobIcon();
    g_sinkIcon = pos->x + size->y + a + b + row->spacing;
}
PIN_FUNC(DrawFeIcon);

// Called through a pointer in the game.
typedef void (*PFN_IconRow)(const CVec2 *, const CVec2 *, int, int, CFeIconRow *);
PFN_IconRow volatile g_iconRowFn = &DrawFeIconRow;

extern "C" __declspec(dllexport) void HarnessEntry_widgets_008(const CVec2 *pos, const CVec2 *size, CFeIconRow *row)
{
    g_iconRowFn(pos, size, 1, 2, row);
}
