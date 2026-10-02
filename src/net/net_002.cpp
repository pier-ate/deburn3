// A front-end panel sprite (config/tu_split.csv tu 345, 0xFA780-0xFAD30). Filed under net/ by the
// split, but it is front-end 2D code (see include/net/fesprites.h). 0xFA840 (the draw callback)
// is decompiled below.
#include <string.h>
#include "net/fesprites.h"
#include "frontend/feview.h"

// FUNCTION: 0x000fa780 ?SetupPanel@CFeSpriteSetup@@
void CFeSpriteSetup::SetupPanel(const CVec2 *anchor, const CVec2 *pivot, const CVec2 *size)
{
    invSize = CVec2(1.0f / size->x, 1.0f / size->y);
    pos = *anchor - *pivot * *size;
    this->size = *size;
    colour = g_feWhite;
    draw = DrawFePanel;
}

// FUNCTION: 0x000fac70  (NONMATCHING: the game keeps the bounds pointer on the stack (loaded once into EAX, ret caller-pop, three callee-saved registers pushed up front); here it arrives in EDI. memcpy, struct copy and a float loop all give EDI; the pass A stand-in also does not take the record in EBX)
void FeEndView(int unused, const CFeBounds *bounds)
{
    CFeViewRecord *rec = g_feViewRecord;
    if (g_2dBatchCount > 0)
        Flush2D();
    Finish2D();
    rec->header[0] = g_feViewHeader[0];
    rec->header[1] = g_feViewHeader[1];
    memcpy(&rec->bounds, bounds, sizeof(rec->bounds));
    rec->m_20 = 0.0f;
    rec->m_24 = 0.0f;
    rec->m_28 = 0.0f;
    rec->m_30 = true;
    if (g_feViewPasses && g_race.current != &g_special) {
        FeViewPassA(rec);
        FeViewPassB(rec);
    }
    FeReleaseHandle(g_feView->handle);
    g_feView = 0;
    g_feViewRecord = 0;
    g_graphicsManager.RenderWater(0);
    Present2D();
}
