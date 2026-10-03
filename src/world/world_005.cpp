// Static-world mesh-group list (config/tu_split.csv tu 503, 0x19B1B0-0x19B1E0, .CRT$XCU segment
// 484; header blocks H1 H2 H3 H5 H4).
#include "core/hconst.h"                // H1 H2 H3 H5 H4
#include "world/staticworld.h"

// FUNCTION: 0x0019b1b0
void CMeshRenderer::RenderList(CMeshGroupList *list)
{
    for (int i = 0; i < list->count; i++)
        RenderGroup(&list->groups[i]);
}
